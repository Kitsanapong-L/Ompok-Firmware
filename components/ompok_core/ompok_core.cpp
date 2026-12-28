#include "ompok_core.h"
#include "ompok_config.h"
#include "ompok_board.h"
#include "ompok_camera.h"
#include "ompok_feeding_task.h"
#include "esp_log.h"

static const char *TAG = "OMPOK";

void ompok_core_init()
{
    ESP_LOGI(TAG, "Ompok Firmware");
    ESP_LOGI(TAG, "Version: %s",
             OMPOK_FIRMWARE_VERSION);

    // Initialize configuration
    if (ompok_config_init() != ESP_OK) {
        ESP_LOGE(TAG, "Configuration init failed");
        return;
    }

    // Initialize board profile
    ompok_board_init();

    const esp_err_t camera_result = ompok_camera_init();
    if (camera_result == ESP_ERR_INVALID_STATE && !ompok_board_get().configured) {
        ESP_LOGI(TAG, "Camera skipped because the board GPIO profile is unset");
    } else if (camera_result != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: %s", esp_err_to_name(camera_result));
    }

    const esp_err_t feeding_result = ompok_feeding_task_init();
    if (feeding_result != ESP_OK) {
        ESP_LOGE(TAG, "Feeding task init failed: %s", esp_err_to_name(feeding_result));
    }

    // Core initialization completed
    ESP_LOGI(TAG, "Core initialization complete");
}
