/**
  ******************************************************************************
  * @file    servo_pwm.h
  * @brief   Module 3 - Dual-axis MG996R Servo PWM driver on TIM1 (50 Hz).
  *          Pan (PA8): 0..180 deg | Tilt (PA9): 0..90 deg.
  ******************************************************************************
  */

#ifndef SERVO_PWM_H
#define SERVO_PWM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "app_config.h"
#include <stdbool.h>
#include <stdint.h>

void    Servo_Init(TIM_HandleTypeDef *htim);
void    Servo_SetOutputEnable(bool enable);
void    Servo_SetAngles(int16_t pan_deg, int16_t tilt_deg);
bool    Servo_StepPan(int16_t delta_deg);
bool    Servo_StepTilt(int16_t delta_deg);
void    Servo_MoveHome(void);
bool    Servo_StepTowardHome(int16_t max_step_deg);
int16_t Servo_GetPan(void);
int16_t Servo_GetTilt(void);

#ifdef __cplusplus
}
#endif

#endif /* SERVO_PWM_H */
