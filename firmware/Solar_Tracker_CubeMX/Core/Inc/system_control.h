/**
  ******************************************************************************
  * @file    system_control.h
  * @brief   Module 6 - Top-level cooperative bare-metal scheduler with
  *          4 dedicated full-frame OLED modes: AUTO, BATTERY, SLEEP, PARK.
  ******************************************************************************
  */

#ifndef SYSTEM_CONTROL_H
#define SYSTEM_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "app_config.h"

typedef enum {
    SYS_MODE_AUTO = 0,
    SYS_MODE_BATTERY,
    SYS_MODE_SLEEP,
    SYS_MODE_PARK
} SystemMode_t;

void System_Init(ADC_HandleTypeDef *hadc,
                 I2C_HandleTypeDef *hi2c,
                 TIM_HandleTypeDef *htim);
void System_Loop(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CONTROL_H */
