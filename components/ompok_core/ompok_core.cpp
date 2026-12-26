#include "ompok_core.h"
#include "esp_log.h"

static const char *TAG = "OMPOK";

void ompok_core_init()
{
    ESP_LOGI(TAG, "Ompok Firmware");
    ESP_LOGI(TAG, "Version: %s", OMPOK_FIRMWARE_VERSION);
    ESP_LOGI(TAG, "Initializing system...");
    ESP_LOGI(TAG, "Core ready");
}