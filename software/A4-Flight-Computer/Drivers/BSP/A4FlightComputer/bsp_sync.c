/**
 * @file bsp_buzzer.c
 * @brief Buzzer board support package implementation.
 * @details This file contains the implementation of the buzzer board support
 * package.
 */

#include "a4_flightcomputer_bsp.h"
#include "main.h"

extern TIM_HandleTypeDef TIM_SYNC;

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

void BSP_Sync_SetTimerPeriod(uint16_t period, uint16_t pwm_compare) {
  __HAL_TIM_SET_AUTORELOAD(&TIM_SYNC, period - 1);
  __HAL_TIM_SET_COMPARE(&TIM_SYNC, TIM_CHANNEL_2, pwm_compare);
}
