#include "ompok_motor.h"

#include "driver/gpio.h"
#include "driver/rmt_tx.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "ompok_board.h"

static const char* TAG = "OMPOK_MOTOR";
static constexpr uint32_t step_clock_hz = 1'000'000;
static constexpr uint16_t half_pulse_us = 2400;

static rmt_channel_handle_t step_channel = nullptr;
static rmt_encoder_handle_t step_encoder = nullptr;

// RMT เรียกฟังก์ชันนี้เพื่อสร้างหนึ่งพัลส์ต่อหนึ่งสเต็ป
static size_t IRAM_ATTR encode_steps(
    const void* data, size_t, size_t written, size_t free_symbols,
    rmt_symbol_word_t* symbols, bool* done, void*)
{
    const size_t steps = *static_cast<const uint32_t*>(data);
    const size_t remaining = steps - written;
    const size_t count = remaining < free_symbols ? remaining : free_symbols;

    rmt_symbol_word_t pulse{};
    pulse.level0 = 1;
    pulse.duration0 = half_pulse_us;
    pulse.level1 = 0;
    pulse.duration1 = half_pulse_us;

    for (size_t i = 0; i < count; ++i) {
        symbols[i] = pulse;
    }

    *done = count == remaining;
    return count;
}

esp_err_t ompok_motor_init()
{
    if (step_channel != nullptr) {
        return ESP_OK;
    }

    const BoardProfile& board = ompok_board_get();
    if (!board.configured || !ompok_board_validate()) {
        return ESP_ERR_INVALID_STATE;
    }

    const MotorPins& pins = board.motor;
    const int control_pins[] = {pins.en, pins.dir, pins.ms1, pins.ms2, pins.ms3};

    for (int pin : control_pins) {
        if (pin < 0) {
            continue;
        }

        const auto gpio = static_cast<gpio_num_t>(pin);
        // EN เป็น active-low จึงเริ่มที่ HIGH ส่วน DIR และ MS ใช้ LOW
        ESP_RETURN_ON_ERROR(gpio_set_level(gpio, pin == pins.en ? 1 : 0),
                            TAG, "Set initial motor pin level");
        ESP_RETURN_ON_ERROR(gpio_set_direction(gpio, GPIO_MODE_OUTPUT),
                            TAG, "Configure motor output");
    }

    rmt_tx_channel_config_t channel_config{};
    channel_config.gpio_num = static_cast<gpio_num_t>(pins.step);
    channel_config.clk_src = RMT_CLK_SRC_DEFAULT;
    channel_config.resolution_hz = step_clock_hz;
    channel_config.mem_block_symbols = 64;
    channel_config.trans_queue_depth = 1;

    rmt_channel_handle_t channel = nullptr;
    ESP_RETURN_ON_ERROR(rmt_new_tx_channel(&channel_config, &channel),
                        TAG, "Create STEP channel");

    rmt_simple_encoder_config_t encoder_config{};
    encoder_config.callback = encode_steps;
    encoder_config.min_chunk_size = 1;

    rmt_encoder_handle_t encoder = nullptr;
    esp_err_t result = rmt_new_simple_encoder(&encoder_config, &encoder);
    if (result == ESP_OK) {
        result = rmt_enable(channel);
    }
    if (result != ESP_OK) {
        if (encoder != nullptr) {
            rmt_del_encoder(encoder);
        }
        rmt_del_channel(channel);
        return result;
    }

    step_channel = channel;
    step_encoder = encoder;
    return ESP_OK;
}

esp_err_t ompok_motor_dispense_steps(uint32_t steps)
{
    if (step_channel == nullptr) {
        return ESP_ERR_INVALID_STATE;
    }
    if (steps == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    const int en_pin = ompok_board_get().motor.en;
    const auto en_gpio = static_cast<gpio_num_t>(en_pin);
    if (en_pin >= 0) {
        ESP_RETURN_ON_ERROR(gpio_set_level(en_gpio, 0), TAG, "Enable motor");
    }

    const rmt_transmit_config_t tx_config{};
    esp_err_t result = rmt_transmit(
        step_channel, step_encoder, &steps, sizeof(steps), &tx_config);

    if (result == ESP_OK) {
        result = rmt_tx_wait_all_done(step_channel, -1);
    }

    if (en_pin >= 0) {
        const esp_err_t disable_result = gpio_set_level(en_gpio, 1);
        if (result == ESP_OK) {
            result = disable_result;
        }
    }

    return result;
}