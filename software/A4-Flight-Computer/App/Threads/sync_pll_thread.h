/**
 * @file sync_pll_thread.h
 * @brief Header file for sync pll thread.
 * @details This file contains the declarations for the sync pll thread.
 */

#ifndef SYNC_PLL_THREAD_H
#define SYNC_PLL_THREAD_H

#include <stdint.h>

#include "app_threadx.h"

void sync_pll_capture_isr(uint32_t capture_value);
void sync_pps_watchdog_isr(void);
void sync_pll_thread_entry(ULONG thread_input);

#endif // SYNC_PLL_THREAD_H