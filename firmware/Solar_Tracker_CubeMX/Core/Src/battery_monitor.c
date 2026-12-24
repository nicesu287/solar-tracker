/**
  ******************************************************************************
  * @file    battery_monitor.c
  * @brief   Module 4 - Battery & Solar voltage monitoring with EMA smoothing.
  ******************************************************************************
  */

#include "battery_monitor.h"
#include "sensor_processing.h"
#include "app_config.h"

static uint8_t  s_initialized = 0U;
static uint32_t s_solar_mv    = 0U;
static uint32_t s_bat_sys_mv  = 0U;
static uint32_t s_bat_out_mv  = 0U;

static uint32_t AdcToMillivolts(uint16_t adc_raw, uint32_t div_ratio)
{
    return ((uint32_t)adc_raw * ADC_VREF_MV * div_ratio) / ADC_MAX_COUNTS;
}

static uint32_t EmaFilter(uint32_t prev, uint32_t sample)
{
    return (prev * 3U + sample) / 4U;
}

static uint8_t VoltageToPercent(uint32_t mv)
{
    if (mv <= BAT_MIN_MV) {
        return 0U;
    }
    if (mv >= BAT_MAX_MV) {
        return 100U;
    }
    return (uint8_t)(((mv - BAT_MIN_MV) * 100U) / (BAT_MAX_MV - BAT_MIN_MV));
}

void Battery_Init(void)
{
    s_initialized = 0U;
    s_solar_mv    = 0U;
    s_bat_sys_mv  = 0U;
    s_bat_out_mv  = 0U;
}

void Battery_Update(PowerTelemetry_t *out)
{
    uint32_t raw_sol  = AdcToMillivolts(Sensor_ReadAdcAvg(ADC_CH_SOLAR_V),   SOLAR_DIV_RATIO);
    uint32_t raw_bat1 = AdcToMillivolts(Sensor_ReadAdcAvg(ADC_CH_BAT_SYS_V), BAT_DIV_RATIO);
    uint32_t raw_bat2 = AdcToMillivolts(Sensor_ReadAdcAvg(ADC_CH_BAT_OUT_V), BAT_DIV_RATIO);

    if (raw_sol > SOLAR_MAX_MV) {
        raw_sol = SOLAR_MAX_MV;
    }

    if (s_initialized == 0U) {
        s_solar_mv    = raw_sol;
        s_bat_sys_mv  = raw_bat1;
        s_bat_out_mv  = raw_bat2;
        s_initialized = 1U;
    } else {
        s_solar_mv    = EmaFilter(s_solar_mv,   raw_sol);
        s_bat_sys_mv  = EmaFilter(s_bat_sys_mv, raw_bat1);
        s_bat_out_mv  = EmaFilter(s_bat_out_mv, raw_bat2);
    }

    if (out != NULL) {
        out->solar_mv    = (uint16_t)s_solar_mv;
        out->bat_sys_mv  = (uint16_t)s_bat_sys_mv;
        out->bat_sys_pct = VoltageToPercent(s_bat_sys_mv);
        out->bat_out_mv  = (uint16_t)s_bat_out_mv;
        out->bat_out_pct = VoltageToPercent(s_bat_out_mv);
    }
}
