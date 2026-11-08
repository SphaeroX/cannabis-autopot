#pragma once

#include "api_state.h"

namespace autopot {

// Starts the REST API v1 on port 80 and mDNS (autopot.local, _autopot._tcp, _http._tcp).
// Safe to call more than once (e.g. on every reconnect); only the first call starts.
void start_http_api(ApiState* state);

}  // namespace autopot
