/**
  ******************************************************************************
  * @file    sensor_processing.c
  * @brief   Module 1 - Sensor Processing implementation.
  ******************************************************************************
  */

#include "sensor_processing.h"

static ADC_HandleTypeDef *s_hadc = NULL;
static int16_t s_ldr_offset[4] = {0, 0, 0, 0};

static int16_t ClampInt16(int32_t val, int16_t low, int16_t high)
{
    if (val < (int32_t)low) {
        return low;
    }
    if (val > (int32_t)high) {
        return high;
    }
    return (int16_t)val;
}

void Sensor_Init(ADC_HandleTypeDef *hadc)
{
    s_hadc = hadc;
    for (uint8_t i = 0; i < 4U; i++) {
        s_ldr_offset[i] = 0;
    }
    if (s_hadc != NULL) {
        (void)HAL_ADCEx_Calibration_Start(s_hadc);
    }
}

uint16_t Sensor_ReadAdcAvg(uint32_t channel)
{
    if (s_hadc == NULL) {
        return 0U;
    }

    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel      = channel;
    sConfig.Rank         = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_71CYCLES_5;

    if (HAL_ADC_ConfigChannel(s_hadc, &sConfig) != HAL_OK) {
        return 0U;
    }

    uint32_t sum = 0U;
    uint8_t  ok_cnt = 0U;

    for (uint8_t i = 0; i < ADC_AVG_SAMPLES; i++) {
        if (HAL_ADC_Start(s_hadc) == HAL_OK) {
            if (HAL_ADC_PollForConversion(s_hadc, 10U) == HAL_OK) {
                sum += (uint16_t)HAL_ADC_GetValue(s_hadc);
                ok_cnt++;
            }
            (void)HAL_ADC_Stop(s_hadc);
        }
    }

    if (ok_cnt == 0U) {
        return 0U;
    }
    return (uint16_t)(sum / ok_cnt);
}

void Sensor_Calibrate(void)
{
    if (s_hadc == NULL) {
        return;
    }

    uint32_t accum[4] = {0U, 0U, 0U, 0U};
    const uint32_t channels[4] = {
        ADC_CH_LDR_TL, ADC_CH_LDR_TR, ADC_CH_LDR_BL, ADC_CH_LDR_BR
    };

    for (uint8_t s = 0; s < LDR_CALIB_SAMPLES; s++) {
        for (uint8_t ch = 0; ch < 4U; ch++) {
            /* Scale 12-bit (0..4095) to 10-bit (0..1023) */
            accum[ch] += (uint32_t)(Sensor_ReadAdcAvg(channels[ch]) >> 2);
        }
    }

    int32_t ch_avg[4];
    int32_t sum_all = 0;
    for (uint8_t ch = 0; ch < 4U; ch++) {
        ch_avg[ch] = (int32_t)(accum[ch] / LDR_CALIB_SAMPLES);
        sum_all += ch_avg[ch];
    }

    int32_t mean = sum_all / 4;
    if (mean < LDR_CALIB_MIN_MEAN) {
        /* Too dark to calibrate reliably; clear offsets */
        for (uint8_t ch = 0; ch < 4U; ch++) {
            s_ldr_offset[ch] = 0;
        }
        return;
    }

    for (uint8_t ch = 0; ch < 4U; ch++) {
        int32_t off = ch_avg[ch] - mean;
        s_ldr_offset[ch] = ClampInt16(off, (int16_t)(-LDR_OFFSET_LIMIT), (int16_t)LDR_OFFSET_LIMIT);
    }
}

void Sensor_UpdateLDR(LDR_Data_t *out)
{
    if (out == NULL) {
        return;
    }

    const uint32_t channels[4] = {
        ADC_CH_LDR_TL, ADC_CH_LDR_TR, ADC_CH_LDR_BL, ADC_CH_LDR_BR
    };
    int16_t val[4];

    for (uint8_t ch = 0; ch < 4U; ch++) {
        int32_t raw10 = (int32_t)(Sensor_ReadAdcAvg(channels[ch]) >> 2);
        int32_t corr  = raw10 - (int32_t)s_ldr_offset[ch];
        val[ch] = ClampInt16(corr, 0, 1023);
    }

    out->tl = val[0];
    out->tr = val[1];
    out->bl = val[2];
    out->br = val[3];

    out->avg_top   = (int16_t)((out->tl + out->tr) / 2);
    out->avg_down  = (int16_t)((out->bl + out->br) / 2);
    out->avg_left  = (int16_t)((out->tl + out->bl) / 2);
    out->avg_right = (int16_t)((out->tr + out->br) / 2);

    out->diff_h = (int16_t)((out->tl + out->bl) - (out->tr + out->br));
    out->diff_v = (int16_t)((out->tl + out->tr) - (out->bl + out->br));

    out->avg_light = (int16_t)((out->tl + out->tr + out->bl + out->br) / 4);

    int16_t m = out->tl;
    if (out->tr > m) { m = out->tr; }
    if (out->bl > m) { m = out->bl; }
    if (out->br > m) { m = out->br; }
    out->max_light = m;
}
