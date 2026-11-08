#include "ota_update.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "api.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "http_api.h"
#include "network.h"
#include "ota.h"

namespace autopot {

namespace {

const char* TAG = "ota";

constexpr uint64_t kSelfTestTimeoutMs = 120000;
constexpr size_t kChunk = 4096;

#ifdef AUTOPOT_OTA_SELFTEST_FAIL
constexpr bool kForceFail = true;  // test build: proves the rollback path
#else
constexpr bool kForceFail = false;
#endif

void self_test_task(void* arg) {
    auto* api = static_cast<ApiState*>(arg);
    const int64_t start_us = esp_timer_get_time();
    uint32_t last_ticks = api->loop_ticks.load();
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        const uint32_t ticks = api->loop_ticks.load();
        const SelfTestInputs in{network_is_connected(), http_api_running(), ticks != last_ticks,
                                kForceFail};
        last_ticks = ticks;
        const uint64_t elapsed = static_cast<uint64_t>(esp_timer_get_time() - start_us) / 1000;
        const SelfTestVerdict verdict = self_test(in, elapsed, kSelfTestTimeoutMs);
        if (verdict == SelfTestVerdict::kValid) {
            esp_ota_mark_app_valid_cancel_rollback();
            ESP_LOGI(TAG, "self-test passed after %llu ms: image marked valid",
                     static_cast<unsigned long long>(elapsed));
            break;
        }
        if (verdict == SelfTestVerdict::kRollback) {
            ESP_LOGE(TAG, "self-test failed (wifi %d, http %d, loop %d, forced %d): rolling back",
                     in.wifi_connected, in.http_running, in.control_loop_ticking, in.force_fail);
            esp_ota_mark_app_invalid_rollback_and_reboot();
            break;  // only reached if no other slot is valid
        }
    }
    vTaskDelete(nullptr);
}

esp_err_t send(httpd_req_t* req, int status, const char* body, size_t len) {
    const char* line = "500 Internal Server Error";
    switch (status) {
        case 200:
            line = "200 OK";
            break;
        case 400:
            line = "400 Bad Request";
            break;
        case 409:
            line = "409 Conflict";
            break;
        case 413:
            line = "413 Payload Too Large";
            break;
        default:
            break;
    }
    httpd_resp_set_status(req, line);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (status != 200) {
        httpd_resp_set_hdr(req, "Connection", "close");  // the rest of the body is not read
    }
    return httpd_resp_send(req, body, static_cast<ssize_t>(len));
}

esp_err_t send_error(httpd_req_t* req, int status, const char* code) {
    char out[64];
    const int len = snprintf(out, sizeof(out), "{\"error\":\"%s\"}", code);
    send(req, status, out, static_cast<size_t>(len));
    return ESP_FAIL;  // closes the connection
}

// Receives exactly len bytes (retries a few timeouts); false when the client went away.
bool receive(httpd_req_t* req, uint8_t* buf, size_t len) {
    size_t got = 0;
    int timeouts = 0;
    while (got < len) {
        const int r = httpd_req_recv(req, reinterpret_cast<char*>(buf + got), len - got);
        if (r == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) {
            continue;
        }
        if (r <= 0) {
            return false;
        }
        got += static_cast<size_t>(r);
    }
    return true;
}

// Reads and discards the rest of a refused upload so the client receives the answer
// instead of a connection reset (the body is at most one OTA slot).
void drain(httpd_req_t* req, size_t remaining) {
    static uint8_t sink[1024];
    while (remaining > 0) {
        const size_t n = std::min(remaining, sizeof(sink));
        if (!receive(req, sink, n)) {
            return;
        }
        remaining -= n;
    }
}

void restart_later(void* /*arg*/) {
    esp_restart();
}

void schedule_restart() {
    static esp_timer_handle_t timer = nullptr;
    if (timer == nullptr) {
        const esp_timer_create_args_t args = {.callback = &restart_later,
                                              .arg = nullptr,
                                              .dispatch_method = ESP_TIMER_TASK,
                                              .name = "ota_restart",
                                              .skip_unhandled_events = false};
        esp_timer_create(&args, &timer);
    }
    esp_timer_start_once(timer, 1000 * 1000);
}

}  // namespace

void start_ota_self_test(ApiState* api) {
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(running, &state) != ESP_OK ||
        state != ESP_OTA_IMG_PENDING_VERIFY) {
        return;
    }
    ESP_LOGW(TAG, "new image %s in %s pending verify: self-test running",
             esp_app_get_description()->version, running->label);
    xTaskCreate(&self_test_task, "ota_selftest", 3072, api, 3, nullptr);
}

esp_err_t handle_ota_upload(httpd_req_t* req) {
    static uint8_t buf[kChunk];
    static char out[192];
    const esp_partition_t* target = esp_ota_get_next_update_partition(nullptr);
    if (target == nullptr) {
        return send_error(req, 500, "no_ota_slot");
    }
    char query[32] = {};
    httpd_req_get_url_query_str(req, query, sizeof(query));
    const bool force = ota_force_requested(query);
    const size_t total = req->content_len;
    const char* current = esp_app_get_description()->version;

    const OtaVerdict size = check_ota_size(total, target->size);
    if (size != OtaVerdict::kAccept) {
        const size_t len = write_ota_refused_response(size, current, "", out, sizeof(out));
        send(req, ota_http_status(size), out, len);
        return ESP_FAIL;
    }

    size_t chunk = std::min(total, kChunk);
    if (!receive(req, buf, chunk)) {
        return ESP_FAIL;
    }
    char next[33];
    if (!read_image_version(buf, chunk, next, sizeof(next))) {
        drain(req, total - chunk);
        return send_error(req, 400, "invalid_image");
    }
    const OtaVerdict verdict = check_ota(current, next, total, target->size, force);
    if (verdict != OtaVerdict::kAccept) {
        drain(req, total - chunk);
        const size_t len = write_ota_refused_response(verdict, current, next, out, sizeof(out));
        send(req, ota_http_status(verdict), out, len);
        return ESP_FAIL;
    }

    ESP_LOGW(TAG, "OTA %s -> %s (%u bytes) into %s%s", current, next, static_cast<unsigned>(total),
             target->label, force ? " (forced)" : "");
    esp_ota_handle_t handle = 0;
    esp_err_t err = esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_begin: %s", esp_err_to_name(err));
        return send_error(req, 500, "ota_begin_failed");
    }
    size_t written = 0;
    while (true) {
        err = esp_ota_write(handle, buf, chunk);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "esp_ota_write: %s", esp_err_to_name(err));
            esp_ota_abort(handle);
            return send_error(req, 500, "ota_write_failed");
        }
        written += chunk;
        if (written >= total) {
            break;
        }
        chunk = std::min(total - written, kChunk);
        if (!receive(req, buf, chunk)) {
            ESP_LOGE(TAG, "upload aborted after %u bytes", static_cast<unsigned>(written));
            esp_ota_abort(handle);
            return ESP_FAIL;
        }
    }
    err = esp_ota_end(handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_end: %s", esp_err_to_name(err));
        return send_error(req, 400, "invalid_image");
    }
    err = esp_ota_set_boot_partition(target);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_ota_set_boot_partition: %s", esp_err_to_name(err));
        return send_error(req, 500, "ota_switch_failed");
    }
    const size_t len = write_ota_done_response(next, current, out, sizeof(out));
    send(req, 200, out, len);
    ESP_LOGW(TAG, "update written, restarting into %s", next);
    schedule_restart();
    return ESP_OK;
}

}  // namespace autopot
