/**
 * @file flight_state_message_thread.c
 * @brief Flight state message thread implementation.
 * @details This file contains the implementation of the flight state message thread.
 */

#include "flight_state_message_thread.h"

/**
 * @brief Flight state message thread entry point.
 * @param argument: Not used
 * @retval None
 */
void flight_state_message_thread_entry(ULONG thread_input)
{
  /* Infinite loop */
  for (;;)
  {
    tx_thread_sleep(1);
  }
}
