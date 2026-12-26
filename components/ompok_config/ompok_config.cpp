#include "ompok_config.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_log.h"

static const char *TAG = "OMPOK_CONFIG";
static const char *NVS_NAMESPACE = "ompok";

// จัดการการเปิดและปิด NVS
template<typename Function>
static esp_err_t access_nvs(
    nvs_open_mode_t mode, Function function)
{
    nvs_handle_t handle;

    esp_err_t err = nvs_open(
        NVS_NAMESPACE, mode, &handle);

    if (err != ESP_OK)
        return err;

    err = function(handle);

    if (err == ESP_OK && mode == NVS_READWRITE)
        err = nvs_commit(handle);

    nvs_close(handle);
    return err;
}

// เริ่มต้นระบบ NVS
esp_err_t ompok_config_init()
{
    esp_err_t err = nvs_flash_init();

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "NVS ready");
    } else {
        ESP_LOGE(TAG, "NVS error: %s",
                 esp_err_to_name(err));
    }

    return err;
}

// บันทึกตัวเลข
esp_err_t ompok_config_save_u32(
    const char *key, uint32_t value)
{
    if (!key)
        return ESP_ERR_INVALID_ARG;

    return access_nvs(NVS_READWRITE,
        [&](nvs_handle_t handle) {
            return nvs_set_u32(handle, key, value);
        });
}

// อ่านตัวเลข
esp_err_t ompok_config_load_u32(
    const char *key, uint32_t *value)
{
    if (!key || !value)
        return ESP_ERR_INVALID_ARG;

    return access_nvs(NVS_READONLY,
        [&](nvs_handle_t handle) {
            return nvs_get_u32(handle, key, value);
        });
}

// บันทึกข้อความ
esp_err_t ompok_config_save_string(
    const char *key, const char *value)
{
    if (!key || !value)
        return ESP_ERR_INVALID_ARG;

    return access_nvs(NVS_READWRITE,
        [&](nvs_handle_t handle) {
            return nvs_set_str(handle, key, value);
        });
}

// อ่านข้อความ
esp_err_t ompok_config_load_string(
    const char *key, char *value, size_t size)
{
    if (!key || !value || size == 0)
        return ESP_ERR_INVALID_ARG;

    return access_nvs(NVS_READONLY,
        [&](nvs_handle_t handle) {
            return nvs_get_str(handle, key, value, &size);
        });
}

// ล้างเฉพาะการตั้งค่าของ Ompok
esp_err_t ompok_config_reset()
{
    return access_nvs(NVS_READWRITE,
        [](nvs_handle_t handle) {
            return nvs_erase_all(handle);
        });
}