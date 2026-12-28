#pragma once

#include "ompok_feeding.h"

struct OmpokFeedingTaskStatus {
    OmpokFeedingStatus meal;
    esp_err_t result;
    bool meal_pending_or_active;
};

// Call once during startup. The task waits for commands.
esp_err_t ompok_feeding_task_init();

// Enqueues a meal. Returns ESP_ERR_INVALID_STATE if one is queued or active.
// The callback runs on the feeding task. Its context must remain valid until
// meal_pending_or_active is false. Copy data needed after the callback returns.
esp_err_t ompok_feeding_task_request_meal(const OmpokFeedingConfig& config,
                                         OmpokFeedingChunkCallback on_chunk, void* context);

// Enqueues an AI decision. The task discards it if the observation is no longer current.
esp_err_t ompok_feeding_task_submit_ai_result(uint64_t observation_id, OmpokFeedingAiResult result);

// Reports the latest state published by the worker and any meal error.
OmpokFeedingTaskStatus ompok_feeding_task_get_status();
