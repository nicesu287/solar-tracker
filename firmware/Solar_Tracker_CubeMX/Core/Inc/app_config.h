/**
  ******************************************************************************
  * @file    app_config.h
  * @brief   Centralized hardware pinout, mechanical calibration, and control
  *          parameters for Energy Storage with Solar Tracker System.
  *          Course: EE3003 - Class L01 - Group 7 (HCMUT)
  *          Architecture: Layered Bare-Metal (Ch.2 & Ch.12 Design Principles)
  ******************************************************************************
  */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include <stdint.h>

/* -------------------------------------------------------------------------- */
/* 1. GPIO Pinout Mapping (Verified against machtest.pdsprj)                  */
/* -------------------------------------------------------------------------- */
#define RELAY_GPIO_Port         GPIOB
#define RELAY_Pin               GPIO_PIN_0

#define BTN_MODE_GPIO_Port      GPIOB
#define BTN_MODE_Pin            GPIO_PIN_1      /* Active-low, internal pull-up */

#define BTN_PARK_GPIO_Port      GPIOB
#define BTN_PARK_Pin            GPIO_PIN_8      /* Active-low, internal pull-up */

#define STATUS_LED_GPIO_Port    GPIOC
#define STATUS_LED_Pin          GPIO_PIN_13     /* Blue Pill onboard LED */

#define I2C1_SCL_GPIO_Port      GPIOB
#define I2C1_SCL_Pin            GPIO_PIN_6
#define I2C1_SDA_GPIO_Port      GPIOB
#define I2C1_SDA_Pin            GPIO_PIN_7

/* -------------------------------------------------------------------------- */
/* 2. ADC1 Channel Mapping (PA0..PA6)                                         */
/* -------------------------------------------------------------------------- */
#define ADC_CH_LDR_TL           ADC_CHANNEL_0   /* PA0: Top-Left LDR */
#define ADC_CH_LDR_TR           ADC_CHANNEL_1   /* PA1: Top-Right LDR */
#define ADC_CH_LDR_BL           ADC_CHANNEL_2   /* PA2: Bottom-Left LDR */
#define ADC_CH_LDR_BR           ADC_CHANNEL_3   /* PA3: Bottom-Right LDR */
#define ADC_CH_SOLAR_V          ADC_CHANNEL_4   /* PA4: Solar panel 18V (11:1) */
#define ADC_CH_BAT_SYS_V        ADC_CHANNEL_5   /* PA5: 2x 18650 system power (2:1) */
#define ADC_CH_BAT_OUT_V        ADC_CHANNEL_6   /* PA6: 4x 18650 output storage (2:1) */

#define ADC_AVG_SAMPLES         4U
#define ADC_VREF_MV             3300U
#define ADC_MAX_COUNTS          4095U

/* -------------------------------------------------------------------------- */
/* 3. Voltage Divider & Battery Parameters (Integer Millivolts)               */
/* -------------------------------------------------------------------------- */
#define SOLAR_DIV_RATIO         11U             /* 100k / 10k divider */
#define SOLAR_MAX_MV            22000U

#define BAT_DIV_RATIO           2U              /* 10k / 10k divider */
#define BAT_MIN_MV              3700U           /* 0% reference (per flowchart) */
#define BAT_MAX_MV              4200U           /* 100% full charge reference */

/* -------------------------------------------------------------------------- */
/* 4. Servo PWM & Mechanical Calibration (TIM1: 50Hz, 1 tick = 1 us)          */
/* -------------------------------------------------------------------------- */
#define SERVO_PAN_TIM_CH        TIM_CHANNEL_1   /* PA8: Pan axis */
#define SERVO_TILT_TIM_CH       TIM_CHANNEL_2   /* PA9: Tilt axis */

#define SERVO_PULSE_MIN_US      500U
#define SERVO_PULSE_MAX_US      2500U
#define SERVO_US_PER_DEG        10

/* Pan axis: 0..180 deg, calibrated center at 90 deg -> 1950 us */
#define PAN_MIN_DEG             0
#define PAN_MAX_DEG             180
#define PAN_HOME_DEG            90
#define PAN_PULSE_CENTER_US     1950

/* Tilt axis: 0..90 deg, calibrated flat home at 45 deg -> 1950 us (1500..2400 us) */
#define TILT_MIN_DEG            0
#define TILT_MAX_DEG            90
#define TILT_HOME_DEG           45
#define TILT_PULSE_CENTER_US    1950

/* Direction signs verified on hardware */
#define PAN_DIR_SIGN            (-1)            /* dH > 0 => Pan  = Pan  - 1 deg */
#define TILT_DIR_SIGN           (-1)            /* dV > 0 => Tilt = Tilt - 1 deg */

/* Sweep demo bounds */
#define SWEEP_PAN_MIN_DEG       30
#define SWEEP_PAN_MAX_DEG       150
#define SWEEP_TILT_MIN_DEG      15
#define SWEEP_TILT_MAX_DEG      75

/* -------------------------------------------------------------------------- */
/* 5. Optical Sensing & Tracking Control Constants (10-bit 0..1023 scale)     */
/* -------------------------------------------------------------------------- */
#define LDR_DEADBAND_TOL        50              /* Indoor demo: ignores ambient drift, fast on flashlight */
#define LDR_NIGHT_THRESHOLD     20
#define LDR_DAY_THRESHOLD       35
#define LDR_CALIB_SAMPLES       8U
#define LDR_CALIB_MIN_MEAN      30
#define LDR_OFFSET_LIMIT        120

/* -------------------------------------------------------------------------- */
/* 6. Timing & Power Management Constants (ms)                                */
/* -------------------------------------------------------------------------- */
#define BTN_DEBOUNCE_MS         20U

#define RELAY_CAP_CHARGE_MS     100U            /* 1000 uF capacitor pre-charge wait */
#define DEADBAND_CUTOFF_MS      3000U           /* Cut servo power after 3 s stable */
#define PARK_SETTLE_MS          1000U           /* Cut servo power after reaching home */
#define NIGHT_CONFIRM_MS        1000U
#define DAY_CONFIRM_MS          500U

#define MAIN_CYCLE_MS           100U            /* Fast 100 ms flashlight detection loop */
#define OLED_REFRESH_MS         500U            /* Refresh OLED & battery every 500 ms */
#define LED_TOGGLE_MS           500U            /* Heartbeat LED toggle period */

/* Smooth 1-degree adaptive tracking (no mid-sweep OLED stutter) */
#define TRACK_FAST_ERR_TH       120             /* Error threshold for fast slew */
#define TRACK_STEP_FAST_DEG     1
#define TRACK_DELAY_FAST_MS     18U
#define TRACK_STEP_FINE_DEG     1
#define TRACK_DELAY_FINE_MS     28U
#define TRACK_MAX_BURST_MS      2500U           /* Follow continuously up to 2.5 s before OLED flush */

#define SLEEP_RTC_WAKEUP_SEC    1800U           /* 30 min RTC alarm wakeup (Flowchart 3) */
#define RTC_LSI_PRESCALER       39999U          /* LSI ~40 kHz / (39999 + 1) = 1 Hz */

#define TASK_BUTTON_MS          10U
#define TASK_TRACKING_MS        50U             /* Sweep step period (1 deg / 50 ms) */
#define TASK_OLED_MS            250U
#define TASK_OLED_SLEEP_MS      2000U

#define LED_BLINK_ACTIVE_MS     500U
#define LED_BLINK_SWEEP_MS      200U
#define LED_BLINK_SLEEP_MS      1000U

/* -------------------------------------------------------------------------- */
/* 7. OLED SSD1306 I2C Settings                                               */
/* -------------------------------------------------------------------------- */
#define OLED_WIDTH              128U
#define OLED_HEIGHT             64U
#define OLED_I2C_ADDR_PRIMARY   0x78U           /* 7-bit 0x3C << 1 */
#define OLED_I2C_ADDR_ALT       0x7AU           /* 7-bit 0x3D << 1 */
#define OLED_I2C_FAST_HZ        400000U
#define OLED_I2C_STD_HZ         100000U

#ifdef __cplusplus
}
#endif

#endif /* APP_CONFIG_H */
