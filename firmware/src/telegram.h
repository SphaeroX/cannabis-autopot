#pragma once

namespace autopot {

// Telegram push channel (Task 16). Credentials: NVS namespace "secrets" (tg_token, tg_chat,
// set via BLE provisioning) or the bench defines from .env. Messages are queued (8) and
// sent by a worker task over HTTPS (esp_http_client + certificate bundle) once Wi-Fi is up;
// failed sends are retried every 30 s. The token, the URL and the chat id are never logged.
void start_telegram();

bool telegram_configured();

// Non-blocking; drops the message (with a log line) if the queue is full.
void telegram_enqueue(const char* text);

}  // namespace autopot
