/**
 * @file flight_state_message_thread.h
 * @brief Header file for flight state message thread.
 * @details This file contains the declarations for the flight state message thread.
 */

#ifndef FLIGHT_STATE_MESSAGE_THREAD_H
#define FLIGHT_STATE_MESSAGE_THREAD_H

#include "app_threadx.h"

void flight_state_message_thread_entry(ULONG thread_input);

#endif // FLIGHT_STATE_MESSAGE_THREAD_H