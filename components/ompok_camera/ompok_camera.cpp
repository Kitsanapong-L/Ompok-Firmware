#include "ompok_camera.h"

#include "ArducamCamera.h"
#include "ompok_board.h"
#include "spi.h"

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

    if (begin(&camera) != CAM_ERR_SUCCESS) {
        ompok_camera_spi_deinit();
        return ESP_FAIL;
    }

    initialized = true;
    return ESP_OK;
}
