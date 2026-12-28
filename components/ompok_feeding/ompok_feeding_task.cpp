#include "ompok_feeding_task.h"

#include <atomic>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

static const char* TAG = "OMPOK_FEEDING";
static constexpr UBaseType_t command_queue_length = 8;
static constexpr uint32_t task_stack_bytes = 4096;
static constexpr TickType_t ai_status_poll_ticks = pdMS_TO_TICKS(100);

enum class CommandType { StartMeal, AiResult };

struct FeedingCommand {
    CommandType type;
    OmpokFeedingConfig config;
    OmpokFeedingChunkCallback on_chunk;
    void* context;
    uint64_t observation_id;
    OmpokFeedingAiResult ai_result;
};

static std::atomic<QueueHandle_t> command_queue{nullptr};
static std::atomic<bool> meal_reserved{false};
static portMUX_TYPE published_status_lock = portMUX_INITIALIZER_UNLOCKED;
static OmpokFeedingTaskStatus published_status{{OmpokFeedingState::Idle, 0, 0}, ESP_OK, false};

static void run_feeding_task(void* argument)
{
    const auto queue = static_cast<QueueHandle_t>(argument);
    bool meal_active = false;
    TickType_t wait_ticks = portMAX_DELAY;
    esp_err_t meal_result = ESP_OK;

    for (;;) {
        FeedingCommand command{};
        if (xQueueReceive(queue, &command, wait_ticks) == pdTRUE) {
            if (command.type == CommandType::StartMeal) {
                meal_active = true;
                meal_result = ompok_feeding_start(command.config, command.on_chunk, command.context);
            } else if (meal_active) {
                const OmpokFeedingStatus current = ompok_feeding_get_status();
                if (current.state == OmpokFeedingState::WaitingForAi &&
                    current.observation_id == command.observation_id) {
                    meal_result = ompok_feeding_on_ai_result(command.observation_id, command.ai_result);
                }
            }
        }

        if (!meal_active) {
            continue;
        }

        const OmpokFeedingStatus current = ompok_feeding_get_status();
        if (current.state == OmpokFeedingState::TimedOut) {
            meal_result = ESP_ERR_TIMEOUT;
        }

        taskENTER_CRITICAL(&published_status_lock);
        published_status.meal = current;
        published_status.result = meal_result;
        taskEXIT_CRITICAL(&published_status_lock);

        meal_active = current.state == OmpokFeedingState::WaitingForAi;
        wait_ticks = meal_active ? ai_status_poll_ticks : portMAX_DELAY;
        if (!meal_active) {
            if (meal_result != ESP_OK) {
                ESP_LOGW(TAG, "Meal ended: %s", esp_err_to_name(meal_result));
            }
            meal_reserved.store(false);
        }
    }
}

esp_err_t ompok_feeding_task_init()
{
    if (command_queue.load() != nullptr) {
        return ESP_OK;
    }

    const QueueHandle_t queue = xQueueCreate(command_queue_length, sizeof(FeedingCommand));
    if (queue == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    if (xTaskCreate(run_feeding_task, "ompok_feeding", task_stack_bytes, queue,
                    tskIDLE_PRIORITY + 1, nullptr) != pdPASS) {
        vQueueDelete(queue);
        return ESP_ERR_NO_MEM;
    }

    command_queue.store(queue);
    return ESP_OK;
}

esp_err_t ompok_feeding_task_request_meal(const OmpokFeedingConfig& config,
                                         OmpokFeedingChunkCallback on_chunk, void* context)
{
    const QueueHandle_t queue = command_queue.load();
    if (queue == nullptr || meal_reserved.exchange(true)) {
        return ESP_ERR_INVALID_STATE;
    }

    const FeedingCommand command{
        .type = CommandType::StartMeal,
        .config = config,
        .on_chunk = on_chunk,
        .context = context,
        .observation_id = 0,
        .ai_result = OmpokFeedingAiResult::Inconclusive,
    };
    if (xQueueSend(queue, &command, 0) != pdTRUE) {
        meal_reserved.store(false);
        return ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}

esp_err_t ompok_feeding_task_submit_ai_result(uint64_t observation_id, OmpokFeedingAiResult result)
{
    if (observation_id == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    const QueueHandle_t queue = command_queue.load();
    if (queue == nullptr || !meal_reserved.load()) {
        return ESP_ERR_INVALID_STATE;
    }

    const FeedingCommand command{
        .type = CommandType::AiResult,
        .config = {},
        .on_chunk = nullptr,
        .context = nullptr,
        .observation_id = observation_id,
        .ai_result = result,
    };
    return xQueueSend(queue, &command, 0) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
}

OmpokFeedingTaskStatus ompok_feeding_task_get_status()
{
    taskENTER_CRITICAL(&published_status_lock);
    OmpokFeedingTaskStatus status = published_status;
    status.meal_pending_or_active = meal_reserved.load();
    taskEXIT_CRITICAL(&published_status_lock);
    return status;
}
