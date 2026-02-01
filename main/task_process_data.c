
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"   
#include "process.h"
#include "task_process_data.h"
#include "task_read_data.h"
#include "freertos/queue.h"
#include "task_oled.h"
#include "process.h"


QueueHandle_t oled_queue;

// variables for avarge voltage
    float v_acc;
    int   v_cnt;

    // variables for avarge curent
    float i_acc;
    int   i_cnt;
    
    // variables for avarge power
    float p_acc;
    int   p_cnt;
    uint8_t p_idx;


    // Biến lưu giá trị mới nhất
    float v_latest;
    float i_latest;
    float p_latest;

void task_process_data(void *pvPamameters)
{
    while(1)
    {
        if(ulTaskNotifyTake(pdTRUE, portMAX_DELAY) == 1) 
        {
        // ===== voltage process =====//
            frame_v_t v = process_v_frame(v_buf);
            v_idx = 0;
            v_acc += v.vrms;
            v_cnt++;

        //====== Average voltage ======//       
            if (v_cnt >= AVG_FRAMES) 
            {
                v_latest = v_acc / v_cnt;
                v_acc = 0.0f;
                v_cnt = 0;
            }
                
        
    
        // ===== current process =====//       
            frame_i_t i = process_i_frame(i_buf);
            i_idx = 0;
            i_acc += i.irms;
            i_cnt++;
        
        // ===== Average current =====//
            if (i_cnt >= AVG_FRAMES) 
            {
                i_latest = i_acc / i_cnt;
                i_acc = 0.0f;
                i_cnt = 0;
            }
        // ===== power process =====//
            frame_p_t p = process_p_frame(vp_buf, ip_buf);
            p_acc += p.p;
            p_cnt++;
        
        // ===== Average power =====//
            if (p_cnt >= AVG_FRAMES) 
            {
                p_latest = p_acc / p_cnt;
                p_acc = 0.0f;
                p_cnt = 0;
            }
        // ===== Data for OLED =====//  
            if (v_cnt == 0 && i_cnt == 0 && p_cnt == 0)
            {
                oled_data_t d = {
                .v = v_latest,
                .i = i_latest,
                .p = p_latest
                };

            xQueueOverwrite(oled_queue, &d);
            }

        } 
    }
}     

void app_task_process_data_init()
{
    oled_queue = xQueueCreate(1, sizeof(oled_data_t));
    xTaskCreatePinnedToCore(&task_process_data, "task_process_data", 4096, NULL, 4, NULL, 1);
}