/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Stream state stub Module
*  File Name           :
*  Author              :  Mitritius J                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stream state Stub                                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:  mitritiusj $$Date:  Aug 03 2012 12:58:01  $  *
*                                                                             *
******************************************************************************/
#include "type.h"
#include "nds/xstd.h"

#include "hditype.h"
#include "device.h"

/* XTV Specific Header*/
#include "xtv1_037.h"

/* MW Specific Header*/
#include "systemutil_common.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicontext.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiipc.h"
#include "locator.h"

/* AppEngine Specific Header*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "context.h"

/*IPC Specific Header*/
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "streamstateserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif


/*******************Static function declearation ****************/
static void NotifyStreamChangeEventToClient(_in_ STREAM_TYPE streamType,
                                            _in_ STREAM_STATE newState,
                                            _in_ ULONG reason_code);


/***************Global function declearation ****************/

SYSTEM_STATUS ENGAPIStreamStateLiveTune_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    LOCATOR locator = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    XULONG  conflict_handle;
    STATUS api_status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    TUNE_STATE tune_state;
    BOOLEAN is_conversion_required;
    BOOLEAN force_tune = FALSE;

    EPGE_DBG(("ENGAPIStreamStateLiveTune_Stub"));

	pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&locator, sizeof(LOCATOR));
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&force_tune);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&is_conversion_required);

    EPGE_DBG(("ENGAPIStreamStateLiveTune_Stub: srv_ref[%d %d %d]"
        "loc_type=%d, force_tune=%d, is_conversion_required=%d",
        locator.loc.srv_ref.service_id, locator.loc.srv_ref.transport_stream_id, locator.loc.srv_ref.original_network_id,
        locator.loc_type, force_tune, is_conversion_required));

    api_status = ENGAPIContextGetPrimaryContextID(&context_id);

    /* context_id is Internal to Engine */
    if ((OK == api_status) && (CONTEXT_ID_INVALID != context_id))
    {
        api_status = (STATUS) ENGAPIStreamStateLiveTune(&locator, &conflict_handle,
                        force_tune, &tune_state, is_conversion_required, context_id);
    }

    EPGE_DBG(("ENGAPIStreamStateLiveTune_Stub: ENGAPIStreamStateLiveTune"
        "status=%d, conflict_handle=%d, tune_state=%d",
        api_status, conflict_handle, tune_state));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, conflict_handle);
    status |= IPCUtil_SerializeUint32(msg, tune_state);

    EPGE_DBG(("ENGAPIStreamStateLiveTune_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamStateStopDecoder_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    STATUS api_status       = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPIStreamStateStopDecoder_Stub"));

    api_status = (STATUS) ENGAPIStreamStateStopDecoder();

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamStateStopDecoder_Stub Exit"));
    return status;
}


SYSTEM_STATUS ENGAPIStreamStateRegisterStreamStateHandler_Stub(BOOLEAN reg,
                                                               uint8_t *pl,
                                                               uint32_t pl_sz,
                                                               IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandler_Stub"));

    if (reg == TRUE)
    {
        EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandler: Register Stream State Handler"));
        ENGAPIStreamStateRegisterStreamStateHandler(NotifyStreamChangeEventToClient);
    }
    else
    {
        EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandler: Remove Stream State Handler"));
        ENGAPIStreamStateRegisterStreamStateHandler(NULL);
    }

    EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandler_Stub Exit"));
    APPENGRPC_FillReturnStatus(msg, OK);
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIStreamStateGetCurrentDecoderLocator_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    LOCATOR locator     = {0};
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;

    EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode_Stub Enter"));

    api_status = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(LOCATOR);

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status = IPCUtil_SerializeData(msg, (uint8_t *)&locator, sizeof(LOCATOR));

    EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamStateSetVideoStopMode_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    XCONNECTION xconn;
    VIDEO_STOP_MODES mode = 0;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&mode);

    EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode_Stub: xconn=%d, mode=%d", xconn, mode));
    api_status = ENGAPIStreamStateSetVideoStopMode(xconn, mode);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStreamStateGetCurrentDecoderInfoEx_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    ULONG msg_len           = 0u;
    XSTATUS api_status      = ERROR;
    CONTEXT_ID context_id   = CONTEXT_ID_INVALID;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&context_id, sizeof(CONTEXT_ID));

    if (CONTEXT_ID_INVALID != context_id)
    {
        api_status = ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, &xconnection, &stream_type);
    }

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, xconnection);
    status |= IPCUtil_SerializeUint32(msg, stream_type);

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx_Stub Exit"));
    return status;
}

static void NotifyStreamChangeEventToClient(_in_ STREAM_TYPE streamType,
                                            _in_ STREAM_STATE newState,
                                            _in_ ULONG reason_code)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;

    EPGE_DBG(("NotifyStreamChangeEventToClient"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    EPGE_DBG(("NotifyStreamChangeEventToClient: msg_len=%d",msg_len));

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_STREAM_STATE);
    status |= IPCUtil_SerializeUint32(&msg, streamType);
    status |= IPCUtil_SerializeUint32(&msg, newState);
    status |= IPCUtil_SerializeUint32(&msg, reason_code);

    if (SERIALIZE_OK == status)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);

        EPGE_DBG(("NotifyStreamChangeEventToClient: SERIALIZE_Success"));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateLiveTune:SERIALIZE_Failed value[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("NotifyStreamChangeEventToClient Exit"));
}

SYSTEM_STATUS ENGAPIStreamStateGetServiceLocator_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    LOCATOR locator     = {0};
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    XCONNECTION xconn   = XCONNECTION_INVALID;;

    EPGE_DBG(("ENGAPIStreamStateGetServiceLocator_Stub Enter"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconn);

    api_status = ENGAPIStreamStateGetServiceLocator(xconn,&locator);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(LOCATOR);

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    if(OK == api_status)
    {
        status |= IPCUtil_SerializeData(msg, (uint8_t *)&locator, sizeof(LOCATOR));
    }

    EPGE_DBG(("ENGAPIStreamStateGetServiceLocator_Stub Exit"));
    return status;
}

