#include "ompok_board.h"
#include "sdkconfig.h"
#include "esp_log.h"
#include "driver/gpio.h"

static const char *TAG = "OMPOK_BOARD";

static const BoardProfile board = {
    .name = "Unconfigured Board",
    .target = CONFIG_IDF_TARGET,
    .camera = {},
    .rs485 = {},
    .motor = {},
    .configured = false
};

const BoardProfile& ompok_board_get()
{
    return board;
}

void ompok_board_init()
{
    ESP_LOGI(TAG, "Board: %s", board.name);
    ESP_LOGI(TAG, "Target: %s", board.target);

    if (!board.configured) {
        ESP_LOGW(TAG, "GPIO profile not configured");
    }
}

bool ompok_board_validate()
{
    if (!board.configured) {
        ESP_LOGW(TAG, "Board not configured");
        return false;
    }

    struct PinCheck {
        const char *name;
        int pin;
        bool output;
        bool required;
    };

    const PinCheck pins[] = {
        {"Camera MOSI", board.camera.mosi, true, true},
        {"Camera MISO", board.camera.miso, false, true},
        {"Camera SCK",  board.camera.sck, true, true},
        {"Camera CS",   board.camera.cs, true, true},

        {"RS485 TX", board.rs485.tx, true, true},
        {"RS485 RX", board.rs485.rx, false, true},
        {"RS485 DE_RE", board.rs485.de_re, true, false},

        {"Motor STEP", board.motor.step, true, true},
        {"Motor DIR",  board.motor.dir, true, true},
        {"Motor EN",   board.motor.en, true, false},
        {"Motor MS1",  board.motor.ms1, true, false},
        {"Motor MS2",  board.motor.ms2, true, false},
        {"Motor MS3",  board.motor.ms3, true, false},
    };

    for (unsigned i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        const auto& p = pins[i];

        if (p.pin == -1 && !p.required) {
            continue;
        }

        if (p.pin < 0 || !GPIO_IS_VALID_GPIO(p.pin)) {
            ESP_LOGE(TAG, "Invalid GPIO: %s", p.name);
            return false;
        }

        if (p.output && !GPIO_IS_VALID_OUTPUT_GPIO(p.pin)) {
            ESP_LOGE(TAG, "Invalid output: %s", p.name);
            return false;
        }

        for (unsigned j = 0; j < i; j++) {
            if (pins[j].pin == p.pin) {
                ESP_LOGE(TAG, "GPIO conflict: %s and %s",
                         p.name, pins[j].name);
                return false;
            }
        }
    }

    ESP_LOGI(TAG, "GPIO validation passed");
    return true;
}