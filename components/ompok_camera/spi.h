#ifndef __SPI_H
#define __SPI_H

#include <stdint.h>
#include "esp_err.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"


#define CAMERA_HOST  SPI2_HOST
#define CAMERA_SPI_CLK_FREQ         (12*1000*1000)   

#ifdef __cplusplus
extern "C" {
#endif

void ompok_camera_spi_configure(int mosi, int miso, int sck);
esp_err_t ompok_camera_spi_init_result(void);
void ompok_camera_spi_deinit(void);

void spiBegin(void);
void spiCsOutputMode(int cs);
void spiCsHigh(int cs);
void spiCsLow(int cs);
uint8_t spiReadWriteByte(uint8_t val);

#ifdef __cplusplus
}
#endif

#endif /*__SPI_H*/
