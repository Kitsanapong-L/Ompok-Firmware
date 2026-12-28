#pragma once

#include <stdint.h>

#include "esp_err.h"

// Call during startup after loading the board profile.
// Returns ESP_ERR_INVALID_STATE if the board GPIO profile is unavailable or invalid.
esp_err_t ompok_camera_init();

// Use capture and read from the same task. A new capture replaces any unread frame.
// Captures one 640x480 JPEG and returns its size in bytes.
esp_err_t ompok_camera_capture_jpeg(uint32_t& jpeg_size);

// Reads into the caller's buffer. A successful read of zero bytes marks the end.
esp_err_t ompok_camera_read_jpeg(uint8_t* buffer, uint32_t capacity, uint32_t& bytes_read);

struct OmpokCameraFrame {
    uint32_t index;
    int64_t capture_started_us;  // Microseconds since boot, before triggering capture.
    uint32_t jpeg_size;
};

// The chunk and metadata are valid until the callback returns.
using OmpokCameraChunkCallback = esp_err_t (*)(const OmpokCameraFrame& frame,
                                               uint32_t offset, const uint8_t* data,
                                               uint32_t size, void* context);

// Captures and reads each frame before starting the next. The interval is measured
// between capture starts. Use zero to capture as fast as the camera and callback allow.
// Call from the camera task. The callback must not call back into the camera API.
esp_err_t ompok_camera_capture_burst(uint32_t frame_count, uint32_t interval_ms,
                                     OmpokCameraChunkCallback on_chunk, void* context);
