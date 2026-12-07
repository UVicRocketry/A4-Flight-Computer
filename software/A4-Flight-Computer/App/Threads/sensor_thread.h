/**
 * @file sensor_thread.h
 * @brief Header file for sensor thread.
 * @details This file contains the declarations for the sensor thread.
 */

#ifndef SENSOR_THREAD_H
#define SENSOR_THREAD_H

#include "app_threadx.h"

void sensor_thread_entry(ULONG thread_input);

#endif // SENSOR_THREAD_H