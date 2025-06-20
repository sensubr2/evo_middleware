/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "rnc_msg.h"

RNC_MSG_STAT RNC_MSG_Init (void){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_Term (void){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_RegisterEventListener (TMS_MSG_TARGET_ID function_id,
                        RNC_MSG_EVENT_LISTENER_CB cb,
                        uint32_t prv_data,
                        RNC_MSG_EVENT_LISTENER_H *listener_h){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_UnregisterEventListener (RNC_MSG_EVENT_LISTENER_H listener_h){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_GetBodySize (RNC_MSG_H msg_h, uint32_t *body_size){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_CopyBodyToBuf (RNC_MSG_H msg_h, int *size ,uint8_t *buffer){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_GetMessageId(RNC_MSG_H msg_h, uint32_t *msg_id){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_FreeHandle(RNC_MSG_H msg_h){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_RetrieveOldestMessage (TMS_MSG_TARGET_ID function_id, RNC_MSG_H *msg_h){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_RetrieveMessagesBy(TMS_MSG_TARGET_ID function_id,
                                        RNC_MSG_H *msg_list,
                                        uint32_t *num_msgs,
                                        uint32_t from){ *num_msgs = 0u; return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_GetNumMessagesBy(TMS_MSG_TARGET_ID function_id, uint32_t *num_msgs){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_GetMessageReadStatus(RNC_MSG_H msg_h, bool *read_status){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_SetMessageReadStatus(RNC_MSG_H msg_h, bool read_status){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_GetMessageInitiationDate(RNC_MSG_H msg_h, SYSTEMTIME_TIMEDATE *date){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_RegisterForwarder(RNC_FORWARDER_CB cb, RNC_MSG_FORWARDER_H *listener_h){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_AddForwardedMessage(char* msg){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_CreateTMSMessage(uint32_t destinationDeviceId,
                                      TMS_MSG_TARGET_ID function_id,
                                      int size,
                                      uint8_t *payload,
                                      char **message){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_FreeTMSMessage(char *message){ return RNC_MSG_STATUS_NOT_SUPPORTED; }

