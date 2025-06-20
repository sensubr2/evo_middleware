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

#ifndef RNC_IPC_COMMON_H_
#define RNC_IPC_COMMON_H_

#include "rnc.h"
#include "rnc_msg.h"
#include "ipc_client.h"
#include "ipc_server.h"

/** @cond PRIVATE_API */

/**  @brief component name*/
#define RNC_IPC_INTERFACE_NAME RNC_COMPONENT_NAME"_MSG"

#define RNC_IPC_MSG_IF_ID ((IPC_MessageId)RNC_MSG_IF_ID)

/**  @brief Get the procedure id send in the "IPC_MessageId" in order to retrieve the right data*/
#define RNC_IPC_GET_PROCEDURE_IN_ID(func) RNC_IPC_PROCEDURE_DATA_IN_##func
#define RNC_IPC_GET_PROCEDURE_OUT_ID(func) RNC_IPC_PROCEDURE_DATA_OUT_##func
  
/**  @brief The procedures ids:*/
/*Sent from client to server*/
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_RegisterEventListener (1U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_UnregisterEventListener (2U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_GetBodySize (3U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_CopyBodyToBuf (4U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_GetMessageId (5U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_FreeHandle (6U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_RetrieveOldestMessage (7U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_GetNumMessagesBy (8U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_GetMessageReadStatus (9U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_SetMessageReadStatus (10U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_RetrieveMessagesBy (11U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_GetMessageInitiation (12U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_RegisterForwarder (13U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_UnregisterForwarder (14U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_AddForwardedMessage (15U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_CreateTMSMessage (16U)
#define RNC_IPC_PROCEDURE_DATA_IN_RNC_MSG_FreeTMSMessage (17U)

/*Sent back from server to client*/
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_RegisterEventListener (101U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_EVENT_LISTENER_CB (102U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_UnregisterEventListener (103U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_GetBodySize (104U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_CopyBodyToBuf (105U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_GetMessageId (106U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_FreeHandle (107U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_RetrieveOldestMessage (108U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_GetNumMessagesBy (109U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_GetMessageReadStatus (110U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_SetMessageReadStatus (111U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_RetrieveMessagesBy (112U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_GetMessageInitiation (113U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_RegisterForwarder (114U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_UnregisterForwarder (115U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_AddForwardedMessage (116U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_FORWARDER_CB (117U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_CreateTMSMessage (118U)
#define RNC_IPC_PROCEDURE_DATA_OUT_RNC_MSG_FreeTMSMessage (119U)

/** @brief data list   */
typedef struct RNC_IPC_MESSAGE_TAG
{
    IPC_ConnectionHandle connectionHandle;
    IPC_MessageId msgId;
    uint8_t *message;/*allocated by the RNC_IPC*/
    uint16_t messageLen;
} RNC_IPC_MESSAGE;


#endif /*RNC_IPC_COMMON_H_*/
