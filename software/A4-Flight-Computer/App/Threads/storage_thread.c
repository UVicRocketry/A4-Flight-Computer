/**
 * @file storage_thread.c
 * @brief Storage thread implementation.
 * @details This file contains the implementation of the storage thread.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "storage_thread.h"
#include "vehicle_state.h"
#include "app_filex.h"

static const ULONG STORAGE_RETRY_DELAY_TICKS = 1000U;
static const ULONG STORAGE_LOOP_DELAY_TICKS = 100U;

typedef struct
{
  bool media_open;
  bool media_abort_pending;
  bool sd_reinitialize;
  bool sd_rx_semaphore_created;
  bool sd_tx_semaphore_created;
} StorageState;

/* Buffer for the FileX media sector cache. */
ALIGN_32BYTES(uint32_t fx_sd_media_memory[FX_STM32_SD_DEFAULT_SECTOR_SIZE / sizeof(uint32_t)]);

FX_MEDIA sdio_disk;
FX_FILE fx_file;

static void storage_wait_before_retry(void);
static void storage_mark_media_error(StorageState *state);
static uint32_t storage_abort_media_if_pending(StorageState *state);
static uint32_t storage_reinitialize_sd(StorageState *state);
static uint32_t storage_open_media(StorageState *state);
static uint32_t storage_prepare_media(StorageState *state);
static uint32_t try_file_overwrite(StorageState *state, const char *filename, const char *data, size_t data_length);

/**
 * @brief Storage thread entry point.
 * @param thread_input Unused.
 * @retval None
 */
void storage_thread_entry(ULONG thread_input)
{
  StorageState state = {0};

  for (;;)
  {
    if (storage_prepare_media(&state) != 0)
    {
      continue;
    }

    // storage write operation
    // Should monitor a queue for data to write,
    // buffer it into appropriate chunk sizes for efficient writing,
    // then write to files on the SD card.

    // For now, write the current tick count to "test.txt" every loop.
    char buffer[32];
    ULONG current_tick = tx_time_get();
    snprintf(buffer, sizeof(buffer), "Tick: %lu", (unsigned long)current_tick);
    if (try_file_overwrite(&state, "test.txt", buffer, strlen(buffer)) != 0)
    {
      continue;
    }

    tx_thread_sleep(STORAGE_LOOP_DELAY_TICKS);
  }
}

static void storage_wait_before_retry(void)
{
  VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
  tx_thread_sleep(STORAGE_RETRY_DELAY_TICKS);
}

static void storage_mark_media_error(StorageState *state)
{
  VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
  state->media_open = false;
  state->media_abort_pending = true;
  state->sd_reinitialize = true;
}

static uint32_t storage_abort_media_if_pending(StorageState *state)
{
  UINT sd_status;

  if (!state->media_abort_pending)
  {
    return 0;
  }

  sd_status = fx_media_abort(&sdio_disk);
  if ((sd_status != FX_SUCCESS) && (sd_status != FX_MEDIA_NOT_OPEN))
  {
    storage_wait_before_retry();
    return 1;
  }

  state->media_abort_pending = false;
  return 0;
}

static uint32_t storage_reinitialize_sd(StorageState *state)
{
  HAL_NVIC_DisableIRQ(SDMMC1_IRQn);
  HAL_NVIC_ClearPendingIRQ(SDMMC1_IRQn);

  if (fx_stm32_sd_deinit(FX_STM32_SD_INSTANCE) != 0)
  {
    storage_wait_before_retry();
    return 1;
  }

  if (state->sd_rx_semaphore_created)
  {
    if (tx_semaphore_delete(&sd_rx_semaphore) != TX_SUCCESS)
    {
      storage_wait_before_retry();
      return 1;
    }
    state->sd_rx_semaphore_created = false;
  }

  if (state->sd_tx_semaphore_created)
  {
    if (tx_semaphore_delete(&sd_tx_semaphore) != TX_SUCCESS)
    {
      storage_wait_before_retry();
      return 1;
    }
    state->sd_tx_semaphore_created = false;
  }

  if (fx_stm32_sd_init(FX_STM32_SD_INSTANCE) != 0)
  {
    storage_wait_before_retry();
    return 1;
  }

  return 0;
}

static uint32_t storage_open_media(StorageState *state)
{
  UINT sd_status = fx_media_open(
      &sdio_disk,
      FX_SD_VOLUME_NAME,
      fx_stm32_sd_driver,
      (VOID *)FX_NULL,
      (VOID *)fx_sd_media_memory,
      sizeof(fx_sd_media_memory));
  if (sd_status != FX_SUCCESS)
  {
    state->sd_reinitialize = true;
    storage_wait_before_retry();
    return 1;
  }

  VehicleState_ClearSelfTestBit(SELF_TEST_ERROR_SD_CARD);
  state->media_open = true;
  state->sd_reinitialize = false;
  state->sd_rx_semaphore_created = true;
  state->sd_tx_semaphore_created = true;
  return 0;
}

static uint32_t storage_prepare_media(StorageState *state)
{
  if (!storage_abort_media_if_pending(state))
  {
    return 1;
  }

  if (state->media_open)
  {
    return 0;
  }

  if (state->sd_reinitialize && !storage_reinitialize_sd(state))
  {
    return 1;
  }

  return storage_open_media(state);
}

static uint32_t try_file_overwrite(StorageState *state, const char *filename, const char *data, size_t data_length)
{
  UINT sd_status = fx_file_open(&sdio_disk, &fx_file, filename, FX_OPEN_FOR_WRITE);
  if (sd_status == FX_NOT_FOUND)
  {
    sd_status = fx_file_create(&sdio_disk, filename);
    if (sd_status != FX_SUCCESS)
    {
      storage_mark_media_error(state);
      return 1;
    }

    sd_status = fx_file_open(&sdio_disk, &fx_file, filename, FX_OPEN_FOR_WRITE);
  }
  else if (sd_status != FX_SUCCESS)
  {
    storage_mark_media_error(state);
    return 1;
  }

  sd_status = fx_file_seek(&fx_file, 0);
  if (sd_status != FX_SUCCESS)
  {
    storage_mark_media_error(state);
    return 1;
  }
  
  sd_status = fx_file_write(&fx_file, data, data_length);
  if (sd_status != FX_SUCCESS)
  {
    storage_mark_media_error(state);
    return 1;
  }

  sd_status = fx_file_close(&fx_file);
  if (sd_status != FX_SUCCESS)
  {
    storage_mark_media_error(state);
    return 1;
  }

  sd_status = fx_media_flush(&sdio_disk);
  if (sd_status != FX_SUCCESS)
  {
    storage_mark_media_error(state);
    return 1;
  }

  return 0;
}