/**
 * @file buzzer_thread.h
 * @brief Header file for buzzer thread.
 * @details This file contains the declarations for the buzzer thread.
 */

#ifndef BUZZER_THREAD_H
#define BUZZER_THREAD_H

#include "app_threadx.h"

void buzzer_thread_entry(ULONG thread_input);

#endif // BUZZER_THREAD_H