/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdbool.h>

#ifndef RNC_MSG_COMMON_H_
#define RNC_MSG_COMMON_H_

RNC_MSG_STAT RNC_MSG_SERVER_Control (bool activate);
RNC_MSG_STAT RNC_MSG_SERVER_RegisterEventListener (uint32_t function_id,
                                                RNC_MSG_EVENT_LISTENER_CB cb,
                                                uint32_t prv_data,
                                                const RNC_MSG_EVENT_LISTENER_H *listener_h);
RNC_MSG_STAT RNC_MSG_SERVER_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h);
RNC_MSG_STAT RNC_MSG_SERVER_GetBodySize (RNC_MSG_H msg_h, const uint32_t *body_size);
RNC_MSG_STAT RNC_MSG_SERVER_CopyBodyToBuf (RNC_MSG_H msg_h, const int *size, const uint8_t *buffer);
RNC_MSG_STAT RNC_MSG_SERVER_GetMessageId(RNC_MSG_H msg_h, const uint32_t *msg_id);
RNC_MSG_STAT RNC_MSG_SERVER_FreeHandle(RNC_MSG_H msg_h);
RNC_MSG_STAT RNC_MSG_SERVER_RetrieveOldestMessage (TMS_MSG_TARGET_ID function_id, const RNC_MSG_H *msg_h);
RNC_MSG_STAT RNC_MSG_SERVER_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id,
                                                RNC_MSG_H *msg_list,
                                                uint32_t *num_msgs,
                                                uint32_t from);
RNC_MSG_STAT RNC_MSG_SERVER_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs);
RNC_MSG_STAT RNC_MSG_SERVER_GetMessageReadStatus(RNC_MSG_H msg_h, bool *read_status);
RNC_MSG_STAT RNC_MSG_SERVER_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status);
RNC_MSG_STAT RNC_MSG_SERVER_GetMessageInitiation(RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date);
RNC_MSG_STAT RNC_MSG_SERVER_RegisterForwarder(RNC_FORWARDER_CB cb, RNC_MSG_FORWARDER_H *listener_h);
RNC_MSG_STAT RNC_MSG_SERVER_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h);
RNC_MSG_STAT RNC_MSG_SERVER_AddForwardedMessage(char* msg);
RNC_MSG_STAT RNC_MSG_SERVER_CreateTMSMessage(uint32_t destinationDeviceId,
                                            TMS_MSG_TARGET_ID function_id,
                                            int size,
                                            uint8_t *payload,
                                            char **message);
RNC_MSG_STAT RNC_MSG_SERVER_FreeTMSMessage(char *message);

#endif /*RNC_MSG_COMMON_H_*/
