/**
 * @file storage_thread.h
 * @brief Header file for storage thread.
 * @details This file contains the declarations for the storage thread.
 */

#ifndef STORAGE_THREAD_H
#define STORAGE_THREAD_H

#include "app_threadx.h"

/* fx sd volume name */
#define FX_SD_VOLUME_NAME "A4 Flight Computer"

/* fx sd number of FATs */
#define FX_SD_NUMBER_OF_FATS 1

/* fx sd Hidden sectors */
#define FX_SD_HIDDEN_SECTORS 0

void storage_thread_entry(ULONG thread_input);

#endif // STORAGE_THREAD_H