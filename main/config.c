#include "config.h"

static const char *TAG = "SPI_CONFIG";
spi_device_handle_t spi_v;
spi_device_handle_t spi_i;
esp_err_t ret;

/*=== SPI bus initialization ===*/

void spi_bus_init(void)
{
    spi_bus_config_t buscfg = {
        .mosi_io_num = 23,
        .miso_io_num = 19,
        .sclk_io_num = 18,
        .max_transfer_sz = 32,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .flags = 0,
    };


    ret = spi_bus_initialize(VSPI_HOST, &buscfg, SPI_DMA_DISABLED);
    if (ret != ESP_OK) 
    {
        ESP_LOGI(TAG, "SPI bus init failed: %d\n", ret);
        return;
    }
    ESP_LOGI(TAG, "SPI bus init success: %d\n", ret);
   
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .queue_size = 2,
        .command_bits = 0,
        .address_bits = 0,
        .dummy_bits = 0,
        .flags = 0,
    };


    devcfg.spics_io_num = 15; // STM voltage
    ret = spi_bus_add_device(VSPI_HOST, &devcfg, &spi_v);
    if (ret != ESP_OK) 
    {
        ESP_LOGI(TAG, "Add device V failed: %d\n", ret);
        return;
    }
    ESP_LOGI(TAG, "Add device V success: %d, handle=%p\n", ret, (void*)spi_v);
   
    devcfg.spics_io_num = 14; // STM current
    ret = spi_bus_add_device(VSPI_HOST, &devcfg, &spi_i);
    if (ret != ESP_OK) 
    {
        ESP_LOGI(TAG, "Add device I failed: %d\n", ret);
        return;
    }
    ESP_LOGI(TAG, "Add device I success: %d, handle=%p\n", ret, (void*)spi_i);
}

/* === External ISR trigger STM32 ===*/
void Ex_ISR_Init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << 13,
        .mode = GPIO_MODE_OUTPUT
    };
    gpio_config(&io);
    gpio_set_level(13, 0);
    vTaskDelay(pdMS_TO_TICKS(50));
    gpio_set_level(13, 1);
}
