/** @file timer_events.c
 *  @brief Timer events implementation file.
 *  @details This file contains the implementations for timer interrupt handlers.
 */

#include "timer_events.h"
#include "sync_pll_thread.h"
#include "vehicle_state.h"
#include "a4_flightcomputer_bsp.h"

void TIM_SYNC_Elapsed_IRQHandler(void)
{
    // increment mission time by 1 ms
    VehicleState_IncrementMissionTime(1U);
    BSP_Sync_UpdateTimerPeriod();
    // TODO: queue CAN message for timestamp
}

void TIM_SYNC_Capture_IRQHandler(uint32_t capture_value)
{
    sync_pll_capture_isr(capture_value);
}

void TIM_PPS_WDG_Elapsed_IRQHandler(void)
{
    sync_pps_watchdog_isr();
}