#include "telegram.h"

#include <cstdio>
#include <cstring>

#include "connectivity.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "json_flat.h"
#include "network.h"
#include "nvs.h"

namespace autopot {

namespace {

const char* TAG = "telegram";

constexpr size_t kMaxText = 200;
constexpr UBaseType_t kQueueLength = 8;
constexpr uint32_t kTaskStackBytes = 8192;  // TLS handshake needs a larger stack
constexpr uint32_t kRetryMs = 30000;
constexpr int kTimeoutMs = 15000;

struct Message {
    char text[kMaxText];
};

TelegramCredentials g_creds;
bool g_configured = false;
QueueHandle_t g_queue = nullptr;

bool load_from_nvs() {
    nvs_handle_t handle = 0;
    if (nvs_open("secrets", NVS_READONLY, &handle) != ESP_OK) {
        return false;
    }
    size_t token_len = sizeof(g_creds.bot_token);
    size_t chat_len = sizeof(g_creds.chat_id);
    const bool ok = nvs_get_str(handle, "tg_token", g_creds.bot_token, &token_len) == ESP_OK &&
                    nvs_get_str(handle, "tg_chat", g_creds.chat_id, &chat_len) == ESP_OK;
    nvs_close(handle);
    return ok;
}

bool load_from_bench() {
#if defined(AUTOPOT_TELEGRAM_BOT_TOKEN) && defined(AUTOPOT_TELEGRAM_CHAT_ID)
    std::snprintf(g_creds.bot_token, sizeof(g_creds.bot_token), "%s", AUTOPOT_TELEGRAM_BOT_TOKEN);
    std::snprintf(g_creds.chat_id, sizeof(g_creds.chat_id), "%s", AUTOPOT_TELEGRAM_CHAT_ID);
    return true;
#else
    return false;
#endif
}

bool send_message(const char* text) {
    static char url[160];
    static char body[512];
    std::snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/sendMessage",
                  g_creds.bot_token);
    JsonWriter json(body, sizeof(body));
    json.begin_object()
        .string_field("chat_id", g_creds.chat_id)
        .string_field("text", text)
        .bool_field("disable_web_page_preview", true)
        .end_object();
    if (!json.ok()) {
        ESP_LOGE(TAG, "message too long");
        return true;  // drop it, retrying cannot help
    }

    esp_http_client_config_t config = {};
    config.url = url;
    config.method = HTTP_METHOD_POST;
    config.timeout_ms = kTimeoutMs;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr) {
        ESP_LOGE(TAG, "http client init failed");
        return false;
    }
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, body, static_cast<int>(json.length()));
    const esp_err_t err = esp_http_client_perform(client);
    const int status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "send failed: %s", esp_err_to_name(err));
        return false;
    }
    if (status != 200) {
        ESP_LOGW(TAG, "send rejected: HTTP %d", status);
        // 4xx (bad token / chat id) will not heal by retrying
        return status >= 400 && status < 500 && status != 429;
    }
    ESP_LOGI(TAG, "sent (%u chars), free heap %u, min %u", static_cast<unsigned>(std::strlen(text)),
             static_cast<unsigned>(esp_get_free_heap_size()),
             static_cast<unsigned>(esp_get_minimum_free_heap_size()));
    return true;
}

void worker(void* /*arg*/) {
    Message msg;
    for (;;) {
        if (xQueuePeek(g_queue, &msg, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        if (!network_is_connected()) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        if (send_message(msg.text)) {
            xQueueReceive(g_queue, &msg, 0);  // done (sent or permanently rejected)
        } else {
            vTaskDelay(pdMS_TO_TICKS(kRetryMs));
        }
    }
}

}  // namespace

void start_telegram() {
    if (load_from_nvs()) {
        g_configured = true;
        ESP_LOGI(TAG, "credentials from NVS");
    } else if (load_from_bench()) {
        g_configured = true;
        ESP_LOGI(TAG, "credentials from .env bench defaults");
    } else {
        ESP_LOGW(TAG, "not configured (no token/chat id): alarms are only logged");
        return;
    }
    g_queue = xQueueCreate(kQueueLength, sizeof(Message));
    configASSERT(g_queue != nullptr);
    xTaskCreate(&worker, "telegram", kTaskStackBytes, nullptr, 4, nullptr);
}

bool telegram_configured() {
    return g_configured;
}

void telegram_enqueue(const char* text) {
    if (!g_configured) {
        return;
    }
    Message msg = {};
    std::snprintf(msg.text, sizeof(msg.text), "%s", text);
    if (xQueueSend(g_queue, &msg, 0) != pdTRUE) {
        ESP_LOGW(TAG, "queue full, message dropped");
    }
}

}  // namespace autopot
