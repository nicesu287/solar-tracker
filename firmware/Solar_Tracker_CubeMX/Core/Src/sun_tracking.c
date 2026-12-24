/**
  ******************************************************************************
  * @file    sun_tracking.c
  * @brief   Module 2 - Dual-axis Sun Tracking implementation (Flowchart 2).
  ******************************************************************************
  */

#include "sun_tracking.h"
#include "servo_pwm.h"
#include "power_manager.h"
#include "button_driver.h"
#include "app_config.h"

static uint32_t s_in_deadband_ms = 0U;

static int16_t AbsInt16(int16_t x)
{
    return (x >= 0) ? x : (int16_t)(-x);
}

static uint8_t AnyButtonLow(void)
{
    if (HAL_GPIO_ReadPin(BTN_MODE_GPIO_Port, BTN_MODE_Pin) == GPIO_PIN_RESET) {
        return 1U;
    }
    if (HAL_GPIO_ReadPin(BTN_PARK_GPIO_Port, BTN_PARK_Pin) == GPIO_PIN_RESET) {
        return 1U;
    }
    return 0U;
}

static uint8_t DelayStepPollButtons(uint32_t delay_ms)
{
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < delay_ms) {
        Button_Update(HAL_GetTick());
        if (AnyButtonLow() != 0U) {
            return 1U;
        }
        HAL_Delay(TASK_BUTTON_MS);
    }
    Button_Update(HAL_GetTick());
    return 0U;
}

void Tracking_Reset(void)
{
    s_in_deadband_ms = 0U;
}

void Tracking_RunCycle(LDR_Data_t *ldr, uint32_t main_dt_ms)
{
    if (ldr == NULL) {
        return;
    }

    int16_t abs_dh = AbsInt16(ldr->diff_h);
    int16_t abs_dv = AbsInt16(ldr->diff_v);

    /* Flowchart 2: |dH| <= tol AND |dV| <= tol */
    if ((abs_dh <= LDR_DEADBAND_TOL) && (abs_dv <= LDR_DEADBAND_TOL)) {
        if (Power_IsRelayOn()) {
            if (s_in_deadband_ms < DEADBAND_CUTOFF_MS) {
                s_in_deadband_ms += main_dt_ms;
            }
            if (s_in_deadband_ms >= DEADBAND_CUTOFF_MS) {
                Power_SetRelay(false);
            }
        }
        return;
    }

    /* Outside deadband: reset deadband stability counter */
    s_in_deadband_ms = 0U;

    /* If Relay is OFF, turn ON and wait for 1000 uF capacitor charge */
    if (!Power_IsRelayOn()) {
        Power_SetRelay(true);
    }

    uint32_t burst_start = HAL_GetTick();

    while ((abs_dh > LDR_DEADBAND_TOL) || (abs_dv > LDR_DEADBAND_TOL)) {
        uint8_t  moved    = 0U;
        uint32_t step_dly = ((abs_dh > TRACK_FAST_ERR_TH) || (abs_dv > TRACK_FAST_ERR_TH))
                            ? TRACK_DELAY_FAST_MS : TRACK_DELAY_FINE_MS;

        if (abs_dh > LDR_DEADBAND_TOL) {
            int16_t mag_h  = (abs_dh > TRACK_FAST_ERR_TH) ? TRACK_STEP_FAST_DEG : TRACK_STEP_FINE_DEG;
            int16_t step_h = (ldr->diff_h > 0) ? (int16_t)(PAN_DIR_SIGN * mag_h)
                                               : (int16_t)(-PAN_DIR_SIGN * mag_h);
            if (Servo_StepPan(step_h)) {
                moved = 1U;
            }
        }

        if (abs_dv > LDR_DEADBAND_TOL) {
            int16_t mag_v  = (abs_dv > TRACK_FAST_ERR_TH) ? TRACK_STEP_FAST_DEG : TRACK_STEP_FINE_DEG;
            int16_t step_v = (ldr->diff_v > 0) ? (int16_t)(TILT_DIR_SIGN * mag_v)
                                               : (int16_t)(-TILT_DIR_SIGN * mag_v);
            if (Servo_StepTilt(step_v)) {
                moved = 1U;
            }
        }

        /* Stop bursting if both axes are already at their mechanical limits */
        if (moved == 0U) {
            break;
        }

        /* Adaptive 2-speed step delay while keeping buttons responsive */
        if (DelayStepPollButtons(step_dly) != 0U) {
            break;
        }

        /* Re-read 4 LDRs (avg 4 samples, minus Offset) */
        Sensor_UpdateLDR(ldr);
        if (ldr->avg_light < LDR_NIGHT_THRESHOLD) {
            break;
        }

        abs_dh = AbsInt16(ldr->diff_h);
        abs_dv = AbsInt16(ldr->diff_v);

        /* Bound burst time so OLED & main loop stay updated every ~1 s */
        if ((HAL_GetTick() - burst_start) >= TRACK_MAX_BURST_MS) {
            break;
        }
    }
}
