/**
  ******************************************************************************
  * @file    oled_ssd1306.h
  * @brief   SSD1306 128x64 I2C OLED driver with bus recovery, address auto-probe
  *          (0x78 / 0x7A), clock-speed fallback (400kHz -> 100kHz), and
  *          4 dedicated full-frame screens (PARK, AUTO, BATTERY, SLEEP).
  ******************************************************************************
  */

#ifndef OLED_SSD1306_H
#define OLED_SSD1306_H

#ifdef __cplusplus
extern "C" {
#endif

#include "app_config.h"
#include <stdbool.h>
#include <stdint.h>

bool OLED_Init(I2C_HandleTypeDef *hi2c);
void OLED_I2C_BusRecovery(void);
bool OLED_IsConnected(void);

void OLED_Clear(void);
void OLED_DrawPixel(int16_t x, int16_t y, uint8_t color);
void OLED_DrawHLine(int16_t x, int16_t y, int16_t w);
void OLED_DrawVLine(int16_t x, int16_t y, int16_t h);
void OLED_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h);
void OLED_DrawProgressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t pct);
void OLED_DrawChar(int16_t x, int16_t y, char c);
void OLED_DrawCharScale2(int16_t x, int16_t y, char c);
void OLED_Print(int16_t x, int16_t y, const char *str);
void OLED_PrintScale2(int16_t x, int16_t y, const char *str);
bool OLED_Update(void);

void OLED_ShowMessage(const char *line1, const char *line2);

/* Dedicated full-frame screens */
void OLED_RenderPark(int16_t pan_deg, int16_t tilt_deg);
void OLED_RenderAuto(int16_t pan_deg, int16_t tilt_deg,
                     int16_t diff_h, int16_t diff_v,
                     int16_t avg_light, uint8_t relay_on,
                     uint16_t solar_mv);
void OLED_RenderBattery(uint8_t bat_sys_pct, uint16_t bat_sys_mv,
                        uint8_t bat_out_pct, uint16_t bat_out_mv);
void OLED_RenderSleep(uint8_t bat_sys_pct, uint8_t bat_out_pct);

#ifdef __cplusplus
}
#endif

#endif /* OLED_SSD1306_H */
