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
*  Task/Module Name    :  XTV Application XTV PVR Event module                *
*  File Name           :  xtvrcmclient.c                                            *
*  Author              :  Leon Mu                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV PVR Event                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.30.1.15  $$Author:   satisha  $$Date:   Aug 13 2007 14:26:02  $ *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"


/* AppEngine specific headers */
#include "cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "corestubs.h"
#include "transportstream.h"
#include "istorage.h"
#include "favourites.h"
#include "onsim.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "xtvmanrec.h"
#include "system.h"
#include "stream.h"
#include "xtvappinit.h"
#include "hephistoryparser.h"
#include "profile.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#ifdef _DEBUG
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

#define XTVRCM_MAX_CONFLICTING_ITEMS    ( EPGE_NV_NUM_ALLOWED_BOOKINGS )

XSTATUS ENGAPIXtvRcmGetConflictHandle(_in_ LOCATOR *locator,
                                      _in_ XRCM_CONFLICT_TYPE conflict_type,
                                      _in_ XTV_DISK_PARTITION_TYPE partition_type,
                                      _out_ XRCM_CONFLICT_HANDLE *conflict_handle, 
                                      _out_ XBOOL *is_exists)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_len = 0u;
    uint32_t out_len = 0u;

    if ((NULL != locator) && (NULL != conflict_handle) && (NULL != is_exists))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint32();;
        out_len += IPCUtil_SizeofUint32();;

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);
        stat = IPCUtil_SerializeUint32(&msg, locator->loc_type);
        stat |= IPCUtil_SerializeUint32(&msg, locator->origin_type);
        stat |= IPCUtil_SerializeUint32(&msg, locator->loc.xtv_prog_id);
        stat |= IPCUtil_SerializeUint32(&msg, conflict_type);
        stat |= IPCUtil_SerializeUint32(&msg, partition_type);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvRcmGetConflictHandle: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }
    
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_RCM_GET_CONFLICT_HANDLE;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIXtvRcmGetConflictHandle: xstatus[%d]", xstatus));

        if (XSTATUS_OK == xstatus)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)conflict_handle);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)is_exists);
            EPGE_DBG(("ENGAPIXtvRcmGetConflictHandle: conflict_handle[%d]; is_exists[%d]", *conflict_handle, *is_exists));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

XSTATUS ENGAPIXtvRcmCheckConflict (_in_ LOCATOR *locator,
                                   _in_ LONG app_conf_type_mask,
                                   _out_ ULONG *conflict_type_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_len = 0u;
    uint32_t out_len = 0u;

    if ((NULL != locator) && (NULL != conflict_type_mask))
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);
        
        stat = IPCUtil_SerializeUint32(&msg, locator->loc_type);
        stat |= IPCUtil_SerializeUint32(&msg, locator->origin_type);
        stat |= IPCUtil_SerializeUint32(&msg, locator->loc.xtv_prog_id);
        stat |= IPCUtil_SerializeUint32(&msg, app_conf_type_mask);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvRcmCheckConflict: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }
    
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_RCM_CHECK_CONFLICT;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIXtvRcmCheckConflict: xstatus[%d]", xstatus));

        if (XSTATUS_OK == xstatus)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)conflict_type_mask);
            EPGE_DBG(("ENGAPIXtvRcmCheckConflict: conflict_type_mask[%d]", *conflict_type_mask));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

XSTATUS ENGAPIXtvRcmGetConflictXtvEventListEx(_in_ XRCM_CONFLICT_HANDLE conflict_handle, 
                                              _in_ XULONG app_query_type, 
                                              _out_ XTV_EVENT_LIST *conflict_list)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_len = 0u;
    uint32_t out_len = 0u;

    if ( (NULL != conflict_list) && (NULL != conflict_list->xtv_event_id_list) )
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();
        out_len += IPCUtil_SizeofUint16();
        out_len += IPCUtil_SizeofUint32() * XTVRCM_MAX_CONFLICTING_ITEMS;

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);
        stat = IPCUtil_SerializeUint32(&msg, conflict_handle);
        stat |= IPCUtil_SerializeUint32(&msg, app_query_type);
        if(stat != SERIALIZE_OK)
        {
            EPGE_ERROR_DBG(("ENGAPIXtvRcmGetConflictXtvEventListEx: Serialize failure"));
            IPCUtil_FreeMessage(&msg);
            return xstatus;
        }
    
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_RCM_GET_CONFLICT_XTV_EVENT_LIST_EX;
        xstatus = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("ENGAPIXtvRcmGetConflictXtvEventListEx: xstatus[%d]", xstatus));

        if (XSTATUS_OK == xstatus)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, &conflict_list->xtv_event_id_list_size);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)conflict_list->xtv_event_id_list, conflict_list->xtv_event_id_list_size * IPCUtil_SizeofUint32());
            EPGE_DBG(("ENGAPIXtvRcmGetConflictXtvEventListEx: xtv_event_id_list_size[%d]", conflict_list->xtv_event_id_list_size));
        }

        IPCUtil_FreeMessage(&msg);
    }
    return xstatus;
}

