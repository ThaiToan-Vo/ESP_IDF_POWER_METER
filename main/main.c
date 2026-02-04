
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "config.h"
#include "process.h"
#include "task_read_data.h"
#include "task_process_data.h"
#include "task_oled.h"

const char *TAG = "SPI_MAIN";

void app_main(void)
{
    spi_bus_init();
    app_task_read_data_init();
    app_task_process_data_init();    
    
    app_task_oled_init();
    Ex_ISR_Init();
    
    
   
    // Validate device handles
    if (!spi_v || !spi_i) 
    {
        ESP_LOGI(TAG, "ERROR: SPI device handles are NULL\n");
        return;
    }
   
    // ESP_LOGI(TAG, "SPI devices initialized, waiting for STM32...\n");
    // vTaskDelay(pdMS_TO_TICKS(500));
    // ESP_LOGI(TAG, "Starting measurement loop...\n");

    
   
    
}
     













