/**
  ******************************************************************************
  * @file    servo_pwm.c
  * @brief   Module 3 - Dual-axis Servo PWM implementation (TIM1 CH1/CH2).
  *          Preserves calibrated center pulses: Pan 90 deg = 1950 us,
  *          Tilt 45 deg = 1950 us.
  ******************************************************************************
  */

#include "servo_pwm.h"

static TIM_HandleTypeDef *s_htim = NULL;
static int16_t s_pan_deg  = PAN_HOME_DEG;
static int16_t s_tilt_deg = TILT_HOME_DEG;

static int16_t ClampInt16(int16_t val, int16_t low, int16_t high)
{
    if (val < low) {
        return low;
    }
    if (val > high) {
        return high;
    }
    return val;
}

static uint16_t ClampPulseUs(int32_t pulse_us)
{
    if (pulse_us < (int32_t)SERVO_PULSE_MIN_US) {
        return (uint16_t)SERVO_PULSE_MIN_US;
    }
    if (pulse_us > (int32_t)SERVO_PULSE_MAX_US) {
        return (uint16_t)SERVO_PULSE_MAX_US;
    }
    return (uint16_t)pulse_us;
}

static uint16_t PanDegToPulse(int16_t deg)
{
    int32_t pulse = (int32_t)PAN_PULSE_CENTER_US + ((int32_t)deg - (int32_t)PAN_HOME_DEG) * SERVO_US_PER_DEG;
    return ClampPulseUs(pulse);
}

static uint16_t TiltDegToPulse(int16_t deg)
{
    int32_t pulse = (int32_t)TILT_PULSE_CENTER_US + ((int32_t)deg - (int32_t)TILT_HOME_DEG) * SERVO_US_PER_DEG;
    return ClampPulseUs(pulse);
}

static void Servo_ApplyPwm(void)
{
    if (s_htim == NULL) {
        return;
    }
    __HAL_TIM_SET_COMPARE(s_htim, SERVO_PAN_TIM_CH, PanDegToPulse(s_pan_deg));
    __HAL_TIM_SET_COMPARE(s_htim, SERVO_TILT_TIM_CH, TiltDegToPulse(s_tilt_deg));
}

void Servo_Init(TIM_HandleTypeDef *htim)
{
    s_htim     = htim;
    s_pan_deg  = PAN_HOME_DEG;
    s_tilt_deg = TILT_HOME_DEG;

    if (s_htim == NULL) {
        return;
    }

    Servo_ApplyPwm();
    (void)HAL_TIM_PWM_Start(s_htim, SERVO_PAN_TIM_CH);
    (void)HAL_TIM_PWM_Start(s_htim, SERVO_TILT_TIM_CH);
    __HAL_TIM_MOE_ENABLE(s_htim);
}

void Servo_SetOutputEnable(bool enable)
{
    if (s_htim == NULL) {
        return;
    }
    if (enable) {
        Servo_ApplyPwm();
        __HAL_TIM_MOE_ENABLE(s_htim);
    } else {
        __HAL_TIM_MOE_DISABLE(s_htim);
    }
}

void Servo_SetAngles(int16_t pan_deg, int16_t tilt_deg)
{
    s_pan_deg  = ClampInt16(pan_deg, PAN_MIN_DEG, PAN_MAX_DEG);
    s_tilt_deg = ClampInt16(tilt_deg, TILT_MIN_DEG, TILT_MAX_DEG);
    Servo_ApplyPwm();
}

bool Servo_StepPan(int16_t delta_deg)
{
    int16_t next = ClampInt16((int16_t)(s_pan_deg + delta_deg), PAN_MIN_DEG, PAN_MAX_DEG);
    bool moved = (next != s_pan_deg);
    s_pan_deg = next;
    if (moved && (s_htim != NULL)) {
        __HAL_TIM_SET_COMPARE(s_htim, SERVO_PAN_TIM_CH, PanDegToPulse(s_pan_deg));
    }
    return moved;
}

bool Servo_StepTilt(int16_t delta_deg)
{
    int16_t next = ClampInt16((int16_t)(s_tilt_deg + delta_deg), TILT_MIN_DEG, TILT_MAX_DEG);
    bool moved = (next != s_tilt_deg);
    s_tilt_deg = next;
    if (moved && (s_htim != NULL)) {
        __HAL_TIM_SET_COMPARE(s_htim, SERVO_TILT_TIM_CH, TiltDegToPulse(s_tilt_deg));
    }
    return moved;
}

void Servo_MoveHome(void)
{
    Servo_SetAngles(PAN_HOME_DEG, TILT_HOME_DEG);
}

bool Servo_StepTowardHome(int16_t max_step_deg)
{
    if (max_step_deg < 1) {
        max_step_deg = 1;
    }

    int16_t err_pan  = (int16_t)(PAN_HOME_DEG  - s_pan_deg);
    int16_t err_tilt = (int16_t)(TILT_HOME_DEG - s_tilt_deg);

    if ((err_pan == 0) && (err_tilt == 0)) {
        return true;
    }

    if (err_pan > max_step_deg) {
        s_pan_deg = (int16_t)(s_pan_deg + max_step_deg);
    } else if (err_pan < (int16_t)(-max_step_deg)) {
        s_pan_deg = (int16_t)(s_pan_deg - max_step_deg);
    } else {
        s_pan_deg = PAN_HOME_DEG;
    }

    if (err_tilt > max_step_deg) {
        s_tilt_deg = (int16_t)(s_tilt_deg + max_step_deg);
    } else if (err_tilt < (int16_t)(-max_step_deg)) {
        s_tilt_deg = (int16_t)(s_tilt_deg - max_step_deg);
    } else {
        s_tilt_deg = TILT_HOME_DEG;
    }

    s_pan_deg  = ClampInt16(s_pan_deg,  PAN_MIN_DEG,  PAN_MAX_DEG);
    s_tilt_deg = ClampInt16(s_tilt_deg, TILT_MIN_DEG, TILT_MAX_DEG);
    Servo_ApplyPwm();

    return (s_pan_deg == PAN_HOME_DEG) && (s_tilt_deg == TILT_HOME_DEG);
}

int16_t Servo_GetPan(void)
{
    return s_pan_deg;
}

int16_t Servo_GetTilt(void)
{
    return s_tilt_deg;
}
