/**
 * @file storage_thread.c
 * @brief Storage thread implementation.
 * @details This file contains the implementation of the storage thread.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "storage_thread.h"
#include "vehicle_state.h"
#include "app_filex.h"

/* Buffer for FileX FX_MEDIA sector cache. */
ALIGN_32BYTES(uint32_t fx_sd_media_memory[FX_STM32_SD_DEFAULT_SECTOR_SIZE / sizeof(uint32_t)]);
/* Define FileX global data structures.  */
FX_MEDIA sdio_disk;

FX_FILE fx_file; /* FileX file control block.  */

static void storage_mark_media_error(bool *media_open, bool *media_abort_pending, bool *sd_reinitialize)
{
  VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
  *media_open = false;
  *media_abort_pending = true;
  *sd_reinitialize = true;
}

/**
 * @brief Storage thread entry point.
 * @param argument: Not used
 * @retval None
 */
void storage_thread_entry(ULONG thread_input)
{
  UINT sd_status = FX_SUCCESS;
  bool media_open = false;
  bool media_abort_pending = false;
  bool sd_reinitialize = false;
  bool sd_rx_semaphore_created = false;
  bool sd_tx_semaphore_created = false;

  for (;;)
  {
    if (media_abort_pending)
    {
      sd_status = fx_media_abort(&sdio_disk);
      if ((sd_status != FX_SUCCESS) && (sd_status != FX_MEDIA_NOT_OPEN))
      {
        VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
        tx_thread_sleep(1000U);
        continue;
      }
      media_abort_pending = false;
    }

    if (!media_open)
    {
      if (sd_reinitialize)
      {
        HAL_NVIC_DisableIRQ(SDMMC1_IRQn);
        HAL_NVIC_ClearPendingIRQ(SDMMC1_IRQn);

        if (fx_stm32_sd_deinit(FX_STM32_SD_INSTANCE) != 0)
        {
          VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
          tx_thread_sleep(1000U);
          continue;
        }

        if (sd_rx_semaphore_created)
        {
          if (tx_semaphore_delete(&sd_rx_semaphore) != TX_SUCCESS)
          {
            VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
            tx_thread_sleep(1000U);
            continue;
          }
          sd_rx_semaphore_created = false;
        }

        if (sd_tx_semaphore_created)
        {
          if (tx_semaphore_delete(&sd_tx_semaphore) != TX_SUCCESS)
          {
            VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
            tx_thread_sleep(1000U);
            continue;
          }
          sd_tx_semaphore_created = false;
        }

        if (fx_stm32_sd_init(FX_STM32_SD_INSTANCE) != 0)
        {
          VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
          tx_thread_sleep(1000U);
          continue;
        }
      }

      /* Open the SD disk driver */
      sd_status = fx_media_open(&sdio_disk, FX_SD_VOLUME_NAME, fx_stm32_sd_driver, (VOID *)FX_NULL, (VOID *)fx_sd_media_memory, sizeof(fx_sd_media_memory));

      /* Check the media open sd_status */
      if (sd_status != FX_SUCCESS)
      {
        VehicleState_SetSelfTestBit(SELF_TEST_ERROR_SD_CARD);
        sd_reinitialize = true;
        tx_thread_sleep(1000U); // wait 1 second before trying again
        continue;               // try again in the next loop iteration
      }
      VehicleState_ClearSelfTestBit(SELF_TEST_ERROR_SD_CARD);
      media_open = true;
      sd_reinitialize = false;
      sd_rx_semaphore_created = true;
      sd_tx_semaphore_created = true;
    }

    // Media is open, here's where the actual storage task loop should go. Should only break if there is a problem with the SD card (i.e. removed).

    // try and write the current tick to a file on the SD card, to test if it is still working.
    // if it fails, set the SD card error flag in the vehicle state
    sd_status = fx_file_open(&sdio_disk, &fx_file, "test.txt", FX_OPEN_FOR_WRITE);
    // if file does not exist, create it
    if (sd_status == FX_NOT_FOUND)
    {
      sd_status = fx_file_create(&sdio_disk, "test.txt");
      if (sd_status != FX_SUCCESS)
      {
        storage_mark_media_error(&media_open, &media_abort_pending, &sd_reinitialize);
        continue; // try again in the next loop iteration
      }
      sd_status = fx_file_open(&sdio_disk, &fx_file, "test.txt", FX_OPEN_FOR_WRITE);
    }
    else if (sd_status != FX_SUCCESS)
    {
      storage_mark_media_error(&media_open, &media_abort_pending, &sd_reinitialize);
      continue; // try again in the next loop iteration
    }

    sd_status = fx_file_seek(&fx_file, 0);
    if (sd_status != FX_SUCCESS)
    {
      storage_mark_media_error(&media_open, &media_abort_pending, &sd_reinitialize);
      continue; // try again in the next loop iteration
    }

    char buffer[32];
    ULONG uwTick = tx_time_get(); // get the current tick count
    snprintf(buffer, sizeof(buffer), "Tick: %lu", (unsigned long)uwTick);
    sd_status = fx_file_write(&fx_file, buffer, strlen(buffer));
    if (sd_status != FX_SUCCESS)
    {
      storage_mark_media_error(&media_open, &media_abort_pending, &sd_reinitialize);
      continue; // try again in the next loop iteration
    }

    sd_status = fx_file_close(&fx_file);
    if (sd_status != FX_SUCCESS)
    {
      storage_mark_media_error(&media_open, &media_abort_pending, &sd_reinitialize);
      continue; // try again in the next loop iteration
    }

    sd_status = fx_media_flush(&sdio_disk);
    if (sd_status != FX_SUCCESS)
    {
      storage_mark_media_error(&media_open, &media_abort_pending, &sd_reinitialize);
      continue; // try again in the next loop iteration
    }

    tx_thread_sleep(100U);
  }
}
