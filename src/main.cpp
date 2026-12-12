#include <cstdio>
#include <cmath>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

constexpr adc_channel_t adc_chan = ADC_CHANNEL_3; // GPIO4 на ESP32-S3
constexpr adc_atten_t adc_atten = ADC_ATTEN_DB_12;
constexpr adc_bitwidth_t adc_width = ADC_BITWIDTH_12;
constexpr int delay_ms = 100;

extern "C" void app_main(void)
{
    // Крок 1: Вмикаємо блок ADC1
    adc_oneshot_unit_handle_t adc = nullptr;
    adc_oneshot_unit_init_cfg_t unit_cfg = {};
    unit_cfg.unit_id = ADC_UNIT_1;
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &adc));

    // Крок 2: Налаштовуємо канал 3 (GPIO4) на цьому блоці
    adc_oneshot_chan_cfg_t chan_cfg = {};
    chan_cfg.atten = adc_atten;     
    chan_cfg.bitwidth = adc_width;  
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, adc_chan, &chan_cfg));

    // Крок 3: Ініціалізація калібрування (Curve Fitting для ESP32-S3)
    adc_cali_handle_t cali_handle = nullptr;
    adc_cali_curve_fitting_config_t cali_cfg = {};
    cali_cfg.unit_id = ADC_UNIT_1;
    cali_cfg.chan = adc_chan;
    cali_cfg.atten = adc_atten;
    cali_cfg.bitwidth = adc_width;
    esp_err_t cali_ret = adc_cali_create_scheme_curve_fitting(&cali_cfg, &cali_handle);
    bool is_calibrated = (cali_ret == ESP_OK);

    // Чекаємо 3 секунди, поки USB Serial/JTAG підключиться до монітора порту
    vTaskDelay(pdMS_TO_TICKS(3000));

    // Інформація про параметри АЦП та шапка таблиці
    printf("\nVref: ~1100 mV | Attenuation: 12 dB | Bitwidth: 12-bit (0..4095)\n");
    printf(" RAW   U_manual(mV)   U_cali(mV)   Error(%%)\n");
    printf("--------------------------------------------\n");

    // Крок 4: Основний цикл зчитування та калібрування
    while (true) {
        int raw = 0;
        ESP_ERROR_CHECK(adc_oneshot_read(adc, adc_chan, &raw));

        float u_manual = (static_cast<float>(raw) / 4095.0f) * 3300.0f;

        int u_cali = 0;
        if (is_calibrated) {
            ESP_ERROR_CHECK(adc_cali_raw_to_voltage(cali_handle, raw, &u_cali));
        }   

        float error_pct = 0.0f;
        if (u_cali > 0) {
            float difference = std::fabs(u_manual - static_cast<float>(u_cali));
            error_pct = (difference / static_cast<float>(u_cali)) * 100.0f;
        }
        
        printf("%4d       %7.1f         %4d       %6.2f\n", raw, u_manual, u_cali, error_pct);

        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}




