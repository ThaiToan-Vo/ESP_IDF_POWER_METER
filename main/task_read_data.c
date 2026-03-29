#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include <stdio.h>
#include "driver/gpio.h"
#include "config.h"
#include "process.h"
#include "task_read_data.h"
#include "esp_log.h"


static const char *TAG = "READ_DATA";

// Buffer tạm để đọc sample
uint16_t v_buf_raw[FRAME_SAMPLES];
uint16_t i_buf_raw[FRAME_SAMPLES];
uint8_t  v_idx;
uint8_t  i_idx;
uint16_t sample_v;
uint16_t sample_i;

// Queue để gửi frame data
QueueHandle_t frame_queue;

TaskHandle_t read_data_handle;



//==== Read sample from SPI slave when ISR triggered ====//

void task_read_data(void *pvParameters)
{
    // Tạo mảng tạm để chứa 50 mẫu sau khi đã tách header và đảo byte
    uint16_t v_temp[FRAME_SAMPLES];
    uint16_t i_temp[FRAME_SAMPLES];
    frame_data_t frame; // struct để gửi qua queue
    while(1)
    {    
        // 1. Đợi thông báo từ ngắt GPIO (chân PA2 từ STM32 kéo lên cao)
        if(ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100)) == 0) 
        {
            // 2. ĐỌC NGUYÊN KHỐI VOLTAGE (51 words)
            // Hàm này tự đảo byte, check header và chép 50 mẫu vào v_temp
            bool okV = spi_read_frame(spi_v, v_temp);

            // 3. ĐỌC NGUYÊN KHỐI CURRENT (51 words)
            bool okI = spi_read_frame(spi_i, i_temp);
            ESP_LOGI(TAG, "CO DATA");
            if (okV && okI) 
            {
                // 4. CHÉP VÀO BUFFER TÍNH TOÁN
                // Vì ta đã nhận đủ 50 mẫu, ta chép thẳng vào buf mà không cần v_idx++
                memcpy(frame.v_buf, v_temp, FRAME_SAMPLES * sizeof(uint16_t));
                memcpy(frame.i_buf, i_temp, FRAME_SAMPLES * sizeof(uint16_t));


                // 5. THÔNG BÁO CHO TASK XỬ LÝ (Processing Task)
                // Lúc này v_idx và i_idx coi như luôn bằng FRAME_SAMPLES
                xQueueSend(frame_queue, &frame, portMAX_DELAY);
            }
            else 
            {
                ESP_LOGI(TAG, "EROR");
                // Log lỗi nếu Header sai hoặc SPI lỗi để dễ Debug
                // ESP_LOGW(TAG, "SPI Frame Error: V=%s, I=%s", okV?"OK":"FAIL", okI?"OK":"FAIL");
            }
        }
    }
}

void app_task_read_data_init()
{
    if (frame_queue == NULL) {
        frame_queue = xQueueCreate(6, sizeof(frame_data_t));
        if (frame_queue == NULL) {
            ESP_LOGE(TAG, "Failed to create frame_queue!");
            return;
        }
    }
    xTaskCreatePinnedToCore(&task_read_data, "task_read_data", 4096, NULL, 5, &read_data_handle, 1);
}