/**
  ******************************************************************************
  * @file    power_manager.c
  * @brief   Module 5 - Power Management, LSI RTC Alarm & Stop Mode driver.
  ******************************************************************************
  */

#include "power_manager.h"
#include "servo_pwm.h"
#include "main.h"
#include "app_config.h"

static bool                  s_relay_on  = false;
static bool                  s_rtc_ready = false;
static volatile WakeSource_t s_wake_src  = WAKE_SRC_RTC;

static bool Rtc_WaitForRtoff(void)
{
    uint32_t timeout = 200000U;
    while (((RTC->CRL & RTC_CRL_RTOFF) == 0U) && (timeout > 0U)) {
        timeout--;
    }
    return (timeout > 0U);
}

static bool Rtc_WaitForRsf(void)
{
    uint32_t timeout = 200000U;
    RTC->CRL &= ~RTC_CRL_RSF;
    while (((RTC->CRL & RTC_CRL_RSF) == 0U) && (timeout > 0U)) {
        timeout--;
    }
    return (timeout > 0U);
}

static uint32_t Rtc_ReadCounter(void)
{
    uint16_t high1 = 0U;
    uint16_t low   = 0U;
    uint16_t high2 = 0U;

    do {
        high1 = (uint16_t)RTC->CNTH;
        low   = (uint16_t)RTC->CNTL;
        high2 = (uint16_t)RTC->CNTH;
    } while (high1 != high2);

    return (((uint32_t)high1) << 16) | (uint32_t)low;
}

static void Power_RtcInit(void)
{
    /* Enable PWR & Backup domain clocks and allow backup register access */
    RCC->APB1ENR |= (RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN);
    PWR->CR |= PWR_CR_DBP;

    /* Keep debug interface active in Stop Mode so ST-Link remains attachable */
    DBGMCU->CR |= DBGMCU_CR_DBG_STOP;

    /* Turn on internal LSI (~40 kHz) */
    RCC->CSR |= RCC_CSR_LSION;
    uint32_t timeout = 200000U;
    while (((RCC->CSR & RCC_CSR_LSIRDY) == 0U) && (timeout > 0U)) {
        timeout--;
    }
    if (timeout == 0U) {
        s_rtc_ready = false;
        return;
    }

    /* Reset backup domain only if RTC clock source is not already LSI */
    uint32_t rtcsel = RCC->BDCR & RCC_BDCR_RTCSEL;
    if (rtcsel != RCC_BDCR_RTCSEL_1) {
        RCC->BDCR |= RCC_BDCR_BDRST;
        RCC->BDCR &= ~RCC_BDCR_BDRST;
        RCC->BDCR = (RCC->BDCR & ~RCC_BDCR_RTCSEL) | RCC_BDCR_RTCSEL_1; /* LSI */
    }
    RCC->BDCR |= RCC_BDCR_RTCEN;

    if (!Rtc_WaitForRsf() || !Rtc_WaitForRtoff()) {
        s_rtc_ready = false;
        return;
    }

    /* Configure 1 Hz prescaler & enable Alarm interrupt */
    RTC->CRL |= RTC_CRL_CNF;
    RTC->PRLH = 0U;
    RTC->PRLL = (uint16_t)RTC_LSI_PRESCALER;
    RTC->CNTH = 0U;
    RTC->CNTL = 0U;
    RTC->ALRH = 0xFFFFU;
    RTC->ALRL = 0xFFFFU;
    RTC->CRL &= ~RTC_CRL_CNF;

    if (!Rtc_WaitForRtoff()) {
        s_rtc_ready = false;
        return;
    }

    RTC->CRH |= RTC_CRH_ALRIE;
    (void)Rtc_WaitForRtoff();

    /* Configure EXTI Line 17 (RTC Alarm) rising-edge wakeup */
    EXTI->PR    = EXTI_PR_PR17;
    EXTI->IMR  |= EXTI_IMR_MR17;
    EXTI->RTSR |= EXTI_RTSR_TR17;

    HAL_NVIC_SetPriority(RTC_Alarm_IRQn, 1U, 0U);
    HAL_NVIC_EnableIRQ(RTC_Alarm_IRQn);

    s_rtc_ready = true;
}

static bool Power_SetRtcAlarmAfter(uint32_t seconds)
{
    if (!s_rtc_ready) {
        return false;
    }

    uint32_t target = Rtc_ReadCounter() + seconds;

    if (!Rtc_WaitForRtoff()) {
        return false;
    }

    RTC->CRL &= ~RTC_CRL_ALRF;
    if (!Rtc_WaitForRtoff()) {
        return false;
    }

    RTC->CRL |= RTC_CRL_CNF;
    RTC->ALRH = (uint16_t)(target >> 16);
    RTC->ALRL = (uint16_t)(target & 0xFFFFU);
    RTC->CRL &= ~RTC_CRL_CNF;

    if (!Rtc_WaitForRtoff()) {
        return false;
    }

    EXTI->PR = EXTI_PR_PR17;
    return true;
}

static void Power_EnableButtonWakeExti(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;

    /* Route PB1 -> EXTI1 and PB8 -> EXTI8 */
    AFIO->EXTICR[0] = (AFIO->EXTICR[0] & ~AFIO_EXTICR1_EXTI1) | AFIO_EXTICR1_EXTI1_PB;
    AFIO->EXTICR[2] = (AFIO->EXTICR[2] & ~AFIO_EXTICR3_EXTI8) | AFIO_EXTICR3_EXTI8_PB;

    EXTI->PR    = (EXTI_PR_PR1 | EXTI_PR_PR8);
    EXTI->FTSR |= (EXTI_FTSR_TR1 | EXTI_FTSR_TR8);
    EXTI->RTSR &= ~(EXTI_RTSR_TR1 | EXTI_RTSR_TR8);
    EXTI->IMR  |= (EXTI_IMR_MR1 | EXTI_IMR_MR8);

    HAL_NVIC_SetPriority(EXTI1_IRQn, 2U, 0U);
    HAL_NVIC_EnableIRQ(EXTI1_IRQn);
    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 2U, 0U);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

static void Power_DisableButtonWakeExti(void)
{
    HAL_NVIC_DisableIRQ(EXTI1_IRQn);
    HAL_NVIC_DisableIRQ(EXTI9_5_IRQn);
    EXTI->IMR  &= ~(EXTI_IMR_MR1 | EXTI_IMR_MR8);
    EXTI->FTSR &= ~(EXTI_FTSR_TR1 | EXTI_FTSR_TR8);
    EXTI->PR    = (EXTI_PR_PR1 | EXTI_PR_PR8);
}

static void Power_WaitButtonRelease(WakeSource_t src)
{
    GPIO_TypeDef *port = (src == WAKE_SRC_BTN_MODE) ? BTN_MODE_GPIO_Port : BTN_PARK_GPIO_Port;
    uint16_t      pin  = (src == WAKE_SRC_BTN_MODE) ? BTN_MODE_Pin       : BTN_PARK_Pin;

    uint32_t start = HAL_GetTick();
    while ((HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET) &&
           ((HAL_GetTick() - start) < 300U)) {
        HAL_Delay(5U);
    }
    HAL_Delay(BTN_DEBOUNCE_MS);
}

void Power_Init(void)
{
    s_relay_on = false;
    s_wake_src = WAKE_SRC_RTC;

    HAL_GPIO_WritePin(RELAY_GPIO_Port, RELAY_Pin, GPIO_PIN_RESET);
    Servo_SetOutputEnable(false);

    Power_RtcInit();
}

void Power_SetRelay(bool enable)
{
    if (enable) {
        if (!s_relay_on) {
            HAL_GPIO_WritePin(RELAY_GPIO_Port, RELAY_Pin, GPIO_PIN_SET);
            s_relay_on = true;
            /* Wait for 1000 uF capacitor to charge */
            HAL_Delay(RELAY_CAP_CHARGE_MS);
            Servo_SetOutputEnable(true);
        }
    } else {
        if (s_relay_on) {
            Servo_SetOutputEnable(false);
            HAL_GPIO_WritePin(RELAY_GPIO_Port, RELAY_Pin, GPIO_PIN_RESET);
            s_relay_on = false;
        }
    }
}

bool Power_IsRelayOn(void)
{
    return s_relay_on;
}

WakeSource_t Power_EnterStopModeSec(uint32_t seconds)
{
    s_wake_src = WAKE_SRC_RTC;

    /* Ensure servo rail is off before sleeping */
    Power_SetRelay(false);

    if (!Power_SetRtcAlarmAfter(seconds)) {
        /* Fallback timed wait if LSI RTC failed to start */
        uint32_t elapsed = 0U;
        uint32_t wait_ms = (seconds > 3600U) ? 3600000U : (seconds * 1000U);
        while (elapsed < wait_ms) {
            if (HAL_GPIO_ReadPin(BTN_MODE_GPIO_Port, BTN_MODE_Pin) == GPIO_PIN_RESET) {
                Power_WaitButtonRelease(WAKE_SRC_BTN_MODE);
                return WAKE_SRC_BTN_MODE;
            }
            if (HAL_GPIO_ReadPin(BTN_PARK_GPIO_Port, BTN_PARK_Pin) == GPIO_PIN_RESET) {
                Power_WaitButtonRelease(WAKE_SRC_BTN_PARK);
                return WAKE_SRC_BTN_PARK;
            }
            HAL_Delay(50U);
            elapsed += 50U;
        }
        return WAKE_SRC_RTC;
    }

    Power_EnableButtonWakeExti();

    /* Suspend SysTick so it doesn't wake CPU before RTC/button */
    HAL_SuspendTick();
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);

    /* Enter STM32 Stop Mode */
    HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);

    /* Immediately disable temporary button wake EXTI, restore 72 MHz clock & SysTick */
    Power_DisableButtonWakeExti();
    SystemClock_Config();
    HAL_ResumeTick();

    WakeSource_t src = s_wake_src;
    if ((src == WAKE_SRC_BTN_MODE) || (src == WAKE_SRC_BTN_PARK)) {
        Power_WaitButtonRelease(src);
    }

    return src;
}

void Power_OnRtcAlarmIRQ(void)
{
    if (s_wake_src == WAKE_SRC_RTC) {
        s_wake_src = WAKE_SRC_RTC;
    }
}

void Power_OnModeWakeIRQ(void)
{
    s_wake_src = WAKE_SRC_BTN_MODE;
}

void Power_OnParkWakeIRQ(void)
{
    s_wake_src = WAKE_SRC_BTN_PARK;
}
