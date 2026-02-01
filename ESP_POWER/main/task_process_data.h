
#ifndef TASK_PROCESS_DATA_H
#define TASK_PROCESS_DATA_H

   // variables for avarge voltage
    extern float v_acc;
    extern int   v_cnt;

    // variables for avarge curent
    extern float i_acc;
    extern int   i_cnt;
    
    // variables for avarge power
    extern float p_acc;
    extern int   p_cnt;
    extern uint8_t p_idx;


    // Biến lưu giá trị mới nhất
    extern float v_latest;
    extern float i_latest;
    extern float p_latest;

    void app_task_process_data_init();
    
#endif /* TASK_PROCESS_DATA_H */