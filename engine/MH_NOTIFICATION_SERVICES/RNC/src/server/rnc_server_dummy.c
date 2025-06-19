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

#include "rnc.h"
#include "rnc_cfg.h"
#include "rnc_msg.h"

RNC_CFG_STAT RNC_CFG_Init (void){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_Term (void){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_SetCpeId(uint32_t cpe_id){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_SetCpeIdStr(char* cpe_id_str){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_GetExternalPort(int* p, uint16_t* ep){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_RegisterExternalPortChangedListener(RNC_CFG_EXT_PORT_LISTENER_CB cb, uint32_t d, 
                             RNC_CFG_EXT_PORT_LISTENER_H *ph){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_UnregisterExternalPortChangedListener(RNC_CFG_EXT_PORT_LISTENER_H h){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_SetOnDemandServerURL(SYSTEMSTRING_Handle url){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_SetOnDemandServerURLChar(const char* url){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_SetXMPPConfiguration( RNC_CFG_XMPP_CONFIGURATION *xmpp_configuration ){ return RNC_CFG_STATUS_NOT_SUPPORTED; }

RNC_CFG_STAT RNC_CFG_RegisterEventListener(RNC_CFG_LISTENER_CB c,uint32_t d,
                                           RNC_CFG_LISTENER_H *ph){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_UnregisterEventListener(RNC_CFG_LISTENER_H h){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_SetDeliveryChannel(int number_of_channels, RNC_CFG_DELIVERY_CHANNEL *delivery_channels){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_SetODSCommunicationTimeOut(uint32_t to){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
RNC_CFG_STAT RNC_CFG_Signal(RNC_CFG_SIGNAL signal){ return RNC_CFG_STATUS_NOT_SUPPORTED; }
/*===========================================================================*/
RNC_MSG_STAT RNC_MSG_Init(void){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_Term(void){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_RegisterEventListener(TMS_MSG_TARGET_ID function_id, RNC_MSG_EVENT_LISTENER_CB cb,
                                            uint32_t prv_data, RNC_MSG_EVENT_LISTENER_H *listener_h)
                                            { return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_UnregisterEventListener(RNC_MSG_EVENT_LISTENER_H listener_h){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_GetBodySize(RNC_MSG_H msg_h, uint32_t *body_size){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
RNC_MSG_STAT RNC_MSG_CopyBodyToBuf(RNC_MSG_H msg_h, int *size ,uint8_t *buffer){ return RNC_MSG_STATUS_NOT_SUPPORTED; }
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

/*===========================================================================*/
SYSTEM_STATUS RNC_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{
    SYSINIT_API_RunLevelNotification rln;

    switch( newstate )
    {
    case SYSINIT_RunLevelRequestInitialise:
        rln = SYSINIT_API_RunLevelNotificationInitialised;
        break;
    case SYSINIT_RunLevelRequestPrepare:
        rln = SYSINIT_API_RunLevelNotificationPrepared;
        break;
    case SYSINIT_RunLevelRequestActive:
        rln = SYSINIT_API_RunLevelNotificationActive;
        break;
    case SYSINIT_RunLevelRequestPVR:
        rln = SYSINIT_API_RunLevelNotificationPVR;
        break;
    case SYSINIT_RunLevelRequestStandby:
        rln = SYSINIT_API_RunLevelNotificationStandby;
        break;
    case SYSINIT_RunLevelRequestShutdown:
        rln = SYSINIT_API_RunLevelNotificationShutdown;
        break;
    default:
        rln = SYSINIT_API_RunLevelNotificationUndef;
        break;
    }

    return SYSINIT_API_NotifyRunLevelChanged( handle, rln );
}

