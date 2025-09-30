/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Rohit Ballurgi
*  Originated       : 28/6/2011
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "xtvtypes.h"
#include "ucos.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "dp_common.h"

#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "locator.h"
#include "service_common.h"
#include "content_util.h"
#include "apicdb.h"
#include "dbm_svm.h"


/* Intermodule includes */
#include "database.h"
#include "eitsc.h"
#include "crcommon.h"
#include "cdb.h"
#ifdef IP_CMDC_SI_CLIENT
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#endif /* IP_CMDC_SI_CLIENT */
#include "enqutils.h"
#include "coredbg.h"
#include "coretask.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "cmi_cmm.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "crcommon.h"
#include "mem_obj.h"
#include "crtimes.h"

#include "dp_common.h"
#include "db_client_api.h"
#include "service_api.h"
#include "event_internal.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"

#ifdef IP_CMDC_SI_CLIENT
/* Intramodule includes */

/* Nvram Includes */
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
/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

#include "blocked.h"
#include "biss.h"
#include "profile.h"

#include "lpsapi_common.h"

#include "servicequery.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_util.h"
#include "cal_common.h"
#include "sqlite3.h"

#include "servicequery.h"
#include "memcfg.h"
#include "dbutil.h"
#include "dp_internal.h"

static CAL_SCH_HANDLE g_sch_handle;

typedef void (*CAL_ENABLE_EIT)(void);

typedef enum
{
    INDX_EITSC_FINISH_SCH_ORDER = 0,
    INDX_TDT_AVAILABLE,
    INDX_SERVICE_LIST_ACQUIRED,
    MAX_EIT_HANDLERS
}F_CAL_ENABLE_EIT_INDX;

#define CAL_EITSC_RETRY_TIME (5 * 50)

static CAL_ENABLE_EIT f_cal_eit_class[MAX_EIT_HANDLERS]; /*[0]One when application registers eit,
                                             [1]the other when tdt arrives
                                             [2]one when servicelist gets acquired */

/* Function Prototypes */
static BOOLEAN IsServiceRefValid(const SERVICE_REF *service_ref);
static void DestroyHandlesOnTimeout(CAL_SESSION *cal_session);
extern void PostSemsNewEitscSubtable(const SERVICE_REF* this_service_ref);
static void ResetEnableEIT(void);
static void UpdateEITRetryInfo(void);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
void static CalculateNumberOfCacheFailedServices(SERVICE_REF *failed_service_list_cache,
        ULONG no_of_services, USHORT *service_list_update_failed_count);

void static FillServiceRefForCacheUpdateFailedServices(
                     SERVICE_REF *failed_service_list_cache, USHORT buffer_size,
                     USHORT service_list_update_failed_count, UBYTE *diagnostics_info);

static BOOLEAN Eitsc_IsServiceScheduleFailedAllRetry(USHORT service_index);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

static int32_t CAL_ScheduleEITService_Clbk(DBS_SERVICE_INFO  *serv_info,
                                           void              *user_info);

static void UpdateInbadSchAcqComplete(SERVICE_REF serv_ref, ULONG loading_stage);

static STATUS CAL_IP_Serv_SetLoadingStage(SERVICE_REF serv_ref, ULONG stage);

BOOLEAN CORE_IsBoxInIPMultiCastOTTMode( void);


/******************************************************************************
*
*  Function Name : Cal_ResetEitServices
*  Description   : Resest number of eit services
*
*  Params        : none
*
*  Returns       : none
*
******************************************************************************/
void Cal_ResetEitServices(void)
{
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_ResetEitServices",
             "resetting g_sch_handle"));

    (void)memset((void*)&g_sch_handle, 0, sizeof(g_sch_handle));
}

/******************************************************************************
*
*  Function Name : GetInbandEitService
*  Description   : Gives the pointer to the eit service
*
*  Params  : [IN] const SERVICE_REF *service_ref
*          : [OUT] ULONG *num_of_events     number of events in a service
*
*  Returns : Pointer to the eit service
*
******************************************************************************/
CAL_EVENT_INFO* GetInbandEitService(const SERVICE_REF *service_ref, ULONG *num_of_events)
{
    CAL_EVENT_INFO *mem_ptr = NULL;
    /* TODO : query has to be implemeted to fetch the data from EIT DB */
    return mem_ptr;
}

/******************************************************************************
*
*  Function Name : CAL_GetEventByEventId
*  Description   : Get the event details by event id
*
*  Params        : [IN]    CAL_EVENT_INFO *eit_service_ptr
*                : [IN] USHORT event_id
*                : [IN] ULONG num_of_events
*
*  Returns       : pointer to CAL_EVENT_INFO
*
******************************************************************************/
CAL_EVENT_INFO* CAL_GetEventByEventId(CAL_EVENT_INFO *eit_service_ptr, USHORT event_id, ULONG num_of_events)
{
    CAL_EVENT_INFO *ret_eit_service_events= NULL;

    CAL_MSG((CORE_SEVERITY_CAUTION,
             INS_FILE_LINE,
             "CAL_GetEventByEventId",
             "Entry"));

    /* TODO : query has to be implemeted to fetch the data from EIT DB */

    return ret_eit_service_events;
}

/******************************************************************************
*
*  Unicode are read 2 bytes at a time starting at odd index
*  UTF 16 requires 2 NULL characters at the end
*  Function Name : CopyDataToBuffer
*  Description   : Copy data to memory, using CAL memory manager
*
*  Input         :     [OUT] MEMORY_OBJECT *memBlockLog
*              [IN] const UBYTE *data_ptr    pointer to data
*                          [IN] ULONG data_length
*
*  Returns       :
*
******************************************************************************/

void CopyDataToBuffer(MEMORY_OBJECT *memBlockLog, const UBYTE *data_ptr, ULONG data_length)
{
    memBlockLog->size = data_length ;
    memBlockLog->tag = NULL ;
    memBlockLog->ptr = NULL ;

    if ( OK == RequestMemory(memBlockLog) )
    {
        (void)memset((void*)memBlockLog->ptr, 0, data_length);
        (void)memcpy(memBlockLog->ptr, (void*)data_ptr, data_length);
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            "CopyDataToBuffer",
                            "CMIMemoryRequest failed"));

    }
}

/******************************************************************************
*
*  Function Name : Cal_CommenceScheduleOrder
*  Description   : To notify cal, application has started registering ip services
*                    for eitsc
*
*  Params        : none
*
*  Returns       : none
*
******************************************************************************/
STATUS Cal_CommenceScheduleOrder(void)
{

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_CommenceScheduleOrder",
             "Commence eitsc"));

    return OK;
}


/******************************************************************************
*
*  Function Name : Cal_FinishScheduleOrder
*  Description   : This is a callback function, called once application
*                    stops registering eit services,
*                  if service list is acquired and tdt is arrived,
*                  then start scheduling eitsc for ip services with cmdc
*
*  Params        : none
*
*  Returns       : STATUS OK
*
******************************************************************************/
/*This is not required to protected by Semaphore as the count is modified only in APP Context*/
void Cal_FinishScheduleOrder(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_EITSC_FINISH_SCHEDULE_ORDER};

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_FinishScheduleOrder","Eitsc service registration done"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_FinishScheduleOrder", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : HandleEitscFinishSchedultOrderNotification
*  Description   : Eitsc service registration is done, now start requesting
*                  EITSC from cmdc, if all other required events are occurred
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleEitscFinishSchedultOrderNotification(void)
{
    ULONG num_services = 0;

    /* Check if sem protection is requried */
    num_services = Eitsc_GetNumServices();

    if(0 < num_services)
    {
        f_cal_eit_class[INDX_EITSC_FINISH_SCH_ORDER] = CheckAndScheduleServiceEitsc;

        /* Making sure, tdt is acquired or not */
        if(f_cal_eit_class[INDX_TDT_AVAILABLE] && f_cal_eit_class[INDX_SERVICE_LIST_ACQUIRED])
        {
            CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleEitscFinishSchedultOrderNotification", "Triggering cal Eit"));

            /* The logic ensures, eventlist(from cmdc) is requested
            only when, the app registeres eit services with core and tdt is acquired */
            CheckAndScheduleServiceEitsc();
        }

        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleEitscFinishSchedultOrderNotification", "Service registration for eitsc is done for %u serivices", num_services));
    }
}


/******************************************************************************
*
*  Function Name : Cal_TdtArrived
*  Description   : This is a callback function, called once TDT is arrived,
*                  if service list is acquired and application has registered
*                  eit services, then start scheduling eitsc for ip services
*                  with cmdc
*
*  Params        : const NDS_TIME *nds_time    gmt time
*
*  Returns       : none
*
******************************************************************************/
void Cal_TdtCb(const NDS_TIME *nds_time)
{
    PL_CAL_NOTIFICATION pld = {CAL_TDT_AVAILABLE};

    nds_time = nds_time;

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_TdtCb","TDT acquired"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_TdtCb", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : HandleTdtAvailableNotification
*  Description   : TDT is now available now eitsc request can be sent to CMDC
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HandleTdtAvailableNotification(void)
{
    TriggerTotReq();

    f_cal_eit_class[INDX_TDT_AVAILABLE] = CheckAndScheduleServiceEitsc;

    /* Making sure, tdt and service list is acquired or not */
    if(f_cal_eit_class[INDX_EITSC_FINISH_SCH_ORDER] &&
       f_cal_eit_class[INDX_SERVICE_LIST_ACQUIRED])
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleTdtAvailableNotification", "Triggering cal eit"));

        /* The logic ensures, eventlist(from cmdc) is requested
        only when, the app registeres eit services with core and tdt is acquired */
        CheckAndScheduleServiceEitsc();
    }
}


/******************************************************************************
*
*  Function Name : Cal_ServiceListAcquired
*  Description   : This is a callback function, called once service list is
*                    aqcuired, if tdt is arrived and application has registered
*                  eit services, then start scheduling eitsc for ip services
*                  with cmdc
*
*  Params        : const NDS_TIME *nds_time    gmt time
*
*  Returns       : none
*
******************************************************************************/
void Cal_ServiceListAcquired(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_SERVICE_LIST_ACQUIRED};

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_ServiceListAcquired", "Eitsc can be scheduled"));

    if(OS_NO_ERR != OSQEasyPost((void *)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_ServiceListAcquired", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : HandleServiceListAcquiredNotification
*  Description   : Service list is acquired, now eitsc request can be sent to CMDC
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HandleServiceListAcquiredNotification(void)
{
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "HandleServiceListAcquiredNotification",
             "Servicelist acquired, now schedule INDX_TDT_AVAILABLE: %d, EIT INDX_EITSC_FINISH_SCH_ORDER: %d",
             f_cal_eit_class[INDX_TDT_AVAILABLE], f_cal_eit_class[INDX_EITSC_FINISH_SCH_ORDER]));

    f_cal_eit_class[INDX_SERVICE_LIST_ACQUIRED] = CheckAndScheduleServiceEitsc;

    /* Making sure, tdt and application registered eit services or not */
    if(f_cal_eit_class[INDX_TDT_AVAILABLE] &&
       f_cal_eit_class[INDX_EITSC_FINISH_SCH_ORDER])
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleServiceListAcquiredNotification", "Triggering cal eit"));

        /* The logic ensures, eventlist(from cmdc) is requested
        only when, the app registeres eit services with core and tdt is acquired */
        CheckAndScheduleServiceEitsc();
    }
}

/******************************************************************************
*
*  Function Name : Cal_EnableEitService
*  Description   : Used to register eit services with cal
*
*  Params        : const SERVICE_REF *service_ref
*
*  Returns       : STATUS:OK on success and ERROR on failure
*
******************************************************************************/
STATUS Cal_EnableEitService(const SERVICE_REF *service_ref)
{
    /* Set the laoding stage to schedule EIT for this service */
    CAL_IP_Serv_SetLoadingStage(*service_ref, CDB_LD_CAL_SCHEDULE_EITSC);

    return OK;
}

static STATUS CAL_IP_Serv_SetLoadingStage(SERVICE_REF serv_ref, ULONG stage)
{
    STATUS status = SQLITE_OK;

    status = DBS_DB_SetLoadingStage(serv_ref, stage);

    return status;
}

/****************************************************************************
*
*  Function Name : IsServiceRefValid
*  Description   : Check if service reference is valid
*  Parameters    : SERVICE REF
*  Returns       : boolean
*
*****************************************************************************/
static BOOLEAN IsServiceRefValid(const SERVICE_REF *service_ref)
{
    BOOLEAN service_ref_valid = TRUE;

    if((0 == service_ref->service_id)&&
       (0 == service_ref->transport_stream_id)&&
       (0 == service_ref->original_network_id))
    {
        service_ref_valid = FALSE;
    }

    return service_ref_valid;
}

/*ULive01129497-CLONE of 586605: [Porting to main]Event list cached,
needs to be updated, whenever there is a change in epg language */
/******************************************************************************
*
*  Function Name : Cal_DisableEitService
*  Description   : Used to disable eit service with cal
*
*  Params        : const SERVICE_REF *service_ref
*
*  Returns       : STATUS
*
******************************************************************************/
STATUS Cal_DisableEitService(const SERVICE_REF *service_ref)
{
    STATUS ret_status = ERROR;
    UBYTE err = OS_TIMEOUT;

    PRINT_SERVICE_REF(*service_ref);

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        if(TRUE == IsServiceRefValid(service_ref))
        {
            CalDisableServiceInCDB((SERVICE_REF *)service_ref);

            g_sch_handle.no_of_service--;
        }

        EVENT_LIST_SEM_POST();
    }

    PRINT_ON_COND((OK != ret_status),
                    (CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_DisableEitService", "Error: service ref %u %u %u ",
                    service_ref->service_id,
                    service_ref->transport_stream_id,
                    service_ref->original_network_id))

    return ret_status;
}

/******************************************************************************
*
*  Function Name : Cal_DisableAllEitServices
*  Description   : Disables all the EIT services
*
*  Params        : none
*  Returns       : STATUS OK
*
******************************************************************************/
STATUS Cal_DisableAllEitServices(void)
{
    STATUS  status = OK;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_DisableAllEitServices",
             "Disabling all EIT services from the cache"));

    /* Reset EIT loading stage for IP services */
    (void)DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE_IP,
                    IGNORE_SERVICE_TRIPLET, BIT_EIT_LOADING_STAGE, IGNORE_FLAG_SET);

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_DisableAllEitServices",
             "Resetting EIT loading stage for IP services"));

    status = CDB_CCI_DiscardAllServicesFromDB(EIT_LIST_TYPE_IP);
    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_CCI_DiscardAllServicesFromDB", "All Services discarded From DB with status [%u] ", status));

    return OK;
}


/******************************************************************************
*
*  Function Name : ProcessInbandSchResp
*  Description   : Processing inband shedule response, updates service status,
*                  schedules eitsc for other services
*
*  Params        : CAL_SESSION *cal_session    cal session pointer
*                : const CAL_EITSC_SERVICE *eit_service  pointer to event list
*
*  Returns       : none
*
******************************************************************************/
void ProcessInbandSchResp(const CAL_EITSC_SERVICE *eit_service)
{
    UBYTE err = OS_TIMEOUT;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG loading_stage = CDB_LD_CAL_NONE;

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessInbandSchResp", "Entry"));

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        status = DBS_DB_GetLoadingStage(eit_service->service_ref, &loading_stage);

        if((status == DP_API_STATUS_OK) && (CDB_LD_CAL_SCHEDULE_EITSC_IN_PROGRESS == loading_stage))
        {
            status = CAL_IP_Serv_SetLoadingStage(eit_service->service_ref,CDB_LD_CAL_EITSC_SCHEDULE_ACQUIRED);

            /* Reset the retry count , if retry inband schedule is success */
            if(g_sch_handle.cache_retry_count != 0)
            {
                UpdateEITRetryInfo();
            }

            if(DP_API_STATUS_OK == status)
            {
                CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                    "ProcessInbandSchResp",
                    "post sems monitoring event(DBM_EV_SEMS_NEW_EITSC_SUBTABLE) to DBMAN for serv %d.%d.%d",
                eit_service->service_ref.original_network_id,
                eit_service->service_ref.transport_stream_id,
                eit_service->service_ref.service_id));

                /*post the DBM_EV_SEMS_NEW_EITSC_SUBTABLE event to DBMAN    */
                PostSemsNewEitscSubtable(&(eit_service->service_ref));
            }
        }
        else
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "ProcessInbandSchResp",
            "EIT not completed YET ,loading stage %d ",loading_stage));
        }
    }
    /* Get the list of services and do the actions on this Clbk fn */
    EVENT_LIST_SEM_POST();

    /* Schedule eitsc for other services */
    CheckAndScheduleServiceEitsc();
}

/******************************************************************************
*
*  Function Name : UpdateFailureStatus
*  Description   : Updates the failure status for the given service index
*  Params        : ULONG service_index
*  Returns       : void
*
******************************************************************************/
/*ULive01715122*/
void UpdateFailureStatus(SERVICE_REF serv_ref, ULONG eit_status)
{
    if( OK == CAL_IP_Serv_SetLoadingStage(serv_ref,eit_status))
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "UpdateFailureStatus",
                 "Inband Acq Failed for serv_ref<%d %d %d>",
                 serv_ref.service_id, serv_ref.transport_stream_id,
                 serv_ref.original_network_id));
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "UpdateFailureStatus",
                "CAL_IP_Serv_SetLoadingStage failed for serv_ref<%d %d %d>",
                serv_ref.service_id, serv_ref.transport_stream_id,
                serv_ref.original_network_id));
    }
}

#ifdef CAL_EIT_TEST_CODE
void cal_test_schedule_eit(void)
{
    CheckAndScheduleServiceEitsc();
}
#endif /* CAL_EIT_TEST_CODE */


/******************************************************************************
*
*  Function Name : ActionCmdcInbandUpdateTimer
*  Description   : Start updating cached event list
*
*  Params        : void *payload
*
*  Returns       : none
*
******************************************************************************/
void ActionCmdcInbandUpdateTimer(void *payload)
{
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "ActionCmdcInbandUpdateTimer",
             "Initiating Event list update"));

    payload = payload;

    /* Change the eit service status to CAL_SCHEDULE_EITSC for al the services */
    ProcessEventlistForUpdate();

    /*Making Event List Timer Invalid After Timer Expiry */
    /*ULive01505070*/
    ResetEventListTimerId();

    /* Start scheduling eitsc for ip services */
    CheckAndScheduleServiceEitsc();
}

/******************************************************************************
*
*  Function Name : ProcessEventlistForUpdate
*  Description   : Change the eit service status to CAL_SCHEDULE_EITSC for al
*                  the services
*
*  Params        : none
*
*  Returns       : none
*
******************************************************************************/
void ProcessEventlistForUpdate(void)
{
    UBYTE err = OS_TIMEOUT;
     /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        /* Reset/Set EIT loading stage for IP services */
        (void)DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE_IP,
                IGNORE_SERVICE_TRIPLET,
                BIT_EIT_LOADING_STAGE,
                (CDB_LD_CAL_SCHEDULE_EITSC << EIT_LOADING_STAGE_BIT_POSITION));

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
        if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
        {
            (void)DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE_SAT,
                IGNORE_SERVICE_TRIPLET,
                BIT_EIT_LOADING_STAGE,
                (CDB_LD_CAL_SCHEDULE_EITSC << EIT_LOADING_STAGE_BIT_POSITION));
        }
#endif

        EVENT_LIST_SEM_POST();
    }
}

/****************************************************************************
*
*  Function Name:  GetStartTimeAndEndTime
*  Description   : Get window start and window end time for inband schedule
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
void GetStartTimeAndEndTime(CAL_EVENT_INFO_REQ *cal_ev_info_req)
{
    NDS_TIME req_time = {0};
#ifdef CORE_CMDC_DBG
    struct tm ansi_time;
#endif /* CORE_CMDC_DBG */
    UBYTE   hours = 0;

    if(OK != GetUtcNdsCurrentTime(&req_time))
    {
        CAL_MSG((CORE_SEVERITY_CAUTION,
        INS_FILE_LINE,
        "GetStartTimeAndEndTime",
        "GetUtcNdsCurrentTime Error"));
    }
    else
    {
        /* CQ1746022: Rounding off the hours by calculating the number of hours based on the seconds. */
        hours = req_time.mutc / SECONDS_PER_HOUR;

        /* Converting the number of hours (obtained after round off) into seconds. */
        req_time.mutc  = hours * SECONDS_PER_HOUR;

        cal_ev_info_req->window_start_time = ConvertNdsTimeToTimeStamp(&req_time);
        cal_ev_info_req->window_end_time = cal_ev_info_req->window_start_time + CAL_EIT_CACHE_LIMIT;
    }

#ifdef CORE_CMDC_DBG
    ConvertTimeStampToNdsTime(cal_ev_info_req->window_start_time, &req_time);
    ConvertNdsTimeToAnsiTime(&req_time, &ansi_time);
#endif /* CORE_CMDC_DBG */

    CAL_MSG((CORE_SEVERITY_NONE,
            INS_FILE_LINE,
            "GetStartTimeAndEndTime",
            "window_start_time h/m/s %u/%u/%u day/month/year %u/%u/%u",
            ansi_time.tm_hour,
            ansi_time.tm_min,
            ansi_time.tm_sec,
            ansi_time.tm_mday,
            ansi_time.tm_mon,
            ansi_time.tm_year));

    PRINT_SERVICE_REF((cal_ev_info_req->service_ref));

}

/****************************************************************************
*
*  Function Name:  UpdateEITRetryInfo
*  Description   : Resets the Parameters related with EIT
*  Parameters    :None
*  Returns       :None
*
*****************************************************************************/
static void UpdateEITRetryInfo(void)
{
    g_sch_handle.cache_retry_count = 0;
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
 *
 *  Function Name : Cal_SetLastInBandEventListCacheTime
 *  Description   : Sets the last time when the inband event list was cached.
 *
 *  Params        : SYSTEMTIME_CLOCK_CALENDAR *cache_time
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetLastInBandEventListCacheTime(SYSTEMTIME_CLOCK_CALENDAR *cache_time)
{
    if (cache_time != NULL)
    {
        g_sch_handle.clock_calendar = *cache_time;
    }
}

/******************************************************************************
 *
 *  Function Name : Cal_GetLastInBandEventListCacheTime
 *  Description   : Gets the last time when the inband event list was cached.
 *
 *  Params        : UBYTE *diagnostics_info, USHORT buffer_size
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_GetLastInBandEventListCacheTime(UBYTE *diagnostics_info, USHORT buffer_size)
{
    UBYTE err = OS_TIMEOUT;

    if ((diagnostics_info != NULL) && (buffer_size != 0))
    {
        EVENT_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            snprintf((char *)diagnostics_info, buffer_size, "Last InBand Evnt List Cache time = %u:%u:%u\r\n",
                g_sch_handle.clock_calendar.hour, g_sch_handle.clock_calendar.minute,
                g_sch_handle.clock_calendar.second);

            snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)), (buffer_size - strlen((char *)diagnostics_info)), "Last InBand Evnt List Cache date = %u-%u-%u\r\n",
                g_sch_handle.clock_calendar.day, g_sch_handle.clock_calendar.month, g_sch_handle.clock_calendar.year);

            EVENT_LIST_SEM_POST();
        }
    }
}

/******************************************************************************
 *
 *  Function Name : Cal_GetEventListCacheInfo
 *  Description   : Gets the number of services for whcih the cache was updated,
 *                       also gets the number of services and their service references
 *                       for which the cache failed if any.
 *
 *  Params        : UBYTE *diagnostics_info
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_GetEventListCacheInfo(UBYTE *diagnostics_info, USHORT buffer_size)
{
    USHORT service_list_update_successful_count = 0;
    USHORT service_list_update_failed_count = 0 ;
    SERVICE_REF *failed_service_list_cache= NULL;
    UBYTE err = OS_TIMEOUT;
    ULONG no_of_services = 0;
    MEMORY_OBJECT mem_obj = {0};

    if (diagnostics_info != NULL)
    {
        EVENT_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            no_of_services = Eitsc_GetNumServices();

            if (no_of_services)
            {
                mem_obj.size = no_of_services * sizeof(SERVICE_REF);

                if (OK == RequestMemory(&mem_obj))
                {
                    failed_service_list_cache = (SERVICE_REF *)mem_obj.ptr;

                    /*  Logic to calculate the number of services for which the cache update failed */
                    CalculateNumberOfCacheFailedServices(failed_service_list_cache,  no_of_services,
                        &service_list_update_failed_count);

                    service_list_update_successful_count = no_of_services - service_list_update_failed_count;

                    snprintf((char *)diagnostics_info, buffer_size , "SL Update Successful Cnt %d Failed %d \r\n",
                            service_list_update_successful_count, service_list_update_failed_count);

                    if (service_list_update_failed_count)
                    {
                        FillServiceRefForCacheUpdateFailedServices(failed_service_list_cache,
                            buffer_size, service_list_update_failed_count, diagnostics_info);
                    }

                    ReleaseMemory(&mem_obj);
                }
            }
            EVENT_LIST_SEM_POST();
        }
    }
}

/****************************************************************************
*
*  Function Name:  CalculateNumberOfCacheFailedServices
*  Description   : Calculate the number of services for which event list cache failed
*  Parameters    :[IN] SERVICE_REF *failed_service_list_cache
*                      :[IN] ULONG no_of_services
*                      :[OUT] USHORT *service_list_update_failed_count
*  Returns       :void
*
*****************************************************************************/
void static CalculateNumberOfCacheFailedServices(SERVICE_REF *failed_service_list_cache,
        ULONG no_of_services, USHORT *service_list_update_failed_count)
{
    USHORT count = 0;

    if ((failed_service_list_cache != NULL ) || (service_list_update_failed_count != NULL))
    {
        for(count = 0; count < no_of_services; count++)
        {
            if (Eitsc_IsServiceScheduleFailedAllRetry(count) == TRUE)
            {
                failed_service_list_cache[*service_list_update_failed_count] = g_sch_handle.eit_service_list[count].service_ref;
                (*service_list_update_failed_count)++;
            }
        }
    }
}

/****************************************************************************
*
*  Function Name:  FillServiceRefForCacheUpdateFailedServices
*  Description   : Fill the service refs of the services for which the event list cache failed
*  Parameters    :[IN] SERVICE_REF *failed_service_list_cache
*                      :[IN] USHORT buffer_size
*                      :[IN] USHORT service_list_update_failed_count
*                      :[OUT] UBYTE *diagnostics_info
*  Returns       :void
*
*****************************************************************************/
void static FillServiceRefForCacheUpdateFailedServices(
                     SERVICE_REF *failed_service_list_cache, USHORT buffer_size,
                     USHORT service_list_update_failed_count, UBYTE *diagnostics_info)
{
    USHORT count = 0;

    if ((failed_service_list_cache != NULL ) ||(diagnostics_info != NULL))
    {
        if ((buffer_size - strlen((char *)diagnostics_info)))
        {
            snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)),
                (buffer_size - strlen((char *)diagnostics_info)), "SL Update Failed SRefs \r\n");

            for (count = 0; (count < service_list_update_failed_count && ((buffer_size - strlen((char *)diagnostics_info)))) > 0; count++)
            {
                snprintf((char *)(diagnostics_info + (strlen((char *)diagnostics_info))), (buffer_size - strlen((char *)diagnostics_info)), "%d %d %d \r\n",
                    failed_service_list_cache[count].service_id, failed_service_list_cache[count].transport_stream_id,
                    failed_service_list_cache[count].original_network_id);
            }
        }
    }
}

/****************************************************************************
*
*  Function Name:  Eitsc_IsServiceScheduleFailedAllRetry
*  Description   : Check if service has all try failed status
*  Parameters    : USHORT service_index
*  Returns       : TRUE if service has all try failed schedule status,else FALSE
*
*****************************************************************************/
static BOOLEAN Eitsc_IsServiceScheduleFailedAllRetry(USHORT service_index)
{
	return (CAL_SCHEDULE_EITSC_FAILED_ALL_RETRY == g_sch_handle.eit_service_list[service_index].schedule_status)? TRUE: FALSE;
}

#endif /* FEATURE_DEBUG_DIAGNOSTICS */


/******************************************************************************
 *
 *  Function Name : CheckAndScheduleServiceEitsc
 *  Description   : It checks for al the services whether eitsc is available or
 *                  not, if not, it will schedule eitsc for that service with
 *                  cmdc
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 *  NOTE          : Make sure this will be called only in cal task context
 ******************************************************************************/
void CheckAndScheduleServiceEitsc(void)
{
    UBYTE err = OS_TIMEOUT;
    SYSTEM_STATUS status = ERROR;
    SYSTEM_STATUS bat_status = ERROR;
    SYSTEM_STATUS ip_status = ERROR;
	
    SERVICE_REF serv_ref = {0}; /* Dummy service ref */
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "CheckAndScheduleServiceEitsc",
                 "Going to start schedule EIT services "));

        /* Get the list of services and do the actions on this Clbk fn */
        filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
       /*For pure IP services filter.flags_which_set as BIT_SERVICE_IN_IP
         For IPMulticast and SAT services filter.flags_which_set as BIT_SERVICE_IN_BAT
       */
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
         if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
         {

             /*In IPMC mode we are searching for both OTT services and multicast services*/			  
             filter.flags_which_set = BIT_SERVICE_IN_BAT;
             bat_status = DBS_DB_GetServiceInfoCb(&filter, CAL_ScheduleEITService_Clbk, NULL);

             filter.flags_which_set = BIT_SERVICE_IN_IP;
             ip_status = DBS_DB_GetServiceInfoCb(&filter, CAL_ScheduleEITService_Clbk, NULL);

             if(bat_status != DP_API_STATUS_OK) 
             {
                 status = bat_status;
             }
             else if(ip_status != DP_API_STATUS_OK) 
             {
                 status = ip_status;
             }
             else
             {
                 status = DP_API_STATUS_OK;
             }
				 
         }
         else
#endif
         {    
              /*Else in Hybrid mode are searching for OTT services*/
              filter.flags_which_set = BIT_SERVICE_IN_IP;
              status = DBS_DB_GetServiceInfoCb(&filter, CAL_ScheduleEITService_Clbk, NULL);
         }              


        /* Status DP_API_STATUS_OK represents all services are requested for eit list
           including the eit timed out services and eit acquired services.
           SQLITE_DONE status indicates that the eit acquistion is still on
           going for some of the services*/
        if(status != DP_API_STATUS_OK)
        {
             UpdateInbadSchAcqComplete(serv_ref, CDB_LD_CAL_EITSC_SCHEDULE_ACQUIRED);
        }

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "CheckAndScheduleServiceEitsc",
                 "status : %d ", status));

        EVENT_LIST_SEM_POST();
    }
}


/******************************************************************************
 *
 *  Function Name : CAL_ScheduleEITService_Clbk
 *  Description   :
 *  Params        : none
 *
 *  Returns       : none
 *
 *  NOTE          : Make sure this will be called only in cal task context
 ******************************************************************************/

static int32_t CAL_ScheduleEITService_Clbk(DBS_SERVICE_INFO  *serv_info,
                                           void              *user_info)
{
    CAL_EVENT_INFO_REQ cal_ev_info_req = {0};
    int sql_status = SQLITE_OK;
    ULONG loading_stage = (serv_info->system_flags & BIT_EIT_LOADING_STAGE) >> EIT_LOADING_STAGE_BIT_POSITION;
    ULONG timer_id = INVALID_TIMER_ID;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "CAL_ScheduleEITService_Clbk",
             "START "));

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "CAL_ScheduleEITService_Clbk",
             "serv_ref: %d %d %d loading_stage: %d",
             serv_info->serv_ref.service_id, serv_info->serv_ref.transport_stream_id,
             serv_info->serv_ref.original_network_id, loading_stage));

    /* Based on loading stage decide what to do */
    switch(loading_stage)
    {
        /* It means yet to schedule EIT for this service */
        case CDB_LD_CAL_SCHEDULE_EITSC:
        {
            /* Inband eit we request service after service */
            cal_ev_info_req.num_of_services = 1;

            CopyServiceRefFromSourceToDest(&(cal_ev_info_req.service_ref), &serv_info->serv_ref, 1);

            GetStartTimeAndEndTime(&cal_ev_info_req);

            if(OK == InbandScheduleRequest(&cal_ev_info_req))
            {
                /* set the laoding stage us 'is in progress' */
                if(OK == CAL_IP_Serv_SetLoadingStage(serv_info->serv_ref,CDB_LD_CAL_SCHEDULE_EITSC_IN_PROGRESS))
                {
                    sql_status = SQLITE_DONE;
                }
            }
        }
        break;

        case CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED_ALL_RETRY:
        case CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED_ALL_RETRY:
        case CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED:
        case CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED:
        {
            if(g_sch_handle.cache_retry_count < MAX_INBAND_RETRY_COUNT)
            {
                if((loading_stage == CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED) ||
                    (loading_stage == CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED))
                {
                    g_sch_handle.cache_retry_count ++;

                     CAL_MSG_L2((CORE_SEVERITY_NONE,
                                         INS_FILE_LINE,
                                         "CAL_ScheduleEITService_Clbk",
                                         "Retry Iteration [%d]",g_sch_handle.cache_retry_count));

                    if(OK == CAL_IP_Serv_SetLoadingStage(serv_info->serv_ref,CDB_LD_CAL_SCHEDULE_EITSC))
                    {
                        ClearEventListTimer();
                        timer_id = SetCmdcSiTimer(CAL_EITSC_RETRY_TIME, CAL_EV_INBAND_CACHE_RETRY);
                        SetEventListTimerId(timer_id);

                        sql_status = SQLITE_DONE;
                    }
                }
            }
            else
            {
                if((CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED == loading_stage) ||
                   (CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED == loading_stage))
                {
                    UpdateInbadSchAcqComplete(serv_info->serv_ref, loading_stage);
                }
            }
        }
        break;

        case CDB_LD_CAL_SCHEDULE_EITSC_IN_PROGRESS:
            sql_status = SQLITE_DONE;
            break;

        default:
        break;
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "CAL_ScheduleEITService_Clbk",
             "sql_status %d",sql_status));

    return sql_status;
}


/****************************************************************************
*
*  Function Name:  UpdateInbadSchAcqComplete
*  Description   : Disable EIT acquisition
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
/*CR01476313*/
static void UpdateInbadSchAcqComplete(SERVICE_REF serv_ref, ULONG loading_stage)
{
    /*Update  Failure Status to FAILED ALL RETRY status so that we dont retry on Service List Update*/

    if(loading_stage == CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED)
    {
        UpdateEITRetryInfo();

        CAL_IP_Serv_SetLoadingStage(serv_ref,CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED_ALL_RETRY);
    }
    else if(loading_stage == CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED)
    {
        UpdateEITRetryInfo();

        CAL_IP_Serv_SetLoadingStage(serv_ref,CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED_ALL_RETRY);
    }
    else
    {
        /* This is to ensure, on service list update EIT scheduling should not be triggered */
        ResetEnableEIT();

        InbandSchAcquisitionComplete();
    }
}



/****************************************************************************
*
*  Function Name:  ResetEnableEIT
*  Description   : Disable EIT acquisition
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/
/*CR01476313*/
static void ResetEnableEIT(void)
{
    f_cal_eit_class[INDX_EITSC_FINISH_SCH_ORDER] = NULL;
    /*This Function Pointer will be set when application calls FinishScheduleOrder */
}


/******************************************************************************
 *
 *  Function Name : Cal_GridWindowRequestTimeout
 *  Description   : In case of sync grid window request, timer will be set for
 *                  each request, on timeout the request will be abandoned
 *
 *  Params        : [IN] CAL_SESSION *cal_session          cal session
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS Cal_GridWindowRequestTimeout(CAL_SESSION *cal_session)
{
    STATUS ret_status = NOT_OK;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_GridWindowRequestTimeout",
             "Grid window request timed out for cal request id [%u] cmdc request id [%u]",
             cal_session->req_id,cal_session->cmdc_req_handle));

    //ret_status =
    cal_session->cal_info_request.info_req.cmdc_req.grid_window_req.callback((void *)cal_session);

       /*Destroying Handles on timeout*/
    DestroyHandlesOnTimeout(cal_session);

    /* Release Session object */
    ret_status |= ReleaseCalSessionObj(cal_session);

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : DestroyHandlesOnTimeout
 *  Description   : In case of grid window request timeout, the property collection handle and the
 *
 *  Params        : [IN] CAL_SESSION *cal_session          cal session
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void DestroyHandlesOnTimeout(CAL_SESSION *cal_session)
{
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "DestroyHandlesOnTimeout",
             "Destroying Handles on Timeout"));

    (void)CMDC_API_Destroy_PropertyCollection((uint32_t)GetCmdcClientRegisteredHandle(),
                                                cal_session->prop_coll_handle);

    (void)CMDC_API_Destroy_Request(cal_session->cmdc_req_handle);
}

/******************************************************************************
 *
 *  Function Name : Cal_GetInbandEventDescription
 *  Description   : Gets the event synopsis for the requested ip service event
 *                  if the event is available in cache
 *
 *  Input Params  : [IN]     const DVB_EVENT_REF *dvb_event_ref
 *                  [OUT]    UBYTE *event_description
 *                  [IN/OUT] USHORT *max_size
 *
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_GetInbandEventDescription(const DVB_EVENT_REF *dvb_event_ref,
                                     UBYTE *event_description,
                                     USHORT *max_size)
{
    STATUS ret_status = NOT_OK;
    STATUS time_status = ERROR;
    NDS_TIME current_time = {0};
    UBYTE max_size_in_byte = *max_size;

    /* get the current time */
    time_status = GetUtcNdsCurrentTime(&current_time);

    if(OK == time_status)
    {
        ret_status = DVBSI_SchEventDescription(dvb_event_ref,
                                               &current_time,
                                               event_description,
                                               &max_size_in_byte,
                                               TRUE);
        *max_size = max_size_in_byte;
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name:  Eitsc_GetNumServices
*  Description   : Get number of service
*  Parameters    :
*  Returns       : Number of services
*
*****************************************************************************/
ULONG Eitsc_GetNumServices(void)
{
    DBS_GET_NUM_SERVICE_FILTER filter = {{0},};
    uint16_t service_count = 0;
    uint16_t service_count_bat = 0;

    /* Fetch all IP services including primary and secondary service */
    filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
    filter.flags_which_set = BIT_SERVICE_IN_IP;
    (void)DBS_DB_GetNumberOfService(&filter, &service_count);

    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
        /*OTT services are IP services and IPMC services are BAT services in IPMC OTT mode*/
        filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
        filter.flags_which_set = BIT_SERVICE_IN_BAT;
        (void)DBS_DB_GetNumberOfService(&filter, &service_count_bat);
        service_count = service_count + service_count_bat;
    }

    return service_count;
}
/****************************************************************************
*
*  Function Name:  Eitsc_GetServiceRef
*  Description   :Get service reference of a service
*  Parameters    :
*  Returns       : service reference
*
*****************************************************************************/
STATUS Eitsc_GetServiceRef(USHORT ip_service_index, SERVICE_REF *serv_ref)
{
    CAL_MSG((CORE_SEVERITY_CRITICAL,
            INS_FILE_LINE,
            "Eitsc_GetServiceRef", "Not supported"));

    return 0; /* Unused currently */
}

/*******************************************************************************
 *
 *  Function Name : ProcessSchEventInfoInCAL
 *  Description   : This function will return the event information for the first
 *                     : event in a service, which starts after event_start_time
 *  Parameters    : CAL_CR_EVENT_DATA  * cal_event_data
 *                      :     -pointer to the structure to which event data has to be copied
 *                      : USHORT event_start_time
 *                      :     - time for which event search has to be done
 *                      : ULONG *event_indx
 *                      :     - pointer to the index of the structure.
 *  Changes       : CAL_CR_EVENT_DATA  * cal_event_data, ULONG *event_indx
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
 /* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
STATUS ProcessSchEventInfoInCAL(CAL_CR_EVENT_DATA* cal_event_data, ULONG event_start_time,
                                            ULONG *event_indx)
{
    STATUS status = NOT_OK;
    /* TODO : query has to be implemeted to fetch the data from EIT DB */

    return (status);
}

#endif /* IP_CMDC_SI_CLIENT */

