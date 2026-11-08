#include "http_api.h"

#include "esp_http_server.h"
#include "esp_log.h"
#include "mdns.h"
#include "nvs_config_store.h"

namespace autopot {

namespace {

const char* TAG = "http_api";

constexpr const char* kHostname = "autopot";
constexpr const char* kInstanceName = "Cannabis Autopot";
constexpr size_t kMaxBody = 1024;
constexpr size_t kMaxResponse = 2048;

ApiState* g_state = nullptr;
httpd_handle_t g_server = nullptr;

// Copies under the mutex; the HTTP task never holds it while sending.
template <typename T>
T locked_copy(const T& source) {
    xSemaphoreTake(g_state->mutex, portMAX_DELAY);
    T copy = source;
    xSemaphoreGive(g_state->mutex);
    return copy;
}

const char* status_line(int code) {
    switch (code) {
        case 200:
            return "200 OK";
        case 400:
            return "400 Bad Request";
        case 409:
            return "409 Conflict";
        case 413:
            return "413 Content Too Large";
        default:
            return "500 Internal Server Error";
    }
}

esp_err_t send_json(httpd_req_t* req, int code, const char* body, size_t len) {
    httpd_resp_set_status(req, status_line(code));
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, body, static_cast<ssize_t>(len));
}

esp_err_t send_error(httpd_req_t* req, int code, const char* error) {
    char body[64];
    const int len = snprintf(body, sizeof(body), "{\"error\":\"%s\"}", error);
    return send_json(req, code, body, static_cast<size_t>(len));
}

// Reads the request body into buf (NUL-terminated). Returns false and answers on errors.
bool read_body(httpd_req_t* req, char* buf, size_t cap, size_t* len) {
    if (req->content_len >= cap) {
        send_error(req, 413, "body_too_large");
        return false;
    }
    size_t received = 0;
    while (received < req->content_len) {
        const int r = httpd_req_recv(req, buf + received, req->content_len - received);
        if (r == HTTPD_SOCK_ERR_TIMEOUT) {
            continue;
        }
        if (r <= 0) {
            send_error(req, 400, "read_failed");
            return false;
        }
        received += static_cast<size_t>(r);
    }
    buf[received] = '\0';
    *len = received;
    return true;
}

esp_err_t get_status(httpd_req_t* req) {
    static char out[kMaxResponse];
    const StatusSnapshot snapshot = locked_copy(g_state->status);
    const size_t len = write_status_json(snapshot, out, sizeof(out));
    return len > 0 ? send_json(req, 200, out, len) : send_error(req, 500, "overflow");
}

esp_err_t get_config(httpd_req_t* req) {
    static char out[kMaxResponse];
    const Config config = locked_copy(g_state->saved_config);
    const size_t len = write_config_json(config, out, sizeof(out));
    return len > 0 ? send_json(req, 200, out, len) : send_error(req, 500, "overflow");
}

esp_err_t put_config(httpd_req_t* req) {
    static char body[kMaxBody];
    static char out[kMaxResponse];
    size_t body_len = 0;
    if (!read_body(req, body, sizeof(body), &body_len)) {
        return ESP_OK;
    }
    Config candidate = locked_copy(g_state->saved_config);
    const PatchResult result = patch_config_json(body, body_len, &candidate);
    if (result.http_status == 200) {
        NvsConfigStore store;
        if (store.open() != ESP_OK || !save_config(store, candidate)) {
            return send_error(req, 500, "save_failed");
        }
        xSemaphoreTake(g_state->mutex, portMAX_DELAY);
        g_state->saved_config = candidate;
        xSemaphoreGive(g_state->mutex);
        ESP_LOGI(TAG, "config saved via REST (applies after restart)");
    }
    const size_t len = write_config_patch_response(result, out, sizeof(out));
    return send_json(req, result.http_status, out, len);
}

esp_err_t get_sim(httpd_req_t* req) {
    static char out[kMaxResponse];
    if (g_state->mode != OperatingMode::kSim) {
        return send_error(req, 409, "not_in_sim_mode");
    }
    const SimSnapshot sim = locked_copy(g_state->sim);
    const size_t len = write_sim_json(sim, out, sizeof(out));
    return len > 0 ? send_json(req, 200, out, len) : send_error(req, 500, "overflow");
}

esp_err_t put_sim(httpd_req_t* req) {
    static char body[kMaxBody];
    static char out[kMaxResponse];
    size_t body_len = 0;
    if (!read_body(req, body, sizeof(body), &body_len)) {
        return ESP_OK;
    }
    const SimPatch patch = patch_sim_json(body, body_len, g_state->mode);
    for (size_t i = 0; i < patch.command_count; ++i) {
        if (xQueueSend(g_state->sim_commands, &patch.commands[i], 0) != pdTRUE) {
            return send_error(req, 500, "queue_full");
        }
    }
    const size_t len = write_sim_patch_response(patch, out, sizeof(out));
    return send_json(req, patch.result.http_status, out, len);
}

void register_uri(const char* uri, httpd_method_t method, esp_err_t (*handler)(httpd_req_t*)) {
    httpd_uri_t route = {};
    route.uri = uri;
    route.method = method;
    route.handler = handler;
    ESP_ERROR_CHECK(httpd_register_uri_handler(g_server, &route));
}

void start_mdns() {
    esp_err_t err = mdns_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "mdns_init failed: %s", esp_err_to_name(err));
        return;
    }
    mdns_hostname_set(kHostname);
    mdns_instance_name_set(kInstanceName);
    mdns_txt_item_t txt[] = {{"api", "v1"}, {"path", "/api/v1"}};
    mdns_service_add(nullptr, "_autopot", "_tcp", 80, txt, 2);
    mdns_service_add(nullptr, "_http", "_tcp", 80, txt, 2);
    ESP_LOGI(TAG, "mDNS: %s.local, services _autopot._tcp and _http._tcp on port 80", kHostname);
}

}  // namespace

void start_http_api(ApiState* state) {
    if (g_server != nullptr) {
        return;
    }
    g_state = state;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 6144;
    const esp_err_t err = httpd_start(&g_server, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "httpd_start failed: %s", esp_err_to_name(err));
        g_server = nullptr;
        return;
    }
    register_uri("/api/v1/status", HTTP_GET, &get_status);
    register_uri("/api/v1/config", HTTP_GET, &get_config);
    register_uri("/api/v1/config", HTTP_PUT, &put_config);
    register_uri("/api/v1/sim", HTTP_GET, &get_sim);
    register_uri("/api/v1/sim", HTTP_PUT, &put_sim);
    ESP_LOGI(TAG, "REST API v1 listening on port 80");
    start_mdns();
}

}  // namespace autopot
