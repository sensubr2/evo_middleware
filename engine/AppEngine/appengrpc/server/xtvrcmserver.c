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
*  File Name           :  xtvrcmserver.c                                            *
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
#include "memman_api.h"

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

#include "xtvrcmserver.h"

#ifdef _DEBUG
#define EPGE_DBG(x)
#define EPGE_ERROR_DBG(x)
#else
#define EPGE_DBG(x)
#define EPGE_ERROR_DBG(x)
#endif

#define XTVRCM_MAX_CONFLICTING_ITEMS    ( EPGE_NV_NUM_ALLOWED_BOOKINGS )

SYSTEM_STATUS ENGAPIXtvRcmGetConflictHandle_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    XSTATUS api_status = XSTATUS_ERROR;
    LOCATOR xtv_loc = {0};
    XRCM_CONFLICT_TYPE conflict_type = E_XRCM_TYPE_UNDEF;
    XTV_DISK_PARTITION_TYPE partition_type = USER_PARTITION;
    XRCM_CONFLICT_HANDLE conflict_handle = 0;
    XBOOL is_exists;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.loc_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.origin_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.loc.xtv_prog_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &conflict_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &partition_type);

    api_status = ENGAPIXtvRcmGetConflictHandle(&xtv_loc, conflict_type, partition_type, &conflict_handle, &is_exists);
    EPGE_DBG(("ENGAPIXtvRcmGetConflictHandle_Stub: api_status[%d]", api_status));
    
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    if (XSTATUS_OK == api_status)
    {
        status |= IPCUtil_SerializeUint32(msg, conflict_handle);
        status |= IPCUtil_SerializeUint32(msg, is_exists);
        EPGE_DBG(("ENGAPIXtvRcmGetConflictHandle_Stub: conflict_handle[%d]; is_exists[%d]", conflict_handle, is_exists));
    }
    return status;
}

SYSTEM_STATUS ENGAPIXtvRcmCheckConflict_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    XSTATUS api_status = XSTATUS_ERROR;
    LOCATOR xtv_loc = {0};
    ULONG app_conf_type_mask = 0;
    ULONG conflict_type_mask = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.loc_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.origin_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&xtv_loc.loc.xtv_prog_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&app_conf_type_mask);

    api_status = ENGAPIXtvRcmCheckConflict(&xtv_loc, app_conf_type_mask, &conflict_type_mask);
    EPGE_DBG(("ENGAPIXtvRcmCheckConflict_Stub: api_status[%d]", api_status));
    
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    if (XSTATUS_OK == api_status)
    {
        status |= IPCUtil_SerializeUint32(msg, conflict_type_mask);
        EPGE_DBG(("ENGAPIXtvRcmCheckConflict_Stub: conflict_type_mask[%d]", conflict_type_mask));
    }
    return status;
}

SYSTEM_STATUS ENGAPIXtvRcmGetConflictXtvEventListEx_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    XSTATUS api_status = XSTATUS_ERROR;
    XRCM_CONFLICT_HANDLE conflict_handle = 0;
    ULONG app_query_type = 0;
    XPROGRAM_ID  xtv_evt_id_list[XTVRCM_MAX_CONFLICTING_ITEMS] = {XPROGRAM_ID_ILLEGAL};
    XTV_EVENT_LIST xtv_evt_list = {0};
    xtv_evt_list.xtv_event_id_list = xtv_evt_id_list;
    xtv_evt_list.xtv_event_id_list_size= 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&conflict_handle);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&app_query_type);

    api_status = ENGAPIXtvRcmGetConflictXtvEventListEx(conflict_handle, app_query_type, &xtv_evt_list);
    EPGE_DBG(("ENGAPIXtvRcmGetConflictXtvEventListEx_Stub: api_status[%d]", api_status));
    
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint32() * XTVRCM_MAX_CONFLICTING_ITEMS;

    status = IPCUtil_AllocateMessage(msg, msg_len, 0);
    if (status != MEMMAN_API_STATUS_OK)
    {
        return status;
    }
    status = IPCUtil_SerializeUint32(msg, api_status);
    if (XSTATUS_OK == api_status)
    {
        if (xtv_evt_list.xtv_event_id_list_size > XTVRCM_MAX_CONFLICTING_ITEMS)
            xtv_evt_list.xtv_event_id_list_size = XTVRCM_MAX_CONFLICTING_ITEMS;
        
        status |= IPCUtil_SerializeUint16(msg, xtv_evt_list.xtv_event_id_list_size);
        status |= IPCUtil_SerializeData(msg, (uint8_t *)xtv_evt_list.xtv_event_id_list, xtv_evt_list.xtv_event_id_list_size * IPCUtil_SizeofUint32());
    }
    return status;
}

