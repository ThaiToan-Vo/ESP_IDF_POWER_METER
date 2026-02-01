#include "freertos/queue.h"

#ifndef TASK_OLED_H
#define TASK_OLED_H

typedef struct {
    float v;
    float i;
    float p;
} oled_data_t;

extern QueueHandle_t oled_queue;

void app_task_oled_init();
#endif /* TASK_OLED_H */