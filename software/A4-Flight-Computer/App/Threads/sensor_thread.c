/**
 * @file sensor_thread.c
 * @brief Sensor thread implementation.
 * @details This file contains the implementation of the sensor thread.
 */

#include "sensor_thread.h"

/**
 * @brief Sensor thread entry point.
 * @param argument: Not used
 * @retval None
 */
void sensor_thread_entry(ULONG thread_input)
{
  /* Infinite loop */
  for (;;)
  {
    tx_thread_sleep(1);
  }
}
