#pragma once

#include <stdint.h>

#include "esp_err.h"
#include "ompok_camera.h"

struct OmpokFeedingConfig {
    uint32_t steps_per_dose;
    uint32_t max_doses_per_meal;  // Includes the initial dose.
    uint32_t frame_count;
    uint32_t frame_interval_ms;
    uint32_t ai_timeout_ms;
};

enum class OmpokFeedingState {
    Idle,
    Dispensing,
    Capturing,
    WaitingForAi,
    Finished,
    TimedOut,
    Failed,
};

enum class OmpokFeedingAiResult {
    FishStillFeeding,
    FishNotFeeding,
    Inconclusive,
};

struct OmpokFeedingStatus {
    OmpokFeedingState state;
    uint32_t doses_dispensed;
    uint64_t observation_id;
};

// All API calls belong to one feeding task. Queue AI results from other tasks
// and deliver them after the capture call returns.
// The callback may run again after a later AI result. Keep its context alive
// for the meal. Frame metadata and data are valid only during the callback.
using OmpokFeedingChunkCallback = esp_err_t (*)(
    uint64_t observation_id, const OmpokCameraFrame& frame, uint32_t offset,
    const uint8_t* data, uint32_t size, void* context);

// Dispenses the first dose and captures an observation synchronously.
esp_err_t ompok_feeding_start(const OmpokFeedingConfig& config,
                              OmpokFeedingChunkCallback on_chunk, void* context);

// Only a timely positive result for the current observation advances the meal.
esp_err_t ompok_feeding_on_ai_result(uint64_t observation_id, OmpokFeedingAiResult result);

// Updates the state if the AI result deadline has passed.
OmpokFeedingStatus ompok_feeding_get_status();
