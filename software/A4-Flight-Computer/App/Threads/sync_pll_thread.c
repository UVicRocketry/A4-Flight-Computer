/**
 * @file sync_pll_thread.c
 * @brief Sync PLL thread implementation.
 * @details This file contains the implementation of the sync PLL thread.
 */

#include "sync_pll_thread.h"
#include "a4_flightcomputer_bsp.h"
#include "main.h"
#include "vehicle_state.h"
#include "can.h"
#include <stdbool.h>
#include <stdio.h>

#define TIMER_CLOCK_HZ 60000000UL // 60 MHz (240 MHz / 4 divider)
#define SYNC_PLL_CAPTURE_QUEUE_DEPTH 16U

#define LOCK_ERROR_THRESHOLD 50 // in timer ticks
#define LOCK_COUNT_THRESHOLD 5U    // number of consecutive captures within the lock error threshold to consider locked
#define HOLDOVER_MISS_THRESHOLD 5U     // number of consecutive missed captures to consider lost lock
#define SYNC_PLL_MIN_PPS_INTERVAL_MS 800U

#define SYNC_PLL_KP 5.0e-4f
#define SYNC_PLL_KI 1.0e-4f

static TX_QUEUE capture_queue;
static ULONG capture_queue_storage[SYNC_PLL_CAPTURE_QUEUE_DEPTH * 2U];

extern UART_HandleTypeDef huart6; // TODO uart methods should be in BSP

typedef enum {
  SYNC_PLL_STATE_INIT = 0x00,
  SYNC_PLL_STATE_LOCKED,
  SYNC_PLL_STATE_DEGRADED,
  SYNC_PLL_STATE_LOS,
  SYNC_PLL_STATE_FAULT,
} sync_pll_state_t;

typedef struct {
  sync_pll_state_t state;
  uint8_t pll_miss_count;
  uint8_t pll_lock_count;
  uint32_t last_pps_mission_time_ms;
  uint16_t last_pps_capture_value;
  uint16_t current_timer_period;
  int64_t phase_integrator;
} sync_pll_status_t;

static sync_pll_status_t pll_status= {0};

static uint16_t wait_for_capture(uint32_t *capture_mission_time_ms);
static UINT sync_pll_thread_init(void);

/**
 * @brief Sync PLL thread entry point.
 * @param ULONG thread_input: Not used
 * @retval None
 */
void sync_pll_thread_entry(ULONG thread_input) {
  if (sync_pll_thread_init() != TX_SUCCESS) {
    Error_Handler();
    for (;;) {
    }
  }

  pll_status.current_timer_period = TIMER_CLOCK_HZ / 1000; // 1 kHz initial frequency

  // need to wait for the first capture
  uint32_t capture_mission_time_ms;
  pll_status.last_pps_capture_value = wait_for_capture(&capture_mission_time_ms);
  pll_status.last_pps_mission_time_ms = capture_mission_time_ms;

  // ensure the timer period is set to the nominal value before starting the loop.
  BSP_Sync_SetTimerPeriodQ16((uint32_t)(TIMER_CLOCK_HZ / 1000) << 16);
  for (;;) {
    uint16_t capture_value = wait_for_capture(&capture_mission_time_ms);
    uint32_t mission_time_ms = capture_mission_time_ms;

    uint32_t mission_time_delta = mission_time_ms - pll_status.last_pps_mission_time_ms;
    int32_t capture_delta = (int32_t)capture_value - (int32_t)pll_status.last_pps_capture_value;

    if (mission_time_delta < SYNC_PLL_MIN_PPS_INTERVAL_MS) {
      // Ignore extra edges; keep the last valid PPS as the interval reference.
      continue;
    }

    BSP_Sync_ResetWatchdog();
    if (pll_status.pll_miss_count > 0) {
      // we missed a PPS signal, so the delta will be longer than 1000 ms and we should not use this to update the PLL.
      // we need to receive at least three before normal updates resume, because the first one might be partway through
      // the high-phase of the PPS signal and the second one will be the first accurate rising edge, so we need to wait for the third one to get a real period.
      pll_status.last_pps_capture_value = capture_value;
      pll_status.last_pps_mission_time_ms = mission_time_ms;
      pll_status.pll_miss_count--;
      pll_status.phase_integrator = 0;
      continue;
    }

    // PLL update logic:

    // Combine the period-count error with the captured phase error.
    pll_status.last_pps_mission_time_ms = mission_time_ms;
    pll_status.last_pps_capture_value = capture_value;

    uint16_t target_capture_value = pll_status.current_timer_period / 2;
    int64_t period_count_error = (int64_t)mission_time_delta - 1000;
    int64_t capture_phase_error =
        (int64_t)capture_value - (int64_t)target_capture_value;
    int64_t phase_error =
        (period_count_error * pll_status.current_timer_period) +
        capture_phase_error;

    pll_status.phase_integrator += (int64_t)phase_error;

    double correction = (SYNC_PLL_KP * phase_error) + (SYNC_PLL_KI * pll_status.phase_integrator);

    // avoid overflowing the updated_period (16-bit)
    if (correction > 500) {
      correction = 500;
    } else if (correction < -500) {
      correction = -500;
    }

    double updated_period = (TIMER_CLOCK_HZ / 1000) + correction; // PI output is an offset from nominal.

    // update lock status
    if (phase_error <= LOCK_ERROR_THRESHOLD && phase_error >= -LOCK_ERROR_THRESHOLD) {
      if (pll_status.state != SYNC_PLL_STATE_LOCKED) {
        pll_status.pll_lock_count++;
      }
    } else {
      pll_status.pll_lock_count = 0;
      if (pll_status.state != SYNC_PLL_STATE_INIT) {
        pll_status.state = SYNC_PLL_STATE_DEGRADED;
      }
    }

    if (updated_period < 1 || updated_period > UINT16_MAX) {
      // if the correction is too large, we probably lost the PPS signal and the PLL is out of control. reset the integrator and skip this update.
      pll_status.pll_miss_count++;
      pll_status.pll_lock_count = 0;
      pll_status.phase_integrator = 0;
      pll_status.state = SYNC_PLL_STATE_DEGRADED;
      VehicleState_SetSelfTestBit(SELF_TEST_ERROR_PLL);
      continue;
    }

    if (pll_status.pll_lock_count >= LOCK_COUNT_THRESHOLD) {
      pll_status.state = SYNC_PLL_STATE_LOCKED;
      BSP_Sync_EnableOutput(); // enable the sync output once first lock is obtained
      VehicleState_ClearSelfTestBit(SELF_TEST_ERROR_PLL);
    }

    uint32_t updated_period_q16 = (uint32_t)(updated_period * 65536.0 + 0.5); // +0.5 to round to nearest int on float to int conversion
    pll_status.current_timer_period = (uint16_t)(updated_period_q16 >> 16);
    BSP_Sync_SetTimerPeriodQ16(updated_period_q16);

    can_msg_sync_pll_t pll_can_msg_payload = {
        .object_id = CAN_OBJ_ID_SYNC_STATUS,
        .mission_time_ms = mission_time_ms,
        .pll_state = (uint8_t)pll_status.state,
        .phase_error = (uint32_t)phase_error,
        .capture_value = capture_value,
        .updated_period_q16 = updated_period_q16
    };

    can_message_t pll_can_msg = {0};
    can_build_message(&pll_can_msg, CAN_MSG_ID_FC_RESPONSE, sizeof(pll_can_msg_payload), (uint8_t *)&pll_can_msg_payload);
    can_queue_message(&pll_can_msg);

    char can_payload[32 + 1];
    snprintf(can_payload, sizeof(can_payload), "02%08X%02X%08X%04X%08X",
             (unsigned int)mission_time_ms, pll_status.state,
             (unsigned int)phase_error, (unsigned short)capture_value,
             (unsigned int)updated_period_q16);

    char msg[256];
    int len = snprintf(
        msg, sizeof(msg),
        "%s time=%6lu, dt=%lu, cap=%u, dcap=%6ld, target=%u, "
        "count_err=%lld, phase_err=%6lld, error=%6lld, integ=%6lld, corr=%.3f, CAN message=%s\r\n",
        (pll_status.state == SYNC_PLL_STATE_INIT) ? "INIT" : (pll_status.state == SYNC_PLL_STATE_LOCKED) ? "LOCK" : (pll_status.state == SYNC_PLL_STATE_DEGRADED) ? "DEGR" : (pll_status.state == SYNC_PLL_STATE_LOS) ? "LOST" : "FALT",
        (unsigned long)mission_time_ms, (unsigned long)mission_time_delta,
        (unsigned)capture_value, (long)capture_delta,
        (unsigned)target_capture_value, (long long)period_count_error,
        (long long)capture_phase_error, (long long)phase_error,
        (long long)pll_status.phase_integrator, updated_period, can_payload);
    HAL_UART_Transmit(&huart6, (uint8_t *)msg, len, 30);
  }
}

void sync_pll_capture_isr(uint32_t capture_value) {
  BSP_LED_1_TOGGLE();
  ULONG message[2] = {
      (ULONG)capture_value,
      (ULONG)VehicleState_GetMissionTime(),
  };
  if (tx_queue_send(&capture_queue, message, TX_NO_WAIT) != TX_SUCCESS) {
    // Error, but we're in an ISR so we should just drop it. Maybe the queue hasn't been set up yet or it's full, but this shouldn't hang the application.
    //Error_Handler();
    //for (;;) {
    //}
  }
}

void sync_pps_watchdog_isr(void) {
  // the watchdog timer has expired, so a PPS signal was missed.

  // increment the miss count.
  if (pll_status.pll_miss_count < HOLDOVER_MISS_THRESHOLD) {
    pll_status.pll_miss_count++;
  }
  
  pll_status.pll_lock_count = 0;

  if (pll_status.state == SYNC_PLL_STATE_INIT) {
    // if we're still in INIT, don't change to DEGR or LOS because we haven't even received a PPS signal yet.
    return;
  }

  if (pll_status.pll_miss_count >= HOLDOVER_MISS_THRESHOLD) {
    pll_status.state = SYNC_PLL_STATE_LOS;
    VehicleState_SetSelfTestBit(SELF_TEST_ERROR_PLL);
    HAL_UART_Transmit(&huart6, (uint8_t *)"LOST\r\n", 6, 20);
  } else {
    pll_status.state = SYNC_PLL_STATE_DEGRADED;
    HAL_UART_Transmit(&huart6, (uint8_t *)"DEGR\r\n", 6, 20);
  }
  
  // TODO: queue CAN message for PLL status
  can_msg_sync_pll_t pll_can_msg_payload = {
      .object_id = CAN_OBJ_ID_SYNC_STATUS,
      .mission_time_ms = VehicleState_GetMissionTime(),
      .pll_state = (uint8_t)pll_status.state,
      .phase_error = 0,
      .capture_value = 0,
      .updated_period_q16 = (uint32_t)(pll_status.current_timer_period << 16)
  };

  can_message_t pll_can_msg = {0};
  can_build_message(&pll_can_msg, CAN_MSG_ID_FC_RESPONSE, sizeof(pll_can_msg_payload), (uint8_t *)&pll_can_msg_payload);
  can_queue_message(&pll_can_msg);
}

static UINT sync_pll_thread_init(void) {
  UINT status = tx_queue_create(&capture_queue, "PPS capture queue",
                                TX_2_ULONG, capture_queue_storage,
                                sizeof(capture_queue_storage));
  if (status != TX_SUCCESS) {
    return status;
  }

  // start input capture on TIM_SYNC channel 1 with interrupt
  if (BSP_Sync_EnableInputCapture() != HAL_OK) {
    return HAL_ERROR;
  }

  return TX_SUCCESS;
}

static uint16_t wait_for_capture(uint32_t *capture_mission_time_ms) {
  ULONG message[2];
  if (tx_queue_receive(&capture_queue, message, TX_WAIT_FOREVER) !=
      TX_SUCCESS) {
    Error_Handler();
    for (;;) {
    }
  }
  *capture_mission_time_ms = (uint32_t)message[1];
  return (uint16_t)message[0];
}
