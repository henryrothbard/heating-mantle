#include <stdio.h>
#include <math.h>

#include "common.h"
#include "config.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_log.h"

#include "esp_clk_tree.h"

#include "input.h"
#include "output.h"
#include "adc.h"
#include "pwm.h"
#include "spi.h"
#include "max6675.h"
#include "display4d7s.h"

typedef struct {
    max6675_handle_t handle;
    float setpoint;
    float temp;
} tc_data_t;

tc_data_t tc_internal;
tc_data_t tc_external;

input_handle_t heat_sw;
input_handle_t stir_sw;

input_handle_t tc_sw;
input_handle_t view_sw;
input_handle_t lock_sw;

adc_handle_t heat_pot;
adc_handle_t stir_pot;

gpio_num_t heat = GPIO_OUT_HEAT;
pwm_handle_t stir;

display4d7s_handle_t display;

#define GPIO_OFF 0
#define GPIO_ON 1
uint8_t stir_val;
uint8_t heat_val;
uint8_t lock_val;

#define TC_SEL_INTERNAL GPIO_OFF
#define TC_SEL_EXTERNAL GPIO_ON
uint8_t tc_sel = TC_SEL_INTERNAL;

#define VIEW_SEL_LIVE GPIO_OFF
#define VIEW_SEL_SET  GPIO_ON
uint8_t view_sel = VIEW_SEL_LIVE;

float stir_pot_val;
float heat_pot_val;

#define POT_VAL_TO_TEMP(val) (val * MAX_TEMP + MIN_TEMP)

void io_task(void *pvParams) {
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(IO_INTERVAL_MS);
    tc_data_t *current_tc;

    while (1) {
        ESP_ASSERT(input_get(tc_sw, &tc_sel));
        ESP_ASSERT(input_get(view_sw, &view_sel));
        ESP_ASSERT(input_get(lock_sw, &lock_val));
        ESP_ASSERT(input_get(stir_sw, &stir_val));
        ESP_ASSERT(input_get(heat_sw, &heat_val));
        ESP_ASSERT(adc_read_norm(stir_pot, &stir_pot_val));
        ESP_ASSERT(adc_read_norm(heat_pot, &heat_pot_val));

        current_tc = &tc_internal;
        if (tc_sel == TC_SEL_EXTERNAL && max6675_connected(tc_external.handle))
            current_tc = &tc_external;
        
        if (lock_val == GPIO_OFF && view_sel == VIEW_SEL_SET)
            current_tc->setpoint = POT_VAL_TO_TEMP(heat_pot_val);

        if (stir_val == GPIO_ON)
            pwm_set_duty_float(stir, stir_pot_val);
        else
            pwm_set_duty_float(stir, 0);

        if (view_sel == VIEW_SEL_SET)
            display4d7s_num(display, (int)(current_tc->setpoint * 10), 1);
        else
            display4d7s_num(display, (int)(current_tc->temp * 10), 1);

        vTaskDelayUntil(&last_wake, period);
    }
}

void ctrl_task(void *pvParams) {
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(CTRL_INTERVAL_MS);

    while (1) {
        tc_internal.temp = max6675_read(tc_internal.handle);
        tc_external.temp = max6675_read(tc_external.handle);

        if (isnan(tc_internal.temp))
            ESP_ASSERT(ESP_ERR_INVALID_STATE);

        if (heat_val == GPIO_ON && (tc_external.setpoint > tc_external.temp) && (isnan(tc_internal.temp) || tc_internal.setpoint > tc_internal.temp))
            gpio_set_level(heat, GPIO_ON);
        else
            gpio_set_level(heat, GPIO_OFF);

        vTaskDelayUntil(&last_wake, period);
    }
}

void app_main() {
    ESP_ASSERT(spi_bus_init(VSPI_HOST, GPIO_MISO, GPIO_MOSI, GPIO_SCLK));

    ESP_ASSERT(max6675_init(VSPI_HOST, GPIO_TC_INT_CS, &tc_internal.handle));
    ESP_ASSERT(max6675_init(VSPI_HOST, GPIO_TC_EXT_CS, &tc_external.handle));

    ESP_ASSERT(display4d7s_init(VSPI_HOST, GPIO_D_RCLK, DISPLAY4D7S_DIGIT_INTERVAL_US, &display));
    ESP_ASSERT(display4d7s_enable(display, DISPLAY4D7S_DIGIT_INTERVAL_US));
    display4d7s_null(display);

    ESP_ASSERT(adc_init(GPIO_POT_HEAT, ADC_ATTEN_DB_12, ADC_BITWIDTH_DEFAULT, POT_TAU_US, true, POT_SAMPLES, &heat_pot));
    ESP_ASSERT(adc_init(GPIO_POT_STIR, ADC_ATTEN_DB_12, ADC_BITWIDTH_DEFAULT, POT_TAU_US, true, POT_SAMPLES, &stir_pot));

    ESP_ASSERT(input_init(GPIO_SW_HEAT, INPUT_PULL_UP, INPUT_DEBOUNCE_US, INPUT_EDGE_ALL, &heat_sw));
    ESP_ASSERT(input_init(GPIO_SW_STIR, INPUT_PULL_UP, INPUT_DEBOUNCE_US, INPUT_EDGE_ALL, &stir_sw));
    ESP_ASSERT(input_init(GPIO_SW_VIEW, INPUT_PULL_UP, INPUT_DEBOUNCE_US, INPUT_EDGE_ALL, &view_sw));
    ESP_ASSERT(input_init(GPIO_SW_TC,   INPUT_PULL_UP, INPUT_DEBOUNCE_US, INPUT_EDGE_ALL, &tc_sw));
    ESP_ASSERT(input_init(GPIO_SW_LOCK, INPUT_PULL_UP, INPUT_DEBOUNCE_US, INPUT_EDGE_ALL, &lock_sw));

    ESP_ASSERT(output_init(GPIO_OUT_HEAT));
    ESP_ASSERT(pwm_init(GPIO_OUT_STIR, PWM_MOTOR_HZ, &stir));

    xTaskCreate(io_task, "io_task", 2048, NULL, 5, NULL);
    xTaskCreate(ctrl_task, "ctrl_task", 2048, NULL, 5, NULL);
}