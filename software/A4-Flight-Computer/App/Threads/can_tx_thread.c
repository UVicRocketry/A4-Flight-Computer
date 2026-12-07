/**
 * @file can_tx_thread.c
 * @brief CAN transmit thread implementation.
 * @details This file contains the implementation of the CAN transmit thread.
 */

#include "can_tx_thread.h"

/**
 * @brief CAN transmit thread entry point.
 * @param argument: Not used
 * @retval None
 */
void can_tx_thread_entry(ULONG thread_input)
{
  /* Infinite loop */
  for (;;)
  {
    tx_thread_sleep(1);
  }
}