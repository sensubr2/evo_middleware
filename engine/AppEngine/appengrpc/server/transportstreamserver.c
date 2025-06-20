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
*  Task/Module Name    :  Transport Stream RPC Server
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the Client(EPG/ITV/BROWSER/NF)
*                         and server for Transport Stream
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/
#include "type.h"
#include "nds/xstd.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiipc.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiinit.h"
#include "locator.h"

/* AppEngine */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "transportstreamserver.h"

#if(defined _DEBUG  || defined WIN32)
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


#define EPGE_MAX_NUM_DESCRIPTOR_INFO (256)

/******************************************************************************/

static void NotifySignalQualityEventToClient(_in_ USHORT tuner_id,
                                             _in_ uint32_t bit_error_rate,
                                             _in_ UBYTE signal_strength,
                                             _in_ UBYTE signal_quality);

static void NotifyCurrentLockStatusToClient(_in_ USHORT tuner_id, _in_ USHORT current_lock_status);

static void NotifySignalQualityEventExToClient(_in_ USHORT tuner_id,
                                               _in_ uint32_t bit_error_rate,
                                               _in_ UBYTE signal_strength,
                                               _in_ UBYTE signal_quality,
                                               _in_ UBYTE carrier_noise_ratio);


/******************************************************************************/

SYSTEM_STATUS ENGAPITransportStreamRegisterSignalQualityHandler_Stub(BOOLEAN reg,
                                                                     uint8_t *pl,
                                                                     uint32_t pl_sz,
                                                                     IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPITransportStreamRegisterSignalQualityHandler_Stub"));

    if (reg == TRUE)
    {
        ENGAPITransportStreamRegisterSignalQualityHandler(NotifySignalQualityEventToClient);
    }
    else
    {
        ENGAPITransportStreamRegisterSignalQualityHandler(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPITransportStreamRegisterSignalQualityExHandler_Stub(BOOLEAN reg,
                                                                       uint8_t *pl,
                                                                       uint32_t pl_sz,
                                                                       IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPITransportStreamRegisterSignalQualityExHandler_Stub"));

    if (reg == TRUE)
    {
        ENGAPITransportStreamRegisterSignalQualityExHandler(NotifySignalQualityEventExToClient);
    }
    else
    {
        ENGAPITransportStreamRegisterSignalQualityExHandler(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);
    return SYSTEM_STATUS_OK;
}


SYSTEM_STATUS ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef_Stub(uint32_t msg_id,
                                                                            uint8_t *pl,
                                                                            uint32_t pl_sz,
                                                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    SERVICE_REF  srv_ref    = {0};
    DELIVERY_DESC del_desc  = {0};
    uint32_t msg_len        = 0u;
    STATUS api_status       = ERROR;

    EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef_Stub Enter"));

    /* step1:Get all i/p params */
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &srv_ref.service_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &srv_ref.transport_stream_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &srv_ref.original_network_id);

    EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef_Stub::srv_ref[%d %d %d]\n",
        srv_ref.service_id, srv_ref.transport_stream_id, srv_ref.original_network_id));

    /* step2:call API */
    api_status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(&srv_ref, &del_desc);

    /* step3:Frame o/p message */
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(DELIVERY_DESC);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    /* serialize the parameters into the serialized message object */
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, del_desc.tag);
    status |= IPCUtil_SerializeUint32(msg, del_desc.network.cable.frequency);
    status |= IPCUtil_SerializeUint32(msg, del_desc.network.cable.symbol_rate);
    status |= IPCUtil_SerializeUint8(msg, del_desc.network.cable.modulation);
    status |= IPCUtil_SerializeUint8(msg, del_desc.network.cable.FEC_inner);
    status |= IPCUtil_SerializeUint8(msg, del_desc.network.cable.FEC_outer);

    return status;
}

SYSTEM_STATUS ENGAPITransportStreamEnableSignalQualityExMonitoring_Stub(uint32_t msg_id,
                                                                        uint8_t *pl,
                                                                        uint32_t pl_sz,
                                                                        IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    USHORT tuner_id;
    BOOLEAN enable;

    EPGE_DBG((" ENGAPITransportStreamEnableSignalQualityExMonitoring_Stub Enter"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &tuner_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&enable);

    api_status = ENGAPITransportStreamEnableSignalQualityExMonitoring(tuner_id, enable);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

SYSTEM_STATUS ENGAPITransportStreamGetFrontEndTypes_Stub(uint32_t msg_id,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= IPCUTIL_STATUS_ERROR;
    STATUS api_status   = ERROR;
    uint32_t msg_len    = 0u;
    ULONG front_end_types;
    USHORT num_of_front_end;

    EPGE_DBG((" ENGAPITransportStreamGetFrontEndTypes_Stub Enter"));

    api_status = ENGAPITransportStreamGetFrontEndTypes(&front_end_types, &num_of_front_end);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    /* serialize the parameters into the serialized message object */
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, front_end_types);
    status |= IPCUtil_SerializeUint16(msg, num_of_front_end);

    EPGE_DBG((" ENGAPITransportStreamGetFrontEndTypes_Stub: EXIT"));
    return status;
}

SYSTEM_STATUS ENGAPITransportStreamGetStartupEntryPointInfo_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS   status= IPCUTIL_STATUS_ERROR;
    STATUS          api_status   = ERROR;
    uint32_t        msg_in_len    = 0u;
    USHORT          source = 0;
    USHORT          ep_index = 0;
    ULONG           front_end_type = 0;


    EPGE_DBG((" ENGAPITransportStreamGetStartupEntryPointInfo_Stub Enter"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&front_end_type);

    api_status =  ENGAPITransportStreamGetStartupEntryPointInfo(front_end_type, &source, &ep_index);

    msg_in_len += IPCUtil_SizeofUint32();
    msg_in_len += sizeof(USHORT);
    msg_in_len += sizeof(USHORT);

    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

    /* serialize the parameters into the serialized message object */
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, source);
    status |= IPCUtil_SerializeUint16(msg, ep_index);

    EPGE_DBG((" ENGAPITransportStreamGetStartupEntryPointInfo_Stub: EXIT"));
    return status;
}

SYSTEM_STATUS ENGAPITransportStreamGetTSFromIndexSrc_Stub(uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS       status= IPCUTIL_STATUS_ERROR;
    STATUS              api_status   = ERROR;
    uint32_t            msg_in_len    = 0u;
    USHORT              source = 0;
    USHORT              ep_index = 0;
    ULONG               front_end_type = 0;
    TRANSPORT_STREAM    transport_stream = {{0}};

    EPGE_DBG((" ENGAPITransportStreamGetTSFromIndexSrc_Stub Enter"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&ep_index);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&source);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&front_end_type);

    api_status =  ENGAPITransportStreamGetTSFromIndexSrc(ep_index, source, front_end_type, &transport_stream);

    msg_in_len += IPCUtil_SizeofUint32();
    msg_in_len += sizeof(TRANSPORT_STREAM);

    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

    /* serialize the parameters into the serialized message object */
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&transport_stream, sizeof(TRANSPORT_STREAM));

    EPGE_DBG((" ENGAPITransportStreamGetTSFromIndexSrc_Stub: status[%d]EXIT", status));
    return status;
}
SYSTEM_STATUS ENGAPITransportStreamEnableSignalQualityMonitoring_Stub(uint32_t msg_id,
                                                                        uint8_t *pl,
                                                                        uint32_t pl_sz,
                                                                        IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    USHORT tuner_id;
    BOOLEAN enable;

    EPGE_DBG((" ENGAPITransportStreamEnableSignalQualityMonitoring_Stub Enter"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&tuner_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&enable);

    api_status = ENGAPITransportStreamEnableSignalQualityMonitoring(tuner_id, enable);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

SYSTEM_STATUS ENGAPITransportStreamTuneToTransportStream_Stub(uint32_t msg_id,
                                                                        uint8_t *pl,
                                                                        uint32_t pl_sz,
                                                                        IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    USHORT tuner_id;
    TRANSPORT_STREAM ts;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&tuner_id);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&ts, sizeof(TRANSPORT_STREAM));

    api_status = ENGAPITransportStreamTuneToTransportStream(tuner_id, &ts);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

#ifdef FEATURE_NGBH_SUPPORT
SYSTEM_STATUS ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub(uint32_t msg_id,
                                                                        uint8_t *pl,
                                                                        uint32_t pl_sz,
                                                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= IPCUTIL_STATUS_ERROR;
    STATUS api_status   = ERROR;
    uint32_t msg_len    = 0u;
    XCONNECTION xconnection;
    DELIVERY_DESC del_desc;

    EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub, Enter"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xconnection);
    EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub, xconnection is [%d]", xconnection));

    api_status = ENGAPITransportStreamGetDeliveryDescriptorFromXconn(xconnection, &del_desc);
    EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub, api_status is [0x%08x]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(DELIVERY_DESC);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub, before IPCUtil_SerializeUint32, api_status is [0x%08x]", api_status));
    status = IPCUtil_SerializeUint32(msg, api_status);
    if(OK == api_status)
    {
        /* serialize the parameters into the serialized message object */
        status |= IPCUtil_SerializeData(msg, (uint8_t *)&del_desc, sizeof(DELIVERY_DESC));
    }

    EPGE_DBG((" ENGAPITransportStreamGetDeliveryDescriptorFromXconn_Stub: EXIT"));
    return status;
}

#endif

SYSTEM_STATUS ENGAPITransportStreamRegisterSignalLockHandler_Stub(BOOLEAN reg,
                                                                  uint8_t *pl,
                                                                  uint32_t pl_sz,
                                                                  IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler_Stub Enter"));

    if (reg == TRUE)
    {
        ENGAPITransportStreamRegisterSignalLockHandler(0, (SignalLockCallback)NotifyCurrentLockStatusToClient);
    }
    else
    {
        ENGAPITransportStreamRegisterSignalLockHandler(0, NULL);
    }

    EPGE_DBG(("ENGAPITransportStreamRegisterSignalLockHandler_Stub Exit"));
    return APPENGRPC_FillReturnStatus(msg, OK);
}

SYSTEM_STATUS ENGAPITransportStreamGetCurrentTuningStatus_Stub( uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    uint32_t msg_len     = 0u;
    ULONG tuner_id       = 0;
    TUNING_STATUS tuning_status = TUNING_STATUS_NOT_AVAILABLE;

    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetCurrentTuningStatus_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&tuner_id);

    api_status = ENGAPITransportStreamGetCurrentTuningStatus(tuner_id, &tuning_status);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, tuning_status);

    EPGE_EXIT_DBG((" ENGAPITransportStreamGetCurrentTuningStatus_Stub"));

    return status;
}

SYSTEM_STATUS ENGAPITransportStreamGetDescriptorInfo_Stub( uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t in_msg     = 0u;
    STATUS status       = ERROR;
    const uint8_t *args = pl;
    USHORT num_bytes    = 0;
    int table_id        = 0;
    int descriptor_tag  = 0;
    UBYTE descriptor_info[EPGE_MAX_NUM_DESCRIPTOR_INFO] = {0};

    EPGE_DBG(("ENGAPITransportStreamGetDescriptorInfo_Stub Enter "));
    args = IPCUtil_DeserializeInt32(args, &table_id);
    args = IPCUtil_DeserializeInt32(args, &descriptor_tag);
    args = IPCUtil_DeserializeUint16(args, &num_bytes);

    EPGE_DBG(("ENGAPITransportStreamGetDescriptorInfo_Stub table_id:%d, desc_tag:%d, len:%d",table_id,descriptor_tag,num_bytes));

    status = ENGAPITransportStreamGetDescriptorInfo(table_id, descriptor_tag, descriptor_info, &num_bytes);

    in_msg += IPCUtil_SizeofUint32();
    in_msg += IPCUtil_SizeofUint16();
    in_msg += num_bytes;

    IPCUtil_AllocateMessage(msg, in_msg, 0);

    stat = IPCUtil_SerializeUint32(msg, status);

    EPGE_DBG(("ENGAPITransportStreamGetDescriptorInfo_Stub status:%d, num_bytes:%d",status, num_bytes));

    if ((OK == status) && (num_bytes > 0) && (stat == SERIALIZE_OK))
    {
        stat |= IPCUtil_SerializeUint16(msg, num_bytes);
        stat |= IPCUtil_SerializeData(msg, descriptor_info, num_bytes);
    }

    return stat;
}

SYSTEM_STATUS ENGAPITransportStreamGetCurrentServiceLocator_Stub( uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    uint32_t msg_len     = 0u;
    LOCATOR service_loc;


    EPGE_ENTRY_DBG(("ENGAPITransportStreamGetCurrentServiceLocator_Stub"));

    api_status = ENGAPITransportStreamGetCurrentServiceLocator(&service_loc);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(LOCATOR);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&service_loc, sizeof(LOCATOR));

    EPGE_EXIT_DBG((" ENGAPITransportStreamGetCurrentServiceLocator_Stub"));

    return status;
}

static void NotifySignalQualityEventExToClient(_in_ USHORT tuner_id,
                                               _in_ uint32_t bit_error_rate,
                                               _in_ UBYTE signal_strength,
                                               _in_ UBYTE signal_quality,
                                               _in_ UBYTE carrier_noise_ratio)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;

    EPGE_DBG(("EPGE_notify_signal_quality_ex_event"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();
    msg_len += IPCUtil_SizeofUint8();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_SIG_QUALITY_EX);
    status |= IPCUtil_SerializeUint16(&msg, tuner_id);
    status |= IPCUtil_SerializeUint32(&msg, bit_error_rate);
    status |= IPCUtil_SerializeUint8(&msg, signal_strength);
    status |= IPCUtil_SerializeUint8(&msg, signal_quality);
    status |= IPCUtil_SerializeUint8(&msg, carrier_noise_ratio);

    if(status  == SERIALIZE_OK)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}

static void NotifySignalQualityEventToClient(_in_ USHORT tuner_id,
                                             _in_ uint32_t bit_error_rate,
                                             _in_ UBYTE signal_strength,
                                             _in_ UBYTE signal_quality)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;

    EPGE_DBG(("NotifySignalQualityEventToClient"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_SIG_QUALITY);
    status |= IPCUtil_SerializeUint16(&msg, tuner_id);
    status |= IPCUtil_SerializeUint32(&msg, bit_error_rate);
    status |= IPCUtil_SerializeUint8(&msg, signal_strength);
    status |= IPCUtil_SerializeUint8(&msg, signal_quality);
    if(status  == SERIALIZE_OK)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;

        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}

static void NotifyCurrentLockStatusToClient(_in_ USHORT tuner_id,
                                            _in_ USHORT current_lock_status)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    EPGE_DBG(("NotifyCurrentLockStatusToClient"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_CURRENT_LOCK_STATUS);
    stat |= IPCUtil_SerializeUint16(&msg, tuner_id);
    stat |= IPCUtil_SerializeUint16(&msg, current_lock_status);
    if(stat == SERIALIZE_OK)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}


