#pragma once

#include <cstdint>

namespace autopot {

// Wi-Fi station with BLE provisioning (Task 14). Call once after NVS is initialised.
// - Stored Wi-Fi credentials: connect directly (the BT memory is released).
// - Bench credentials from .env (AUTOPOT_WIFI_SSID/PASSWORD): connect without provisioning.
// - Otherwise: BLE provisioning (espressif/network_provisioning, security 1 with a proof of
//   possession) plus the custom endpoint "telegram" for the bot token and chat id.
// Reconnects with exponential backoff; starts SNTP (Europe/Berlin) once connected.
void start_network();

// Local minutes after midnight once SNTP has synced, otherwise -1.
int32_t network_minutes_of_day();

// Erases Wi-Fi and Telegram credentials and restarts into provisioning.
[[noreturn]] void network_reset_and_restart();

}  // namespace autopot
