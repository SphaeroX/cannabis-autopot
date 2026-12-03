#pragma once

#include <atomic>

#include "api.h"
#include "config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "history.h"

namespace autopot {

// State shared between the control task (writer) and the HTTP handlers (readers).
// Every access holds `mutex`; sim changes go through `sim_commands` (SimCommand items) and
// are applied by the control task.
// Calibration request from the HTTP task; the control task measures and replies.
struct CalibrationRequest {
    CalibrationPoint point;
};

struct ApiState {
    SemaphoreHandle_t mutex = nullptr;
    StatusSnapshot status;
    SimSnapshot sim;
    Config saved_config{};  // what GET /config returns; applied after a restart
    OperatingMode mode = OperatingMode::kSim;
    std::atomic<uint32_t> loop_ticks{0};  // control-loop heartbeat for the OTA self-test
    QueueHandle_t sim_commands = nullptr;
    QueueHandle_t calibration_requests = nullptr;  // CalibrationRequest, length 1
    QueueHandle_t calibration_replies = nullptr;   // CalibrationOutcome, length 1
    QueueHandle_t manual_requests = nullptr;       // ManualRequest, length 1
    QueueHandle_t manual_replies = nullptr;        // ManualOutcome, length 1
    HistoryLog* history = nullptr;                 // nullptr if the partition is missing
    SemaphoreHandle_t history_mutex = nullptr;     // guards `history` (append vs. read)
};

}  // namespace autopot
