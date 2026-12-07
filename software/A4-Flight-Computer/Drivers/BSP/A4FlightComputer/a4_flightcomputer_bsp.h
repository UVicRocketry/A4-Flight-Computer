/**
 * @file a4_flightcomputer_bsp.h
 * @brief A4 Flight Computer Board Support Package header.
 * @details This file contains the interface declarations for the A4 Flight
 * Computer Board Support Package.
 */

#ifndef A4_FLIGHTCOMPUTER_BSP_H
#define A4_FLIGHTCOMPUTER_BSP_H

#include <stdbool.h>
#include <stdint.h>

/* --- Buzzer --- */
void BSP_Buzzer_On();
void BSP_Buzzer_Start(uint32_t frequency_hz);
void BSP_Buzzer_Stop(void);
void BSP_Buzzer_Off(void);

/* --- LED --- */
/** @brief Turns LED_1 (red) on */
void BSP_LED_1_ON();
/** @brief Turns LED_1 (red) off */
void BSP_LED_1_OFF();
/** @brief Toggles LED_1 (red) */
void BSP_LED_1_TOGGLE();
/** @brief Turns LED_2 (green) on */
void BSP_LED_2_ON();
/** @brief Turns LED_2 (green) off */
void BSP_LED_2_OFF();
/** @brief Toggles LED_2 (green) */
void BSP_LED_2_TOGGLE();

/* --- Sync Timer and Output --- */
void BSP_Sync_EnableOutput(void);
void BSP_Sync_DisableOutput(void);
/* Period is Q16.16 timer ticks; the update ISR distributes fractional ticks. */
void BSP_Sync_SetTimerPeriodQ16(uint32_t period_q16);
/* Call from the sync timer update ISR to apply the next dithered period. */
void BSP_Sync_UpdateTimerPeriod(void);
uint32_t BSP_Sync_EnableInputCapture(void);
uint32_t BSP_Sync_DisableInputCapture(void);
void BSP_Sync_ResetWatchdog(void);

#endif /* A4_FLIGHTCOMPUTER_BSP_H */