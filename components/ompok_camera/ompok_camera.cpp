#include "ompok_camera.h"

#include "ArducamCamera.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ompok_board.h"
#include "spi.h"

#include <algorithm>

// The Arducam readBuff API documents a transfer length smaller than 255 bytes.
static constexpr uint32_t max_jpeg_read_size = 254;
static ArducamCamera camera;
static bool initialized = false;

esp_err_t ompok_camera_init()
{
    if (initialized) {
        return ESP_OK;
    }

    const BoardProfile& board = ompok_board_get();
    if (!board.configured || !ompok_board_validate()) {
        return ESP_ERR_INVALID_STATE;
    }

    const CameraPins& pins = board.camera;
    ompok_camera_spi_configure(pins.mosi, pins.miso, pins.sck);

    // The SDK constructor invokes spiBegin and configures the CS pin.
    camera = createArducamCamera(pins.cs);
    const esp_err_t spi_result = ompok_camera_spi_init_result();
    if (spi_result != ESP_OK) {
        ompok_camera_spi_deinit();
        return spi_result;
    }

    camera.lowPowerMode = CAM_POWER_MODE_NORMAL;
    camera.receivedLength = 0;
    if (begin(&camera) != CAM_ERR_SUCCESS) {
        ompok_camera_spi_deinit();
        return ESP_FAIL;
    }

    initialized = true;
    return ESP_OK;
}

esp_err_t ompok_camera_capture_jpeg(uint32_t& jpeg_size)
{
    jpeg_size = 0;
    if (!initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    camera.receivedLength = 0;
    if (takePicture(&camera, CAM_IMAGE_MODE_VGA, CAM_IMAGE_PIX_FMT_JPG) != CAM_ERR_SUCCESS) {
        camera.receivedLength = 0;
        return ESP_FAIL;
    }

    jpeg_size = camera.receivedLength;
    return jpeg_size > 0 ? ESP_OK : ESP_ERR_INVALID_SIZE;
}

esp_err_t ompok_camera_read_jpeg(uint8_t* buffer, uint32_t capacity, uint32_t& bytes_read)
{
    bytes_read = 0;
    if (!initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (buffer == nullptr || capacity == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    bytes_read = readBuff(&camera, buffer, std::min(capacity, max_jpeg_read_size));
    return ESP_OK;
}

esp_err_t ompok_camera_capture_burst(uint32_t frame_count, uint32_t interval_ms,
                                     OmpokCameraChunkCallback on_chunk, void* context)
{
    if (!initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (frame_count == 0 || on_chunk == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    const int64_t interval_us = static_cast<int64_t>(interval_ms) * 1000;
    int64_t next_capture_us = 0;
    uint8_t chunk[max_jpeg_read_size];

    for (uint32_t index = 0; index < frame_count; ++index) {
        for (int64_t wait_us = next_capture_us - esp_timer_get_time(); wait_us > 0;
             wait_us = next_capture_us - esp_timer_get_time()) {
            const auto ticks = static_cast<TickType_t>(
                (wait_us * configTICK_RATE_HZ + 999999) / 1000000);
            vTaskDelay(ticks);
        }

        OmpokCameraFrame frame = {index, esp_timer_get_time(), 0};
        esp_err_t result = ompok_camera_capture_jpeg(frame.jpeg_size);
        if (result != ESP_OK) {
            return result;
        }
        next_capture_us = frame.capture_started_us + interval_us;

        uint32_t offset = 0;
        while (offset < frame.jpeg_size) {
            uint32_t bytes_read = 0;
            result = ompok_camera_read_jpeg(chunk, sizeof(chunk), bytes_read);
            if (result != ESP_OK) {
                return result;
            }
            if (bytes_read == 0) {
                return ESP_ERR_INVALID_SIZE;
            }
            result = on_chunk(frame, offset, chunk, bytes_read, context);
            if (result != ESP_OK) {
                return result;
            }
            offset += bytes_read;
        }
    }
    return ESP_OK;
}
