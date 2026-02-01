
#include "process.h"

#ifndef TASK_READ_DATA_H
#define TASK_READ_DATA_H


// variables for voltage
extern uint16_t v_buf[FRAME_SAMPLES];
extern uint16_t vp_buf[FRAME_SAMPLES];
extern uint8_t  v_idx;
extern uint16_t sample_v;

// variables for curent
extern uint16_t i_buf[FRAME_SAMPLES];
extern uint16_t ip_buf[FRAME_SAMPLES];
extern uint8_t i_idx;
extern uint16_t sample_i;

void app_task_read_data_init();


#endif /* TASK_READ_DATA_H */