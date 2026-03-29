#include "process.h"

static const char *TAG = "SPI_PROCESS";

// convert ADC value
float adc_to_vin(uint16_t adc)
{
    return (adc * ADC_TO_VOLT_SCALE);
}

/*=== Master read sample from Slave ===*/ 


bool spi_read_frame(spi_device_handle_t dev, uint16_t *out_buf) {
    if (!dev || !out_buf) return false;

    // Phải dùng mảng tĩnh hoặc mảng nằm ngoài stack nếu truyền nhận lớn
    static uint16_t dummy_tx[51] = {0}; 
    static uint16_t rx_raw[51];

    spi_transaction_t t;
    memset(&t, 0, sizeof(t));

    // ĐỘ DÀI TÍNH BẰNG BIT
    t.length = 51 * 16; 
    
    // TRỎ VÀO BUFFER (KHÔNG DÙNG FLAGS SPI_TRANS_USE_TXDATA)
    t.tx_buffer = dummy_tx; 
    t.rx_buffer = rx_raw;
    
    // Flags để trống (hoặc = 0)
    t.flags = 0; 

    esp_err_t ret = spi_device_transmit(dev, &t);
    if (ret != ESP_OK) {
        // Log lỗi cụ thể nếu truyền thất bại
        return false;
    }

    // Đảo byte (Swap)
    for (int i = 0; i < 51; i++) {
        uint16_t val = rx_raw[i];
        rx_raw[i] = (val >> 8) | (val << 8);
    }

    // Kiểm tra Header
    if (rx_raw[0] != 0xAAAA) {
        return false; 
    }

    // Chép 50 mẫu vào out_buf (bỏ qua header ở index 0)
    memcpy(out_buf, &rx_raw[1], 50 * sizeof(uint16_t));

    return true;
}


/*=== Process voltage ===*/

frame_v_t process_v_frame(uint16_t *v_buf)
{
    frame_v_t r;
    float mean = 0.0f;
    float sum  = 0.0f;


    /* 1. ADC -> Vin, tính mean */
    for (int i = 0; i < FRAME_SAMPLES; i++) 
    {
        float vin = (v_buf[i] * VREF) / ADC_MAX;
        mean += vin;
    }
    mean /= FRAME_SAMPLES;



    /* 2. Trừ mean, tính RMS tại ADC */
    for (int i = 0; i < FRAME_SAMPLES; i++) 
    {
        float vin = adc_to_vin(v_buf[i]);
        float v_ac = vin - mean;
        sum += v_ac * v_ac;
    }


    float vin_rms = sqrtf(sum / FRAME_SAMPLES);


    /* 3. Scale RMS - từ Volt tham chiếu sang Volt thực tế */
    r.vrms = vin_rms * V_SCALE;  
   


    return r;
}

/*=== Process current ===*/

frame_i_t process_i_frame(uint16_t *i_buf)
{
    frame_i_t r;
    static float offsetI = 1863.0f; // giá trị ADC với vref=3.36, và adc 12 bit
    float sum  = 0.0f;
    float filter_I = 0.0f;
    float sqI =0.0f; // square current (bình phương dòng điện)


    // for (int i = 0; i < FRAME_SAMPLES; i++) 
    // {
    //     offsetI += adc_to_vin(i_buf[i]);
    // }
    // offsetI /= FRAME_SAMPLES;


    for (int i = 0; i < FRAME_SAMPLES; i++) 
    {
        // float i_ac = adc_to_vin(i_buf[i]) - offsetI;
        // sum += i_ac * i_ac;

        offsetI = (offsetI +(i_buf[i] - offsetI)/1024.0f);
        filter_I = i_buf[i] - offsetI;
        sqI = filter_I * filter_I;
        sum += sqI;
    }


    float rms_adc = sqrtf(sum / FRAME_SAMPLES);


    // /* Trừ noise RMS đúng bản chất */
    // float rms_eff = 0.0f;
    // if (rms_adc > I_ADC_RMS_NOISE) 
    // {
    //     rms_eff = sqrtf( rms_adc * rms_adc - I_ADC_RMS_NOISE * I_ADC_RMS_NOISE );
    // }


    r.irms    = rms_adc * 0.002775f ;  // thay đổi trực tiếp I_scale để kiểm tra 3.53f , 0.002775f là giá trị để biến đổi raw ADC và hệ số 
    r.mean    = offsetI;
    r.rms_adc = rms_adc;


    return r;
}

/*=== Process average power ===*/

frame_p_t process_p_frame(uint16_t *v_buf, uint16_t *i_buf)
{
    frame_p_t r;
    static float offsetI = 1863.0f; // giá trị ADC với vref=3.36, và adc 12 bit
    float sumI  = 0.0f;
    float filter_I = 0.0f;
    float sqI =0.0f; // square current (bình phương dòng điện)
    
    static float offsetV = 1863.0f; // giá trị ADC với vref=3.36, và adc 12 bit
    float sumV  = 0.0f;
    float filter_V = 0.0f;
    float sqV =0.0f; // square voltage (bình phương điện áp)

    float inst_p = 0.0f;
    float sum_p  = 0.0f;

    float Vcal = 197.55f; // giá trị điện áp scale 220V / 1.16V(sau chia áp) / 0.96(gain)
    float Ical = 3.38f;  // giá trị dòng điện scale 1000 / 51 * 1 / 5.8

    /* 1. Loại bỏ offset */
    for (int n = 0; n < FRAME_SAMPLES; n++) 
    {
        offsetI = (offsetI +(i_buf[n] - offsetI)/1024.0f);
        filter_I = i_buf[n] - offsetI;
        sqI = filter_I * filter_I;
        sumI += sqI;

        offsetV = (offsetV +(v_buf[n] - offsetV)/1024.0f);
        filter_V = v_buf[n] - offsetV;

        sqV = filter_V * filter_V;
        sumV += sqV;

        inst_p = filter_I * filter_V;
        // Thử thay n bằng (n + k) % 50 để dịch chuyển I so với V
        // Thử k lần lượt là 1, 2, 3, 4
        sum_p += filter_V * ( (float)i_buf[(n + 4) % FRAME_SAMPLES] - offsetI );

        

    }
    
    float I_ratio = Ical * 3.3f / 4095.0f;
    r.irms    = sqrtf(sumI / FRAME_SAMPLES) * I_ratio;
    float V_ratio = Vcal * 3.3f / 4095.0f;
    r.vrms    = sqrtf(sumV / FRAME_SAMPLES) * V_ratio;

    r.p = (sum_p / FRAME_SAMPLES) * I_ratio * V_ratio;
    r.apparent_power = r.irms * r.vrms;
    r.pf = r.p / r.apparent_power;

    // /* 2. Trừ DC offset, triệt tiêu noise, rồi nhân tức thời */
    // for (int n = 0; n < FRAME_SAMPLES; n++) 
    // {
    //     float v_ac = (adc_to_vin(v_buf[n]) - mean_v)* V_SCALE;  // Chuyển sang Volt thực tế ngay khi tính v_ac
    //     float i_ac = (adc_to_vin(i_buf[n]) - mean_i)*I_SCALE;
       
    //     // Triệt tiêu noise từ i_ac trước nhân
    //     // Công thức: i_ac_cleaned² = i_ac² - noise²
    //     float i_ac_sq = i_ac * i_ac;
    //     float noise_sq = I_ADC_RMS_NOISE * I_ADC_RMS_NOISE;
    //     sum_p += v_ac * i_ac;
       
       
    // }


    // /* 3. Scale sang Watt */
    // // Công suất = (trung bình của v_ac × i_ac) × V_SCALE × I_SCALE
    // r.p = (sum_p / FRAME_SAMPLES) ;


    return r;
}