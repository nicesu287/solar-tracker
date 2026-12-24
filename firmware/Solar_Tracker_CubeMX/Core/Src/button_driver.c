/**
  ******************************************************************************
  * @file    button_driver.c
  * @brief   Non-blocking debounced state-machine button driver.
  *          Both buttons fire BTN_EVT_PRESSED immediately on debounced press.
  ******************************************************************************
  */

#include "button_driver.h"
#include "app_config.h"

typedef struct {
    GPIO_TypeDef  *port;
    uint16_t       pin;
    uint8_t        raw_prev;
    uint8_t        stable_state;
    uint32_t       debounce_tick;
    ButtonEvent_t  pending_evt;
} ButtonCtx_t;

static ButtonCtx_t s_btns[BTN_ID_COUNT];

static uint8_t Button_ReadPressed(const ButtonCtx_t *ctx)
{
    return (HAL_GPIO_ReadPin(ctx->port, ctx->pin) == GPIO_PIN_RESET) ? 1U : 0U;
}

void Button_Init(uint32_t now_ms)
{
    s_btns[BTN_ID_MODE].port = BTN_MODE_GPIO_Port;
    s_btns[BTN_ID_MODE].pin  = BTN_MODE_Pin;

    s_btns[BTN_ID_PARK].port = BTN_PARK_GPIO_Port;
    s_btns[BTN_ID_PARK].pin  = BTN_PARK_Pin;

    for (uint8_t i = 0; i < (uint8_t)BTN_ID_COUNT; i++) {
        uint8_t pressed = Button_ReadPressed(&s_btns[i]);
        s_btns[i].raw_prev      = pressed;
        s_btns[i].stable_state  = pressed;
        s_btns[i].debounce_tick = now_ms;
        s_btns[i].pending_evt   = BTN_EVT_NONE;
    }
}

void Button_Update(uint32_t now_ms)
{
    for (uint8_t i = 0; i < (uint8_t)BTN_ID_COUNT; i++) {
        ButtonCtx_t *b = &s_btns[i];
        uint8_t raw = Button_ReadPressed(b);

        if (raw != b->raw_prev) {
            b->raw_prev      = raw;
            b->debounce_tick = now_ms;
        }

        if ((now_ms - b->debounce_tick) >= BTN_DEBOUNCE_MS) {
            if (raw != b->stable_state) {
                b->stable_state = raw;
                if (raw == 1U) {
                    b->pending_evt = BTN_EVT_PRESSED;
                }
            }
        }
    }
}

ButtonEvent_t Button_PopEvent(ButtonId_t id)
{
    if (id >= BTN_ID_COUNT) {
        return BTN_EVT_NONE;
    }
    ButtonEvent_t evt = s_btns[id].pending_evt;
    s_btns[id].pending_evt = BTN_EVT_NONE;
    return evt;
}
