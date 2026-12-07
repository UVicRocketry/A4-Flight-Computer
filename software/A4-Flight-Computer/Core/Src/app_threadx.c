/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    app_threadx.c
 * @author  MCD Application Team
 * @brief   ThreadX applicative file
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "app_threadx.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "buzzer_thread.h"
#include "can_rx_thread.h"
#include "can_tx_thread.h"
#include "flight_state_message_thread.h"
#include "sensor_thread.h"
#include "storage_thread.h"
#include "sync_pll_thread.h"


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define BUZZER_THREAD_STACK_SIZE 1024U
#define CAN_RX_THREAD_STACK_SIZE 1024U
#define CAN_TX_THREAD_STACK_SIZE 1024U
#define FLIGHT_STATE_MESSAGE_THREAD_STACK_SIZE 1024U
#define SENSOR_THREAD_STACK_SIZE 1024U
#define SYNC_PLL_THREAD_STACK_SIZE 2048U
#define STORAGE_THREAD_STACK_SIZE 2048U

#define BUZZER_THREAD_PRIO 5U
#define CAN_RX_THREAD_PRIO 14U
#define CAN_TX_THREAD_PRIO 20U
#define FLIGHT_STATE_MESSAGE_THREAD_PRIO 15U
#define SENSOR_THREAD_PRIO 12U
#define STORAGE_THREAD_PRIO 8U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

static TX_THREAD buzzer_thread;
static TX_THREAD can_rx_thread;
static TX_THREAD can_tx_thread;
static TX_THREAD flight_state_message_thread;
static TX_THREAD sensor_thread;
static TX_THREAD sync_pll_thread;
static TX_THREAD storage_thread;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

static UINT CreateThreadFromPool(TX_BYTE_POOL *byte_pool, TX_THREAD *thread,
                                 CHAR *name, VOID (*entry)(ULONG),
                                 ULONG stack_size, UINT priority);

/* USER CODE END PFP */

/**
 * @brief  Application ThreadX Initialization.
 * @param memory_ptr: memory pointer
 * @retval int
 */
UINT App_ThreadX_Init(VOID *memory_ptr) {
  UINT ret = TX_SUCCESS;

  /* USER CODE BEGIN App_ThreadX_MEM_POOL */

  TX_BYTE_POOL *byte_pool = (TX_BYTE_POOL *)memory_ptr;

  /* USER CODE END App_ThreadX_MEM_POOL */

  /* USER CODE BEGIN App_ThreadX_Init */

  ret = CreateThreadFromPool(byte_pool, &buzzer_thread, "buzzer",
                             buzzer_thread_entry, BUZZER_THREAD_STACK_SIZE,
                             BUZZER_THREAD_PRIO);
  if (ret != TX_SUCCESS) {
    return ret;
  }

  ret = CreateThreadFromPool(byte_pool, &can_rx_thread, "can rx",
                             can_rx_thread_entry, CAN_RX_THREAD_STACK_SIZE,
                             CAN_RX_THREAD_PRIO);
  if (ret != TX_SUCCESS) {
    return ret;
  }

  ret = CreateThreadFromPool(byte_pool, &can_tx_thread, "can tx",
                             can_tx_thread_entry, CAN_TX_THREAD_STACK_SIZE,
                             CAN_TX_THREAD_PRIO);
  if (ret != TX_SUCCESS) {
    return ret;
  }

  ret = CreateThreadFromPool(
      byte_pool, &flight_state_message_thread, "flight state message",
      flight_state_message_thread_entry, FLIGHT_STATE_MESSAGE_THREAD_STACK_SIZE,
      FLIGHT_STATE_MESSAGE_THREAD_PRIO);
  if (ret != TX_SUCCESS) {
    return ret;
  }

  ret = CreateThreadFromPool(byte_pool, &sensor_thread, "sensor",
                             sensor_thread_entry, SENSOR_THREAD_STACK_SIZE,
                             SENSOR_THREAD_PRIO);
  if (ret != TX_SUCCESS) {
    return ret;
  }

  ret = CreateThreadFromPool(byte_pool, &sync_pll_thread, "sync pll",
                             sync_pll_thread_entry, SYNC_PLL_THREAD_STACK_SIZE,
                             SENSOR_THREAD_PRIO);
  if (ret != TX_SUCCESS) {
    return ret;
  }

  ret = CreateThreadFromPool(byte_pool, &storage_thread, "storage",
                             storage_thread_entry, STORAGE_THREAD_STACK_SIZE,
                             STORAGE_THREAD_PRIO);
  if (ret != TX_SUCCESS) {
    return ret;
  }

  /* USER CODE END App_ThreadX_Init */

  return ret;
}

/**
 * @brief  Function that implements the kernel's initialization.
 * @param  None
 * @retval None
 */
void MX_ThreadX_Init(void) {
  /* USER CODE BEGIN Before_Kernel_Start */

  /* USER CODE END Before_Kernel_Start */

  tx_kernel_enter();

  /* USER CODE BEGIN Kernel_Start_Error */

  /* USER CODE END Kernel_Start_Error */
}

/* USER CODE BEGIN 1 */

static UINT CreateThreadFromPool(TX_BYTE_POOL *byte_pool, TX_THREAD *thread,
                                 CHAR *name, VOID (*entry)(ULONG),
                                 ULONG stack_size, UINT priority) {
  VOID *stack = TX_NULL;
  UINT status = tx_byte_allocate(byte_pool, &stack, stack_size, TX_NO_WAIT);
  if (status != TX_SUCCESS) {
    return TX_POOL_ERROR;
  }

  status =
      tx_thread_create(thread, name, entry, 0UL, stack, stack_size, priority,
                       priority, TX_NO_TIME_SLICE, TX_AUTO_START);
  if (status != TX_SUCCESS) {
    UINT release_status = tx_byte_release(stack);
    if (release_status != TX_SUCCESS) {
      return release_status;
    }
    return TX_THREAD_ERROR;
  }

  return TX_SUCCESS;
}

/* USER CODE END 1 */
