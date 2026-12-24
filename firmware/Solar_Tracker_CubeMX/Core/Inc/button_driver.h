/**
  ******************************************************************************
  * @file    button_driver.h
  * @brief   Non-blocking debounced driver for MODE (PB1) and PARK 90 (PB8)
  *          buttons (Active-Low with internal Pull-Up).
  ******************************************************************************
  */

#ifndef BUTTON_DRIVER_H
#define BUTTON_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum {
    BTN_ID_MODE = 0,
    BTN_ID_PARK,
    BTN_ID_COUNT
} ButtonId_t;

typedef enum {
    BTN_EVT_NONE = 0,
    BTN_EVT_PRESSED
} ButtonEvent_t;

void Button_Init(uint32_t now_ms);
void Button_Update(uint32_t now_ms);
ButtonEvent_t Button_PopEvent(ButtonId_t id);

#ifdef __cplusplus
}
#endif

#endif /* BUTTON_DRIVER_H */
