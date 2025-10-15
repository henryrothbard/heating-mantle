#pragma once

#include "driver/gpio.h"

// Potentiometers
#define GPIO_POT_HEAT   GPIO_NUM_36 // VP

#define GPIO_POT_STIR   GPIO_NUM_39 // VN

// Inputs
#define GPIO_SW_HEAT    GPIO_NUM_32
#define GPIO_SW_STIR    GPIO_NUM_33
#define GPIO_SW_VIEW    GPIO_NUM_14
#define GPIO_SW_TC      GPIO_NUM_27
#define GPIO_SW_LOCK    GPIO_NUM_26

//SPI
#define GPIO_MOSI       GPIO_NUM_23
#define GPIO_MISO       GPIO_NUM_19
#define GPIO_SCLK       GPIO_NUM_18

// Outputs
#define GPIO_OUT_HEAT   GPIO_NUM_17
#define GPIO_OUT_STIR   GPIO_NUM_16

// MAX6675
#define GPIO_TC_INT_CS     GPIO_NUM_22
#define GPIO_TC_EXT_CS     GPIO_NUM_21

// Display
#define GPIO_D_RCLK     GPIO_NUM_13

// Config
#define MAX_TEMP 450
#define MIN_TEMP 0

#define PWM_MOTOR_HZ 25000
#define STIR_FADE_MS 10

#define INPUT_DEBOUNCE_US 20000

#define POT_SAMPLES 32
#define POT_TAU_US  20000

#define IO_INTERVAL_MS 50
#define CTRL_INTERVAL_MS 220
#define DISPLAY4D7S_DIGIT_INTERVAL_US 2000

#define ADC_USE_FLOAT