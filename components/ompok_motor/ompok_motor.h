#pragma once

#include <stdint.h>
#include "esp_err.h"

esp_err_t ompok_motor_init();
esp_err_t ompok_motor_dispense_steps(uint32_t steps);