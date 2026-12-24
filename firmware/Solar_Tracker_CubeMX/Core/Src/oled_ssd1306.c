/**
  ******************************************************************************
  * @file    oled_ssd1306.c
  * @brief   SSD1306 128x64 I2C OLED driver (1024-byte static framebuffer).
  *          Uses integer fixed-point formatting so nano.specs printf works
  *          without -u _printf_float.
  ******************************************************************************
  */

#include "oled_ssd1306.h"
#include <stdio.h>
#include <string.h>

static I2C_HandleTypeDef *s_hi2c = NULL;
static uint8_t  s_addr = OLED_I2C_ADDR_PRIMARY;
static bool     s_connected = false;
static uint8_t  s_buffer[OLED_WIDTH * OLED_HEIGHT / 8U]; /* 1024 bytes */

static const uint8_t s_init_seq[26] = {
    0xAE,       /* Display OFF */
    0xD5, 0x80, /* Display clock divide ratio */
    0xA8, 0x3F, /* Multiplex ratio: 64 */
    0xD3, 0x00, /* Display offset: 0 */
    0x40,       /* Display start line: 0 */
    0x8D, 0x14, /* Enable internal charge pump */
    0x20, 0x00, /* Horizontal addressing mode */
    0xA1,       /* Segment re-map */
    0xC8,       /* COM output scan direction */
    0xDA, 0x12, /* COM pins hardware config */
    0x81, 0xCF, /* Contrast */
    0xD9, 0xF1, /* Pre-charge period */
    0xDB, 0x40, /* VCOMH deselect level */
    0x2E,       /* Deactivate scroll */
    0xA4,       /* Entire display ON follows RAM */
    0xA6,       /* Normal display */
    0xAF        /* Display ON */
};

/* Standard 5x7 ASCII font table (' ' [32] to '_' [95]) */
static const uint8_t s_font5x7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* 32 ' ' */
    {0x00, 0x00, 0x5F, 0x00, 0x00}, /* 33 '!' */
    {0x00, 0x07, 0x00, 0x07, 0x00}, /* 34 '"' */
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, /* 35 '#' */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* 36 '$' */
    {0x23, 0x13, 0x08, 0x64, 0x62}, /* 37 '%' */
    {0x36, 0x49, 0x55, 0x22, 0x50}, /* 38 '&' */
    {0x00, 0x05, 0x03, 0x00, 0x00}, /* 39 '\'' */
    {0x00, 0x1C, 0x22, 0x41, 0x00}, /* 40 '(' */
    {0x00, 0x41, 0x22, 0x1C, 0x00}, /* 41 ')' */
    {0x08, 0x2A, 0x1C, 0x2A, 0x08}, /* 42 '*' */
    {0x08, 0x08, 0x3E, 0x08, 0x08}, /* 43 '+' */
    {0x00, 0x50, 0x30, 0x00, 0x00}, /* 44 ',' */
    {0x08, 0x08, 0x08, 0x08, 0x08}, /* 45 '-' */
    {0x00, 0x60, 0x60, 0x00, 0x00}, /* 46 '.' */
    {0x20, 0x10, 0x08, 0x04, 0x02}, /* 47 '/' */
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* 48 '0' */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* 49 '1' */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* 50 '2' */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* 51 '3' */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* 52 '4' */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* 53 '5' */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* 54 '6' */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* 55 '7' */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* 56 '8' */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* 57 '9' */
    {0x00, 0x36, 0x36, 0x00, 0x00}, /* 58 ':' */
    {0x00, 0x56, 0x36, 0x00, 0x00}, /* 59 ';' */
    {0x08, 0x14, 0x22, 0x41, 0x00}, /* 60 '<' */
    {0x14, 0x14, 0x14, 0x14, 0x14}, /* 61 '=' */
    {0x00, 0x41, 0x22, 0x14, 0x08}, /* 62 '>' */
    {0x02, 0x01, 0x51, 0x09, 0x06}, /* 63 '?' */
    {0x32, 0x49, 0x79, 0x41, 0x3E}, /* 64 '@' */
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* 65 'A' */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* 66 'B' */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* 67 'C' */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* 68 'D' */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* 69 'E' */
    {0x7F, 0x09, 0x09, 0x01, 0x01}, /* 70 'F' */
    {0x3E, 0x41, 0x41, 0x51, 0x32}, /* 71 'G' */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* 72 'H' */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* 73 'I' */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* 74 'J' */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* 75 'K' */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* 76 'L' */
    {0x7F, 0x02, 0x04, 0x02, 0x7F}, /* 77 'M' */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* 78 'N' */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* 79 'O' */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* 80 'P' */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* 81 'Q' */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* 82 'R' */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* 83 'S' */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* 84 'T' */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* 85 'U' */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* 86 'V' */
    {0x7F, 0x20, 0x18, 0x20, 0x7F}, /* 87 'W' */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* 88 'X' */
    {0x03, 0x04, 0x78, 0x04, 0x03}, /* 89 'Y' */
    {0x61, 0x51, 0x49, 0x45, 0x43}, /* 90 'Z' */
    {0x00, 0x7F, 0x41, 0x41, 0x00}, /* 91 '[' */
    {0x02, 0x04, 0x08, 0x10, 0x20}, /* 92 '\\' */
    {0x00, 0x41, 0x41, 0x7F, 0x00}, /* 93 ']' */
    {0x04, 0x02, 0x01, 0x02, 0x04}, /* 94 '^' */
    {0x40, 0x40, 0x40, 0x40, 0x40}  /* 95 '_' */
};

static void I2C_ShortDelay(void)
{
    for (volatile uint32_t i = 0; i < 60U; i++) {
        __NOP();
    }
}

void OLED_I2C_BusRecovery(void)
{
    if (s_hi2c == NULL) {
        return;
    }

    GPIO_InitTypeDef gpio = {0};

    (void)HAL_I2C_DeInit(s_hi2c);

    __HAL_RCC_GPIOB_CLK_ENABLE();
    gpio.Pin   = I2C1_SCL_Pin | I2C1_SDA_Pin;
    gpio.Mode  = GPIO_MODE_OUTPUT_OD;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(I2C1_SCL_GPIO_Port, &gpio);

    /* Release both lines high */
    HAL_GPIO_WritePin(I2C1_SCL_GPIO_Port, I2C1_SCL_Pin | I2C1_SDA_Pin, GPIO_PIN_SET);
    I2C_ShortDelay();

    /* Send 9 clock pulses on SCL to release a stuck slave */
    for (uint8_t i = 0; i < 9U; i++) {
        HAL_GPIO_WritePin(I2C1_SCL_GPIO_Port, I2C1_SCL_Pin, GPIO_PIN_RESET);
        I2C_ShortDelay();
        HAL_GPIO_WritePin(I2C1_SCL_GPIO_Port, I2C1_SCL_Pin, GPIO_PIN_SET);
        I2C_ShortDelay();
    }

    /* Generate STOP condition: SDA low -> SCL high -> SDA high */
    HAL_GPIO_WritePin(I2C1_SDA_GPIO_Port, I2C1_SDA_Pin, GPIO_PIN_RESET);
    I2C_ShortDelay();
    HAL_GPIO_WritePin(I2C1_SCL_GPIO_Port, I2C1_SCL_Pin, GPIO_PIN_SET);
    I2C_ShortDelay();
    HAL_GPIO_WritePin(I2C1_SDA_GPIO_Port, I2C1_SDA_Pin, GPIO_PIN_SET);
    I2C_ShortDelay();

    /* Re-initialize I2C peripheral (MSP reconfigures PB6/PB7 as AF_OD) */
    (void)HAL_I2C_Init(s_hi2c);
}

static bool OLED_ProbeAddresses(void)
{
    if (HAL_I2C_IsDeviceReady(s_hi2c, OLED_I2C_ADDR_PRIMARY, 2U, 15U) == HAL_OK) {
        s_addr = OLED_I2C_ADDR_PRIMARY;
        return true;
    }
    if (HAL_I2C_IsDeviceReady(s_hi2c, OLED_I2C_ADDR_ALT, 2U, 15U) == HAL_OK) {
        s_addr = OLED_I2C_ADDR_ALT;
        return true;
    }
    return false;
}

static bool OLED_SendInitSequence(void)
{
    for (uint8_t i = 0; i < sizeof(s_init_seq); i++) {
        uint8_t cmd = s_init_seq[i];
        if (HAL_I2C_Mem_Write(s_hi2c, s_addr, 0x00U, I2C_MEMADD_SIZE_8BIT, &cmd, 1U, 15U) != HAL_OK) {
            return false;
        }
    }
    return true;
}

static bool OLED_WriteCmd(uint8_t cmd)
{
    return (HAL_I2C_Mem_Write(s_hi2c, s_addr, 0x00U, I2C_MEMADD_SIZE_8BIT, &cmd, 1U, 15U) == HAL_OK);
}

bool OLED_Init(I2C_HandleTypeDef *hi2c)
{
    if (hi2c != NULL) {
        s_hi2c = hi2c;
    }
    if (s_hi2c == NULL) {
        s_connected = false;
        return false;
    }

    if (HAL_I2C_GetState(s_hi2c) == HAL_I2C_STATE_BUSY) {
        OLED_I2C_BusRecovery();
    }

    /* Try Fast Mode (400 kHz) first */
    bool found = OLED_ProbeAddresses();
    if (!found) {
        /* Fallback to Standard Mode (100 kHz) for noisy breadboards / pull-ups */
        s_hi2c->Init.ClockSpeed = OLED_I2C_STD_HZ;
        OLED_I2C_BusRecovery();
        found = OLED_ProbeAddresses();
    }

    if (!found) {
        s_connected = false;
        return false;
    }

    if (!OLED_SendInitSequence()) {
        s_connected = false;
        return false;
    }

    s_connected = true;
    return true;
}

bool OLED_IsConnected(void)
{
    return s_connected;
}

void OLED_Clear(void)
{
    memset(s_buffer, 0x00, sizeof(s_buffer));
}

void OLED_DrawPixel(int16_t x, int16_t y, uint8_t color)
{
    if ((x < 0) || (x >= (int16_t)OLED_WIDTH) || (y < 0) || (y >= (int16_t)OLED_HEIGHT)) {
        return;
    }
    uint16_t idx = (uint16_t)x + (uint16_t)(y / 8) * OLED_WIDTH;
    uint8_t  bit = (uint8_t)(1U << (y % 8));
    if (color != 0U) {
        s_buffer[idx] |= bit;
    } else {
        s_buffer[idx] &= (uint8_t)(~bit);
    }
}

void OLED_DrawHLine(int16_t x, int16_t y, int16_t w)
{
    for (int16_t i = 0; i < w; i++) {
        OLED_DrawPixel(x + i, y, 1U);
    }
}

void OLED_DrawVLine(int16_t x, int16_t y, int16_t h)
{
    for (int16_t i = 0; i < h; i++) {
        OLED_DrawPixel(x, y + i, 1U);
    }
}

void OLED_DrawRect(int16_t x, int16_t y, int16_t w, int16_t h)
{
    if ((w <= 0) || (h <= 0)) {
        return;
    }
    OLED_DrawHLine(x, y, w);
    OLED_DrawHLine(x, (int16_t)(y + h - 1), w);
    OLED_DrawVLine(x, y, h);
    OLED_DrawVLine((int16_t)(x + w - 1), y, h);
}

void OLED_DrawProgressBar(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t pct)
{
    if ((w <= 4) || (h <= 4)) {
        return;
    }
    if (pct > 100U) {
        pct = 100U;
    }

    OLED_DrawRect(x, y, w, h);

    int16_t inner_w = (int16_t)(w - 4);
    int16_t fill_w  = (int16_t)(((int32_t)inner_w * (int32_t)pct) / 100);

    for (int16_t dx = 0; dx < fill_w; dx++) {
        for (int16_t dy = 2; dy < (int16_t)(h - 2); dy++) {
            OLED_DrawPixel((int16_t)(x + 2 + dx), (int16_t)(y + dy), 1U);
        }
    }
}

void OLED_DrawChar(int16_t x, int16_t y, char c)
{
    if ((c >= 'a') && (c <= 'z')) {
        c = (char)(c - 32);
    }
    if ((c < 32) || (c > '_')) {
        c = ' ';
    }
    uint8_t idx = (uint8_t)(c - 32);
    for (uint8_t col = 0; col < 5U; col++) {
        uint8_t line = s_font5x7[idx][col];
        for (uint8_t row = 0; row < 8U; row++) {
            if ((line & (1U << row)) != 0U) {
                OLED_DrawPixel(x + (int16_t)col, y + (int16_t)row, 1U);
            }
        }
    }
}

void OLED_DrawCharScale2(int16_t x, int16_t y, char c)
{
    if ((c >= 'a') && (c <= 'z')) {
        c = (char)(c - 32);
    }
    if ((c < 32) || (c > '_')) {
        c = ' ';
    }
    uint8_t idx = (uint8_t)(c - 32);
    for (uint8_t col = 0; col < 5U; col++) {
        uint8_t line = s_font5x7[idx][col];
        for (uint8_t row = 0; row < 7U; row++) {
            if ((line & (1U << row)) != 0U) {
                int16_t px = (int16_t)(x + col * 2U);
                int16_t py = (int16_t)(y + row * 2U);
                OLED_DrawPixel(px,     py,     1U);
                OLED_DrawPixel(px + 1, py,     1U);
                OLED_DrawPixel(px,     py + 1, 1U);
                OLED_DrawPixel(px + 1, py + 1, 1U);
            }
        }
    }
}

void OLED_Print(int16_t x, int16_t y, const char *str)
{
    if (str == NULL) {
        return;
    }
    while (*str != '\0') {
        OLED_DrawChar(x, y, *str++);
        x = (int16_t)(x + 6);
    }
}

void OLED_PrintScale2(int16_t x, int16_t y, const char *str)
{
    if (str == NULL) {
        return;
    }
    while (*str != '\0') {
        OLED_DrawCharScale2(x, y, *str++);
        x = (int16_t)(x + 12);
    }
}

bool OLED_Update(void)
{
    if (s_hi2c == NULL) {
        return false;
    }

    if (!s_connected) {
        if (!OLED_Init(s_hi2c)) {
            return false;
        }
    }

    /* Set column address 0..127 and page address 0..7 */
    if (!OLED_WriteCmd(0x21U) || !OLED_WriteCmd(0x00U) || !OLED_WriteCmd(0x7FU) ||
        !OLED_WriteCmd(0x22U) || !OLED_WriteCmd(0x00U) || !OLED_WriteCmd(0x07U)) {
        s_connected = false;
        return false;
    }

    /* Flush in 16-byte chunks (64 chunks = 1024 bytes, Proteus & HW safe) */
    for (uint16_t i = 0; i < (uint16_t)sizeof(s_buffer); i = (uint16_t)(i + 16U)) {
        if (HAL_I2C_Mem_Write(s_hi2c, s_addr, 0x40U, I2C_MEMADD_SIZE_8BIT,
                              &s_buffer[i], 16U, 30U) != HAL_OK) {
            s_connected = false;
            return false;
        }
    }

    return true;
}

void OLED_ShowMessage(const char *line1, const char *line2)
{
    OLED_Clear();
    OLED_DrawRect(0, 0, (int16_t)OLED_WIDTH, (int16_t)OLED_HEIGHT);
    OLED_Print(16, 6, "EE3003 - NHOM 07");
    OLED_DrawHLine(4, 17, 120);
    if (line1 != NULL) {
        OLED_Print(8, 28, line1);
    }
    if (line2 != NULL) {
        OLED_Print(8, 42, line2);
    }
    (void)OLED_Update();
}

void OLED_RenderPark(int16_t pan_deg, int16_t tilt_deg)
{
    char buf[32];

    OLED_Clear();
    OLED_DrawRect(0, 0, 128, 64);
    OLED_PrintScale2(40, 6, "PARK");
    OLED_DrawHLine(6, 24, 116);

    snprintf(buf, sizeof(buf), "PAN  : %3d DEG", (int)pan_deg);
    OLED_Print(22, 32, buf);

    snprintf(buf, sizeof(buf), "TILT : %3d DEG", (int)tilt_deg);
    OLED_Print(22, 46, buf);

    (void)OLED_Update();
}

void OLED_RenderAuto(int16_t pan_deg, int16_t tilt_deg,
                     int16_t diff_h, int16_t diff_v,
                     int16_t avg_light, uint8_t relay_on,
                     uint16_t solar_mv)
{
    char buf[32];
    uint16_t sol_whole = solar_mv / 1000U;
    uint16_t sol_frac  = (solar_mv % 1000U) / 100U;

    OLED_Clear();
    OLED_DrawRect(0, 0, 128, 64);
    OLED_PrintScale2(40, 4, "AUTO");
    OLED_DrawHLine(6, 20, 116);

    snprintf(buf, sizeof(buf), "PAN:%3d  TILT:%2d", (int)pan_deg, (int)tilt_deg);
    OLED_Print(16, 24, buf);

    snprintf(buf, sizeof(buf), "dH:%+4d  dV:%+4d", (int)diff_h, (int)diff_v);
    OLED_Print(16, 34, buf);

    snprintf(buf, sizeof(buf), "LDR:%3d  RLY:%s", (int)avg_light,
             (relay_on != 0U) ? "ON " : "OFF");
    OLED_Print(16, 44, buf);

    snprintf(buf, sizeof(buf), "SOLAR: %2u.%1uV", (unsigned)sol_whole, (unsigned)sol_frac);
    OLED_Print(28, 54, buf);

    (void)OLED_Update();
}

void OLED_RenderBattery(uint8_t bat_sys_pct, uint16_t bat_sys_mv,
                        uint8_t bat_out_pct, uint16_t bat_out_mv)
{
    char buf[32];
    uint16_t sys_v = bat_sys_mv / 1000U;
    uint16_t sys_c = (bat_sys_mv % 1000U) / 10U;
    uint16_t out_v = bat_out_mv / 1000U;
    uint16_t out_c = (bat_out_mv % 1000U) / 10U;

    OLED_Clear();
    OLED_DrawRect(0, 0, 128, 64);
    OLED_Print(7, 4, "PIN NGUON & PIN SAC");
    OLED_DrawHLine(4, 14, 120);

    snprintf(buf, sizeof(buf), "NGUON:%3u%%  %u.%02uV",
             (unsigned)bat_sys_pct, (unsigned)sys_v, (unsigned)sys_c);
    OLED_Print(13, 18, buf);
    OLED_DrawProgressBar(12, 28, 104, 8, bat_sys_pct);

    snprintf(buf, sizeof(buf), "SAC  :%3u%%  %u.%02uV",
             (unsigned)bat_out_pct, (unsigned)out_v, (unsigned)out_c);
    OLED_Print(13, 40, buf);
    OLED_DrawProgressBar(12, 50, 104, 8, bat_out_pct);

    (void)OLED_Update();
}

void OLED_RenderSleep(uint8_t bat_sys_pct, uint8_t bat_out_pct)
{
    char buf[32];

    OLED_Clear();
    OLED_DrawRect(0, 0, 128, 64);
    OLED_PrintScale2(34, 6, "SLEEP");
    OLED_DrawHLine(6, 24, 116);

    OLED_Print(13, 30, "RELAY: OFF (STOP)");

    snprintf(buf, sizeof(buf), "PIN NGUON : %3u%%", (unsigned)bat_sys_pct);
    OLED_Print(16, 42, buf);

    snprintf(buf, sizeof(buf), "PIN SAC   : %3u%%", (unsigned)bat_out_pct);
    OLED_Print(16, 52, buf);

    (void)OLED_Update();
}
