/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  TransportStream support
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the Client(EPG/ITV/BROWSER/NF)
*                         and server for TransportStream support.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiinit.h"
#include "locator.h"

/* AppEngine */
#include "appbase.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif

/******************************** Declarations ****************************/
void TRANSPORTSTREAMCLIENT_SignalQualityHandlerStub(void *payload, void *clbk_fp);
void TRANSPORTSTREAMCLIENT_SignalQualityExHandlerStub(void *payload, void *clbk_fp);
void TRANSPORTSTREAMCLIENT_LockStatusHandlerStub(void *payload, void *clbk_fp);

/******************************** Definitions ******************************/
STATUS ENGAPITransportStreamRegisterSignalQualityHandler(_in_ SignalQualityCallback handler)
{
    EPGE_DBG(("ENGAPITransportStreamRegisterSignalQualityExHandler"));
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_SIG_QUALITY, (void *)handler);
    return OK;
}

STATUS ENGAPITransportStreamRegisterSignalQualityExHandler(_in_ SignalQualityExCallback handler)
{
    EPGE_DBG(("ENGAPITransportStreamRegisterSignalQualityExHandler"));
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_SIG_QUALITY_EX, (void *)handler);
    return OK;
}

/* Register the Signal Lock by default only one tuner is considered */
STATUS ENGAPITransportStreamRegisterSignalLockHandler(_in_ USHORT tuner_id, _in_ SignalLockCallback clbk)
{
    EPGE_DBG(("ENGAPITransportStreamRegisterCurrentLockStatusHandler"));
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_CURRENT_LOCK_STATUS, clbk);
    return OK;
}

STATUS ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef( _in_ SERVICE_REF  *srv_ref,
                                                                _out_ DELIVERY_DESC *del_desc)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;

    EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef enter "));

    if ((NULL != srv_ref) && (NULL != del_desc))
    {
        msg_len += sizeof(SERVICE_REF);
        out_len += IPCUtil_SizeofUint32();
        out_len += sizeof(DELIVERY_DESC);

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint16(&msg, srv_ref->service_id);
        stat |= IPCUtil_SerializeUint16(&msg, srv_ref->transport_stream_id);

        stat |= IPCUtil_SerializeUint16(&msg, srv_ref->original_network_id);
        if(stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_DELIVERY_DESC_SRV_REF;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint8(args, &del_desc->tag);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)&del_desc->network.cable.frequency);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)&del_desc->network.cable.symbol_rate);
                args = IPCUtil_DeserializeUint8(args, &del_desc->network.cable.modulation);
                args = IPCUtil_DeserializeUint8(args, &del_desc->network.cable.FEC_inner);
                args = IPCUtil_DeserializeUint8(args, &del_desc->network.cable.FEC_outer);
            }

            EPGE_DBG(("Out::tag[%d]frequency[0x%x] symbol_rate[0x%x]modulation[%d]FEC_inner[%d]FEC_outer[%d]",
                            del_desc->tag,
                            del_desc->network.cable.frequency,
                            del_desc->network.cable.symbol_rate,
                            del_desc->network.cable.modulation,
                            del_desc->network.cable.FEC_inner,
                            del_desc->network.cable.FEC_outer));

        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef: EXIT"));
    return status;
}

STATUS ENGAPITransportStreamEnableSignalQualityExMonitoring(_in_ USHORT tuner_id,
                                                            _in_ BOOLEAN enable)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPITransportStreamEnableSignalQualityExMonitoring Enter "));

    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint16(&msg, tuner_id);
    stat |= IPCUtil_SerializeUint8(&msg, enable);
    if(stat == SERIALIZE_OK)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_ENABLE_SIG_QTY_EX_MONITORING;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    return status;
}

STATUS ENGAPITransportStreamGetFrontEndTypes(_out_ ULONG *front_end_types, _out_ USHORT *num_of_front_end)
{
    IPCUtil_Message msg = {0};
    uint32_t status     = ERROR;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;

    EPGE_DBG(("ENGAPITransportStreamGetFrontEndTypes Enter"));

    if ((NULL != front_end_types) && (NULL != num_of_front_end))
    {
        out_len += IPCUtil_SizeofUint32();
        out_len += sizeof(ULONG);
        out_len += sizeof(USHORT);

        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_FRONT_END_TYPES;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)front_end_types);
            args = IPCUtil_DeserializeUint16(args, num_of_front_end);
            EPGE_DBG(("front_end_types[%d] num_of_front_end[%d]\n", *front_end_types, *num_of_front_end));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPITransportStreamGetFrontEndTypes:EXIT "));
    return status;
}

STATUS ENGAPITransportStreamGetCurrentTuningStatus(_in_ DEVICE_NO tuner_id,
                                                   _out_ TUNING_STATUS* tune_status)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetCurrentTuningStatus"));

    if (NULL != tune_status)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        stat = IPCUtil_SerializeUint32(&msg, tuner_id);
        if (SERIALIZE_OK == stat)
        {

            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CURRENT_TUNING_STATUS;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, tune_status);
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPITransportStreamGetCurrentTuningStatus"));
    return status;
}

STATUS ENGAPITransportStreamGetStartupEntryPointInfo (_in_ ULONG frontendtype, _out_ USHORT *source, _out_ USHORT *ep_index)
{
    IPCUtil_Message     msg = {0};
    uint32_t            status = ERROR;
    uint32_t            msg_in_len = 0u;
    uint32_t            msg_out_len = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPITransportStreamGetStartupEntryPointInfo Enter"));

    if ((NULL != source) && (NULL != ep_index))
    {
        msg_in_len += sizeof(ULONG);
        msg_out_len += sizeof(USHORT);
        msg_out_len += sizeof(USHORT);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeUint32(&msg, frontendtype);
        if(status  == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_STARTUP_ENTRY_POINT_INF;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint16(args, source);
                args = IPCUtil_DeserializeUint16(args, ep_index);
                EPGE_DBG(("status[%d] source[%d] ep_index[%d]\n", status, *source, *ep_index));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPITransportStreamGetStartupEntryPointInfo:EXIT "));
    return status;
}

STATUS ENGAPITransportStreamGetTSFromIndexSrc (_in_ USHORT ep_index,
   _in_ USHORT source, _in_ ULONG front_end_type, _out_ TRANSPORT_STREAM* transport_stream)
{
    IPCUtil_Message     msg = {0};
    uint32_t            status = ERROR;
    uint32_t            msg_in_len = 0u;
    uint32_t            msg_out_len = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPITransportStreamGetTSFromIndexSrc Enter"));

    if(NULL != transport_stream)
    {
        msg_in_len += sizeof(USHORT);
        msg_in_len += sizeof(USHORT);
        msg_in_len += sizeof(ULONG);
        msg_out_len += sizeof(TRANSPORT_STREAM);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status  = IPCUtil_SerializeUint16(&msg, ep_index);
        status |= IPCUtil_SerializeUint16(&msg, source);
        status |= IPCUtil_SerializeUint32(&msg, front_end_type);
        if(status  == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_TS_FROM_INDEX_SRC;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)transport_stream, sizeof(TRANSPORT_STREAM));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPITransportStreamGetTSFromIndexSrc: status[%d] EXIT ", status));
    return status;
}

#ifdef FEATURE_NGBH_SUPPORT

STATUS ENGAPITransportStreamGetDeliveryDescriptorFromXconn(_in_ XCONNECTION xconnection, _out_ DELIVERY_DESC *del_desc)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_msg_len    = 0u;
    STATUS status       = ERROR;
    const uint8_t *args = NULL;

    EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromXconn Enter, conn is [%d] ", xconnection));

    if(NULL != del_desc)
    {
        msg_len += sizeof(XCONNECTION);
        out_msg_len += sizeof(DELIVERY_DESC);

        IPCUtil_AllocateMessage(&msg, msg_len, out_msg_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_TS_GET_DELIVERYDESCRIPTOR_FROM_XCONN;

        stat = IPCUtil_SerializeUint32(&msg, xconnection);
        if(stat  == SERIALIZE_OK)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            EPGE_DBG(("ENGAPITransportStreamGetDeliveryDescriptorFromXconn , after APPENGRPCCLIENT_SendMsgToServer, status is [%d] ", status));
            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)del_desc, sizeof(DELIVERY_DESC));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }


    return status;

}

#endif

STATUS ENGAPITransportStreamTuneToTransportStream(_in_ USHORT tuner_id, _in_ TRANSPORT_STREAM* transport_stream)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPITransportStreamTuneToTransportStream Enter "));

    if (NULL != transport_stream)
    {
            msg_len += IPCUtil_SizeofUint16();
            msg_len += sizeof(TRANSPORT_STREAM);

            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_TUNE_TO_TS;

            stat = IPCUtil_SerializeUint16(&msg, tuner_id);
            stat |= IPCUtil_SerializeData(&msg, (uint8_t *)transport_stream, sizeof(TRANSPORT_STREAM));
            if(stat  == SERIALIZE_OK)
            {
                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            }

            IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPITransportStreamTuneToTransportStream exit, status is [0x%08x]\n", status));

    return status;
}

STATUS ENGAPITransportStreamEnableSignalQualityMonitoring(_in_ USHORT tuner_id,
                                                            _in_ BOOLEAN enable)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPITransportStreamEnableSignalQualityExMonitoring Enter "));

    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, tuner_id);
    stat |= IPCUtil_SerializeUint8(&msg, enable);
    if(stat  == SERIALIZE_OK)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_TS_ENABLE_SIG_QTY_MONITORING;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    return status;
}

STATUS ENGAPITransportStreamGetDescriptorInfo(_in_ int table_id,
                                             _in_ int descriptor_tag,
                                             _in_out_ UBYTE *descriptor_info,
                                             _in_out_ USHORT *length)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t in_msg     = 0u;
    STATUS status       = ERROR;
    const uint8_t *args = NULL;

    EPGE_DBG(("ENGAPITransportStreamGetDescriptorInfo Enter "));

    if (descriptor_info && length)
    {
        in_msg += IPCUtil_SizeofInt32();
        in_msg += IPCUtil_SizeofInt32();
        in_msg += IPCUtil_SizeofUint16();

        IPCUtil_AllocateMessage(&msg, in_msg, *length + IPCUtil_SizeofUint16());

        stat = IPCUtil_SerializeInt32(&msg, table_id);
        stat = IPCUtil_SerializeInt32(&msg, descriptor_tag);
        stat = IPCUtil_SerializeUint16(&msg, *length);
        if (stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_TS_GET_DESC_INFO;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint16(args, length);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)descriptor_info, *length);
            }
        }

        IPCUtil_FreeMessage(&msg);
    }
    return status;
}


void TRANSPORTSTREAMCLIENT_SignalQualityHandlerStub(void *payload, void *clbk_fp)
{
    USHORT tuner_id;
    ULONG bit_error_rate;
    UBYTE signal_strength;
    UBYTE signal_quality;

    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeUint16(arg, &tuner_id);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&bit_error_rate);
    arg = IPCUtil_DeserializeUint8(arg, &signal_strength);
    arg = IPCUtil_DeserializeUint8(arg, &signal_quality);


    ((SignalQualityCallback) clbk_fp)(
        tuner_id,
        bit_error_rate,
        signal_strength,
        signal_quality);
}

void TRANSPORTSTREAMCLIENT_SignalQualityExHandlerStub(void *payload, void *clbk_fp)
{
    USHORT tuner_id;
    ULONG bit_error_rate;
    UBYTE signal_strength;
    UBYTE signal_quality;
    UBYTE carrier_noise_ratio;
    UBYTE transport_stream_id;
    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeUint16(arg, &tuner_id);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&bit_error_rate);
    arg = IPCUtil_DeserializeUint8(arg, &signal_strength);
    arg = IPCUtil_DeserializeUint8(arg, &signal_quality);
    arg = IPCUtil_DeserializeUint8(arg, &carrier_noise_ratio);
    arg = IPCUtil_DeserializeUint8(arg, &transport_stream_id);


    ((SignalQualityExCallback) clbk_fp)(
        tuner_id,
        bit_error_rate,
        signal_strength,
        signal_quality,
        carrier_noise_ratio,
        transport_stream_id);
}

/* Non-SARFT std. Need to implement SARFT std. */
void TRANSPORTSTREAMCLIENT_LockStatusHandlerStub(void *payload, void *clbk_fp)
{
    USHORT current_lock_status;
    USHORT tuner_id;
    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeUint16(arg, &tuner_id);
    arg = IPCUtil_DeserializeUint16(arg, &current_lock_status);

    ((SignalLockCallback)clbk_fp)(tuner_id, current_lock_status);
}

STATUS ENGAPITransportStreamGetCurrentServiceLocator(_out_ LOCATOR *service_loc)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetCurrentServiceLocator"));

    if (NULL != service_loc)
    {
        msg_out_len += sizeof(LOCATOR);

        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CURRENT_SERVICE_LOC;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)service_loc, sizeof(LOCATOR));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPITransportStreamGetCurrentServiceLocator"));
    return status;

}

