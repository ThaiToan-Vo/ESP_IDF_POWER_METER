#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include "driver/gpio.h"
#include "config.h"
#include "process.h"
#include "task_read_data.h"
#include "process.h"


#define INPUT_PIN 10

// variables for voltage
uint16_t v_buf[FRAME_SAMPLES];
uint16_t vp_buf[FRAME_SAMPLES];
uint8_t  v_idx;
uint16_t sample_v;

// variables for curent
uint16_t i_buf[FRAME_SAMPLES];
uint16_t ip_buf[FRAME_SAMPLES];
uint8_t i_idx;
uint16_t sample_i;

TaskHandle_t ISR_SPI;
TaskHandle_t task_process_handle;
static void IRAM_ATTR gpio_interrupt_handler(void *args)
{
    vTaskNotifyGiveFromISR(ISR_SPI, NULL);
}


//==== Read sample from SPI slave when ISR triggered ====//

void task_read_data(void *pvParameters)
{
    while(1)
    {    
        if(ulTaskNotifyTake(pdTRUE, portMAX_DELAY) == 1) 
        {
        /* ===== READ VOLTAGE ===== */
            if (spi_read_sample(spi_v, &sample_v)) 
            {
                if (v_idx < FRAME_SAMPLES) 
                {
                    v_buf[v_idx] = sample_v;
                    vp_buf[v_idx] = sample_v;
                    //ESP_LOGI (TAG, "Sample V[%d]: %d", v_idx, sample_v);
                    v_idx++;
                }
            }

        /* ===== READ CURRENT ===== */
            if (spi_read_sample(spi_i, &sample_i)) 
            {
                if (i_idx < FRAME_SAMPLES) 
                {
                    i_buf[i_idx] = sample_i;
                    ip_buf[i_idx] = sample_i;
                    //ESP_LOGI (TAG, "Sample I[%d]: %d", i_idx, sample_i);
                    i_idx++;
                }
            }

        //======= Notify for task process data =======//
            if (v_idx == FRAME_SAMPLES && i_idx == FRAME_SAMPLES)
            {
                xTaskNotifyGive(task_process_handle);
            }
        }
    }
}

void app_task_read_data_init()
{
    // ===== Config GPIO for data ready ISR from STM32 =====//

    gpio_config_t io_conf = {
    .pin_bit_mask = 1ULL << INPUT_PIN,
    .mode = GPIO_MODE_INPUT,
    .intr_type = GPIO_INTR_NEGEDGE,     
    .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&io_conf);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(INPUT_PIN, gpio_interrupt_handler, (void *)INPUT_PIN);

    xTaskCreatePinnedToCore(&task_read_data, "task_read_data", 4096, NULL, 5, &ISR_SPI, 1);
}
