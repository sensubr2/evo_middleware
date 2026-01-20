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
*  Task/Module Name    :  DVBSIM stub Module                             *
*  File Name           :                                             *
*  Author              :  Mazahir Andaleeb                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  EPG stub                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.1  $$Author:   mazahira  $$Date:   31 05 2012 08:00:01  $   *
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
#include "apicontext.h"
#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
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
#include "applog.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "dvbsimserver.h"

#if(defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

/****************** Static Functions decleartions *****************/
static void NotifyEPGUpdateEventToClient(_in_ USHORT SITableId,
                                         _in_ LOCATOR *loc,
                                         _in_ USHORT numSchDays);

static void NotifyPATUpdateToClient( USHORT ts_id, UBYTE version);

static void NotifyTOTUpdateToClient(_in_ LONG offset);

static void NotifyServiceListUpdateToClient(USHORT source, USHORT status, USHORT table_mask);

/********************* Functions definition *********************/
SYSTEM_STATUS ENGAPIDvbSimGetDefaultSiLanguagePref_Stub(uint32_t msg_id,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    uint32_t msg_len            = 0u;
    SYSTEM_STATUS status        = SERIALIZE_FAILURE;
    STATUS api_status           = ERROR;
    ISO639 arg_default_si_lang  = {{0}};

    api_status = ENGAPIDvbSimGetDefaultSiLanguagePref(&arg_default_si_lang);
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(ISO639);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, arg_default_si_lang.lang[0]);
    status |= IPCUtil_SerializeUint8(msg, arg_default_si_lang.lang[1]);
    status |= IPCUtil_SerializeUint8(msg, arg_default_si_lang.lang[2]);

    return status;
}

SYSTEM_STATUS ENGAPIDvbSimSetSiLanguagePref_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status   = ERROR;
    ISO639  si_lang     = {{0}};
    const uint8_t *arg  = pl;

    arg = IPCUtil_DeserializeUint8(arg, &(si_lang.lang[0]));
    arg = IPCUtil_DeserializeUint8(arg, &(si_lang.lang[1]));
    arg = IPCUtil_DeserializeUint8(arg, &(si_lang.lang[2]));
    api_status = ENGAPIDvbSimSetSiLanguagePref(si_lang);

    APPENGRPC_FillReturnStatus(msg, api_status);

    return status;
}

SYSTEM_STATUS ENGAPIDvbSimGetTimeOffset_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    LONG offset         = 0;

    api_status = ENGAPIDvbSimGetTimeOffset(&offset);
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(LONG);

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, offset);

    return status;
}

SYSTEM_STATUS ENGAPIDvbSimRegisterTOTUpdateHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    if (reg == TRUE)
    {
        ENGAPIDvbSimRegisterTOTUpdateHandler(NotifyTOTUpdateToClient);
    }
    else
    {
        ENGAPIDvbSimRegisterTOTUpdateHandler(NULL);
    }
    APPENGRPC_FillReturnStatus(msg, OK);
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIDvbSimRegisterSIChangeHandler_Stub(BOOLEAN reg,
                                                       uint8_t *pl,
                                                       uint32_t pl_sz,
                                                       IPCUtil_Message *msg)
{
    if (reg == TRUE)
    {
        ENGAPIDvbSimRegisterSIChangeHandler(NotifyEPGUpdateEventToClient);
    }
    else
    {
        ENGAPIDvbSimRegisterSIChangeHandler(NULL);
    }
    APPENGRPC_FillReturnStatus(msg, OK);
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIDvbSimRegisterPATNotifyCallback_Stub(BOOLEAN reg,
                                                         uint8_t *pl,
                                                         uint32_t pl_sz,
                                                         IPCUtil_Message *msg)
{
    if (reg == TRUE)
    {
        ENGAPIDvbSimRegisterPATNotifyCallback(NotifyPATUpdateToClient);
    }
    else
    {
        ENGAPIDvbSimRegisterPATNotifyCallback(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIDvbSimRegisterServiceListUpdateHandler_Stub(BOOLEAN reg,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg)
{
    if (reg == TRUE)
    {
        ENGAPIDvbSimRegisterServiceListUpdateHandler(NotifyServiceListUpdateToClient);
    }
    else
    {
        ENGAPIDvbSimRegisterServiceListUpdateHandler(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    return SYSTEM_STATUS_OK;
}


SYSTEM_STATUS ENGAPIDvbSimGetServiceName_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint32_t msg_len    = 0u;
    LOCATOR serv_loc = {0};
    USHORT service_name_length = MAX_DVB_TITLE;
    UBYTE service_name[MAX_DVB_TITLE + 1] = {0};

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceName_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&serv_loc, sizeof(LOCATOR));

    switch(serv_loc.loc_type)
    {
        case LOCATOR_TYPE_DVB_SERVICE:
        {
            api_status = ENGAPIDvbSimGetServiceName(&serv_loc, service_name,
                            &service_name_length);

            msg_len += IPCUtil_SizeofUint32();
            msg_len += sizeof(USHORT);
            msg_len += service_name_length;

            IPCUtil_AllocateMessage(msg, msg_len, 0);

            status = IPCUtil_SerializeUint32(msg, api_status);
            status |= IPCUtil_SerializeData(msg, (uint8_t *)&service_name_length,
                                sizeof(USHORT));
            status |= IPCUtil_SerializeData(msg, (uint8_t*)service_name,
                        service_name_length);
            break;
        }
        default:
            EPGE_ERROR_DBG(("No Locator type found !!!"));
            status = APPENGRPC_FillReturnStatus(msg, ERROR);
            break;
        }

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceName_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIDvbSimGetServiceInfo_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint32_t msg_len    = 0u;
    DVB_SERVICE_INFO service_info = {0};
    LOCATOR serv_loc = {0};

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetServiceInfo_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&serv_loc.loc_type,
                                    sizeof(ULONG));
    switch (serv_loc.loc_type)
    {
        case LOCATOR_TYPE_DVB_SERVICE:
        {
            pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&(serv_loc.loc.srv_ref),
                                    sizeof(SERVICE_REF));
            api_status = ENGAPIDvbSimGetServiceInfo(&serv_loc, &service_info);

            msg_len += IPCUtil_SizeofUint32();
            msg_len += sizeof(DVB_SERVICE_INFO);
            IPCUtil_AllocateMessage(msg, msg_len, 0);

            status = IPCUtil_SerializeUint32(msg, api_status);
            status |= IPCUtil_SerializeData(msg, (uint8_t *)&service_info,
                                sizeof(DVB_SERVICE_INFO));
        }
        break;

        default:
        {
            EPGE_ERROR_DBG(("No Locator type found !!!"));
            status = APPENGRPC_FillReturnStatus(msg, ERROR);
            break;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIDvbSimGetServiceInfo_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(
                                             uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    SYSTEM_STATUS   status= SERIALIZE_FAILURE;
    STATUS          api_status = ERROR;
    uint32_t        msg_len    = 0;
    GROUP_ID_REF    group_id_ref = {0};
    ULONG           srv_group_id = 0;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&group_id_ref, sizeof(GROUP_ID_REF));
    EPGE_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub(): VOD_BARKER_TS_ID[%d]", group_id_ref.group_id ));
    
    api_status = ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(group_id_ref, &srv_group_id );

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(ULONG);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    
    status  = IPCUtil_SerializeUint32(msg, api_status); 
    if (OK == api_status)
    {
        status |= IPCUtil_SerializeData(msg, (uint8_t *)&srv_group_id, sizeof(ULONG));
    }
    
    EPGE_EXIT_DBG(("ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID_Stub"));
    return status;
}

static void NotifyTOTUpdateToClient(LONG offset)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_TOT_UPDATE);
    stat |= IPCUtil_SerializeUint32(&msg, offset);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);
}

static void NotifyEPGUpdateEventToClient(_in_ USHORT SITableId,
                                         _in_ LOCATOR *loc,
                                         _in_ USHORT numSchDays)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += sizeof(SERVICE_REF);
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_EPG_UPDATE);
    status |= IPCUtil_SerializeUint16(&msg, SITableId);
    status |= IPCUtil_SerializeUint16(&msg, loc->loc.srv_ref.service_id);
    status |= IPCUtil_SerializeUint16(&msg, loc->loc.srv_ref.transport_stream_id);
    status |= IPCUtil_SerializeUint16(&msg, loc->loc.srv_ref.original_network_id);
    status |= IPCUtil_SerializeUint16(&msg, numSchDays);
    if (SERIALIZE_OK == status)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);
}

static void NotifyPATUpdateToClient( USHORT ts_id, UBYTE version)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_PAT_UPDATE);
    stat |= IPCUtil_SerializeUint16(&msg, ts_id);
    stat |= IPCUtil_SerializeUint8(&msg, version);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}

static void NotifyServiceListUpdateToClient(USHORT source, USHORT status, USHORT table_mask)
{
    uint32_t msg_len = 0;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_SERVICE_LIST_UPDATE);
    stat |= IPCUtil_SerializeUint16(&msg, source);
    stat |= IPCUtil_SerializeUint16(&msg, status);
    stat |= IPCUtil_SerializeUint16(&msg, table_mask);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}

SYSTEM_STATUS ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub(
    uint32_t msg_id,
    uint8_t *pl,
    uint32_t pl_sz,
    IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_ENTRY_DBG(("ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub"));

    ENGAPIDvbSimClearBroadcasterNetworkTuneTimer();
    status = APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_EXIT_DBG(("ENGAPIDvbSimClearBroadcasterNetworkTuneTimer_Stub"));
    return status;
}

