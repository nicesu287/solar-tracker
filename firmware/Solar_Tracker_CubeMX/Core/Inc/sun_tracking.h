/**
  ******************************************************************************
  * @file    sun_tracking.h
  * @brief   Module 2 - Dual-axis deadband sun tracking algorithm implementing
  *          Flowchart 2 (BAM SANG 2 TRUC):
  *          - dH = (TL + BL) - (TR + BR)
  *          - dV = (TL + TR) - (BL + BR)
  *          - Deadband hold & >= 1 s Relay cutoff
  *          - Step loop 1 deg / 50 ms until balanced or burst limit
  ******************************************************************************
  */

#ifndef SUN_TRACKING_H
#define SUN_TRACKING_H

#ifdef __cplusplus
extern "C" {
#endif

#include "sensor_processing.h"
#include <stdint.h>

void Tracking_Reset(void);
void Tracking_RunCycle(LDR_Data_t *ldr, uint32_t main_dt_ms);

#ifdef __cplusplus
}
#endif

#endif /* SUN_TRACKING_H */
