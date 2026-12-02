/**
 * @file can_tx_thread.h
 * @brief Header file for CAN transmit thread.
 * @details This file contains the declarations for the CAN transmit thread.
 */

#ifndef CAN_TX_THREAD_H
#define CAN_TX_THREAD_H

#include "app_threadx.h"

void can_tx_thread_entry(ULONG thread_input);

#endif // CAN_TX_THREAD_H