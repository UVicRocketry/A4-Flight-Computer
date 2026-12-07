/**
 * @file bsp_buzzer.c
 * @brief Buzzer board support package implementation.
 * @details This file contains the implementation of the buzzer board support
 * package.
 */

#include "a4_flightcomputer_bsp.h"
#include "main.h"

extern TIM_HandleTypeDef TIM_SYNC;
extern TIM_HandleTypeDef TIM_PPS_WDG;

#define SYNC_PERIOD_FRACTION_MASK 0xFFFFU
#define SYNC_PERIOD_FRACTION_BITS 16U

static volatile uint32_t sync_period_q16 = (60000UL << SYNC_PERIOD_FRACTION_BITS);
static uint16_t sync_period_fraction_accumulator;

void BSP_Sync_EnableOutput(void) {
  // start PWM output on channel 2
  HAL_TIM_PWM_Start(&TIM_SYNC, TIM_CHANNEL_2);
}

void BSP_Sync_DisableOutput(void) {
  //__HAL_TIM_SET_AUTORELOAD(&TIM_BUZZ, period - 1);
  //__HAL_TIM_SET_COMPARE(&TIM_BUZZ, TIM_CHANNEL_4, period / 2); // 50% duty
  // cycle
  HAL_TIM_PWM_Start(&TIM_SYNC, TIM_CHANNEL_2);
}

void BSP_Sync_SetTimerPeriodQ16(uint32_t period_q16) {
  sync_period_q16 = period_q16;
}

void BSP_Sync_UpdateTimerPeriod(void) {
  uint32_t period_q16 = sync_period_q16;
  uint32_t period = period_q16 >> SYNC_PERIOD_FRACTION_BITS;
  uint32_t fraction_sum =
      sync_period_fraction_accumulator +
      (period_q16 & SYNC_PERIOD_FRACTION_MASK);

  sync_period_fraction_accumulator =
      (uint16_t)(fraction_sum & SYNC_PERIOD_FRACTION_MASK);
  period += fraction_sum >> SYNC_PERIOD_FRACTION_BITS;

  __HAL_TIM_SET_AUTORELOAD(&TIM_SYNC, period - 1U);
  __HAL_TIM_SET_COMPARE(&TIM_SYNC, TIM_CHANNEL_2, period / 2U);
}

uint32_t BSP_Sync_EnableInputCapture(void) {
  return HAL_TIM_IC_Start_IT(&TIM_SYNC, TIM_CHANNEL_1);
}

uint32_t BSP_Sync_DisableInputCapture(void) {
  return HAL_TIM_IC_Stop_IT(&TIM_SYNC, TIM_CHANNEL_1);
}

void BSP_Sync_ResetWatchdog(void) {
  __HAL_TIM_SET_COUNTER(&TIM_PPS_WDG, 0);
}
