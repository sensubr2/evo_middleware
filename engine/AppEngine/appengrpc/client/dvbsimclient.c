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
*  Task/Module Name    :  DVB service information module
*  File Name           :  dvbsimclient.c                                      *
*  Author              :  Mei, Frank                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  DVB service infomration module
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   dipankard  $$Date:   Jul 19 2007 17:17:54 $ *
*                                                                             *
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
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "cfg.h"
#include "memcfg.h"
#include "dvbsim.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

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

/***************Global function declearation ****************/

void DVBSIMCLIENT_TableAcquiredHandlerStub(void *payload, void *clbk_fp);

void DVBSIMCLIENT_TOTUpdateHandlerStub(void *payload, void *clbk_fp);

void DVBSIMCLIENT_ServiceListUpdateHandlerStub(void *payload, void* clbk);

/********************* Function definition ******************/

/* Register for TOT offset update */
void ENGAPIDvbSimRegisterTOTUpdateHandler(_in_ TOTUpdateClBk clbkFunc)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_TOT_UPDATE, (void *)clbkFunc);
}

/* Register the EPG update */
void ENGAPIDvbSimRegisterSIChangeHandler(_in_ SITableAquiredClBk handler)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_EPG_UPDATE, (void *)handler);
}

STATUS ENGAPIDvbSimGetDefaultSiLanguagePref(_out_ ISO639* arg_default_si_lang )
{
    uint32_t status     = ERROR;
    IPCUtil_Message msg = {0};
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;

    if (NULL != arg_default_si_lang)
    {
        out_len += IPCUtil_SizeofUint32();
        out_len += sizeof(ISO639);

        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_DEFAULT_SI_LANG;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, &((*arg_default_si_lang).lang[0]));
            args = IPCUtil_DeserializeUint8(args, &((*arg_default_si_lang).lang[1]));
            args = IPCUtil_DeserializeUint8(args, &((*arg_default_si_lang).lang[2]));
        }

        IPCUtil_FreeMessage(&msg);
    }

    return status;
}

STATUS ENGAPIDvbSimSetSiLanguagePref(_in_ ISO639 arg_default_si_lang )
{
    STATUS status       = ERROR;
    uint32_t msg_len    = 0u;
    IPCUtil_Message msg = {0};

    msg_len += sizeof(ISO639);

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    status = IPCUtil_SerializeUint8(&msg, arg_default_si_lang.lang[0]);
    status |= IPCUtil_SerializeUint8(&msg, arg_default_si_lang.lang[1]);
    status |= IPCUtil_SerializeUint8(&msg, arg_default_si_lang.lang[2]);
    if (SERIALIZE_OK == status)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_DEFAULT_SI_LANG;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);
    return status;
}

STATUS ENGAPIDvbSimGetTimeOffset(_out_ LONG* offset)
{
    uint32_t status     = ERROR;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t out_len    = 0u;

    if (NULL != offset)
    {
        out_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_TOT_OFFSET;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)offset);
            EPGE_DBG(("ENGAPIGetTimeOffset: time=%d", *offset));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS ENGAPIDvbSimGetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_name,
                                _in_out_ USHORT *size)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceName"));

    if (serv_loc != NULL && serv_name != NULL && size != NULL)
    {
        switch (serv_loc->loc_type)
        {
            case LOCATOR_TYPE_DVB_SERVICE:
            {
                msg_len += sizeof(LOCATOR);
                msg_out_len += sizeof(USHORT);
                msg_out_len += *size;

                IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

                stat = IPCUtil_SerializeData(&msg, (uint8_t *)serv_loc, sizeof(LOCATOR));

                if (stat == SERIALIZE_OK)
                {
                    *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_SERVICE_NAME;

                    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                    if (OK == status)
                    {
                        args = IPCUtil_GetOutBuffer(&msg);
                        args = IPCUtil_DeSerializeData(args, (uint8_t*)size, sizeof(USHORT));
                        args = IPCUtil_DeSerializeData(args, (uint8_t *)serv_name, *size);
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d", stat));
                }
                IPCUtil_FreeMessage(&msg);
            }
            break;

            default:
                break;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceName"));
    return status;
}

STATUS ENGAPIDvbSimGetServiceInfo(_in_ LOCATOR *serv_loc,
                                  _out_ DVB_SERVICE_INFO *service_info)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceInfo"));

    if (serv_loc != NULL && service_info != NULL)
    {
        switch (serv_loc->loc_type)
        {
            case LOCATOR_TYPE_DVB_SERVICE:
            {
                msg_len += sizeof(ULONG);
                msg_len += sizeof(SERVICE_REF);
                msg_out_len += sizeof(DVB_SERVICE_INFO);

                IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

                stat = IPCUtil_SerializeData(&msg, (uint8_t *)&(serv_loc->loc_type),
                        sizeof(ULONG));
                stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&(serv_loc->loc.srv_ref),
                        sizeof(SERVICE_REF));

                if (stat == SERIALIZE_OK)
                {
                    *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_SERVICE_INFO;

                    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                    if (OK == status)
                    {
                        args = IPCUtil_GetOutBuffer(&msg);
                        args = IPCUtil_DeSerializeData(args, (uint8_t*)service_info,
                                sizeof(DVB_SERVICE_INFO));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d", stat));
                }
                IPCUtil_FreeMessage(&msg);
            }
            break;

            default:
                break;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceInfo"));
    return status;
}

STATUS ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(
    _in_ GROUP_ID_REF group_id_ref,
    _out_ ULONG *srv_group_id)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID"));

    if (srv_group_id != NULL)
    {
        msg_len += sizeof(GROUP_ID_REF);
        msg_out_len += sizeof(ULONG);
        EPGE_DBG(("client ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(): VOD_BARKER_TS_ID[%d]", group_id_ref.group_id ));
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
        
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&group_id_ref, sizeof(GROUP_ID_REF));        
        if (stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_SERVICE_GROUP_ID;
        
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        
            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)srv_group_id, sizeof(ULONG));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d", stat));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID"));
    return status;
}

void DVBSIMCLIENT_TableAcquiredHandlerStub(void *payload, void *clbk_fp)
{
    USHORT SITableId;
    LOCATOR loc;
    USHORT numSchDays;
    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeUint16(arg, &SITableId);
    arg = IPCUtil_DeserializeUint16(arg, &loc.loc.srv_ref.service_id);
    arg = IPCUtil_DeserializeUint16(arg, &loc.loc.srv_ref.transport_stream_id);
    arg = IPCUtil_DeserializeUint16(arg, &loc.loc.srv_ref.original_network_id);
    arg = IPCUtil_DeserializeUint16(arg, &numSchDays);

    EPGE_DBG(("EPG_UPDATE_HandlerStub: SITableId[%d], service_id[%d], \
                                transport_stream_id[%d], original_network_id[%d], numSchDays[%d]",
                                SITableId, loc.loc.srv_ref.service_id, loc.loc.srv_ref.transport_stream_id,
                                loc.loc.srv_ref.original_network_id, numSchDays));

    ((SITableAquiredClBk)clbk_fp)(SITableId, &loc, numSchDays);
}

void DVBSIMCLIENT_TOTUpdateHandlerStub(void *payload, void *clbk_fp)
{
    LONG offset = -1;
    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeInt32(arg, (int32_t *)&offset);

    ((TOTUpdateClBk)clbk_fp)(offset);
}

void ENGAPIDvbSimRegisterPATNotifyCallback( _in_ PAT_NOTIFICATION_CALLBACK clbk)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_PAT_UPDATE, (void *)clbk);
}

void ENGAPIDvbSimRegisterServiceListUpdateHandler(_in_ ServiceListUpdateClBk clbk)
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_SERVICE_LIST_UPDATE, (void *)clbk);
}

void DVBSIMCLIENT_PATUpdateHandlerStub( void *payload, void* clbk)
{
    USHORT ts_id;
    UBYTE version_number;
    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&ts_id);
    arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&version_number);

    ((PAT_NOTIFICATION_CALLBACK)clbk)(ts_id, version_number);
}

void DVBSIMCLIENT_ServiceListUpdateHandlerStub(void *payload, void* clbk)
{
    USHORT source;
    USHORT status;
    USHORT table_mask;

    const uint8_t *arg = payload;

    arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&source);
    arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&status);
    arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&table_mask);

    ((ServiceListUpdateClBk)clbk)(source, status, table_mask);
}

void ENGAPIDvbSimClearBroadcasterNetworkTuneTimer(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimClearBroadcasterNetworkTuneTimer"));

    IPCUtil_AllocateMessage(&msg, 0, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_CLEAR_BROADCASTER_NETWORK_TUNE_TIMER;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIDvbSimClearBroadcasterNetworkTuneTimer: SendMsgToServer Failed status[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPIDvbSimClearBroadcasterNetworkTuneTimer"));
    return;
}

