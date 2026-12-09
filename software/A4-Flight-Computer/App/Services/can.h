/** @file can.h
 *  @brief CAN services header file.
 *  @details This file contains the declarations for shared CAN services.
 */

#include "flight_fsm.h"
#include <stdint.h>

typedef struct {
    uint16_t id; // CAN message ID (11-bit)
    uint8_t payload_len; // length of the payload in bytes (0-64)
    uint8_t payload[64]; // payload data
} can_message_t;

typedef struct {
    uint8_t object_id;
    uint32_t mission_time_ms;
} can_msg_timestamp_t;

typedef struct {
    uint8_t object_id;
    flight_state_t flight_state;
} can_msg_flight_state_t;

typedef struct {
    uint8_t object_id;
    uint32_t mission_time_ms;
    uint8_t pll_state;
    uint32_t phase_error;
    uint16_t capture_value;
    uint32_t updated_period_q16;
} can_msg_sync_pll_t;

typedef enum {
    CAN_MSG_ID_TIMESTAMP = 0x008,
    CAN_MSG_ID_FC_REQUEST = 0x010,
    CAN_MSG_ID_TELEMETRY_REQUEST = 0x014,
    CAN_MSG_ID_POWER_REQUEST = 0x018,
    CAN_MSG_ID_FC_RESPONSE = 0x090,
    CAN_MSG_ID_TELEMETRY_RESPONSE = 0x094,
    CAN_MSG_ID_POWER_RESPONSE = 0x098,
    CAN_MSG_ID_CAMERA_REQUEST = 0x100,
    CAN_MSG_ID_NOSECONE_REQUEST = 0x110,
    CAN_MSG_ID_STRAIN_REQUEST = 0x120, // id + strain_channel -> 0x120...0x12F for 16 channels
    CAN_MSG_ID_CAMERA_RESPONSE = 0x180,
    CAN_MSG_ID_NOSECONE_RESPONSE = 0x190,
    CAN_MSG_ID_STRAIN_RESPONSE = 0x1A0, // id + strain_channel -> 0x1A0...0x1AF for 16 channels
} can_message_id_t;

#define CAN_OBJ_ID_TIMESTAMP 0x01
#define CAN_OBJ_ID_FLIGHT_STATE 0x01
#define CAN_OBJ_ID_SYNC_STATUS 0x02
#define CAN_OBJ_ID_HF_SENSOR 0x03
#define CAN_OBJ_ID_LF_SENSOR 0x04
#define CAN_OBJ_ID_POSITION_ESTIMATE 0x05

#define CAN_OBJ_ID_GPS_POSITION 0x01
#define CAN_OBJ_ID_GPS_TIME 0x02

void can_queue_message(can_message_t *msg);
void can_build_message(can_message_t *msg, uint16_t id, uint8_t payload_len, uint8_t *payload);