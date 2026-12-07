/**
 * @file can_rx_thread.c
 * @brief CAN receive thread implementation.
 * @details This file contains the implementation of the CAN receive thread.
 */

#include "can_rx_thread.h"

/**
 * @brief CAN receive thread entry point.
 * @param argument: Not used
 * @retval None
 */
void can_rx_thread_entry(ULONG thread_input)
{
  /* Infinite loop */
  for (;;)
  {
    tx_thread_sleep(1);
  }
}