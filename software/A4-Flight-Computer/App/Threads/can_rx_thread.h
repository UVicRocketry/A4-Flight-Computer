/**
 * @file can_rx_thread.h
 * @brief Header file for CAN receive thread.
 * @details This file contains the declarations for the CAN receive thread.
 */

#ifndef CAN_RX_THREAD_H
#define CAN_RX_THREAD_H

#include "app_threadx.h"

void can_rx_thread_entry(ULONG thread_input);

#endif // CAN_RX_THREAD_H