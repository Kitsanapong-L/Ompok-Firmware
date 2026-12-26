#pragma once

#include "esp_err.h"

// Call during startup after loading the board profile.
// Returns ESP_ERR_INVALID_STATE if the board GPIO profile is unavailable or invalid.
esp_err_t ompok_camera_init();
