/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Stream state
*  File Name           :
*  Author              :  Mitritius J                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Stream state
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   mitritiusj $$Date:   Aug 03 2012 12:50:54 $ *
*                                                                             *
******************************************************************************/
#include "type.h"
#include "device.h"
#include <nds/xstd.h>

/* XTV Specefic */
#include "xtv1_037.h"

/* MW Specefic */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apigui.h"
#include "apicontext.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "dvbsim.h"
#include "streamstate.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"


#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

/******************************** Declarations ****************************/

typedef void (*StreamStateStatusChangeClBk)(STREAM_TYPE stream_type, STREAM_STATE new_state, XULONG reason);

void STREAMSTATECLIENT_StatusChangeHandlerStub(void *payload, void *clbk_fp);

/******************************** Definitions ******************************/

/* Need to support SARFT std */
void ENGAPIStreamStateRegisterStreamStateHandler(_in_ StreamStateStatusChangeClBk handler)
{
    EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandlerEx"));
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_STREAM_STATE, handler);
    EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandlerEx Exit"));
}

XSTATUS ENGAPIStreamStateLiveTune(_in_ LOCATOR * locator, _out_ XULONG  *conflict_handle,
                                _in_ BOOLEAN force_tune, _out_ TUNE_STATE *tune_state,
                                _in_ BOOLEAN is_conversion_required, _in_ CONTEXT_ID context_id)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIStreamStateLiveTune"));

    if ((locator != NULL) && (conflict_handle != NULL) && (tune_state != NULL))
    {
        msg_len += sizeof(LOCATOR);
        msg_len += IPCUtil_SizeofUint8();
        msg_len += IPCUtil_SizeofUint8();

        out_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint32();
        EPGE_DBG(("ENGAPIStreamStateLiveTune: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)locator, sizeof(LOCATOR));
        stat |= IPCUtil_SerializeUint8(&msg, force_tune);
        stat |= IPCUtil_SerializeUint8(&msg, is_conversion_required);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STREAM_STATE_LIVE_TUNE;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)conflict_handle);
                args = IPCUtil_DeserializeUint32(args, tune_state);
                EPGE_DBG(("ENGAPIStreamStateLiveTune: conflict_handle=%d, tune_state=%d", *conflict_handle, *tune_state));
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStreamStateLiveTune: IPC SendSyncMse Failed status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStateLiveTune:SERIALIZE_Failed value[%d]", stat));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStreamStateLiveTune Exit"));
    return status;
}

XSTATUS ENGAPIStreamStateStopDecoder(void)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPIStreamStateStopDecoder"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_STREAM_STATE_STOP_DECODER;
    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateStopDecoder: IPC SendSyncMse Failed status[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIStreamStateStopDecoder Exit"));
    return status;
}

STATUS ENGAPIStreamStateGetCurrentDecoderLocator(_out_ LOCATOR *locator)
{
    IPCUtil_Message msg = {0};
    uint32_t status     = ERROR;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator Enter"));

    if (NULL != locator)
    {
        out_len += sizeof(LOCATOR);

        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CURRENT_SERV_LOCATOR;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)locator, sizeof(LOCATOR));
            EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator: IPC SendSyncMse success"));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator: IPC SendSyncMse Failed status[%d]", status));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator Exit"));
    return status;
}

XSTATUS ENGAPIStreamStateSetVideoStopMode(_in_ XCONNECTION xconnection,
                                            _in_ VIDEO_STOP_MODES mode)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    uint32_t status     = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode: msg_len=%d, out_len=%d", msg_len, out_len));

    IPCUtil_AllocateMessage(&msg, msg_len, out_len);

    stat = IPCUtil_SerializeUint32(&msg, xconnection);
    stat |= IPCUtil_SerializeUint32(&msg, mode);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STREAM_STATE_SET_VIDEO_STOP_MODE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK != status)
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStateSetVideoStopMode: IPC SendSyncMse Failed status[%d]", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateSetVideoStopMode:SERIALIZE_Failed value[%d]", stat));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode Exit"));
    return status;
}

void STREAMSTATECLIENT_StatusChangeHandlerStub(void *payload, void *clbk_fp)
{
    STREAM_TYPE type;
    STREAM_STATE state;
    XULONG reason;
    const uint8_t *arg = payload;

    EPGE_DBG(("STREAMSTATECLIENT_StatusChangeHandlerStub"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&type);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&state);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&reason);

    ((StreamStateStatusChangeClBk)clbk_fp)(type, state, reason);

    EPGE_DBG(("STREAMSTATECLIENT_StatusChangeHandlerStub Exit"));
}

XSTATUS ENGAPIStreamStateGetCurrentDecoderInfoEx( _in_ CONTEXT_ID context_id,
                _out_ XCONNECTION * xconnection, _out_ STREAM_TYPE * stream_type)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    XSTATUS status      = ERROR;
    const uint8_t *args = NULL;
    XCONNECTION xconn   = 0;
    STREAM_TYPE type    = 0;

    if ((NULL != xconnection) || (NULL != stream_type))
    {
        msg_len += sizeof(CONTEXT_ID);
        out_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint32();

        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&context_id, sizeof(CONTEXT_ID));

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STREAM_STATE_GET_CUR_DEC_INFO;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)&xconn);
                args = IPCUtil_DeserializeUint32(args, &type);

                if (xconnection)
                {
                    *xconnection = xconn;
                }
                if (stream_type)
                {
                    *stream_type = type;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx:SERIALIZE_Failed value[%d]", stat));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx Exit"));
    return status;
}

XSTATUS
    ENGAPIStreamStateGetServiceLocator(_in_ XCONNECTION xconnection, _out_ LOCATOR *service_loc)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    XSTATUS status      = ERROR;
    const uint8_t *args = NULL;

    if ((NULL != service_loc))
    {
        msg_len += IPCUtil_SizeofUint32();
        out_len += sizeof(LOCATOR);

        EPGE_DBG(("ENGAPIStreamStateGetServiceLocator: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint32(&msg, xconnection);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STREAM_STATE_GET_SERV_LOC;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)service_loc, sizeof(LOCATOR));
                EPGE_DBG(("ENGAPIStreamStateGetServiceLocator: IPC SendSyncMsg success"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStateGetServiceLocator:SERIALIZE_Failed value[%d]", stat));
        }
        IPCUtil_FreeMessage(&msg);
    }
 
    EPGE_DBG(("ENGAPIStreamStateGetServiceLocator Exit"));
    return status;

}


