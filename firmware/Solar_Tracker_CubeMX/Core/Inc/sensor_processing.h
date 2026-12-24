/**
  ******************************************************************************
  * @file    sensor_processing.h
  * @brief   Module 1 - ADC1 multi-channel sampling (71.5 cycles, 4-sample avg)
  *          and 4-LDR startup offset calibration.
  ******************************************************************************
  */

#ifndef SENSOR_PROCESSING_H
#define SENSOR_PROCESSING_H

#ifdef __cplusplus
extern "C" {
#endif

#include "app_config.h"
#include <stdint.h>

typedef struct {
    int16_t tl;
    int16_t tr;
    int16_t bl;
    int16_t br;
    int16_t avg_top;
    int16_t avg_down;
    int16_t avg_left;
    int16_t avg_right;
    int16_t diff_h;     /* Horizontal error: (TL + BL) - (TR + BR) */
    int16_t diff_v;     /* Vertical error:   (TL + TR) - (BL + BR) */
    int16_t avg_light;
    int16_t max_light;
} LDR_Data_t;

void     Sensor_Init(ADC_HandleTypeDef *hadc);
uint16_t Sensor_ReadAdcAvg(uint32_t channel);
void     Sensor_Calibrate(void);
void     Sensor_UpdateLDR(LDR_Data_t *out);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_PROCESSING_H */
