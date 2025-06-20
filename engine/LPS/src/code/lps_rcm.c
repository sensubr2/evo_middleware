/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_rcm.c
 *  \brief LPS RESOURCE CONFLICT MANAGEMENT
 *
 *  This module is responsible for managing the conflicts when doing the booking
 *  by the clients
 *
 *  \see lpsapi_xctlgser.h
 *  \see lps_xctlgser.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <string.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xsignup.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

#include "xwrap_rcm.h"
#include "lpsapi_init.h"
#include "lpsapi_common.h"
#include "lpsapi_event.h"
#include "lpsapi_book.h"
#include "lpsapi_xsetup.h"
#include "lpsapi_signup.h"
#include "lpsapi_list.h"
#include "lpsapi_rcm.h"

#include "lps_util.h"
#include "lps_init.h"
#include "lps_event.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "lps_dp_xctlgser.h"
#else
#include "lps_xctlgser.h"
#endif /* FEATURE_PPVR_SUPPORT */
#include "lps_rcm.h"
#include "lps_debug.h"
#include "lps_config.h"

#include "dvr_rcm.h"

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/


/*******************************************************************************
 *                            Typedef enumerations                             *
 ***************************************************************************** */

/* This enum is required for resetting the conflict list.
  * RESET_TYPE_ALL - Reset the conflict list completely.
  * RESET_TYPE_SPECIFIC_EVENT -Reset the specific event with the matching program id.
  */
typedef enum _RESET_TYPE
{
    RESET_TYPE_NONE                  = 0,
    RESET_TYPE_ALL                   = 1,
    RESET_TYPE_SPECIFIC_EVENT        = 2
}RESET_TYPE;

/*******************************************************************************
 *                            Typedef Structures                               *
 ***************************************************************************** */

typedef struct _LIVE_CONFLICT_INFO
{
    LOCATOR service_loc;
    ULONG conflict_handle;
    CONTEXT_ID context_id;
    BOOLEAN is_valid;
}LIVE_CONFLICT_INFO;

typedef struct _CONFLICT_RESOLUTION_LIST
{
    ULONG       xprog_id[XTVRCM_MAX_CONFLICTING_ITEMS];
    ULONG       conflict_handle;
    USHORT      list_size;
}CONFLICT_RESOLUTION_LIST;

typedef struct _LIVE_JOB_INFO
{
    XRCM_JOB_HANDLE job_handle;
} LIVE_JOB_INFO;
/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/
static LIVE_CONFLICT_INFO f_live_conflict_info = {{0}};

/* This structure stores the xprog_id's which were added during the reminder
conflict pop-up. */
static CONFLICT_RESOLUTION_LIST f_cancelled_rem_list;

static LIVE_JOB_INFO f_live_job_info[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{0}};

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/
static XSTATUS GetConflictEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XRCM_QUERY_TYPE xtv_query_type,
    _out_ XTV_EVENT_LIST *conflict_list, _in_ XUSHORT max_list_size);

static BOOLEAN IsEventInList(_in_ XTV_EVENT_LIST *conflict_list,
    _in_ XPROGRAM_ID program_id);

static XSTATUS PopulateList(_in_ XRCM_JOB_SET *job_sets,
    _out_ XTV_EVENT_LIST *conflict_list, _in_ XUSHORT max_list_size);

static XSTATUS AddLiveJobToList(_out_ XTV_EVENT_LIST *conflict_list);

static XSTATUS GetJobsSharingWithLive(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XRCM_JOB_SET job_sets,
    _out_ XTV_EVENT_LIST *conflict_list, _in_ XUSHORT max_list_size);

static XSTATUS GetJobs(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XRCM_QUERY_TYPE xtv_query_type,
    XRCM_QUERY_PARAMETERS *query_params, _out_ XRCM_JOB_SET *job_sets);

static void ClearLiveJobHandleList(void);

static void ResetReminderConflictList(RESET_TYPE reset_type, ULONG xtv_prog_id);

static XSTATUS UpdateRemindersInRemindList(void);

static XSTATUS AddRemindersInConflictList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ LOCATOR *xtv_event_locator);

static void getXTVQueryTypeFromAppQueryType(_in_ QUERY_TYPE query_type,
    _out_ XRCM_QUERY_TYPE *xtv_query_type);

/*******************************************************************************
 *                  Public Function Definitions                                *
 ******************************************************************************/
/* Get conflict list from given conflict type */
XSTATUS LPS_API_XRCMGetConflictXtvEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XULONG app_query_type,
    _out_ XTV_EVENT_LIST *conflict_list)
{
    XSTATUS status = XSTATUS_ERROR;
    XRCM_QUERY_TYPE xtv_query_type = 0;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;

    E_XRCM_DISK_CONF_MODE disk_conf_mode = E_XRCM_DISK_CONF_MODE_UNDEF;
    XDEL_MODE deletion_mode = E_XDEL_MODE_LAST;
    XBOOL list_conflicting_jobs = XTRUE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictXtvEventListCache", "Entry"));

	if ( (XRCM_CONFLICT_HANDLE_ILLEGAL == conflict_handle) ||
		( conflict_list == NULL) || (conflict_list->xtv_event_id_list == NULL) )
	{
		return status;
	}

    LPS_MUTEX_LOCK;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictXtvEventListCache ",
        "conflict_handle %ld,session_handle = %ld, app_query_type = %d",
        conflict_handle,session_handle,app_query_type));

        XSETUP_GetDeletionMode(&deletion_mode);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMGetConflictXtvEventList :",
            "Current deletion mode = %ld", deletion_mode));

        if(deletion_mode == E_XDEL_MODE_WARN)
        {
            status = LPS_API_GetXTVClientID(&lps_xtv_client_id);

            if (XSTATUS_OK == status)
            {
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XRCMGetConflictXtvEventList :",
                    "RCM Get Disk conflict mode for conflict handle = %ld",
                    conflict_handle));

                status = XWRAP_RCM_GetDiskConflictMode(conflict_handle,
                            lps_xtv_client_id, &disk_conf_mode);

                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XRCMGetConflictXtvEventList :",
                    " RCM Disk conflict mode = %ld & status = %d",
                    disk_conf_mode, status));

                list_conflicting_jobs =
                    !(status == XSTATUS_OK && disk_conf_mode == E_XRCM_DISK_CONF_MODE_SUGGESTION);
            }
        }

    if(list_conflicting_jobs == XTRUE)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            " LPS_API_XRCMGetConflictXtvEventListCache ", "querying for conflict list"));

        getXTVQueryTypeFromAppQueryType(app_query_type,&xtv_query_type);
        status = GetConflictEventList(conflict_handle, session_handle, xtv_query_type,
                    conflict_list, XTVRCM_MAX_CONFLICTING_ITEMS);

        if(app_query_type == QUERY_TYPE_MONITORING_AFFECTING)
        {
            status = GetConflictEventList(conflict_handle,session_handle,
                E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE, conflict_list,
                XTVRCM_MAX_CONFLICTING_ITEMS);

            if (XSTATUS_OK == status)
            {
                status = GetConflictEventList(conflict_handle,session_handle,
                    E_XRCM_QUERY_TYPE_MONITORING_MONITORED, conflict_list,
                    XTVRCM_MAX_CONFLICTING_ITEMS);
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictXtvEventListCache ",
        "returns conf event list size = %d status = %d", \
        conflict_list->xtv_event_id_list_size, status));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictXtvEventListCache", "Exit"));

    return status;
}

XSTATUS LPS_API_XRCMGetConflictHandle(_in_ LOCATOR *locator,
    _in_ XRCM_CONFLICT_TYPE conflict_type,
    _in_ XQUOTA_ID partition_type,
    _out_ XRCM_CONFLICT_HANDLE *conflict_handle, _out_ XBOOL *is_conflict_exists)
{
    XRCM_CONFLICT_PARAMS_HANDLE param_handle = XRCM_CONFLICT_PARAMS_HANDLE_ILLEGAL;
    XRCM_STRATEGY_VAL conflict_strategy = E_XRCM_STRATEGY_VAL_UNDEF;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictHandle", "Entry"));
    LPS_MUTEX_LOCK;

    if((NULL != locator) && (NULL != conflict_handle) && (NULL != is_conflict_exists))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMGetConflictHandle"," prog id %ld,conflict_type = %ld",
            locator->loc.xtv_prog_id,conflict_type));

        xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);

        if(XSTATUS_OK == xstatus)
        {
            xstatus = XWRAP_RCM_CreateConflictParams(&param_handle);
        }

        if(xstatus == XSTATUS_OK)
        {
            if(conflict_type == XTV_CONFLICT_TUNER_PREDICTED)
            {
                conflict_strategy = E_XRCM_STRATEGY_VAL_OVERLAPPING_REMINDERS;
            }
            else if(conflict_type == XTV_CONFLICT_STARTTIME_REMIDERS)
            {
                conflict_type = XTV_CONFLICT_TUNER_PREDICTED;
                conflict_strategy = E_XRCM_STRATEGY_VAL_SAME_START_TIME_REMINDERS;
            }
            else if (conflict_type == XTV_CONFLICT_DISK_SAVE)
            {
                conflict_type = E_XRCM_TYPE_DISK_SAVE;
            }

            xstatus = XWRAP_RCM_SetConflictType(param_handle, conflict_type);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPS_API_XRCMGetConflictHandle",
                " XRCM_SetConflictType = %ld",conflict_type));
            xstatus |= XWRAP_RCM_SetProgramId(param_handle, locator->loc.xtv_prog_id);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                " XRCM_SetProgramId ", "id= %ld",locator->loc.xtv_prog_id));

            if(conflict_strategy != E_XRCM_STRATEGY_VAL_UNDEF)
            {
                xstatus |= XWRAP_RCM_SetConflictStrategy(param_handle,conflict_strategy);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "XRCM_SetConflictStrategy ", "with = %ld",conflict_strategy));
            }

            if (conflict_type == E_XRCM_TYPE_DISK_SAVE)
            {
                XWRAP_RCM_SetTargetQuota(param_handle, partition_type);
            }

            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_RCM_GetConflictHandle(param_handle, lps_xtv_client_id,
                                conflict_handle,is_conflict_exists);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XRCMGetConflictHandle ", "check conflict for "
                    "prog id %ld, is_exists = %d, conflict_handle = %ld",
                    locator->loc.xtv_prog_id, *is_conflict_exists, *conflict_handle));
            }
            XWRAP_RCM_ReleaseConflictParams(param_handle);
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "LPS_API_XRCMGetConflictHandle: ",
                "Failed to Create Conflict ParamsHandler"));
        }
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictHandle ", "xstatus = %d",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictHandle", "Exit"));

    return xstatus;
}

/* Check for the conflict type based on the application conflict type mask &
 * return the conflict exists mask */
XSTATUS LPS_API_XRCMCheckConflict (_in_ LOCATOR *locator,
    _in_ LONG app_conf_type_mask, _out_ ULONG *conflict_type_mask)
{
    XSTATUS                 xstatus                 = XSTATUS_ERROR;
    ULONG                   conflict_mask           = 0;
    XBOOL                   check_conflict          = XFALSE;
    XRCM_CONFLICT_HANDLE    conflict_handle         = XRCM_CONFLICT_HANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMCheckConflict", "Entry"));
    LPS_MUTEX_LOCK;

    if(locator != NULL && (locator->loc).xtv_prog_id != XPROGRAM_ID_ILLEGAL)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMCheckConflict ", "prog id %ld,app_conf_type_mask = %ld",
            locator->loc.xtv_prog_id,app_conf_type_mask));

        if ((app_conf_type_mask & CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK) ==
             CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK)
        {
            xstatus = LPS_API_XRCMGetConflictHandle(locator,
                        (XRCM_CONFLICT_TYPE)XTV_CONFLICT_TUNER_PREDICTED,
                        XQUOTA_ID_USER, &conflict_handle, &check_conflict);

            if(xstatus == XSTATUS_OK && check_conflict == XTRUE)
            {
                conflict_mask = CONFLICT_TYPE_TUNER_PREDICTED_BOOKING_MASK;
                LPS_API_XRCMReleaseConflict(conflict_handle);
            }
        }

        if ((app_conf_type_mask & CONFLICT_TYPE_STARTTIME_REMIDERS_MASK) ==
             CONFLICT_TYPE_STARTTIME_REMIDERS_MASK)
        {
            xstatus = LPS_API_XRCMGetConflictHandle(locator,
                        (XRCM_CONFLICT_TYPE)XTV_CONFLICT_STARTTIME_REMIDERS,
                        XQUOTA_ID_USER, &conflict_handle, &check_conflict);
            if(xstatus == XSTATUS_OK && check_conflict == XTRUE)
            {
                conflict_mask |= CONFLICT_TYPE_STARTTIME_REMIDERS_MASK;
                LPS_API_XRCMReleaseConflict(conflict_handle);
            }
        }

        if ((app_conf_type_mask & CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK) ==
            CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK)
        {
            xstatus = LPS_API_XRCMGetConflictHandle(locator,
                        (XRCM_CONFLICT_TYPE)XTV_CONFLICT_DISK_PREDICTED,
                        XQUOTA_ID_USER, &conflict_handle, &check_conflict);
            if(xstatus == XSTATUS_OK && check_conflict == XTRUE)
            {
                conflict_mask |= CONFLICT_TYPE_DISK_PREDICTED_BOOKING_MASK;
                LPS_API_XRCMReleaseConflict(conflict_handle);
            }
        }

        *conflict_type_mask = conflict_mask;
        xstatus = XSTATUS_OK;
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMCheckConflict :", "conflict_type_mask = %ld",*conflict_type_mask));
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XRCMCheckConflict ", "xstatus = %d",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMCheckConflict", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMIsResolved(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _out_ XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMIsResolved", "Entry"));
    LPS_MUTEX_LOCK;

    if((conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL) && (is_resolved != NULL))
    {
        xstatus = XWRAP_RCM_IsResolved(conflict_handle,is_resolved);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMIsResolved: ", "for conflict_handle = %ld is_resolved = "
            "%ld xstatus = %d", conflict_handle, *is_resolved,xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMIsResolved", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMCheckTunerImmediateConflict(_in_ XLOCATOR *src_locator,
    _in_ XLOCATOR *destination_locator, _out_ XRCM_CONFLICT_HANDLE *conflict_handle,
    _out_ XBOOL *conflict_exists)
{
    XRCM_CONFLICT_PARAMS_HANDLE param_handle = XRCM_CONFLICT_PARAMS_HANDLE_ILLEGAL;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMCheckTunerImmediateConflict", "Entry"));
    LPS_MUTEX_LOCK;

    if(src_locator != NULL && destination_locator != NULL)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMCheckTunerImmediateConflict",": with src locator evt id= %d "
            "service id = %d, network id = %d & transportstream id = %d ",
            src_locator->type.event.event_id, src_locator->type.event.service_id,
            src_locator->type.event.original_network_id,
            src_locator->type.event.transport_stream_id));

        xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);

        if(XSTATUS_OK == xstatus)
        {
            xstatus = XWRAP_RCM_CreateConflictParams(&param_handle);
        }
        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_RCM_SetConflictType(param_handle, E_XRCM_TYPE_TUNER_IMMEDIATE);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "XRCM_SetConflictType: ", "return xstatus = %d",xstatus));

            xstatus |= XWRAP_RCM_SetLiveSource(param_handle, src_locator);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "XRCM_SetLiveSource: ", "return xstatus = %d",xstatus));

            xstatus |= XWRAP_RCM_SetLiveDestination(param_handle, destination_locator);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "XRCM_SetLiveDestination: ", "return xstatus = %d",xstatus));

            xstatus |= XWRAP_RCM_SetLiveStrategy(param_handle,
                            F_XPVR_LIVE_STRATEGY_MONITOR);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "XRCM_SetLiveStrategy: ", "return xstatus = %d",xstatus));

            xstatus |= XWRAP_RCM_SetLivePriority(param_handle,
                        CLIENT_GetLivePriority());
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "XRCM_SetLivePriority: ", "return xstatus = %d",xstatus));

            xstatus |= XWRAP_RCM_SetConflictStrategy(param_handle,
                        E_XRCM_STRATEGY_VAL_DONT_CHECK_AHEAD);
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "XRCM_SetConflictStrategy: ", "return xstatus = %d",xstatus));

            if(xstatus == XSTATUS_OK)
            {
                xstatus = XWRAP_RCM_GetConflictHandle(param_handle,lps_xtv_client_id,
                            conflict_handle,conflict_exists);
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "LPS_API_XRCMCheckTunerImmediateConflict: ",
                    "Get Conflict handle = %ld, xstatus = %d",conflict_handle, xstatus));
            }
            XWRAP_RCM_ReleaseConflictParams(param_handle);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "XTVRCM_CheckTunerImmediateConflict: ", "return xstatus = %d",xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMCheckTunerImmediateConflict", "Exit"));

    return xstatus;
}

void LPS_API_XRCMClearConflictInfo(_in_ XULONG conflict_handle,_in_ LONG app_conf_type)
{
    return;
}

void LPS_API_XRCMSetConflictLiveInfo(_in_ LOCATOR *service_locator,
    _in_ XRCM_CONFLICT_HANDLE conflict_handle, _in_ CONTEXT_ID context_id)
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMSetConflictLiveInfo ", "Entry"));
    LPS_MUTEX_LOCK;

    if(service_locator != NULL)
    {
        f_live_conflict_info.is_valid = TRUE;
        f_live_conflict_info.service_loc = *service_locator;
        f_live_conflict_info.conflict_handle = conflict_handle;
        f_live_conflict_info.context_id = context_id;

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMSetConflictLiveInfo: ",
            "Live service Locator service id = [%d] transport id = [%d] "
            "Network id = [%d] Conflict Handle =[%ld] context_id : [%d]",
            service_locator->loc.srv_ref.service_id,
            service_locator->loc.srv_ref.transport_stream_id,
            service_locator->loc.srv_ref.original_network_id,
            conflict_handle, context_id));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMSetConflictLiveInfo ", "Exit"));
}

/* Gets the current live locator involved in the conflict */
XSTATUS LPS_API_XRCMGetConflictLiveLocator(_out_ LOCATOR *service_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictLiveLocator", "Entry"));
    LPS_MUTEX_LOCK;

    if(service_locator != NULL)
    {
        if(f_live_conflict_info.is_valid == TRUE)
        {
           /* If channel change conflict exists , the service to which we are
            * trying to tune will be conflict live locator */
            *service_locator = f_live_conflict_info.service_loc;
            xstatus = XSTATUS_OK;
        }
        else
        {
            xstatus = LPSCONFIG_GetCurrentDecoderServiceLocator(LPSCONFIG_GetPrimaryContextId(),
                        service_locator);
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMGetConflictLiveLocator: ",
            "Live service Locator service id = [%d] transport id = [%d] "
            "Network id = [%d] ", service_locator->loc.srv_ref.service_id,
            service_locator->loc.srv_ref.transport_stream_id,
            service_locator->loc.srv_ref.original_network_id));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictLiveLocator", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMGetConflictLiveLocatorEx(_out_ LOCATOR *service_locator,
    _out_ USHORT *number_of_conflict_live_locators)
{
    LOCATOR current_live_locator = {0};
    USHORT loop_index = 0;
    XLOCATOR xlocator = {{{0}}};
    XDATA xdata = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictLiveLocatorEx", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != service_locator) && (NULL != number_of_conflict_live_locators))
    {
        xdata.data = (XUCHAR *)&xlocator;
        xdata.length = sizeof(XLOCATOR);

        *number_of_conflict_live_locators = 0;

        for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
        {
            if (XRCM_JOB_HANDLE_ILLEGAL == f_live_job_info[loop_index].job_handle)
            {
                continue;
            }

            xstatus = XWRAP_RCM_GetJobPropValue(f_live_job_info[loop_index].job_handle,
                                    XRCM_JOB_PROP_DEST_LOCATOR, &xdata);
            if ((f_live_conflict_info.is_valid == TRUE) &&
                (xlocator.type.context.context_id == f_live_conflict_info.context_id))
            {
                service_locator[*number_of_conflict_live_locators] =
                                                f_live_conflict_info.service_loc;
                (*number_of_conflict_live_locators)++;
            }
            else
            {
                status = LPSCONFIG_GetCurrentDecoderServiceLocator(xlocator.type.context.context_id,
                            &current_live_locator);
                if (OK == status)
                {
                    service_locator[*number_of_conflict_live_locators] = current_live_locator;
                    (*number_of_conflict_live_locators)++;
                    xstatus = XSTATUS_OK;
                }
            }
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictLiveLocatorEx : ", "live locators  :%d, xstatus : %d",
        *number_of_conflict_live_locators, xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMGetConflictLiveLocatorEx", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMReleaseConflict(_in_ XRCM_CONFLICT_HANDLE conflict_handle)
{
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMReleaseConflict", "Entry"));
    LPS_MUTEX_LOCK;

    if(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
    {
        xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);

        if(XSTATUS_OK == xstatus)
        {
            xstatus = XWRAP_RCM_ReleaseConflictHandle(conflict_handle,
                        lps_xtv_client_id);
        }

        if ((xstatus == XSTATUS_OK) &&
            (f_live_conflict_info.conflict_handle == conflict_handle))
        {
            /* The live conflict info will be invalidated/cleared
             * if the corresponding conflict is closed */
            f_live_conflict_info.is_valid = FALSE;
        }

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMReleaseConflict: ",
            "for conflict_handle = %ld  xstatus = %d", conflict_handle,xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMReleaseConflict", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMOpenConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _out_ XRCM_SESSION_HANDLE *session_handle)
{
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMOpenConflictSession", "Entry"));
    LPS_MUTEX_LOCK;

    if((conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL) && (session_handle!=NULL))
    {
        xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);

        if(XSTATUS_OK == xstatus)
        {
            xstatus = XWRAP_RCM_BeginConflictSession(conflict_handle,
                lps_xtv_client_id, session_handle);
        }
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMOpenConflictSession: ",
            "for conflict_handle = %ld session_handle = %ld xstatus = %d",
            conflict_handle, *session_handle, xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " LPS_API_XRCMOpenConflictSession", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMCloseConflictSession(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle)
{
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       " LPS_API_XRCMCloseConflictSession", "Entry"));
    LPS_MUTEX_LOCK;

    if(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL)
    {
        xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);

        if(XSTATUS_OK == xstatus)
        {
            xstatus = XWRAP_RCM_EndConflictSession(conflict_handle,
                        lps_xtv_client_id, session_handle);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XRCMCloseConflictSession: ",
                "for conflict_handle = %ld session_handle = %ld xstatus = %d",
                conflict_handle, session_handle, xstatus));
        }
        /* Clear the complete reminder conflict list. */
        if (f_cancelled_rem_list.conflict_handle == conflict_handle)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XRCMCloseConflictSession: ",
                "Calling ResetReminderConflictList() with ALL."));

            ResetReminderConflictList(RESET_TYPE_ALL, 0);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMCloseConflictSession", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMTestResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _out_ XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMTestResolution", "Entry"));
    LPS_MUTEX_LOCK;

    if((conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL) &&
        (session_handle != XRCM_SESSION_HANDLE_ILLEGAL) &&
        (is_resolved != NULL ))
    {
        xstatus = XWRAP_RCM_TestResolution(conflict_handle,session_handle,is_resolved);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPS_API_XRCMTestResolution: ",
            "for conflict_handle = %ld session_handle = %ld is_resolved = %ld xstatus = %d",
            conflict_handle, session_handle, *is_resolved, xstatus));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMTestResolution", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMResetResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMResetResolution", "Entry"));
    LPS_MUTEX_LOCK;

    if((conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL) &&
        (session_handle != XRCM_SESSION_HANDLE_ILLEGAL))
    {
        xstatus = XWRAP_RCM_ResetResolution(conflict_handle,session_handle);
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMCloseConflictSession: ",
            "for conflict_handle = %ld session_handle = %ld xstatus = %d",
            conflict_handle,session_handle,xstatus));

        /* Reset the reminder conflict list if items are added already. */
        if (f_cancelled_rem_list.conflict_handle == conflict_handle)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XRCMResetResolution: ",
                "Calling ResetReminderConflictList() with ALL."));

            ResetReminderConflictList(RESET_TYPE_ALL, 0);
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " LPS_API_XRCMResetResolution", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XRCMResetJobInResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XRCM_JOB_HANDLE job_handle = XRCM_JOB_HANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
            " LPS_API_XRCMResetJobInResolution", "Entry"));
    LPS_MUTEX_LOCK;

    if(conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL && session_handle != XRCM_SESSION_HANDLE_ILLEGAL
        && xtv_event_locator != NULL && xtv_event_locator->loc.xtv_prog_id != XPROGRAM_ID_ILLEGAL)
    {
        xstatus = XWRAP_RCM_GetRecordJobByProgId(xtv_event_locator->loc.xtv_prog_id,
                    &job_handle);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = XWRAP_RCM_RemoveJobFromResolution(conflict_handle,session_handle,job_handle);

        /* Reset the reminder conflict list if items are added already. */
        if (f_cancelled_rem_list.conflict_handle == conflict_handle)
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPS_API_XRCMResetJobInResolution: ",
                "Calling ResetReminderConflictList() for prog_id %ul.",
                xtv_event_locator->loc.xtv_prog_id));

            ResetReminderConflictList(RESET_TYPE_SPECIFIC_EVENT, xtv_event_locator->loc.xtv_prog_id);
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPS_API_XRCMResetJobInResolution: ",
        "return status = %d",xstatus));

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " LPS_API_XRCMResetJobInResolution", "Exit"));
    return xstatus;
}

XSTATUS LPS_API_XRCMCommitResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XBOOL conflict_resolved,
    _out_ XBOOL *is_resolved)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMCommitResolution", "Entry"));
    LPS_MUTEX_LOCK;

    if((conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL) &&
        (session_handle != XRCM_SESSION_HANDLE_ILLEGAL) &&
        (is_resolved != NULL))
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMCommitResolution: ",
            "for conflict_handle = %ld session_handle = %ld conflict_resolved = %d", \
            conflict_handle,session_handle,conflict_resolved));

        /*
         * ULive00872588 - Mark f_is_delete_notified_to_EPG as not notified
         * to send the notification to EPG. Because some series event might
         * be deleted in XWRAP_RCM_CommitResolution.
         */
        LPSEVENT_ResetDeleteNotifiedToEPGFlag();
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMCommitResolution: ",
            "LPSEVENT_ResetDeleteNotifiedToEPGFlag() as not notified"));

        xstatus = XWRAP_RCM_CommitResolution(conflict_handle,
                    session_handle, conflict_resolved, is_resolved);

        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "LPS_API_XRCMCommitResolution: ", "returns is_resolved = %ld "
            "xstatus = %d", *is_resolved, xstatus));

        if ((*is_resolved == XTRUE) && (f_cancelled_rem_list.conflict_handle == conflict_handle))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XRCMCommitResolution: ", "Updating Reminders conflict list."));
            UpdateRemindersInRemindList();
        }
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "LPS_API_XRCMCommitResolution", "Exit"));

    return xstatus;
}

XSTATUS LPS_API_XRCMAddItemToResolution(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XRCM_JOB_HANDLE job_handle = XRCM_JOB_HANDLE_ILLEGAL;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "LPS_API_XRCMAddItemToResolution", "Entry"));
    LPS_MUTEX_LOCK;

    if ((NULL != xtv_event_locator)&&
        (xtv_event_locator->loc.xtv_prog_id != XPROGRAM_ID_ILLEGAL) &&
        (xtv_event_locator->loc.xtv_prog_id != LIVE_PROGRAM_ID))
    {
        xstatus = XWRAP_RCM_GetRecordJobByProgId(xtv_event_locator->loc.xtv_prog_id,
                    &job_handle);
    }

    if (xstatus == XSTATUS_OK)
    {
        if ((conflict_handle != XRCM_CONFLICT_HANDLE_ILLEGAL) &&
            (session_handle != XRCM_SESSION_HANDLE_ILLEGAL))
        {
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XRCMAddItemToResolution: ",
                "for conflict_handle = %ld session_handle = %ld job_handle = %d",
                conflict_handle, session_handle, job_handle));

            xstatus = XWRAP_RCM_AddJobToResolution(conflict_handle, session_handle,
                        job_handle, XRCM_CANCEL_PARAMS_HANDLE_ILLEGAL);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "LPS_API_XRCMAddItemToResolution: ", "return xstatus = %d", xstatus));

            if (xstatus == XSTATUS_OK)
                AddRemindersInConflictList(conflict_handle, xtv_event_locator);
        }
    }
    else
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPS_API_XRCMAddItemToResolution",
            "Failed to get Job Handler from locator"));
    }

    LPS_MUTEX_UNLOCK;
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        " LPS_API_XRCMAddItemToResolution", "Exit"));

    return xstatus;
}

XSTATUS LPSRCM_Init()
{
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSRCM_Init ", "called "));
    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSRCM_Init: ",
        "f_appeng_xtv_client_id = %ld", lps_xtv_client_id));

#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XWRAP_RCM_RegisterResolver(lps_xtv_client_id,
                        XRCM_RESOLVER_PARAMS_HANDLE_ILLEGAL);
    }
#endif
	LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSRCM_Init: ",
        "return status = %d", xstatus));
    return xstatus;
}

XSTATUS LPSRCM_DeInit(void)
{
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XSTATUS xstatus = XSTATUS_ERROR;

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "LPSRCM_DeInit ", "called "));
    xstatus = LPS_API_GetXTVClientID(&lps_xtv_client_id);

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"LPSRCM_DeInit: ",
        "f_appeng_xtv_client_id = %ld", lps_xtv_client_id));

#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XWRAP_RCM_DeRegisterResolver(lps_xtv_client_id);
    }
    else	
#endif
    {
        xstatus = XSTATUS_OK;
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "LPSRCM_DeInit: ",
        "return status = %d", xstatus));
	
    return xstatus;
}

/* Function to initialize unitialized global variables */
void LPSRCM_InitGlobals(void)
{
    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " LPSRCM_InitGlobals ", "Entry"));
    ResetReminderConflictList(RESET_TYPE_ALL, 0);
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, " LPSRCM_InitGlobals ", "Exit"));
}

/*******************************************************************************
 *                               STATIC FUNCTIONS                              *
 *******************************************************************************/

static XSTATUS GetConflictEventList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XRCM_QUERY_TYPE xtv_query_type,
    _out_ XTV_EVENT_LIST *conflict_list, _in_ XUSHORT max_list_size)
{
    XRCM_JOB_HANDLE job_handle[XTVRCM_MAX_CONFLICTING_ITEMS] = {0};
    XRCM_JOB_SET job_sets;
    XSTATUS xstatus = XSTATUS_ERROR;

    job_sets.p_jobs = &job_handle[0];
    job_sets.max_jobs = XTVRCM_MAX_CONFLICTING_ITEMS;
    job_sets.actual_num_jobs = 0;
    job_sets.is_all = XTRUE;

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetConflictEventList : ",
        "xtv_query_type : %d", xtv_query_type));

    switch (xtv_query_type)
    {
        case E_XRCM_QUERY_TYPE_MONITORING_MONITORED:
            /* In case of E_XRCM_QUERY_TYPE_MONITORING_MONITORED, add the jobs that are
             * not associated with any of the recordings */
            xstatus = AddLiveJobToList(conflict_list);
            break;

        case E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE:
            /* Gets the list of live jobs, and then gets the list of jobs sharing
             * with the live jobs */
            ClearLiveJobHandleList();
            xstatus = GetJobs(conflict_handle, session_handle,
                        E_XRCM_QUERY_TYPE_MONITORING_MONITORED, NULL, &job_sets);
            if (XSTATUS_OK == xstatus)
            {
                xstatus = GetJobsSharingWithLive(conflict_handle, session_handle,
                            job_sets, conflict_list, max_list_size);
            }
            break;

        case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING:
        case E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER:
        case E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER:
        case E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET:
        case E_XRCM_QUERY_TYPE_MONITORING_AFFECTING:
        case E_XRCM_QUERY_TYPE_INITIATING_JOBS:
        case E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET:
        case E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER:
            xstatus = GetJobs(conflict_handle, session_handle, xtv_query_type,
                        NULL, &job_sets);
            if (XSTATUS_OK == xstatus)
            {
                xstatus = PopulateList(&job_sets, conflict_list, max_list_size);
            }
            break;

        default :
            break;
        }

    if(xstatus == XSTATUS_ERROR)
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetConflictEventList: ",
            "Failed to Get the conflict event list status = %d", xstatus));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "GetConflictEventList : ",
        "xstatus : %d", xstatus));
    return xstatus;
}

static XSTATUS PopulateList(_in_ XRCM_JOB_SET *job_sets,
    _out_ XTV_EVENT_LIST *conflict_list, _in_ XUSHORT max_list_size)
{
    USHORT rcm_index = 0;
    XPROGRAM_ID program_id = XPROGRAM_ID_ILLEGAL;
    XSTATUS xstatus = XSTATUS_OK;

    for(rcm_index = 0; (rcm_index < job_sets->actual_num_jobs) && (rcm_index < max_list_size); rcm_index++)
    {
        xstatus = XWRAP_RCM_GetCatalogItemProgId(job_sets->p_jobs[rcm_index], &program_id);

        if(xstatus == XSTATUS_OK)
        {
            if ((FALSE == IsEventInList(conflict_list, program_id)) &&
                (conflict_list->xtv_event_id_list_size < XTVRCM_MAX_CONFLICTING_ITEMS))
            {
                conflict_list->xtv_event_id_list[conflict_list->xtv_event_id_list_size] = program_id;
                (conflict_list->xtv_event_id_list_size)++;
            }
        }
    }

    return xstatus;
}

static XSTATUS AddLiveJobToList(_out_ XTV_EVENT_LIST *conflict_list)
{
    USHORT loop_index = 0;

    for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
    {
        if (XRCM_JOB_HANDLE_ILLEGAL != f_live_job_info[loop_index].job_handle)
        {
            conflict_list->xtv_event_id_list[conflict_list->xtv_event_id_list_size] = LIVE_PROGRAM_ID;
            (conflict_list->xtv_event_id_list_size)++;
        }
    }

    return XSTATUS_OK;
}

static XSTATUS GetJobsSharingWithLive(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XRCM_JOB_SET job_sets,
    _out_ XTV_EVENT_LIST *conflict_list, _in_ XUSHORT max_list_size)
{
    XRCM_QUERY_PARAMETERS query_params = {{{0}}};
    XRCM_JOB_HANDLE job_handle_live[XTVRCM_MAX_CONFLICTING_ITEMS]  = {0};
    XRCM_JOB_SET job_sets_sharing_live;
    USHORT loop_index = 0;
    XSTATUS xstatus = XSTATUS_ERROR;

    for(loop_index = 0; loop_index < job_sets.actual_num_jobs; loop_index++)
    {
        query_params.params.tuner_imm_param.job_handle = job_sets.p_jobs[loop_index];
        job_sets_sharing_live.p_jobs = &job_handle_live[0];
        job_sets_sharing_live.max_jobs = XTVRCM_MAX_CONFLICTING_ITEMS;
        job_sets_sharing_live.actual_num_jobs = 0;
        job_sets_sharing_live.is_all = XTRUE;

        xstatus = GetJobs(conflict_handle, session_handle,
            E_XRCM_QUERY_TYPE_SHARING_WITH_MONITORED_LIVE,
                                &query_params, &job_sets_sharing_live);
        if (XSTATUS_OK == xstatus)
        {
            if (job_sets_sharing_live.actual_num_jobs == 0)
            {
                f_live_job_info[loop_index].job_handle = job_sets.p_jobs[loop_index];
            }
            else
            {
                xstatus = PopulateList(&job_sets_sharing_live, conflict_list, max_list_size);
            }
        }
    }
    return xstatus;
}

static BOOLEAN IsEventInList(_in_ XTV_EVENT_LIST *conflict_list,
    _in_ XPROGRAM_ID program_id)
{
    USHORT list_index = 0;
    BOOLEAN event_found = FALSE;

    for (list_index = 0; list_index < conflict_list->xtv_event_id_list_size; list_index++)
    {
        if (program_id == conflict_list->xtv_event_id_list[list_index])
        {
            event_found = TRUE;
            break;
        }
    }

    return event_found;
}

static XSTATUS GetJobs(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ XRCM_SESSION_HANDLE session_handle, _in_ XRCM_QUERY_TYPE xtv_query_type,
    XRCM_QUERY_PARAMETERS *query_params, _out_ XRCM_JOB_SET *job_sets)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XRCM_QUERY_HANDLE query_handle = 0;

    xstatus = XWRAP_RCM_OpenQueryWithParams(conflict_handle, session_handle,
                xtv_query_type,XFALSE, query_params, &query_handle);

    if (query_handle == XRCM_JOB_HANDLE_ILLEGAL)
    {
        job_sets->actual_num_jobs = 0;
        xstatus = XSTATUS_OK;
    }

    if(xstatus == XSTATUS_OK && query_handle != XRCM_JOB_HANDLE_ILLEGAL)
    {
        xstatus = XWRAP_RCM_QueryGetNextJobs(conflict_handle, session_handle,
                    query_handle,job_sets);

        if(xstatus == XSTATUS_OK)
        {
            xstatus = XWRAP_RCM_CloseQuery(conflict_handle,session_handle,query_handle);
        }
    }
    return xstatus;
}

static void ClearLiveJobHandleList(void)
{
    USHORT loop_index = 0;

    for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
    {
        f_live_job_info[loop_index].job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    }
}

static XSTATUS AddRemindersInConflictList(_in_ XRCM_CONFLICT_HANDLE conflict_handle,
    _in_ LOCATOR *xtv_event_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XUSHORT list_index = 0;

    /* Check whether the item need to be added to reminder
    conflict list or not.*/
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                xtv_event_locator, &program_handle);

    if (xstatus == XSTATUS_OK)
    {
        XULONG l_booking_type = 0;
        xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle,
                    &l_booking_type);
        booking_type = (XTV_BOOKING_TYPE)l_booking_type;
        if ((xstatus == XSTATUS_OK) &&
            ((booking_type == XTV_BOOKING_TYPE_SCHEDULE_REMIND) ||
             (booking_type == XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND) ||
             (booking_type == XTV_BOOKING_TYPE_REMOTE_BOOK_REMIND)) )
        {
            f_cancelled_rem_list.conflict_handle = conflict_handle;
            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "AddRemindersInConflictList: ",
                "Reminder with prog_id %ul added to the reminder conflict list.",
                xtv_event_locator->loc.xtv_prog_id));

            for (list_index = 0; list_index < XTVRCM_MAX_CONFLICTING_ITEMS; list_index++)
            {
                if (f_cancelled_rem_list.xprog_id[list_index] == XPROGRAM_ID_ILLEGAL)
                {
                    f_cancelled_rem_list.xprog_id[list_index] =
                                            xtv_event_locator->loc.xtv_prog_id;
                    f_cancelled_rem_list.list_size++;
                    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "AddRemindersInConflictList: ",
                        "Reminder with prog_id %ul added to the reminder conflict list.",
                        f_cancelled_rem_list.xprog_id[list_index]));
                    break;
                }
            }
        }
    }

    return xstatus;
}

static void ResetReminderConflictList(RESET_TYPE reset_type, ULONG xtv_prog_id)
{
    XUSHORT list_index = 0;

    if (reset_type == RESET_TYPE_ALL)
    {
        /* Clear the complete reminder conflict list. */
        memset(&f_cancelled_rem_list.xprog_id, XPROGRAM_ID_ILLEGAL,
            (sizeof(ULONG)*XTVRCM_MAX_CONFLICTING_ITEMS));

        f_cancelled_rem_list.conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
        f_cancelled_rem_list.list_size = 0;
    }
    else
    {
        for (list_index = 0; list_index < XTVRCM_MAX_CONFLICTING_ITEMS;
        list_index++)
        {
            if ((f_cancelled_rem_list.xprog_id[list_index] == xtv_prog_id))
            {
                f_cancelled_rem_list.xprog_id[list_index] = XPROGRAM_ID_ILLEGAL;
                f_cancelled_rem_list.list_size--;
                break;
            }
        }
    }
    return;
}

static void getXTVQueryTypeFromAppQueryType(_in_ QUERY_TYPE query_type,
    _out_ XRCM_QUERY_TYPE *xtv_query_type)
{
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "getXTVQueryTypeFromAppQueryType",":for query_type=%d",query_type));

    switch(query_type)
    {
        case QUERY_TYPE_BOOKING_CONFLICTING_RECORDING:
            *xtv_query_type = E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING;
            break;

        case QUERY_TYPE_BOOKING_CONFLICTING_REMINDER:
        case QUERY_TYPE_BOOKING_CONFLICTING_START_TIME:
            *xtv_query_type = E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER;
            break;

        case QUERY_TYPE_DISK_RECORDED_SINGLE_EVENT:
            *xtv_query_type = E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER;
            break;

        case QUERY_TYPE_DISK_RECORDED_SUFFICIENT_SET:
            *xtv_query_type = E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SUFFICIENT_SET;
            break;

        case QUERY_TYPE_MONITORING_AFFECTING:
            *xtv_query_type = E_XRCM_QUERY_TYPE_MONITORING_AFFECTING;
            break;

        case QUERY_TYPE_INITIATING_JOBS:
            *xtv_query_type = E_XRCM_QUERY_TYPE_INITIATING_JOBS;
            break;

        case QUERY_TYPE_BOOKING_CONFLICTING_SUFFICIENT_SET:
            *xtv_query_type = E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET;
            break;

        case QUERY_TYPE_DISK_QUOTA_FREE_FOR_SAVE_OFFER:
            *xtv_query_type = E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER;
            break;

        default:
            break;
    }

    return;
}

#ifdef FEATURE_PPVR_SUPPORT

static XSTATUS UpdateRemindersInRemindList(void)
{
    XSTATUS xstatus = XSTATUS_OK;
    LOCATOR xtv_event_locator;
    XUSHORT list_index = 0;

    /* Check whether the added item in Resolution is a reminder booking or not.
     * If it is reminder booking and then it should be removed from the reminder
     * list and list should be updated again. */

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "UpdateRemindersInRemindList: ", "list_size: %d", f_cancelled_rem_list.list_size));
    if (f_cancelled_rem_list.list_size > 0)
    {
        for (list_index = 0; list_index < XTVRCM_MAX_CONFLICTING_ITEMS; list_index++)
        {
            if (f_cancelled_rem_list.xprog_id[list_index] != XPROGRAM_ID_ILLEGAL)
            {
                 /* Construct an event locator for the same. */
                xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                xtv_event_locator.loc.xtv_prog_id =
                    f_cancelled_rem_list.xprog_id[list_index];

                /* Update the reminders if the booking type is REMINDER */
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "UpdateRemindersInRemindList: ", "Removing reminder with prog_id "
                            "%ul from the reminder list.", xtv_event_locator.loc.xtv_prog_id));

                LPSDP_ClearAutoTuneInformation(xtv_event_locator.loc.xtv_prog_id);
                LPSDP_ClearReminderInformation(xtv_event_locator.loc.xtv_prog_id);
                UpdateNextReminderEvent();

                f_cancelled_rem_list.xprog_id[list_index] = XPROGRAM_ID_ILLEGAL;
                f_cancelled_rem_list.list_size--;
            }
        }
    }
    f_cancelled_rem_list.conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;
    return xstatus;
}

#else

static XSTATUS UpdateRemindersInRemindList(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
    LOCATOR xtv_event_locator;
    XUSHORT list_index = 0;

    /* Check whether the added item in Resolution is a reminder booking or not.
     * If it is reminder booking and then it should be removed from the reminder
     * list and list should be updated again. */
    catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "UpdateRemindersInRemindList: ", "list_size: %d", f_cancelled_rem_list.list_size));
    if (f_cancelled_rem_list.list_size > 0)
    {
        for (list_index = 0; list_index < XTVRCM_MAX_CONFLICTING_ITEMS; list_index++)
        {
            if (f_cancelled_rem_list.xprog_id[list_index] != XPROGRAM_ID_ILLEGAL)
            {
                 /* Construct an event locator for the same. */
                xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                xtv_event_locator.loc.xtv_prog_id =
                    f_cancelled_rem_list.xprog_id[list_index];

                /* Update the reminders if the booking type is REMINDER */
                LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "UpdateRemindersInRemindList: ", "Removing reminder with prog_id "
                    "%ul from the reminder list.", xtv_event_locator.loc.xtv_prog_id));

                if (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle))
                {
                    LPSXCTLGSER_ClearAutoTuneInformation(&xtv_event_locator);

                    xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle,
                                &xtv_event_locator, &program_handle);

                    if (XPROGHANDLE_ILLEGAL != program_handle)
                    {
                        LPSXCTLGSER_ClearReminderInformation(program_handle);
                    }

                    LPSXCTLGSER_UpdateReminders();
                    LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
                }

                f_cancelled_rem_list.xprog_id[list_index] = XPROGRAM_ID_ILLEGAL;
                f_cancelled_rem_list.list_size--;
            }
        }
    }

    f_cancelled_rem_list.conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL;

    return xstatus;
}

#endif /* FEATURE_PPVR_SUPPORT */

