/** @file can.c
 *  @brief CAN services implementation file.
 *  @details This file contains the implementation for shared CAN services.
 */

#include "can.h"

void can_queue_message(can_message_t *msg) {
    // TODO: add the message to a queue and signal the CAN thread to send it.
    // TODO should the queue be in priority order here, or should the CAN thread
    //      pick the highest priority (lowest ID) message from the queue?
    //      how does this work with ThreadX queues?
}

void can_build_message(can_message_t *msg, uint16_t id, uint8_t payload_len, uint8_t *payload) {
    msg->id = id;
    msg->payload_len = payload_len;
    for (uint8_t i = 0; i < payload_len && i < sizeof(msg->payload); i++) {
        msg->payload[i] = payload[i];
    }
}