/**
  ******************************************************************************
  * @file    power_manager.h
  * @brief   Module 5 - Relay 5V control (with 1000 uF capacitor charge wait),
  *          internal LSI RTC Alarm (30 min), and STM32 Stop Mode (Flowchart 3).
  ******************************************************************************
  */

#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    WAKE_SRC_RTC = 0,
    WAKE_SRC_BTN_MODE,
    WAKE_SRC_BTN_PARK
} WakeSource_t;

void         Power_Init(void);
void         Power_SetRelay(bool enable);
bool         Power_IsRelayOn(void);

WakeSource_t Power_EnterStopModeSec(uint32_t seconds);

/* Interrupt notification hooks called from stm32f1xx_it.c */
void Power_OnRtcAlarmIRQ(void);
void Power_OnModeWakeIRQ(void);
void Power_OnParkWakeIRQ(void);

#ifdef __cplusplus
}
#endif

#endif /* POWER_MANAGER_H */
