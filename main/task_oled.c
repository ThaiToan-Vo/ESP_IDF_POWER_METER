
#include <stdio.h>
#include <esp_log.h>
#include <ssd1306.h>
#include "task_oled.h"

void task_oled( void *pvParameters)
{
    init_ssd1306();
    oled_data_t d;
    char buf[32];   
    while(1)
    {   
        vTaskDelay(pdMS_TO_TICKS(1000));

        if (xQueuePeek(oled_queue, &d, 0) == pdTRUE)
        {
            snprintf(buf, sizeof(buf), "V: %.2f", d.v);
            ssd1306_print_str(0, 0, buf, false);

            snprintf(buf, sizeof(buf), "I: %.2f", d.i);
            ssd1306_print_str(0, 16, buf, false);

            snprintf(buf, sizeof(buf), "P: %.2f", d.p);
            ssd1306_print_str(0, 32, buf, false);
        }
    }
}
void app_task_oled_init()
{
    xTaskCreatePinnedToCore(&task_oled, "task_oled", 4096, NULL, 3, NULL, 2);
}