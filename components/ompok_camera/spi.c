#include "spi.h"
#include <string.h>

static spi_device_handle_t spi;
static int mosi_pin = -1;
static int miso_pin = -1;
static int sck_pin = -1;
static esp_err_t init_result = ESP_ERR_INVALID_STATE;

void ompok_camera_spi_configure(int mosi, int miso, int sck)
{
    mosi_pin = mosi;
    miso_pin = miso;
    sck_pin = sck;
}

esp_err_t ompok_camera_spi_init_result(void)
{
    return init_result;
}

void ompok_camera_spi_deinit(void)
{
    if (spi != NULL) {
        spi_bus_remove_device(spi);
        spi = NULL;
        spi_bus_free(CAMERA_HOST);
    }
    init_result = ESP_ERR_INVALID_STATE;
}

void spiBegin(void)
{
    if (spi != NULL || mosi_pin < 0 || miso_pin < 0 || sck_pin < 0) {
        return;
    }

    spi_bus_config_t buscfg={
        .miso_io_num = miso_pin,
        .mosi_io_num = mosi_pin,
        .sclk_io_num = sck_pin,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .data4_io_num = -1,
        .data5_io_num = -1,
        .data6_io_num = -1,
        .data7_io_num = -1,
        .max_transfer_sz = 32,
    };

    spi_device_interface_config_t devcfg={
        .mode=0,                                //SPI mode 0
        .spics_io_num=-1,               //CS pin
        .queue_size=256,                          //We want to be able to queue 7 transactions at a time
        .clock_speed_hz = CAMERA_SPI_CLK_FREQ,
    };

    init_result = spi_bus_initialize(CAMERA_HOST, &buscfg, SPI_DMA_DISABLED);
    if (init_result != ESP_OK) {
        return;
    }

    init_result = spi_bus_add_device(CAMERA_HOST, &devcfg, &spi);
    if (init_result != ESP_OK) {
        spi_bus_free(CAMERA_HOST);
    }
}

void spiCsOutputMode(int cs)
{
    if (init_result != ESP_OK) {
        return;
    }

    gpio_config_t io_conf = {};
    uint64_t pinSel = 1ULL << cs;
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = pinSel;
    io_conf.pull_down_en = 0;
    io_conf.pull_up_en = 0;
    init_result = gpio_config(&io_conf);
}

void spiCsHigh(int cs)
{
    gpio_set_level(cs, 1);
}

void spiCsLow(int cs)
{
    if (init_result == ESP_OK) {
        init_result = gpio_set_level(cs, 0);
    }
}

uint8_t spiReadWriteByte(uint8_t val)
{
    uint8_t rt = 0;
    spi_transaction_t t;
    memset(&t, 0, sizeof(t));       //Zero out the transaction
    t.length=8;                     //Command is 8 bits
    t.tx_buffer=&val;               //The data is the cmd itself
    t.user=(void*)0;                //D/C needs to be set to 0
    t.rxlength = 8;
    t.flags = SPI_TRANS_USE_RXDATA;
    spi_device_polling_transmit(spi, &t);  //Transmit!
    rt = t.rx_data[0];
    return rt;
}
