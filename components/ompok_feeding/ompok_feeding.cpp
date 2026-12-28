#include "ompok_feeding.h"

#include "esp_timer.h"
#include "ompok_motor.h"

static OmpokFeedingConfig config{};
static OmpokFeedingStatus status = {OmpokFeedingState::Idle, 0, 0};
static OmpokFeedingChunkCallback on_chunk = nullptr;
static void* chunk_context = nullptr;
static uint64_t last_observation_id = 0;
static int64_t ai_deadline_us = 0;

static esp_err_t forward_chunk(const OmpokCameraFrame& frame, uint32_t offset,
                               const uint8_t* data, uint32_t size, void*)
{
    return on_chunk(status.observation_id, frame, offset, data, size, chunk_context);
}

static esp_err_t dispense_and_capture()
{
    status.state = OmpokFeedingState::Dispensing;
    esp_err_t result = ompok_motor_dispense_steps(config.steps_per_dose);
    if (result != ESP_OK) {
        status.state = OmpokFeedingState::Failed;
        return result;
    }
    ++status.doses_dispensed;

    status.observation_id = ++last_observation_id;
    status.state = OmpokFeedingState::Capturing;
    result = ompok_camera_capture_burst(
        config.frame_count, config.frame_interval_ms, forward_chunk, nullptr);
    if (result != ESP_OK) {
        status.state = OmpokFeedingState::Failed;
        return result;
    }

    if (status.doses_dispensed == config.max_doses_per_meal) {
        status.state = OmpokFeedingState::Finished;
    } else {
        ai_deadline_us = esp_timer_get_time() + static_cast<int64_t>(config.ai_timeout_ms) * 1000;
        status.state = OmpokFeedingState::WaitingForAi;
    }
    return ESP_OK;
}

esp_err_t ompok_feeding_start(const OmpokFeedingConfig& meal_config,
                              OmpokFeedingChunkCallback chunk_callback, void* context)
{
    const OmpokFeedingState state = ompok_feeding_get_status().state;
    if (state == OmpokFeedingState::Dispensing || state == OmpokFeedingState::Capturing ||
        state == OmpokFeedingState::WaitingForAi) {
        return ESP_ERR_INVALID_STATE;
    }
    if (meal_config.steps_per_dose == 0 || meal_config.max_doses_per_meal == 0 ||
        meal_config.frame_count == 0 || meal_config.ai_timeout_ms == 0 || chunk_callback == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    status = {OmpokFeedingState::Idle, 0, 0};
    esp_err_t result = ompok_camera_init();
    if (result == ESP_OK) {
        result = ompok_motor_init();
    }
    if (result != ESP_OK) {
        status.state = OmpokFeedingState::Failed;
        return result;
    }

    config = meal_config;
    on_chunk = chunk_callback;
    chunk_context = context;
    return dispense_and_capture();
}

esp_err_t ompok_feeding_on_ai_result(uint64_t observation_id, OmpokFeedingAiResult result)
{
    const OmpokFeedingStatus current = ompok_feeding_get_status();
    if (observation_id == 0 || observation_id != current.observation_id) {
        return ESP_ERR_INVALID_STATE;
    }
    if (current.state == OmpokFeedingState::TimedOut) {
        return ESP_ERR_TIMEOUT;
    }
    if (current.state != OmpokFeedingState::WaitingForAi) {
        return ESP_ERR_INVALID_STATE;
    }

    if (result == OmpokFeedingAiResult::FishStillFeeding) {
        return dispense_and_capture();
    }
    status.state = OmpokFeedingState::Finished;
    return ESP_OK;
}

OmpokFeedingStatus ompok_feeding_get_status()
{
    if (status.state == OmpokFeedingState::WaitingForAi && esp_timer_get_time() >= ai_deadline_us) {
        status.state = OmpokFeedingState::TimedOut;
    }
    return status;
}
