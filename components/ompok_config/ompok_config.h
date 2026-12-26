#pragma once

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

esp_err_t ompok_config_init();

// Integer configuration
esp_err_t ompok_config_save_u32(
    const char *key, uint32_t value);

esp_err_t ompok_config_load_u32(
    const char *key, uint32_t *value);

// String configuration
esp_err_t ompok_config_save_string(
    const char *key, const char *value);

esp_err_t ompok_config_load_string(
    const char *key, char *value, size_t size);

// Configuration reset
esp_err_t ompok_config_reset();