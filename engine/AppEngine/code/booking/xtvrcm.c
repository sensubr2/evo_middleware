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
*  Task/Module Name    :  XTV Resource Conflict Module                        *
*  File Name           :  XtvRcm.c                                            *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Handles all the Resourse Conflicts                  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.15.1.2  $$Author:   sujaln  $$Date:   May 03 2007 16:01:58  $ *
*                                                                             *
******************************************************************************/
#include <time.h>
#include <string.h>

#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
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

#include "lpsapi_common.h"
#include "lpsapi_event.h"
#include "lpsapi_rcm.h"

/* App Engine Includes */
#include "appevent.h"
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "states.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "stream.h"
#include "onsim.h"
#include "xtvappengclient.h"
#include "system.h"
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
#include "context.h"
#include "xtvappinit.h"
#include "xtvrcm.h"
#include "clientdef.h"
#include "appeng_mutex.h"

/* For Logger */
#include "applog.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

UBYTE   g_xtvrcm_comp_id = INVALID_COMP_ID;

/* generalizing the debug macro for this file specific debug macro*/


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVRCM_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

#ifdef FEATURE_AMS
/* Only maximum of 10 conflict can be logged */
#define MAX_EVENTS_RESOLVED_PER_CONFLICT    (10)

typedef struct
    _CONFLICT_DATA_FOR_AMS
    {
        XRCM_CONFLICT_HANDLE    conflict_handle;
        XRCM_SESSION_HANDLE     session_handle;
        XTV_BOOKING_TYPE        booking_type;
        XPROGRAM_ID             xprog_id[MAX_EVENTS_RESOLVED_PER_CONFLICT];
        USHORT                  event_id[MAX_EVENTS_RESOLVED_PER_CONFLICT];
        USHORT                  ch_num[MAX_EVENTS_RESOLVED_PER_CONFLICT];
    }CONFLICT_DATA_FOR_AMS;
#endif

typedef enum
    _RESOLUTION_TYPE
    {
        RESOLUTION_TYPE_NONE              = 0,
        RESOLUTION_TYPE_STOP              = 1,
        RESOLUTION_TYPE_DELETE            = 2
    }RESOLUTION_TYPE;

static CONFLICT_INFO        f_tuner_imm_conf_info       = {0};
static CONFLICT_INFO        f_disk_imm_conf_info        = {0};
static CONFLICT_EVENT_LIST  f_xtv_conflict_evt_list     = {{0}};

#ifdef FEATURE_AMS
static CONFLICT_DATA_FOR_AMS f_rcm_data = { XRCM_CONFLICT_HANDLE_ILLEGAL,
                                            XRCM_SESSION_HANDLE_ILLEGAL,
                                            XTV_BOOKING_TYPE_UNKNOWN,
                                            { XPROGRAM_ID_ILLEGAL },
                                            { 0 },
                                            { ILLEGAL_CHANNEL_NUMBER }};
#endif

static XTVConflictEventStatusChangeClBk notifyXTVConflictEventStatusChange = NULL;

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/

static void ResolveDiskImmediateConflict (_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ RESOLUTION_TYPE res_type);

static STATUS StartConflictTimer(_in_ XRCM_CONFLICT_TYPE conflict_type, _in_ TIMEUTIL_TIMER *timer,
                _in_ USHORT time_out);

static STATUS DiskConflictTimerProc (TIMEUTIL_TIMER *timer);

static STATUS TunerConflictTimerProc (TIMEUTIL_TIMER *timer);

static XBOOL IsEqualConflictEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
                _in_ XRCM_SESSION_HANDLE session_handle, _in_ XLONG app_query_type);

static void ClearConflictInfo(_in_ XULONG conflict_handle);

#ifdef FEATURE_AMS
static STATUS AMSAddItemInResolutionList(_in_ XPROGRAM_ID xtv_prog_id);
static void AMSRemoveItemFromResolutionList(_in_ XPROGRAM_ID xtv_prog_id);
static void AMSFetchEventIdAndChannelNumber(void);
static void AMSLogConflictData(void);
static void AMSClearConflictList(void);
#endif

/*********************External Functions exposed*****************************/

void
    ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler(_in_ XTVConflictEventStatusChangeClBk clbkFunc)
    {
        EPGE_ENTRY_DBG((" ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler"));

        notifyXTVConflictEventStatusChange = clbkFunc;

        EPGE_DBG((" Registred the Immediate conflict notification clbkFunc = %u",clbkFunc));
        EPGE_EXIT_DBG((" ENGAPIXtvRcmRegisterXtvConflictEventChangeHandler"));
    }

/* Get conflict list from given conflict type */
XSTATUS
    ENGAPIXtvRcmGetConflictXtvEventListCache (_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,
        _in_ XULONG app_query_type, _out_ XTV_EVENT_LIST *conflict_list)
    {
        XSTATUS status = XSTATUS_OK;
        static XPROGRAM_ID  xtv_evt_id_list[XTVRCM_MAX_CONFLICTING_ITEMS] = {XPROGRAM_ID_ILLEGAL};

        EPGE_ENTRY_DBG((" ENGAPIXtvRcmGetConflictXtvEventListCache"));
        EPGE_DBG((" ENGAPIXtvRcmGetConflictXtvEventListCache conflict_handle %ld,session_handle = %ld,      \
                    app_query_type = %d",conflict_handle,session_handle,app_query_type));
        if(IsEqualConflictEventList(conflict_handle,session_handle,app_query_type) == XFALSE)
        {
            conflict_list->xtv_event_id_list = &xtv_evt_id_list[0];
            BOOKING_MODULE_LOCK;
            status = LPS_API_XRCMGetConflictXtvEventList(conflict_handle, session_handle,
                        app_query_type, conflict_list);
            BOOKING_MODULE_UNLOCK;

            f_xtv_conflict_evt_list.xtv_evt_list = *conflict_list;
            f_xtv_conflict_evt_list.valid_xtv_evt_list = XTRUE;
            f_xtv_conflict_evt_list.conflict_handle = conflict_handle;
            f_xtv_conflict_evt_list.query_type = app_query_type;
        }
        else
        {
            /* Copy the conflict event list */
            *conflict_list = f_xtv_conflict_evt_list.xtv_evt_list;
            status = XSTATUS_OK;
        }
        EPGE_DBG((" ENGAPIXtvRcmGetConflictXtvEventListCache returns conf event list size = %d status = %d",    \
                    f_xtv_conflict_evt_list.xtv_evt_list.xtv_event_id_list_size,status));
        EPGE_EXIT_DBG((" ENGAPIXtvRcmGetConflictXtvEventListCache"));

        return status;
    }

/* Get conflict event list with internal session operation */
XSTATUS
    ENGAPIXtvRcmGetConflictXtvEventListEx (_in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ XULONG app_query_type,
        _out_ XTV_EVENT_LIST *conflict_list)
    {
        XSTATUS status = XSTATUS_ERROR;
        XRCM_SESSION_HANDLE session_handle = XRCM_SESSION_HANDLE_ILLEGAL;
        XTV_EVENT_LIST temp_conflict_list = {0};

        EPGE_ENTRY_DBG((" ENGAPIXtvRcmGetConflictXtvEventListEx"));

        if (conflict_list == NULL || conflict_list->xtv_event_id_list == NULL)
        {
            return status;
        }
        BOOKING_MODULE_LOCK;
        status = LPS_API_XRCMOpenConflictSession(conflict_handle,&session_handle);
        BOOKING_MODULE_UNLOCK;
        EPGE_DBG((" ENGAPIXtvRcmGetConflictXtvEventListEx conflict_handle %ld,session_handle = %ld,                                \
                    app_query_type = %d",conflict_handle,session_handle,app_query_type));
        if(XSTATUS_OK == status)
        {
            status = ENGAPIXtvRcmGetConflictXtvEventListCache(conflict_handle, session_handle, app_query_type, &temp_conflict_list);
            if (status == XSTATUS_OK)
            {
                conflict_list->xtv_event_id_list_size = temp_conflict_list.xtv_event_id_list_size;
                memcpy(conflict_list->xtv_event_id_list, temp_conflict_list.xtv_event_id_list, temp_conflict_list.xtv_event_id_list_size * sizeof(ULONG));
            }
            BOOKING_MODULE_LOCK;
            status |= LPS_API_XRCMCloseConflictSession(conflict_handle,session_handle);
            status |= LPS_API_XRCMReleaseConflict(conflict_handle);
            BOOKING_MODULE_UNLOCK;
            status |= ENGAPIXtvRcmDestoryConflictEventList(conflict_handle, session_handle, app_query_type);
        }

        EPGE_DBG((" ENGAPIXtvRcmGetConflictXtvEventListEx returns conf event list size = %d status = %d",    \
                    conflict_list->xtv_event_id_list_size,status));
        EPGE_EXIT_DBG((" ENGAPIXtvRcmGetConflictXtvEventListEx"));

        return status;
    }


XSTATUS ENGAPIXtvRcmGetConflictHandle(_in_ LOCATOR *locator,
            _in_ XRCM_CONFLICT_TYPE conflict_type,
            _in_ XTV_DISK_PARTITION_TYPE partition_type,
            _out_ XRCM_CONFLICT_HANDLE *conflict_handle, _out_ XBOOL *is_exists)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmGetConflictHandle"));

    xstatus = LPS_API_XRCMGetConflictHandle(locator, conflict_type, partition_type,
                conflict_handle, is_exists);

    EPGE_DBG((" LPS_API_XRCMGetConflictHandle xstatus = %d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvRcmGetConflictHandle"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/* Check for the conflict type based on the application conflict type mask & return the conflict exists mask */
XSTATUS ENGAPIXtvRcmCheckConflict (_in_ LOCATOR *locator,_in_ LONG app_conf_type_mask,
        _out_ ULONG *conflict_type_mask)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmCheckConflict"));

    xstatus = LPS_API_XRCMCheckConflict(locator, app_conf_type_mask,
                conflict_type_mask);

    EPGE_DBG((" ENGAPIXtvRcmCheckConflict xstatus = %d",xstatus));
    EPGE_EXIT_DBG((" ENGAPIXtvRcmCheckConflict"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

void ENGAPIXtvRcmClearConflictInfo(_in_ XULONG conflict_handle,_in_ LONG app_conf_type)
{
    BOOKING_MODULE_LOCK;
    LPS_API_XRCMClearConflictInfo(conflict_handle, app_conf_type);
    BOOKING_MODULE_UNLOCK;
    return;
}

/* Gets the current live locator involved in the conflict */
XSTATUS ENGAPIXtvRcmGetConflictLiveLocator(_out_ LOCATOR *service_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmGetConflictLiveLocator"));

    xstatus = LPS_API_XRCMGetConflictLiveLocator(service_locator);

    EPGE_EXIT_DBG((" ENGAPIXtvRcmGetConflictLiveLocator"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvRcmGetConflictLiveLocatorEx(_out_ LOCATOR *service_locator, _out_ USHORT *number_of_conflict_live_locators)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmGetConflictLiveLocatorEx"));

    xstatus = LPS_API_XRCMGetConflictLiveLocatorEx(service_locator, number_of_conflict_live_locators);

    EPGE_EXIT_DBG((" ENGAPIXtvRcmGetConflictLiveLocatorEx"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvRcmDestoryConflictEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XULONG app_query_type)
{
    XSTATUS         xstatus = XSTATUS_OK;
    XBOOL           is_equal = XFALSE;

    EPGE_ENTRY_DBG((" ENGAPIXtvRcmDestoryConflictEventList"));

    if(f_xtv_conflict_evt_list.valid_xtv_evt_list == XTRUE)
    {
        is_equal = IsEqualConflictEventList(conflict_handle,session_handle,app_query_type);
        if(is_equal == XTRUE)
        {
            /* Destroy the event list */
            f_xtv_conflict_evt_list.valid_xtv_evt_list = XFALSE;
            EPGE_DBG(("ENGAPIXtvRcmDestoryConflictEventList(): Conflict event list is destroyed"));
        }
    }
    EPGE_EXIT_DBG((" ENGAPIXtvRcmDestoryConflictEventList"));

    return xstatus;
}

XSTATUS ENGAPIXtvRcmIsResolved(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _out_ XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmIsResolved"));
    xstatus = LPS_API_XRCMIsResolved(conflict_handle, is_resolved);
    EPGE_EXIT_DBG((" ENGAPIXtvRcmIsResolved"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvRcmReleaseConflict(_in_ XRCM_CONFLICT_HANDLE conflict_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmReleaseConflict"));
    xstatus = LPS_API_XRCMReleaseConflict(conflict_handle);
    EPGE_EXIT_DBG((" ENGAPIXtvRcmReleaseConflict"));
    BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_CONFLICT_MONITOR;
        ems_msg.info.conflict_data.conflict_handle = conflict_handle;
        ems_msg.info.conflict_data.notify_type = EMS_XRCM_NOTIFY_CONFLICT_RELEASE;
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    return xstatus;
}

XSTATUS ENGAPIXtvRcmOpenConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _out_ XRCM_SESSION_HANDLE *session_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmOpenConflictSession"));
    xstatus = LPS_API_XRCMOpenConflictSession(conflict_handle, session_handle);
    EPGE_EXIT_DBG((" ENGAPIXtvRcmOpenConflictSession"));
    BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_CONFLICT_MONITOR;
        ems_msg.info.conflict_data.conflict_handle = conflict_handle;
        ems_msg.info.conflict_data.notify_type = EMS_XRCM_NOTIFY_CONFLICT_OPENED;
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    return xstatus;
}

XSTATUS ENGAPIXtvRcmCloseConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmCloseConflictSession"));
    xstatus = LPS_API_XRCMCloseConflictSession(conflict_handle, session_handle);
    EPGE_EXIT_DBG((" ENGAPIXtvRcmCloseConflictSession"));
    BOOKING_MODULE_UNLOCK;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_CONFLICT_MONITOR;
        ems_msg.info.conflict_data.conflict_handle = conflict_handle;
        ems_msg.info.conflict_data.notify_type = EMS_XRCM_NOTIFY_CONFLICT_CLOSED;
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    return xstatus;
}

XSTATUS ENGAPIXtvRcmTestResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmTestResolution"));
    xstatus = LPS_API_XRCMTestResolution(conflict_handle, session_handle,
                is_resolved);
    EPGE_EXIT_DBG((" ENGAPIXtvRcmTestResolution"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvRcmResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /* AMS functions uses global variable hence, put under LOCK */
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmResetResolution"));
    xstatus = LPS_API_XRCMResetResolution(conflict_handle, session_handle);

#ifdef FEATURE_AMS
    if ((xstatus == XSTATUS_OK) &&
        (conflict_handle == f_rcm_data.conflict_handle) &&
        (session_handle  == f_rcm_data.session_handle))
    {
        AMSClearConflictList();
    }
#endif

    EPGE_EXIT_DBG((" ENGAPIXtvRcmResetResolution"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvRcmResetJobInResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /* AMS functions uses global variable hence, put under LOCK */
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmResetJobInResolution"));
    if (NULL != xtv_event_locator)
    {
        xstatus = LPS_API_XRCMResetJobInResolution(conflict_handle, session_handle,
                    xtv_event_locator);
#ifdef FEATURE_AMS
        if ((xstatus == XSTATUS_OK) &&
            (conflict_handle == f_rcm_data.conflict_handle) &&
            (session_handle  == f_rcm_data.session_handle))
        {
            AMSRemoveItemFromResolutionList(xtv_event_locator->loc.xtv_prog_id);
        }
#endif
    }

    EPGE_EXIT_DBG((" ENGAPIXtvRcmResetJobInResolution"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvRcmCommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL conflict_resolved,
    _out_ XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /* AMS functions uses global variable hence, put under LOCK */
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmCommitResolution"));

#ifdef FEATURE_AMS
    AMSFetchEventIdAndChannelNumber();
#endif

    xstatus = LPS_API_XRCMCommitResolution(conflict_handle, session_handle,
                                                conflict_resolved, is_resolved);

#ifdef FEATURE_AMS
    if ((xstatus == XSTATUS_OK) &&
        (conflict_handle == f_rcm_data.conflict_handle) &&
        (session_handle  == f_rcm_data.session_handle))
    {
        AMSLogConflictData();
    }
    AMSClearConflictList();
#endif

    EPGE_EXIT_DBG((" ENGAPIXtvRcmCommitResolution"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS ENGAPIXtvRcmAddItemToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmAddItemToResolution"));
    if(NULL != xtv_event_locator)
    {
        xstatus = LPS_API_XRCMAddItemToResolution(conflict_handle, session_handle,
                    xtv_event_locator);
#ifdef FEATURE_AMS
        if (xstatus == XSTATUS_OK)
        {
            f_rcm_data.conflict_handle = conflict_handle;
            f_rcm_data.session_handle = session_handle;
            if ((AMSAddItemInResolutionList(xtv_event_locator->loc.xtv_prog_id)) == ERROR)
            {
                EPGE_DBG(("ENGAPIXtvRcmAddItemToResolution: cannot add into the "
                            "resolution list for AMS logging as it supports max of 10 conflicts"));
            }
        }
#endif
    }
    EPGE_EXIT_DBG((" ENGAPIXtvRcmAddItemToResolution"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/****************Functions Internal To AppEngine ******************************/
void XTVRCM_RegisterForXDebug()
{
    EPGE_ENTRY_DBG(("XTVRCM_RegisterForXDebug"));
    APPDebugRegisterCompXDebug("XRCM:EPGE", &g_xtvrcm_comp_id);
    EPGE_EXIT_DBG(("XTVRCM_RegisterForXDebug"));
}

XSTATUS ENGAPIXtvRcmCheckTunerImmediateConflict(_in_ XLOCATOR *src_locator,
    _in_ XLOCATOR *destination_locator, _out_ XRCM_CONFLICT_HANDLE *conflict_handle,
    _out_ XBOOL *conflict_exists)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" ENGAPIXtvRcmCheckTunerImmediateConflict"));
    xstatus = LPS_API_XRCMCheckTunerImmediateConflict(src_locator,
                    destination_locator, conflict_handle, conflict_exists);
    EPGE_EXIT_DBG((" ENGAPIXtvRcmCheckTunerImmediateConflict"));
    BOOKING_MODULE_UNLOCK;

    return xstatus;
}

/* Gets the conflict information which caused the ITV Exit */
XSTATUS
    ENGAPIXtvRcmGetConflictCacheForITVExit (_out_ CONFLICT_INFO *conflict_info)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR;

        EPGE_ENTRY_DBG((" ENGAPIXtvRcmGetConflictCacheForITVExit"));
        if(conflict_info != NULL)
        {
            if(f_tuner_imm_conf_info.is_conflict_on_itv_exit == XTRUE)
            {
                conflict_info->conflict_handle = f_tuner_imm_conf_info.conflict_handle ;
                conflict_info->conflict_type = XTV_CONFLICT_TUNER_IMMEDIATE;
                conflict_info->conflict_reason = f_tuner_imm_conf_info.conflict_reason;
                f_tuner_imm_conf_info.is_conflict_on_itv_exit = XFALSE;
                xstatus = XSTATUS_OK;
            }
            else if(f_disk_imm_conf_info.is_conflict_on_itv_exit == XTRUE)
            {
                conflict_info->conflict_handle = f_disk_imm_conf_info.conflict_handle ;
                conflict_info->conflict_type = XTV_CONFLICT_DISK_IMMEDIATE;
                f_disk_imm_conf_info.is_conflict_on_itv_exit = XFALSE;
                xstatus = XSTATUS_OK;
            }
            EPGE_DBG(("ENGAPIXtvRcmGetConflictCacheForITVExit: conflict_info handle = %ld, conf type = %ld & reason = %ld",     \
                            conflict_info->conflict_handle,conflict_info->conflict_type,conflict_info->conflict_reason));
        }
        EPGE_EXIT_DBG((" ENGAPIXtvRcmGetConflictCacheForITVExit"));
        return xstatus;
    }

/* Call Back function registered for the event AP_EV_XCONFLICT_NOTIFY */
STATUS XTVRCM_ConflictHandler (_in_ ULONG event,_in_ void *payload)
{
    LPS_NOTIFY_CONFLICT_PAYLOAD *lps_conflict_paylod     = NULL;
    STATUS                       status                  = STATUS_CONTINUE;
    XDEL_MODE                    deletion_mode           = E_XDEL_MODE_LAST;
    XULONG                       conflict_reason         = XTV_CONFLICT_REASON_UNKNOWN;
    USHORT                       time_out                = 0;
    XNOTIFY_TYPE                 notify_type             = 0;
    XRCM_CONFLICT_HANDLE         conflict_handle         = 0;
    XRCM_CONFLICT_TYPE           conflict_type           = E_XRCM_TYPE_UNDEF;
    XTV_CONFLICT_TYPE            eng_conflict_type       = XTV_CONFLICT_TYPE_NONE;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    if (NULL == payload)
    {
        EPGE_ERROR_DBG(("NULL payload \n"));
        return status;
    }
    lps_conflict_paylod = (LPS_NOTIFY_CONFLICT_PAYLOAD *)payload;
    conflict_handle     = lps_conflict_paylod->conflict_handle;
    notify_type         = (XNOTIFY_TYPE)lps_conflict_paylod->notify_type;
    conflict_type       = lps_conflict_paylod->conflict_type;
    conflict_reason     = lps_conflict_paylod->conflict_reason;
    EPGE_DBG((" Got Immediate conflict Notification: %ld ",notify_type));

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if(EMS_RunLevelState_IsRunning())
    {
        ems_msg.msg_class = E_EMS_SRV_CLASS_CONFLICT_MONITOR;
        ems_msg.info.conflict_data.conflict_handle = lps_conflict_paylod->conflict_handle;
        ems_msg.info.conflict_data.notify_type = (EMS_NOTIFY_TYPE)lps_conflict_paylod->notify_type;
        ems_msg.info.conflict_data.conflict_type = lps_conflict_paylod->conflict_type;
        ems_msg.info.conflict_data.conflict_reason = lps_conflict_paylod->conflict_reason;
        EMS_MONITOR_SendMessage(&ems_msg);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    if(notify_type == E_XRCM_NOTIFY_CONFLICT_OPENED)
    {
        if(conflict_type == E_XRCM_TYPE_TUNER_IMMEDIATE)
        {
            EPGE_DBG((" Got Tuner IMMediate conflict Notification"));
            if(conflict_reason != XTV_CONFLICT_REASON_LIVE_TUNING)
            {
                conflict_reason = XTV_CONFLICT_REASON_RECORD_STARTING;
            }

            f_tuner_imm_conf_info.conflict_handle = conflict_handle;
            f_tuner_imm_conf_info.conflict_reason = conflict_reason;
            if (ENGAPIStatesGetApplicationType() != A_ITV)
            {
                if(notifyXTVConflictEventStatusChange != NULL)
                {
                    EPGE_DBG((" Notifying Tuner Immediate conflict Notification conflict_handle = %ld, conflict_reason = %ld",  \
                                conflict_handle,conflict_reason));
                    notifyXTVConflictEventStatusChange(E_XRCM_NOTIFY_CONFLICT_OPENED,conflict_handle,XTV_CONFLICT_TUNER_IMMEDIATE,conflict_reason);
                }
                else
                {
                    time_out = CLIENT_GetTunerConflictTimeout();
                    StartConflictTimer(conflict_type,&f_tuner_imm_conf_info.timer, time_out);
                }
            }
            else
            {
                EPGE_DBG(("XTVRCM_ConflictHandler: Exiting the ITV App "));
                f_tuner_imm_conf_info.is_conflict_on_itv_exit = XTRUE;
                /* ITV is running, exit it and reload EPG */
                ENGAPIAppStateSetLastITVExitEvent(event);
                ApplicationExitInteractive();
            }
        }
        else if( (conflict_type == E_XRCM_TYPE_DISK_IMMEDIATE) ||
            (conflict_type == E_XRCM_TYPE_DISK_SAVE) )
        {
            EPGE_DBG((" Got Disk IMMediate conflict Notification"));
            f_disk_imm_conf_info.conflict_handle = conflict_handle;

            if (ENGAPIStatesGetApplicationType() != A_ITV)
            {
                /* Post the message to the application through Listner */
                if(notifyXTVConflictEventStatusChange != NULL)
                {
                    if(conflict_type == E_XRCM_TYPE_DISK_IMMEDIATE)
                    {
                        eng_conflict_type = XTV_CONFLICT_DISK_IMMEDIATE;
                    }
                    else if (conflict_type == E_XRCM_TYPE_DISK_SAVE)
                    {
                        eng_conflict_type = XTV_CONFLICT_DISK_SAVE;
                    }
                    EPGE_DBG((" Notifying Disk Immediate conflict Notification conflict_handle = %ld ",conflict_handle));
                    notifyXTVConflictEventStatusChange(E_XRCM_NOTIFY_CONFLICT_OPENED,conflict_handle,eng_conflict_type,0);
                }
                else
                {
                    XTVCONTROL_GetDeletionMode(&deletion_mode);
                    EPGE_DBG((" Current deletion mode = %ld",deletion_mode));
                    switch(deletion_mode)
                    {
                    case E_XDEL_MODE_WARN:
                        time_out = CLIENT_GetDiskConflictWarningModeTimeout();
                        break;
                    case E_XDEL_MODE_MANUAL:
                    case E_XDEL_MODE_AUTO:
                        time_out = CLIENT_GetDiskConflictManualModeTimeout();
                        break;
                    default:
                        EPGE_ERROR_DBG(("Unknown Type deletion_mode = %ul\n",deletion_mode));
                        break;
                    }

                    StartConflictTimer(conflict_type,&f_disk_imm_conf_info.timer,time_out);
                }
            }
            else
            {
                EPGE_DBG(("XTVRCM_ConflictHandler: Exiting the ITV App "));
                f_disk_imm_conf_info.is_conflict_on_itv_exit = XTRUE;
                /* ITV is running, exit it and reload EPG */
                ENGAPIAppStateSetLastITVExitEvent(event);
                ApplicationExitInteractive();
            }
        }
        status = OK;
    } /* END notify_type == CONFLICT_OPENED */
    else if(notify_type == E_XRCM_NOTIFY_CONFLICT_RESOLVED)
    {
        if (notifyXTVConflictEventStatusChange != NULL)
        {
            notifyXTVConflictEventStatusChange(E_XRCM_NOTIFY_CONFLICT_RESOLVED,
                conflict_handle, conflict_type, 0);
        }
        ClearConflictInfo(conflict_handle);
        EPGE_DBG(("XTVRCM_ConflictHandler: Clear the conflict information"));
        status = OK;
    }

    return status;
}


void XTVRCM_SetConflictLiveInfo(_in_ LOCATOR *service_locator,
    _in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ CONTEXT_ID context_id)
{
    BOOKING_MODULE_LOCK;
    EPGE_ENTRY_DBG((" XTVRCM_SetConflictLiveInfo "));
    if(service_locator != NULL)
    {
        LPS_API_XRCMSetConflictLiveInfo(service_locator, conflict_handle, context_id);
    }
    EPGE_EXIT_DBG((" XTVRCM_SetConflictLiveInfo "));
    BOOKING_MODULE_UNLOCK;
    return;
}

STATUS XTVRCM_SelfNotifyTunerImmediateConflict(XRCM_CONFLICT_HANDLE  conflict_handle)
{
    LPS_XTV_NOTIFY_PARAMS notify_payload = {0};
    XNOTIFY_PAYLOAD *conflict_payload    = NULL;

    notify_payload.notification_source = NOTIFICATION_SOURCE_XCONFLICT;
    conflict_payload = &notify_payload.payload.conflict_payload.xtv_payload;
    notify_payload.payload.conflict_payload.conflict_type = E_XRCM_TYPE_TUNER_IMMEDIATE;
    conflict_payload->identifier = conflict_handle;
    conflict_payload->reason = E_XRCM_NOTIFY_CONFLICT_OPENED;
    conflict_payload->result.unsigned_short_val[1] = XTV_CONFLICT_REASON_LIVE_TUNING;
    notify_payload.handlerFunc = XTVRCM_HandleLiveConflict ;

    return APISendSelfEvent(AP_EV_XCONFLICT_NOTIFY, &notify_payload, sizeof(LPS_XTV_NOTIFY_PARAMS));
}

/* Function to change the payload to new LPS processed payload for Live conflict handling. */
STATUS XTVRCM_HandleLiveConflict(void* payload, BOOLEAN is_propagate)
{
    LPS_XTV_NOTIFY_PARAMS *lps_xtv_payload = NULL;
    LPS_XRCM_NOTIFICATION_PAYLOAD *lps_xrcm_notify_payload = NULL;
    LPS_NOTIFY_CONFLICT_PAYLOAD lps_notify_conflict_paylod = { 0 };
    STATUS status = ERROR;

    lps_xtv_payload = (LPS_XTV_NOTIFY_PARAMS *)payload;
    lps_xrcm_notify_payload = (LPS_XRCM_NOTIFICATION_PAYLOAD *)(&(lps_xtv_payload->payload.conflict_payload));

    lps_notify_conflict_paylod.conflict_type = E_XRCM_TYPE_TUNER_IMMEDIATE;
    lps_notify_conflict_paylod.conflict_handle = lps_xrcm_notify_payload->xtv_payload.identifier;
    lps_notify_conflict_paylod.notify_type = E_XRCM_NOTIFY_CONFLICT_OPENED;
    lps_notify_conflict_paylod.conflict_reason = XTV_CONFLICT_REASON_LIVE_TUNING;

    status = XTVRCM_ConflictHandler (AP_EV_XCONFLICT_NOTIFY, (void*)&lps_notify_conflict_paylod);

    return status;
}

/****************************Static Functions *************************************/
static XBOOL
    IsEqualConflictEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ XRCM_SESSION_HANDLE session_handle,
        _in_ XLONG app_query_type)
    {
        XBOOL       is_equal    = XFALSE;

        if(f_xtv_conflict_evt_list.valid_xtv_evt_list == TRUE)
        {
            if(conflict_handle == f_xtv_conflict_evt_list.conflict_handle)
            {
                if(app_query_type == f_xtv_conflict_evt_list.query_type)
                {
                    is_equal = XTRUE;
                }
            }
        }
        return is_equal;
    }

/* Auto resolve the Disk conflict by deleting the events from disk */
static void
    ResolveDiskImmediateConflict (_in_ XRCM_CONFLICT_HANDLE conflict_handle,_in_ RESOLUTION_TYPE resolution_type)
    {
        XSTATUS             status          = XSTATUS_ERROR;
        XRCM_SESSION_HANDLE session_handle  = XRCM_SESSION_HANDLE_ILLEGAL;
        XTV_EVENT_LIST      conflict_list   = {0};
        LOCATOR             xtv_event_locator = {0};
        XUSHORT             rcm_index           = 0;
        XBOOL               is_resolved     = XFALSE;
        QUERY_TYPE          query_type      = QUERY_TYPE_NONE;

        if(resolution_type == RESOLUTION_TYPE_STOP)
        {
            query_type = QUERY_TYPE_INITIATING_JOBS;
        }
        else
        {
            query_type = QUERY_TYPE_DISK_RECORDED_SUFFICIENT_SET;
        }

        status = ENGAPIXtvRcmOpenConflictSession(conflict_handle,&session_handle);

        if(status == XSTATUS_OK)
        {
            status = ENGAPIXtvRcmGetConflictXtvEventListCache(conflict_handle,session_handle,
                        query_type,&conflict_list);
        }
        else
        {
            EPGE_ERROR_DBG(("ResolveDiskImmediateConflict: Failed to open Conflict Session"));
        }

        if(status == XSTATUS_OK)
        {
            xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            for(rcm_index = 0; rcm_index < conflict_list.xtv_event_id_list_size ; rcm_index++)
            {
                xtv_event_locator.loc.xtv_prog_id = conflict_list.xtv_event_id_list[rcm_index];
                status = LPS_API_XRCMAddItemToResolution(conflict_handle, session_handle,
                                    &xtv_event_locator);
            }
        }

        if(status == XSTATUS_OK)
        {
            ENGAPIXtvRcmCommitResolution(conflict_handle,session_handle,XFALSE,&is_resolved);
            ENGAPIXtvRcmCloseConflictSession(conflict_handle,session_handle);
            ENGAPIXtvRcmReleaseConflict(conflict_handle);
        }

        ENGAPIXtvRcmDestoryConflictEventList(conflict_handle,session_handle,query_type);
        return;
    }


/* Timer Functions */
static STATUS
    StartConflictTimer(_in_ XRCM_CONFLICT_TYPE conflict_type, _in_ TIMEUTIL_TIMER *timer, _in_ USHORT time_out)
    {
        /*Clear the existing time before starting the new one */
        TIMEUTIL_ClearTimer(timer);

        if ( (conflict_type == E_XRCM_TYPE_DISK_IMMEDIATE) ||
            (conflict_type == E_XRCM_TYPE_DISK_SAVE) )
        {
            timer->timer_proc = DiskConflictTimerProc;
        }
        else
        {
            timer->timer_proc = TunerConflictTimerProc;
        }
        timer->delay = (ULONG)time_out;
        TIMEUTIL_SetTimer(timer);

        return(OK);
    }

/* Timeout of the Disk conflict */
static STATUS
    DiskConflictTimerProc (_in_ TIMEUTIL_TIMER *timer)
    {
        XDEL_MODE       del_mode        = E_XDEL_MODE_LAST;
        XSTATUS         status          = XSTATUS_ERROR;

        status = XSETUP_GetDeletionMode(&del_mode);
        EPGE_DBG((" Current deletion mode = %ld",del_mode));
        if(status == XSTATUS_OK)
        {
            if(del_mode == E_XDEL_MODE_WARN)
            {
                ResolveDiskImmediateConflict(f_disk_imm_conf_info.conflict_handle,RESOLUTION_TYPE_DELETE);
            }
            else if(del_mode == E_XDEL_MODE_MANUAL)
            {
                ResolveDiskImmediateConflict(f_disk_imm_conf_info.conflict_handle,RESOLUTION_TYPE_STOP);
            }
            TIMEUTIL_ClearTimer(&f_disk_imm_conf_info.timer);
        }
        else
        {
            EPGE_ERROR_DBG(("DiskConflictTimerProc: Failed to get Deletion mode"));
        }

        f_disk_imm_conf_info.conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

        return(OK);
    }

static STATUS
    TunerConflictTimerProc (_in_ TIMEUTIL_TIMER *timer)
    {
        /* XRCM_SESSION_HANDLE     session_handle  = XRCM_SESSION_HANDLE_ILLEGAL; */

        if(f_tuner_imm_conf_info.conflict_reason != XTV_CONFLICT_REASON_LIVE_TUNING)
        {
            /* TBD:
            ENGAPIXtvRcmOpenConflictSession(f_tuner_imm_conf_info.conflict_handle, &session_handle);
            */
        }

        ENGAPIXtvRcmReleaseConflict(f_tuner_imm_conf_info.conflict_handle);

        f_tuner_imm_conf_info.conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
        f_tuner_imm_conf_info.conflict_reason = XTV_CONFLICT_REASON_UNKNOWN;

        return (OK);
    }

static void
    ClearConflictInfo(_in_ XULONG conflict_handle)
    {
        EPGE_DBG(("ClearConflictInfo:Clear the conflict Information "));

        if(f_tuner_imm_conf_info.conflict_handle == conflict_handle)
        {
            TIMEUTIL_ClearTimer(&f_tuner_imm_conf_info.timer);
            memset(&f_tuner_imm_conf_info, 0, sizeof(CONFLICT_INFO));
        }
        else if(f_disk_imm_conf_info.conflict_handle == conflict_handle)
        {
            TIMEUTIL_ClearTimer(&f_disk_imm_conf_info.timer);
            memset(&f_disk_imm_conf_info, 0, sizeof(CONFLICT_INFO));
        }
    }

#ifdef FEATURE_AMS
static STATUS AMSAddItemInResolutionList(XPROGRAM_ID xtv_prog_id)
{
    STATUS status   = ERROR;
    UBYTE   idx     = 0;

    for (; idx < MAX_EVENTS_RESOLVED_PER_CONFLICT; idx++)
    {
        if (f_rcm_data.xprog_id[idx] == XPROGRAM_ID_ILLEGAL)
        {
            f_rcm_data.xprog_id[idx] = xtv_prog_id;
            status = OK;
            break;
        }
    }
    return status;
}

static void AMSRemoveItemFromResolutionList(XPROGRAM_ID xtv_prog_id)
{
    UBYTE   idx                                             = 0;
    UBYTE   new_list_idx                                    = 0;
    XPROGRAM_ID xprog_id[MAX_EVENTS_RESOLVED_PER_CONFLICT]  = {XPROGRAM_ID_ILLEGAL};

    for (; idx < MAX_EVENTS_RESOLVED_PER_CONFLICT; idx++)
    {
        if (f_rcm_data.xprog_id[idx] == XPROGRAM_ID_ILLEGAL)
        {
            break;
        }
        else if (f_rcm_data.xprog_id[idx] != xtv_prog_id)
        {
            xprog_id[new_list_idx] = f_rcm_data.xprog_id[idx];
            new_list_idx++;
        }
    }
    memcpy(f_rcm_data.xprog_id, xprog_id, sizeof(XPROGRAM_ID) * MAX_EVENTS_RESOLVED_PER_CONFLICT);
}

static void AMSFetchEventIdAndChannelNumber(void)
{
    XSTATUS         xstatus             = XSTATUS_ERROR;
    LOCATOR         xtv_event_locator   = {0};
    UBYTE           idx                 = 0;

    for (; ((idx < MAX_EVENTS_RESOLVED_PER_CONFLICT) &&
                (f_rcm_data.xprog_id[idx] != XPROGRAM_ID_ILLEGAL)); idx++)
    {
        xtv_event_locator.loc.xtv_prog_id = f_rcm_data.xprog_id[idx];

        if (f_rcm_data.booking_type == XTV_BOOKING_TYPE_UNKNOWN)
        {
            xstatus = LPS_API_GetXTVEventBookingType(&xtv_event_locator,(XTV_BOOKING_TYPE*)&(f_rcm_data.booking_type));
        }
        xstatus |= LPS_API_GetXTVEventServiceChannelNumber(&xtv_event_locator, &f_rcm_data.ch_num[idx]);
        xstatus |= LPS_API_GetEventIdFromProgId(xtv_event_locator.loc.xtv_prog_id, &f_rcm_data.event_id[idx]);

        EPGE_DBG(("AMSFetchEventIdAndChannelNumber: status[%d] for xprog id[%d] => ch_num[%d]\
            event_id[%d]", xstatus, f_rcm_data.xprog_id[idx], f_rcm_data.ch_num[idx],
            f_rcm_data.event_id[idx]));
    }
}

static void AMSLogConflictData(void)
{
    UBYTE idx   = 0;

    for (; ((idx < MAX_EVENTS_RESOLVED_PER_CONFLICT) &&
                (f_rcm_data.xprog_id[idx] != XPROGRAM_ID_ILLEGAL)); idx++)
    {
        XTVEIM_LogBookingEvent(f_rcm_data.event_id[idx], f_rcm_data.booking_type,
                                    AMS_ACTION_ID_DELETED, f_rcm_data.ch_num[idx]);
    }
}

static void AMSClearConflictList(void)
{
    UBYTE idx   = 0;

    for (; idx < MAX_EVENTS_RESOLVED_PER_CONFLICT; idx++)
    {
        f_rcm_data.xprog_id[idx] = XPROGRAM_ID_ILLEGAL;
        f_rcm_data.event_id[idx] =  0;
        f_rcm_data.ch_num[idx] = ILLEGAL_CHANNEL_NUMBER;
    }
    f_rcm_data.conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    f_rcm_data.session_handle = XRCM_SESSION_HANDLE_ILLEGAL;
    f_rcm_data.booking_type = XTV_BOOKING_TYPE_UNKNOWN;
}

#endif

