#pragma once

#include <cstddef>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace autopot {

constexpr size_t kConsoleLineMax = 64;

// Starts an esp_console REPL on UART0 with the sim commands (see sim_command.h). Each
// command line is copied into `queue` (items of kConsoleLineMax chars); the control task
// parses and applies it, so the console never touches the model directly.
void start_sim_console(QueueHandle_t queue);

}  // namespace autopot
