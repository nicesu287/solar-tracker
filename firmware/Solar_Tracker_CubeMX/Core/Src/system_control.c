/**
  ******************************************************************************
  * @file    system_control.c
  * @brief   Module 6 - Main loop implementing all 3 flowcharts and 4 dedicated
  *          full-frame OLED screens:
  *          - PARK    (PB8): Large "PARK" + Pan/Tilt angles only
  *          - AUTO    (PB1): Full-frame AUTO tracking status
  *          - BATTERY (PB1): Full-frame %pin nguon & %pin sac + progress bars
  *          - SLEEP   (PB1 or dark >= 1 s): Full-frame SLEEP + RTC Stop Mode
  ******************************************************************************
  */

#include "system_control.h"
#include "button_driver.h"
#include "oled_ssd1306.h"
#include "servo_pwm.h"
#include "sensor_processing.h"
#include "sun_tracking.h"
#include "battery_monitor.h"
#include "power_manager.h"

static SystemMode_t     s_mode = SYS_MODE_AUTO;
static LDR_Data_t       s_ldr;
static PowerTelemetry_t s_power;

static uint32_t s_dark_ms        = 0U;
static uint32_t s_park_settle_ms = 0U;
static uint32_t s_last_loop_tick = 0U;
static uint32_t s_oled_accum_ms  = 0U;
static uint32_t s_led_accum_ms   = 0U;
static bool     s_in_sleep       = false;
static bool     s_force_oled     = true;

static void System_RefreshOled(void)
{
    if (s_in_sleep || (s_mode == SYS_MODE_SLEEP)) {
        OLED_RenderSleep(s_power.bat_sys_pct, s_power.bat_out_pct);
    } else if (s_mode == SYS_MODE_PARK) {
        OLED_RenderPark(Servo_GetPan(), Servo_GetTilt());
    } else if (s_mode == SYS_MODE_BATTERY) {
        OLED_RenderBattery(s_power.bat_sys_pct, s_power.bat_sys_mv,
                           s_power.bat_out_pct, s_power.bat_out_mv);
    } else {
        OLED_RenderAuto(Servo_GetPan(), Servo_GetTilt(),
                        s_ldr.diff_h, s_ldr.diff_v,
                        s_ldr.avg_light, Power_IsRelayOn() ? 1U : 0U,
                        s_power.solar_mv);
    }
}

static bool System_HandleButtons(void)
{
    bool changed = false;

    if (Button_PopEvent(BTN_ID_MODE) == BTN_EVT_PRESSED) {
        Tracking_Reset();
        s_dark_ms        = 0U;
        s_park_settle_ms = 0U;

        if (s_mode == SYS_MODE_AUTO) {
            s_mode = SYS_MODE_BATTERY;
        } else if (s_mode == SYS_MODE_BATTERY) {
            s_mode = SYS_MODE_SLEEP;
        } else {
            /* From SLEEP or PARK -> back to AUTO */
            s_mode = SYS_MODE_AUTO;
        }
        s_force_oled = true;
        changed = true;
    }

    if (Button_PopEvent(BTN_ID_PARK) == BTN_EVT_PRESSED) {
        Tracking_Reset();
        s_dark_ms        = 0U;
        s_park_settle_ms = 0U;

        if (s_mode != SYS_MODE_PARK) {
            s_mode = SYS_MODE_PARK;
            Power_SetRelay(true);
            /* Smooth homing runs step-by-step in System_Loop() */
        } else {
            s_mode = SYS_MODE_AUTO;
        }
        s_force_oled = true;
        changed = true;
    }

    return changed;
}

static void System_WaitSlice(uint32_t wait_ms)
{
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < wait_ms) {
        Button_Update(HAL_GetTick());
        if (System_HandleButtons()) {
            /* Exit 1 s wait immediately on button press for instant response */
            break;
        }
        HAL_Delay(TASK_BUTTON_MS);
    }
}

/* Flowchart 3: Deep Sleep & Periodic Wakeup (30 min RTC Alarm + Stop Mode) */
static void System_RunSleepSequence(bool manual_sleep)
{
    s_in_sleep = true;
    Power_SetRelay(false);
    System_RefreshOled();

    while (1) {
        /* Arm RTC Alarm = 30 min & enter STM32 Stop Mode (restores 72 MHz on wake) */
        WakeSource_t wake_src = Power_EnterStopModeSec(SLEEP_RTC_WAKEUP_SEC);

        /* Wakeup: read V_dp (PA5), V_lt (PA6), 4 LDR (PA0..PA3) */
        Battery_Update(&s_power);
        Sensor_UpdateLDR(&s_ldr);

        if (wake_src == WAKE_SRC_BTN_MODE) {
            s_in_sleep       = false;
            s_dark_ms        = 0U;
            s_mode           = SYS_MODE_AUTO;
            s_force_oled     = true;
            s_last_loop_tick = HAL_GetTick();
            Button_Init(HAL_GetTick());
            System_RefreshOled();
            return;
        }

        if (wake_src == WAKE_SRC_BTN_PARK) {
            s_in_sleep       = false;
            s_dark_ms        = 0U;
            s_park_settle_ms = 0U;
            s_mode           = SYS_MODE_PARK;
            s_force_oled     = true;
            s_last_loop_tick = HAL_GetTick();
            Button_Init(HAL_GetTick());
            Power_SetRelay(true);
            System_RefreshOled();
            return;
        }

        /* Woken by RTC Alarm: refresh SLEEP screen with updated %pin */
        System_RefreshOled();

        /* Auto-sleep wakes back to AUTO when sunlight returns (L_tb >= day threshold) */
        if (!manual_sleep && (s_ldr.avg_light >= LDR_DAY_THRESHOLD)) {
            s_in_sleep       = false;
            s_dark_ms        = 0U;
            s_mode           = SYS_MODE_AUTO;
            s_force_oled     = true;
            s_last_loop_tick = HAL_GetTick();
            Power_SetRelay(true);
            return;
        }
    }
}

/* Flowchart 1: Startup sequence */
void System_Init(ADC_HandleTypeDef *hadc,
                 I2C_HandleTypeDef *hi2c,
                 TIM_HandleTypeDef *htim)
{
    s_mode           = SYS_MODE_AUTO;
    s_in_sleep       = false;
    s_dark_ms        = 0U;
    s_park_settle_ms = 0U;
    s_oled_accum_ms  = 0U;
    s_led_accum_ms   = 0U;
    s_force_oled     = false;

    Button_Init(HAL_GetTick());
    Sensor_Init(hadc);
    Battery_Init();

    /* Flowchart 1: PB0 = 0 (Relay OFF), Pan = 90 deg, Tilt = 90 deg */
    Servo_Init(htim);
    Power_Init();
    Tracking_Reset();

    /* Initialize OLED I2C1 (400 kHz with auto-recovery & 100 kHz fallback) */
    (void)OLED_Init(hi2c);
    OLED_ShowMessage("HOMING SERVOS...", "PAN:90  TILT:45");

    /* Physically move servos to Home (90, 45) at startup, then cut Relay */
    Power_SetRelay(true);
    Servo_MoveHome();
    HAL_Delay(700U);
    Power_SetRelay(false);

    OLED_ShowMessage("CALIBRATING LDR", "PLEASE WAIT...");

    /* Sample 4-channel ambient baseline -> Offset[1..4] */
    Sensor_Calibrate();
    Sensor_UpdateLDR(&s_ldr);
    Battery_Update(&s_power);

    System_RefreshOled();
    s_last_loop_tick = HAL_GetTick();
}

/* Fast 100 ms control loop with 500 ms OLED/LED refresh */
void System_Loop(void)
{
    uint32_t cycle_start = HAL_GetTick();
    uint32_t dt_ms       = cycle_start - s_last_loop_tick;
    if ((dt_ms < MAIN_CYCLE_MS) || (dt_ms > 5000U)) {
        dt_ms = MAIN_CYCLE_MS;
    }
    s_last_loop_tick = cycle_start;

    /* 1. Read 4 LDR sensors every 100 ms for instant flashlight pickup */
    Sensor_UpdateLDR(&s_ldr);

    /* 2. Check buttons (PB1 MODE, PB8 PARK 90) */
    Button_Update(cycle_start);
    (void)System_HandleButtons();

    /* 3. Execute mode branch */
    if (s_mode == SYS_MODE_PARK) {
        if (s_park_settle_ms < PARK_SETTLE_MS) {
            Power_SetRelay(true);
            bool at_home = (Servo_GetPan() == PAN_HOME_DEG) && (Servo_GetTilt() == TILT_HOME_DEG);

            if (!at_home) {
                /* Smooth unbroken glide toward Home (90, 45) without OLED stutter */
                uint32_t burst_start = HAL_GetTick();
                while (!at_home && ((HAL_GetTick() - burst_start) < 2000U)) {
                    at_home = Servo_StepTowardHome(1);
                    s_force_oled = true;

                    uint32_t step_start = HAL_GetTick();
                    while ((HAL_GetTick() - step_start) < 20U) {
                        Button_Update(HAL_GetTick());
                        if (System_HandleButtons()) {
                            return;
                        }
                        HAL_Delay(TASK_BUTTON_MS);
                    }
                }
            } else {
                /* Arrived at Home: hold 1 s to settle, then cut Relay */
                s_park_settle_ms += dt_ms;
                if (s_park_settle_ms >= PARK_SETTLE_MS) {
                    Power_SetRelay(false);
                }
            }
        } else {
            Power_SetRelay(false);
        }
    } else if (s_mode == SYS_MODE_SLEEP) {
        System_RunSleepSequence(true);
        return;
    } else {
        /* SYS_MODE_AUTO and SYS_MODE_BATTERY both run tracking & dark check */
        if (s_ldr.avg_light < LDR_NIGHT_THRESHOLD) {
            s_dark_ms += dt_ms;
            if (s_dark_ms >= NIGHT_CONFIRM_MS) {
                System_RunSleepSequence(false);
                return;
            }
        } else {
            s_dark_ms = 0U;
            int16_t prev_pan  = Servo_GetPan();
            int16_t prev_tilt = Servo_GetTilt();
            Tracking_RunCycle(&s_ldr, dt_ms);
            if ((Servo_GetPan() != prev_pan) || (Servo_GetTilt() != prev_tilt)) {
                s_force_oled = true;
            }
        }
    }

    /* 4. Refresh battery telemetry & OLED every 500 ms (or immediately on mode change) */
    s_oled_accum_ms += dt_ms;
    if (s_force_oled || (s_oled_accum_ms >= OLED_REFRESH_MS)) {
        s_force_oled    = false;
        s_oled_accum_ms = 0U;
        Battery_Update(&s_power);
        System_RefreshOled();
    }

    /* 5. Heartbeat LED (PC13) every 500 ms */
    s_led_accum_ms += dt_ms;
    if (s_led_accum_ms >= LED_TOGGLE_MS) {
        s_led_accum_ms = 0U;
        HAL_GPIO_TogglePin(STATUS_LED_GPIO_Port, STATUS_LED_Pin);
    }

    /* 6. Wait remainder of 100 ms cycle while polling buttons every 10 ms */
    uint32_t elapsed = HAL_GetTick() - cycle_start;
    if (elapsed < MAIN_CYCLE_MS) {
        System_WaitSlice(MAIN_CYCLE_MS - elapsed);
    }
}
