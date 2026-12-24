/**
  ******************************************************************************
  * @file    battery_monitor.h
  * @brief   Module 4 - Integer-millivolt monitoring for Solar panel (PA4),
  *          2x 18650 system power pack (PA5), and 4x 18650 output pack (PA6).
  ******************************************************************************
  */

#ifndef BATTERY_MONITOR_H
#define BATTERY_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef struct {
    uint16_t solar_mv;
    uint16_t bat_sys_mv;
    uint8_t  bat_sys_pct;
    uint16_t bat_out_mv;
    uint8_t  bat_out_pct;
} PowerTelemetry_t;

void Battery_Init(void);
void Battery_Update(PowerTelemetry_t *out);

#ifdef __cplusplus
}
#endif

#endif /* BATTERY_MONITOR_H */
