/**
 * @file vehicle_state.h
 * @brief Vehicle state management.
 * @details This file contains the interface for managing or checking the state of the vehicle.
 */

#ifndef VEHICLE_STATE_H
#define VEHICLE_STATE_H

#include <stdbool.h>
#include <stdint.h>
#include "flight_fsm.h"

typedef struct
{
    uint8_t channel_states;
    uint16_t temp_psu;
    uint16_t temp_cell_1;
    uint16_t temp_cell_2;
    uint16_t v_bat_mV;
} psu_state_t;

#define SELF_TEST_ERROR_NONE 0
#define SELF_TEST_ERROR_SD_CARD 1 << 0         // SD card test failed (unable to read/write to SD card or card not present)
#define SELF_TEST_ERROR_CAN_BUS 1 << 1         // CAN bus test failed (no ACKs received to test messages, or failed to send test messages)
#define SELF_TEST_ERROR_BREAKAWAY 1 << 2       // no continuity on breakaway sense connector
#define SELF_TEST_ERROR_ONBOARD_SENSORS 1 << 3 // One or more on-board sensors test failed (unable to read from sensor, or sensor reading out of range)
#define SELF_TEST_ERROR_PSU 1 << 4             // no status message received from PSU module
#define SELF_TEST_ERROR_BATTERY 1 << 5         // battery voltage out of range (too low or too high)
#define SELF_TEST_ERROR_TELEMETRY 1 << 6       // no status messagee received from telemetry module
#define SELF_TEST_ERROR_PLL 1 << 7             // PLL is not locked to PPS signal
#define SELF_TEST_ERROR_OTHER 1 << 8           // other self-test error (not specified)

typedef uint16_t self_test_result_t;

typedef struct
{
    uint32_t mission_time_ms; // time since boot (actually since sync timer start) in milliseconds
    bool psu_state_valid;
    psu_state_t psu_state;
    bool self_test_completed;                // indicates if the self-test has been completed.
    self_test_result_t self_test_error_bits; // bitfield representing different self-test errors.
    flight_fsm_t flight_state_fsm;
    bool breakaway_continuity; // indicates if the breakaway sense connector has continuity (true) or not (false).
} vehicle_state_t;

void VehicleState_IncrementMissionTime(uint32_t delta_ms);
uint32_t VehicleState_GetMissionTime(void);
bool VehicleState_GetCurrentState(vehicle_state_t *state);
void VehicleState_SetPSUState(psu_state_t *psu_state);
bool VehicleState_GetSelfTestResult(self_test_result_t *result);
void VehicleState_SetSelfTestBit(self_test_result_t mask);
void VehicleState_ClearSelfTestBit(self_test_result_t mask);

#endif /* VEHICLE_STATE_H */