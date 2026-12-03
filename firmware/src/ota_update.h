#pragma once

#include "api_state.h"
#include "esp_http_server.h"

namespace autopot {

// First boot after an OTA update (image "pending verify", Task 22): checks Wi-Fi, the REST
// server and the control loop once per second; marks the image valid when all run,
// otherwise rolls back to the previous slot after the timeout. No-op for an image that is
// already valid (e.g. flashed over USB).
void start_ota_self_test(ApiState* api);

// POST /api/v1/ota[?force=1]: raw .bin body, streamed into the free OTA slot.
esp_err_t handle_ota_upload(httpd_req_t* req);

}  // namespace autopot
