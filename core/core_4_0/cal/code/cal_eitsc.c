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
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"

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

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_util.h"
#include "cal_common.h"

#define CAL_EITSC_RETRY_TIME (5 * 50)

static CAL_SCH_HANDLE g_sch_handle;

typedef void (*CAL_ENABLE_EIT)(void);

typedef enum
{
    INDX_EITSC_FINISH_SCH_ORDER = 0,
    INDX_TDT_AVAILABLE,
    INDX_SERVICE_LIST_ACQUIRED,
    MAX_EIT_HANDLERS
}F_CAL_ENABLE_EIT_INDX;

static CAL_ENABLE_EIT f_cal_eit_class[MAX_EIT_HANDLERS]; /*[0]One when application registers eit,
                                             [1]the other when tdt arrives
                                             [2]one when servicelist gets acquired */

/* Function Prototypes */
static void DestroyHandlesOnTimeout(CAL_SESSION *cal_session);
static BOOLEAN CheckIsEitServiceRegistered(const SERVICE_REF *service_ref);
static BOOLEAN CheckIsEitServiceEnabled(const SERVICE_REF *service_ref);
static ULONG Eitsc_GetNumEvents(USHORT service_index);
static void Eitsc_PrintServiceDetails(USHORT service_index);
static BOOLEAN Eitsc_IsServiceScheduled(USHORT service_index);
static CAL_EITSC_SERVICE *Eitsc_GetEitServiceList(USHORT service_index);
static CAL_EVENT_INFO *Eitsc_GetEitInfo(USHORT service_index);
extern void PostSemsNewEitscSubtable(const SERVICE_REF* this_service_ref);
void Eitsc_FreeServiceSchedule(USHORT service_index);
void Eitsc_UpdateServiceSchedule(USHORT service_index, const CAL_EITSC_SERVICE *eit_service);
BOOLEAN Eitsc_IsScheduleInProgress(USHORT service_index, const CAL_EITSC_SERVICE *eit_service);
static void ResetEnableEIT(void);

static void ScheduleEitSC_Required(CAL_EITSC_SERVICE *scheduledata);
static void ScheduleEitSC_NotRequired(CAL_EITSC_SERVICE *scheduledata);
static ULONG GetEventStartTime(CAL_EVENT_INFO *event_info);
static void CopyToCALCREventData(CAL_CR_EVENT_DATA* cal_event_data, CAL_EVENT_INFO *event_info);
static void ReArrangeEITList(USHORT serv_indx);
/*ULive01751045*/
static void TriggerEITScheduleRetry(void);
static BOOLEAN IsEITRetryRequired(UBYTE *count);
static void UpdateServiceScheduleState(CAL_EIT_STATUS eit_status);
static BOOLEAN CheckEITFailureStatus(void);
static void UpdateScheduleState(void);
static void SetAppropriateScheduleStatus(CAL_EITSC_SERVICE *eitsc_service, USHORT indx);

static BOOLEAN Eitsc_IsScheduleResponseFailed(USHORT service_index);
static BOOLEAN Eitsc_IsScheduleRequestFailed(USHORT service_index);
#ifdef FEATURE_DEBUG_DIAGNOSTICS
void static CalculateNumberOfCacheFailedServices(SERVICE_REF *failed_service_list_cache,
        ULONG no_of_services, USHORT *service_list_update_failed_count);

void static FillServiceRefForCacheUpdateFailedServices(
                     SERVICE_REF *failed_service_list_cache, USHORT buffer_size,
                     USHORT service_list_update_failed_count, UBYTE *diagnostics_info);

static BOOLEAN Eitsc_IsServiceScheduleFailedAllRetry(USHORT service_index);
static BOOLEAN Eitsc_IsServiceScheduleRequestFailedAllRetry(USHORT service_index);
static void CalculateNumberofCacheFailedRequest(ULONG num_of_services, USHORT *event_list_update_failed_Request);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

typedef void (*SCHEDULE_EITSC)(CAL_EITSC_SERVICE *scheduledata);

static SCHEDULE_EITSC ScheduleEitSC[] =  {
                                            ScheduleEitSC_Required,
                                            ScheduleEitSC_NotRequired
                                         };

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
    USHORT service_indx = 0;
    CAL_EVENT_INFO *mem_ptr = NULL;
    ULONG num_services = 0 ;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "GetInbandEitService",
             "Entry"));
    num_services = Eitsc_GetNumServices();

    for(service_indx = 0; service_indx < num_services; service_indx++)
    {
        if(OK == CompareServiceRef(Eitsc_GetServiceRef(service_indx), service_ref))
        {
            if((mem_ptr = Eitsc_GetEitInfo(service_indx) ))
            {
                *num_of_events = Eitsc_GetNumEvents(service_indx);
            }
            else
            {
                mem_ptr = NULL;
                *num_of_events = 0;

                CAL_MSG((CORE_SEVERITY_CAUTION,
                         INS_FILE_LINE,
                         "GetInbandEitService",
                         "Memory tag NULL"));
            }

            break;
        }
    }

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "GetInbandEitService",
             "Exit mem_ptr = %d",mem_ptr));

    return mem_ptr;
}

/******************************************************************************
*
*  Function Name : CalCheckForCRIDINFO
*  Description   : Checks if any event has valid push id or series id
*
*  Params        : [IN]    CAL_EVENT_INFO *eit_service_ptr
*
*
*  Returns       : TRUE or FALSE
*
******************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
BOOLEAN CalCheckForCRIDINFO(CAL_EVENT_INFO *event_info)
{
    BOOLEAN ret_status = FALSE;

    if( event_info->push_info.push_id != 0 || event_info->crid_info.series_id != 0 )
        ret_status = TRUE;

    return ret_status;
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
    CAL_EVENT_INFO *eit_service_events = eit_service_ptr;
    CAL_EVENT_INFO *ret_eit_service_events= NULL;
    ULONG event_indx = 0;

    CAL_MSG((CORE_SEVERITY_CAUTION,
             INS_FILE_LINE,
             "CAL_GetEventByEventId",
             "Entry"));

    if(NULL != eit_service_events)
    {
        for(event_indx = 0; event_indx < num_of_events; event_indx++)
        {
            if(eit_service_events[event_indx].event_id == event_id)
            {
                ret_eit_service_events = &eit_service_events[event_indx];
                break;
            }
        }

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "CAL_GetEventByEventId",
                 "Exit ret_eit_service_events = %d",ret_eit_service_events));
    }

    return ret_eit_service_events;
}


/******************************************************************************
*
*  Function Name : GetCalEventDescription
*  Description   : Get the cal event description
*
*  Params        : [IN]    DVB_EVENT_REF *dvb_event_ref
*                : [IN]    NDS_TIME *date_time
*                : [OUT]   UBYTE *event_description
*                :[IN/OUT] max size
*
*  Returns       : STATUS
*
******************************************************************************/
/*ULive01502235 [HEADEND] [ASTRO_5C_PVR-SAT-5C-098]The Video Mosaic application is not working properly*/
STATUS GetCalEventDescription(const DVB_EVENT_REF *dvb_event_ref, UBYTE *event_description, UBYTE *max_size)
{
    SERVICE_REF serv_ref = {0};
    CAL_EVENT_INFO *event_info = NULL;
    CAL_EVENT_INFO *event_detail = NULL;
    ULONG num_of_events = 0;
    STATUS status = NOT_OK;
    USHORT max_value = *max_size;
    UBYTE err = OS_TIMEOUT;

    GET_SERVICE_REF(serv_ref, dvb_event_ref);

    /*ULive01728230 */
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        event_info = GetInbandEitService(&serv_ref, &num_of_events);

        if (event_info != NULL)
        {
            event_detail = CAL_GetEventByEventId(event_info, dvb_event_ref->event_id,num_of_events);

            if (event_detail != NULL)
            {
                CopyStringFromSourceToDestBuffer(event_detail->synopsis_mem_block.ptr,
                event_description,
                event_detail->synopsis_length,
                &max_value);
                *max_size = (UBYTE)max_value;
                status = OK;
            }
        }

        EVENT_LIST_SEM_POST();
    }

    return status;
}

/******************************************************************************
*
*  Function Name : GetCalEventRecordReplayinfo
*  Description   : Get the cal RecordReplayinfo description
*
*  Params        : [IN]    DVB_EVENT_REF *dvb_event_ref
*
*                : [OUT]   UBYTE *recordreplayinfo
*
*
*  Returns       : STATUS
*
******************************************************************************/

STATUS GetCalEventRecordReplayinfo(const DVB_EVENT_REF *dvb_event_ref, UBYTE *recordreplayinfo)
{
	SERVICE_REF serv_ref = {0};
	CAL_EVENT_INFO *event_info = NULL;
	CAL_EVENT_INFO *event_detail = NULL;
	ULONG num_of_events = 0;
	UBYTE err = OS_TIMEOUT;
	STATUS status = NOT_OK;

	GET_SERVICE_REF(serv_ref, dvb_event_ref);
	EVENT_LIST_SEM_PEND(err);

	if (OS_NO_ERR == err)
    {
        event_info = GetInbandEitService(&serv_ref, &num_of_events);

        if (event_info != NULL)
        {
            event_detail = CAL_GetEventByEventId(event_info, dvb_event_ref->event_id,num_of_events);

            if (event_detail != NULL)
            {
                *recordreplayinfo=event_detail->record_replay_access_info;
				status=OK;
            }
        }

        EVENT_LIST_SEM_POST();
    }

    return status;



}


/******************************************************************************
*
*  Function Name : CopyStringFromSourceToDestBuffer
*  Description   : Copy string from source buffer to destination buffer
*
*  Params        : [IN]  const UBYTE *source_string
*                : [IN]  USHORT source_len
*                : [OUT] UBYTE *destination_buffer
*                : [OUT] USHORT *dest_len
*
*  Returns       : none
*
******************************************************************************/
void CopyStringFromSourceToDestBuffer(const UBYTE *source_string,
                                      UBYTE *destination_buffer,
                                      USHORT source_len,
                                      USHORT *dest_len)
{
    USHORT usable_length = source_len;

    if((NULL != source_string) && (NULL != destination_buffer))
    {
        if(0 < source_len)
        {
            if (source_string[0] == UTF8_PREFIX)
            {
                if ((source_len+1) > dest_len[0])
                {
                    usable_length = (dest_len[0] - 1);
                }
            }
            else if (source_string[0] == UNICODE_PREFIX)
            {
                if ((source_len+2) > dest_len[0])
                {
                    usable_length = (dest_len[0] - 2);
                }

                /*Unicode are read 2 bytes at a time starting at odd index*/
                if ((usable_length % 2) == 0)
                {
                    usable_length-=1;
                }
            }


            (void)memcpy((void*)destination_buffer,
                                      (void*)source_string,
                                      usable_length);

            if (source_string[0] == UTF8_PREFIX)
            {
                destination_buffer[usable_length] = STRING_TERMINATOR;
                dest_len[0] = (usable_length + 1);
            }
            else if (source_string[0] == UNICODE_PREFIX)
            {
                /* UTF 16 requires 2 NULL characters at the end */
                destination_buffer[usable_length] = STRING_TERMINATOR;

                destination_buffer[usable_length + 1] = STRING_TERMINATOR;

                dest_len[0] = (usable_length + 2);
            }
        }
        else
        {
            dest_len[0] = 0;
            destination_buffer[0] = STRING_TERMINATOR;
        }
    }

    return;
}

/******************************************************************************
*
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
             "Servicelist acquired, now schedule EIT"));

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
*  Function Name : CalCheckIsEitServiceEnabled
*  Description   : Checks if the eit service is already enabled
*
*  Params        : [IN] const SERVICE_REF *service_ref
*
*  Returns       : BOOLEAN eit_service_enabled
*
******************************************************************************/
/*Not required to be Protected by Semaphore as the count is updated in App Context*/
static BOOLEAN CheckIsEitServiceRegistered(const SERVICE_REF *service_ref)
{
    ULONG indx = 0;
    BOOLEAN eit_service_registered = FALSE;
    ULONG num_services = 0;

    num_services = Eitsc_GetNumServices();

    while(indx < num_services)
    {
        if( OK == CompareServiceRef(service_ref, Eitsc_GetServiceRef(indx)))
        {
            eit_service_registered = TRUE;
            break;
        }
        indx++;
    }

    return eit_service_registered;
}


/****************************************************************************
*
*  Function Name:  CheckIsEitServiceEnabled
*  Description   : Check if service is enabled for EIT schedule
*  Parameters    :
*  Returns       : TRUE if service is enabled for EIT schedule, else FALSE
*
*****************************************************************************/
/*Semaphore Protection is done in the caller of this function*/
static BOOLEAN CheckIsEitServiceEnabled(const SERVICE_REF *service_ref)
{
    SERVICE_LIST* p_service_list = NULL;
    BOOLEAN eit_service_enabled = FALSE;

    if (NULL != (p_service_list = Cal_GetServiceFromServiceListByReference(service_ref))&&
        (0 != p_service_list->service_info.eitsc_flag))
    {
        eit_service_enabled = TRUE;
    }

    return eit_service_enabled;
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
    STATUS ret_status = ERROR;
    ULONG service_index = 0;
    BOOLEAN eit_already_enabled = FALSE;
    CAL_EITSC_SERVICE *eit_service = NULL;
    UBYTE err = OS_TIMEOUT;
    UBYTE error = OS_TIMEOUT;


    eit_already_enabled = CheckIsEitServiceRegistered(service_ref);

    PRINT_ON_COND((eit_already_enabled == TRUE),
            (CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_EnableEitService", "service ref %u %u %u is already Registered",
            service_ref->service_id,
            service_ref->transport_stream_id,
            service_ref->original_network_id))

    if(FALSE == eit_already_enabled)
    {
        service_index = Eitsc_GetNumServices();
        PRINT_ON_COND((CAL_MAX_NUMBER_OF_SERVICES<service_index),
        (CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_EnableEitService", "service_ref %u %u %u",
        service_ref->service_id,
        service_ref->transport_stream_id,
        service_ref->original_network_id))

        if(CAL_MAX_NUMBER_OF_SERVICES >= service_index)
        {
            SERVICE_LIST_SEM_PEND(error);

            if (OS_NO_ERR == error)
            {
                eit_already_enabled = CheckIsEitServiceEnabled(service_ref);

                SERVICE_LIST_SEM_POST();
            }

            PRINT_ON_COND((eit_already_enabled == FALSE),
                      (CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_EnableEitService", "eitsc flag not enabled serv ref %u %u %u",
                      service_ref->service_id,
                      service_ref->transport_stream_id,
                      service_ref->original_network_id))

            /* Get cmdc service id from service list table */
            if(eit_already_enabled)
            {
                /*ULive01728230*/
                EVENT_LIST_SEM_PEND(err);

                if (OS_NO_ERR == err)
                {
                    eit_service = Eitsc_GetEitServiceList(service_index);

                    SET_CMDC_SCHEDULE_STATUS(eit_service->schedule_status, CAL_SCHEDULE_EITSC);

                    COPY_SERV_REF(&eit_service->service_ref, service_ref);

                    g_sch_handle.no_of_service++;

                    EVENT_LIST_SEM_POST();
                }

                CAL_MSG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         "Cal_EnableEitService",
                         "service_ref %u %u %u",
                         service_ref->service_id,
                         service_ref->transport_stream_id,
                         service_ref->original_network_id));

                ret_status = OK;
            }
        }
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name : IsServiceRefValid
*  Description   : Check if service reference is valid
*  Parameters    : SERVICE REF
*  Returns       : boolean
*
*****************************************************************************/
BOOLEAN IsServiceRefValid(const SERVICE_REF *service_ref)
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
    USHORT service_indx = 0;
    CAL_EITSC_SERVICE *eit_service_list = NULL;
    UBYTE err = OS_TIMEOUT;

    PRINT_SERVICE_REF(*service_ref);

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        if(TRUE == IsServiceRefValid(service_ref))
        {
            for(service_indx  = 0; ((g_sch_handle.no_of_service)&&(service_indx < CAL_MAX_NUMBER_OF_SERVICES)); service_indx++)
            {
                if(OK == CompareServiceRef(service_ref, Eitsc_GetServiceRef(service_indx)))
                {
                    eit_service_list = Eitsc_GetEitServiceList(service_indx);

                    ret_status = CAL_FreeEitService(&eit_service_list->mem_block_log,
                                 eit_service_list->num_of_events);

                    memset((void*)eit_service_list, 0, sizeof(CAL_EITSC_SERVICE));

                    ReArrangeEITList(service_indx + 1);

                    g_sch_handle.no_of_service--;

                    ret_status = OK;
                    break;
                }
            }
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
*  Function Name : ReArrangeEITList
*  Description   : Rearranges the remaining entries after the index of the service which has been
*                       removed
*
*  Params        : none
*  Returns       : none
*
******************************************************************************/
static void ReArrangeEITList(USHORT serv_indx)
{
    USHORT indx = 0;
    USHORT serv_count = (USHORT)Eitsc_GetNumServices();
    CAL_EITSC_SERVICE *src = NULL;
    CAL_EITSC_SERVICE *dest = NULL;

    /* serv count will still have old value and we will start from the index after the service which we have
        removed */
    for (indx = serv_indx ; indx < serv_count ; indx++)
    {
        src = Eitsc_GetEitServiceList(indx);

        /*We will copy to the prev indx which is already cleared */
        dest = Eitsc_GetEitServiceList(indx - 1);

        if ((NULL != src) && (NULL != dest))
        {
            memcpy((void *)dest, (void *)src, sizeof(CAL_EITSC_SERVICE));

            /*Clear the contents of the index which we have already copied */
            memset((void *)src, 0, sizeof(CAL_EITSC_SERVICE));
        }
    }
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
    ULONG service_indx = 0;
    ULONG num_services = 0;
    CAL_EITSC_SERVICE *eitsc_service = NULL ;
    UBYTE err = OS_TIMEOUT;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_DisableAllEitServices",
             "Disabling all EIT services from the cache"));

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        num_services = Eitsc_GetNumServices();

        for(service_indx = 0; service_indx < num_services; service_indx++)
        {
            eitsc_service = Eitsc_GetEitServiceList(service_indx);

            if(0 != eitsc_service->num_of_events)
            {
                (void)CAL_FreeEitService(&eitsc_service->mem_block_log,
                eitsc_service->num_of_events);
            }
        }

        Cal_ResetEitServices();

        EVENT_LIST_SEM_POST();
    }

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
*                : ULONG num_of_service    number of services
*
*  Returns       : none
*
******************************************************************************/
void ProcessInbandSchResp(const CAL_EITSC_SERVICE *eit_service,
                          ULONG no_of_service)
{
    USHORT index_1 = 0;
    USHORT index_2 = 0;
    ULONG num_services = 0;
    UBYTE err = OS_TIMEOUT;

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessInbandSchResp","num_of_service %u",no_of_service));

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        num_services = Eitsc_GetNumServices();

        for(index_1 = 0; index_1 < no_of_service; index_1++)
        {
            for(index_2 = 0; index_2 < num_services; index_2++)
            {
                if(TRUE == Eitsc_IsScheduleInProgress(index_2, eit_service))
                {
                    Eitsc_FreeServiceSchedule(index_2) ;

                    Eitsc_UpdateServiceSchedule(index_2, eit_service) ;

                    Eitsc_PrintServiceDetails(index_2);

                    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ProcessInbandSchResp","post sems monitoring event(DBM_EV_SEMS_NEW_EITSC_SUBTABLE) to DBMAN"));

#ifdef IP_CMDC_SI_CLIENT
                    /*post the DBM_EV_SEMS_NEW_EITSC_SUBTABLE event to DBMAN    */
                    PostSemsNewEitscSubtable(Eitsc_GetServiceRef(index_2));
#endif
                    break;
                }
            }
        }
        EVENT_LIST_SEM_POST();
    }

    /* service_etisc_cache_retry_count is used to keep a track of the number of times EITSC
            is requested for a service when the schedule could not be acquired due to server error
            or communicatin error with the server. Resetting the count here while swtiching to next
            service */
    ResetEitscRetryCountForServerError();
    
    /* Schedule eitsc for other services */
    CheckAndScheduleServiceEitsc();

    return;
}


/****************************************************************************
*
*  Function Name:  Eitsc_FreeServiceSchedule
*  Description   : Free inband info for a particular service
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
/*Semaphore protection done in the caller of this function*/
void Eitsc_FreeServiceSchedule(USHORT service_index)
{
    CAL_EITSC_SERVICE *eitsc_service = NULL ;

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "FreeServiceSchedule",
             "Free memory tag"));

    eitsc_service = Eitsc_GetEitServiceList(service_index);

    if(OK != CAL_FreeEitService(&eitsc_service->mem_block_log,
                                 eitsc_service->num_of_events))
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "ProcessInbandSchResp",
                 "ERROR: CAL_FreeEitService failed"));
    }

    eitsc_service->num_of_events = 0;
}


/****************************************************************************
*
*  Function Name:  Eitsc_UpdateServiceSchedule
*  Description   : Update inband info of a service
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
void Eitsc_UpdateServiceSchedule(USHORT service_index, const CAL_EITSC_SERVICE *eit_service)
{
    COPY_EVENT_MEM_BLOCK_LOG(&g_sch_handle.eit_service_list[service_index].mem_block_log,
                                &eit_service->mem_block_log);
    g_sch_handle.eit_service_list[service_index].num_of_events = eit_service->num_of_events;
    g_sch_handle.eit_service_list[service_index].schedule_status = CAL_EITSC_AQUIRED;
}


/****************************************************************************
*
*  Function Name:  Eitsc_IsScheduleInProgress
*  Description   : Is inband acquisition in progress for a service
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
BOOLEAN Eitsc_IsScheduleInProgress(USHORT service_index, const CAL_EITSC_SERVICE *eit_service)
{
    BOOLEAN eitsc_in_progress = FALSE;

    if((CAL_SCHEDULE_EITSC_IN_PROGRESS == g_sch_handle.eit_service_list[service_index].schedule_status)&&
       (OK == CompareServiceRef(&(eit_service->service_ref), &(g_sch_handle.eit_service_list[service_index].service_ref))))
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        eitsc_in_progress = TRUE;
    }

    return eitsc_in_progress;
}

/******************************************************************************
*
*  Function Name : EitscScheduleInProgress
*  Description   : Checks of EITSC Schedule is in Progress for the given service index
*  Params        : ULONG service_index
*  Returns       : BOOLEAN
*
******************************************************************************/
/*ULive01715122*/
BOOLEAN IsEitscScheduleInProgress(ULONG service_index)
{
    return (CAL_SCHEDULE_EITSC_IN_PROGRESS == g_sch_handle.eit_service_list[service_index].schedule_status)? TRUE:FALSE;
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
void UpdateFailureStatus(ULONG service_index, CAL_EIT_STATUS eit_status)
{
    g_sch_handle.eit_service_list[service_index].schedule_status = eit_status;

    CAL_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "UpdateFailureStatus",
                         "Inband Acq Failed serv id [%d] TS id [%d] NetId [%d]", g_sch_handle.eit_service_list[service_index].service_ref.service_id,
                                                                          g_sch_handle.eit_service_list[service_index].service_ref.transport_stream_id,
                                                                          g_sch_handle.eit_service_list[service_index].service_ref.original_network_id));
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
    USHORT service_indx = 0;
    ULONG num_services = 0;
    CAL_EITSC_SERVICE *eit_service_list = NULL ;
    UBYTE err = OS_TIMEOUT;

     /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        num_services = Eitsc_GetNumServices();

        /* In order to reschedule eventlist for any update, need to change the schedule
        status for each service */
        for(service_indx = 0; service_indx < num_services; service_indx++)
        {
            eit_service_list = Eitsc_GetEitServiceList(service_indx) ;

            SET_CMDC_SCHEDULE_STATUS(eit_service_list->schedule_status, CAL_SCHEDULE_EITSC);
        }

        EVENT_LIST_SEM_POST();
    }
}


/****************************************************************************
*
*  Function Name:  getNextFromScheduleTable
*  Description   : Get next service for which inband must be scheduled
*  Parameters    :
*  Returns       : CAL_EITSC_SERVICE *eit_service_list
*
*****************************************************************************/
/*Semaphore Protection don in the caller of this function*/
static CAL_EITSC_SERVICE * getNextFromScheduleTable()
{
    USHORT service_indx = 0;
    CAL_EITSC_SERVICE * ret_scheduledata = NULL;
    ULONG num_services = 0;

    num_services = Eitsc_GetNumServices();

    for(service_indx = 0; service_indx < num_services; service_indx++)
    {
        if(Eitsc_IsServiceScheduled(service_indx))
        {
            ret_scheduledata = Eitsc_GetEitServiceList(service_indx);
            break;
        }
    }

    return ret_scheduledata;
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

    PRINT_SERVICE_REF((cal_ev_info_req->service_ref[0]));

}


/****************************************************************************
*
*  Function Name:  ScheduleEitSC_Required
*  Description   : Schedule inband for required service
*  Parameters    : [In] CAL_EITSC_SERVICE * scheduledata
*  Returns       : none
*
*****************************************************************************/
static void ScheduleEitSC_Required(CAL_EITSC_SERVICE * scheduledata)
{
    CAL_EVENT_INFO_REQ cal_ev_info_req = {0} ;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ScheduleEitSC_Required", "Schedule eit for next service"));

    cal_ev_info_req.num_of_services = 1; /* Inband eit we request service after service */

    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    CopyServiceRefFromSourceToDest(cal_ev_info_req.service_ref, &(scheduledata->service_ref), 1);

    SET_CMDC_SCHEDULE_STATUS(scheduledata->schedule_status, CAL_SCHEDULE_EITSC_IN_PROGRESS);

    GetStartTimeAndEndTime(&cal_ev_info_req);

    /* Schedule inband eit */
    InbandScheduleRequest(&cal_ev_info_req);
}


/****************************************************************************
*
*  Function Name:  ScheduleEitSC_NotRequired
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void ScheduleEitSC_NotRequired(CAL_EITSC_SERVICE * scheduledata)
{
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "ScheduleEitSC_NotRequired",
             "Check Retry Required"));
/*ULive01751045*/
    if (IsEITRetryRequired(&g_sch_handle.cache_retry_count))
    {
         CAL_MSG_L2((CORE_SEVERITY_NONE,
                             INS_FILE_LINE,
                             "ScheduleEitSC_NotRequired",
                             "Retry Iteration [%d]",g_sch_handle.cache_retry_count));

        UpdateServiceScheduleState(CAL_SCHEDULE_EITSC);

        TriggerEITScheduleRetry();
    }
    else
    {
        /*Update  Failure Status to FAILED ALL RETRY status so that we dont retry on Service List Update*/
        UpdateEITRetryInfo();

        /* This is to ensure, on service list update EIT scheduling should not be triggered */
        ResetEnableEIT();

        InbandSchAcquisitionComplete();
    }
}
/*ULive01751045*/
/****************************************************************************
*
*  Function Name:  TriggerEITScheduleRetry
*  Description   : Does a Self Post to CAL to Trigger EITSC
*  Parameters    :None
*  Returns       :None
*
*****************************************************************************/
static void TriggerEITScheduleRetry(void)
{
    /*Do a self post to CAL Task to Start Scheduling EIT */
       if (OS_NO_ERR != OSQEasyPost(NULL,
                                                    0,
                                                    CAL_EV_QUEUE,
                                                    GetCalTaskSourceId(),
                                                    GetCalTaskSourceId(),
                                                    CAL_EV_INBAND_CACHE_RETRY))
       {

           CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "TriggerEITScheduleRetry","OSQEasyPost Failed!!!"));
       }
}

/****************************************************************************
*
*  Function Name:  UpdateEITRetryInfo
*  Description   : Resets the Parameters related with EIT
*  Parameters    :None
*  Returns       :None
*
*****************************************************************************/
void UpdateEITRetryInfo(void)
{
    g_sch_handle.cache_retry_count = 0;

    UpdateScheduleState();
}

/****************************************************************************
*
*  Function Name:  IsEITRetryRequired
*  Description   : Checks if EIT Retry is Required
*  Parameters    :UBYTE *count
*  Returns       :BOOLEAN
*
*****************************************************************************/
static BOOLEAN IsEITRetryRequired(UBYTE *count)
{
    BOOLEAN retry_req = FALSE;

    if ((*count < MAX_INBAND_RETRY_COUNT) && (TRUE == CheckEITFailureStatus()))
    {
        (*count)++;
        retry_req = TRUE;
    }

    return retry_req ;
}

/****************************************************************************
*
*  Function Name:  UpdateServiceScheduleState
*  Description   : Updates the status based on Request and Resposne failed
*  Parameters    :CAL_EIT_STATUS eit_status
*  Returns       :None
*
*****************************************************************************/
static void UpdateServiceScheduleState(CAL_EIT_STATUS eit_status)
{
    USHORT indx = 0;
    USHORT eitsc_num_services = 0;
    CAL_EITSC_SERVICE *eitsc_service = NULL;

    eitsc_num_services = (USHORT)Eitsc_GetNumServices();

    for (indx = 0; indx < eitsc_num_services; indx ++)
    {
		if ((Eitsc_IsScheduleResponseFailed(indx)) || (Eitsc_IsScheduleRequestFailed(indx)))
        {
            eitsc_service = Eitsc_GetEitServiceList(indx);

            if (NULL != eitsc_service)
            {
                SET_CMDC_SCHEDULE_STATUS(eitsc_service->schedule_status, eit_status);
            }
        }
    }
}

/****************************************************************************
*
*  Function Name:  UpdateScheduleState
*  Description   : Updates the schedule status of every service
*  Parameters    :none
*  Returns       :None
*
*****************************************************************************/
/*ULive01912975*/
static void UpdateScheduleState(void)
{
    USHORT indx = 0;
    USHORT eitsc_num_services = 0;
    CAL_EITSC_SERVICE *eitsc_service = NULL;

    eitsc_num_services = (USHORT)Eitsc_GetNumServices();

    for (indx = 0; indx < eitsc_num_services; indx ++)
    {
        if ((Eitsc_IsScheduleResponseFailed(indx))|| (Eitsc_IsScheduleRequestFailed(indx)))
        {
            eitsc_service = Eitsc_GetEitServiceList(indx);

            if (NULL != eitsc_service)
            {
                SetAppropriateScheduleStatus(eitsc_service, indx);
            }
        }
    }
}

/****************************************************************************
*
*  Function Name:  SetAppropriateScheduleStatus
*  Description   : Sets the state of the service based on Request/Response failure
*                  status
*  Parameters    :none
*  Returns       :None
*
*****************************************************************************/
/*ULive01912975*/
static void SetAppropriateScheduleStatus(CAL_EITSC_SERVICE *eitsc_service, USHORT indx)
{
	if (Eitsc_IsScheduleResponseFailed(indx))
	{
		SET_CMDC_SCHEDULE_STATUS(eitsc_service->schedule_status, CAL_SCHEDULE_EITSC_RESPONSE_FAILED_ALL_RETRY);
	}
	else if (Eitsc_IsScheduleRequestFailed(indx))
	{
		SET_CMDC_SCHEDULE_STATUS(eitsc_service->schedule_status, CAL_SCHEDULE_EITSC_REQUEST_FAILED_ALL_RETRY);
	}
}

/****************************************************************************
*
*  Function Name:  CheckEITFailureStatus
*  Description   : Check if any service has schedule status as failed
*  Parameters    :None
*  Returns       :BOOLEAN
*
*****************************************************************************/
static BOOLEAN CheckEITFailureStatus(void)
{
    BOOLEAN failure_status = FALSE;
    USHORT indx = 0;
    USHORT eitsc_num_services = 0;

    eitsc_num_services = (USHORT)Eitsc_GetNumServices();

    for (indx = 0; indx < eitsc_num_services; indx ++)
    {
		if ((Eitsc_IsScheduleResponseFailed(indx)) || (Eitsc_IsScheduleRequestFailed(indx)))
        {
            failure_status = TRUE;
            break;
        }
    }

    return failure_status;
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS

/****************************************************************************
*
*  Function Name:  Eitsc_IsServiceScheduleFailedAllRetry
*  Description   : Check if service has all try failed status
*  Parameters    : USHORT service_index
*  Returns       : TRUE if service has all try failed schedule status,else FALSE
*
*****************************************************************************/
/*ULive01912975*/
static BOOLEAN Eitsc_IsServiceScheduleFailedAllRetry(USHORT service_index)
{
	return (CAL_SCHEDULE_EITSC_RESPONSE_FAILED_ALL_RETRY == g_sch_handle.eit_service_list[service_index].schedule_status)? TRUE: FALSE;
}

/****************************************************************************
*
*  Function Name:  Eitsc_IsServiceScheduleFailedAllRetry
*  Description   : Check if service has all try failed Request
*  Parameters    : USHORT service_index
*  Returns       : TRUE if service has all try failed schedule status,else FALSE
*
*****************************************************************************/
/*ULive01912975*/
static BOOLEAN Eitsc_IsServiceScheduleRequestFailedAllRetry(USHORT service_index)
{
	return (CAL_SCHEDULE_EITSC_REQUEST_FAILED_ALL_RETRY == g_sch_handle.eit_service_list[service_index].schedule_status)?TRUE:FALSE;
}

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
    SYSTEMTIME_CLOCK_CALENDAR next_update_time = {0};

    if ((diagnostics_info != NULL) && (buffer_size != 0))
    {
        EVENT_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            if ((g_sch_handle.clock_calendar.day == 0) && (g_sch_handle.clock_calendar.month == 0)
                && (g_sch_handle.clock_calendar.year == 0) && (g_sch_handle.clock_calendar.hour == 0)
                && (g_sch_handle.clock_calendar.minute == 0) && (g_sch_handle.clock_calendar.second == 0))
            {
                snprintf((char *)diagnostics_info, buffer_size, "Last EIT(IP) Cached time = Time Not Available\r\n");
            }
            else
            {
                snprintf((char *)diagnostics_info, buffer_size, "Last EIT(IP) Cached time = %u-%u-%u, %02u:%02u:%02u\r\n",
                    g_sch_handle.clock_calendar.day, g_sch_handle.clock_calendar.month, g_sch_handle.clock_calendar.year,
                    g_sch_handle.clock_calendar.hour, g_sch_handle.clock_calendar.minute,
                    g_sch_handle.clock_calendar.second);
            }

            /* Next update time */
            if (SYSTEMTIME_STATUS_OK != GetNextCacheUpdateTime(EVENT_LIST_UPDATE, &next_update_time))
            {
                snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)), (buffer_size - strlen((char *)diagnostics_info)), "Next EIT(IP) Caching time = Time Not Available\r\n");
            }
            else
            {
                snprintf((char *)(diagnostics_info + strlen((char *)diagnostics_info)), (buffer_size - strlen((char *)diagnostics_info)), "Next EIT(IP) Caching time = %u-%u-%u, %02u:%02u:%02u\r\n",
                    next_update_time.day, next_update_time.month, next_update_time.year, next_update_time.hour, next_update_time.minute,
                    next_update_time.second);
            }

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
    USHORT event_list_update_successful_count = 0;
    USHORT event_list_update_failed_request_count = 0;
    USHORT event_list_update_failed_response_count = 0 ;
    SERVICE_REF *failed_event_list_cache= NULL;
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
                    failed_event_list_cache = (SERVICE_REF *)mem_obj.ptr;

                    /*  Logic to calculate the number of services for which the cache update failed */
                    CalculateNumberOfCacheFailedServices(failed_event_list_cache,  no_of_services,
                        &event_list_update_failed_response_count);

                    CalculateNumberofCacheFailedRequest(no_of_services, &event_list_update_failed_request_count);

                    event_list_update_successful_count = no_of_services - (event_list_update_failed_response_count + event_list_update_failed_request_count);

                    snprintf((char *)diagnostics_info, buffer_size , "EIT(IP) acq Success = %d, Failed Resp = %d, Failed Req = %u\r\n", 
                            event_list_update_successful_count, event_list_update_failed_response_count, event_list_update_failed_request_count);

                    if (event_list_update_failed_response_count)
                    {
                        FillServiceRefForCacheUpdateFailedServices(failed_event_list_cache,
                            buffer_size, event_list_update_failed_response_count, diagnostics_info);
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
*  Function Name:  CalculateNumberofCacheFailedRequest
*  Description   : Calculate the number of services for which event list cache
*                  Req failed
*  Parameters    :[IN] SERVICE_REF *failed_service_list_cache
*                      :[IN] ULONG no_of_services
*                      :[OUT] USHORT *service_list_update_failed_count
*  Returns       :void
*
*****************************************************************************/
/*ULive01912975*/
static void CalculateNumberofCacheFailedRequest(ULONG num_of_services, USHORT* event_list_update_failed_Request)
{
	USHORT count = 0;

	for (count = 0; count < num_of_services ; count++)
	{
		if (TRUE == Eitsc_IsServiceScheduleRequestFailedAllRetry(count))
		{
			(*event_list_update_failed_Request)++;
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
                (buffer_size - strlen((char *)diagnostics_info)), "EL Update Failed Resp SRefs \r\n");

            for (count = 0; (count < service_list_update_failed_count && ((buffer_size - strlen((char *)diagnostics_info)))) > 0; count++)
            {
                snprintf((char *)(diagnostics_info + (strlen((char *)diagnostics_info))), (buffer_size - strlen((char *)diagnostics_info)), "%d %d %d \r\n",
                    failed_service_list_cache[count].service_id, failed_service_list_cache[count].transport_stream_id,
                    failed_service_list_cache[count].original_network_id);
            }
        }
    }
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
    CAL_EITSC_SERVICE * Scheduledata = NULL;
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        Scheduledata = getNextFromScheduleTable();

        (*ScheduleEitSC[Scheduledata == NULL])(Scheduledata);

        EVENT_LIST_SEM_POST();
    }
}

/******************************************************************************
 *
 *  Function Name : RetryScheduleServiceEitscOnFailure
 *  Description   : Retries to schedule EITSC for service in case of 
 *                  server error or http communication error
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void RetryScheduleServiceEitscOnFailure(void)
{
    ULONG timer_id = INVALID_TIMER_ID;
    UBYTE err = OS_TIMEOUT;

    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {    
        if (IsEITRetryRequired(&g_sch_handle.service_etisc_cache_retry_count))
        {
            UpdateServiceScheduleState(CAL_SCHEDULE_EITSC);

            ClearEventListTimer();

            if (INVALID_TIMER_ID == GetEventListTimerId())
            {
                timer_id = SetCmdcSiTimer(CAL_EITSC_RETRY_TIME, CAL_EV_INBAND_CACHE_RETRY);
                SetEventListTimerId(timer_id);
            }
        }
        EVENT_LIST_SEM_POST();
    }
}

/******************************************************************************
 *
 *  Function Name : ResetEitscRetryCountForServerError
 *  Description   : Resets the EITSC retry count in case of server or communication error
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void ResetEitscRetryCountForServerError(void)
{
    if (0 != g_sch_handle.service_etisc_cache_retry_count)
    {
        g_sch_handle.service_etisc_cache_retry_count = 0;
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
             "Grid window request timed out for cal request id [%u] cmdc request id [%u]",cal_session->req_id,cal_session->cmdc_req_handle));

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
 *				request handle needs to be destroyed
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
    CAL_EVENT_INFO *cal_eit_service = NULL;
    CAL_EVENT_INFO *event_ptr = NULL;
    SERVICE_REF service_ref = {0};
    ULONG num_of_events = 0;
    STATUS ret_status = NOT_OK;
    UBYTE err = OS_TIMEOUT;

    DvbEventRefToServiceRef(&service_ref,dvb_event_ref);

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        cal_eit_service = GetInbandEitService(&service_ref, &num_of_events);

        PRINT_ON_COND((NULL == cal_eit_service),
        (CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetInbandEventDescription","ERROR: service 0x%x 0x%x 0x%x not found",
        service_ref.service_id,
        service_ref.transport_stream_id,
        service_ref.original_network_id))

        if(NULL != cal_eit_service)
        {
            event_ptr = CAL_GetEventByEventId(cal_eit_service, dvb_event_ref->event_id, num_of_events);

            PRINT_ON_COND((NULL == event_ptr),
            (CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetInbandEventDescription", "ERROR: event 0x%x 0x%x 0x%x 0x%x not found",
            dvb_event_ref->event_id,
            service_ref.service_id,
            service_ref.transport_stream_id,
            service_ref.original_network_id))

            if(NULL != event_ptr)
            {
                PRINT_ON_COND((NULL == event_ptr->synopsis_mem_block.tag),
                             (CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetInbandEventDescription","synopsis not present for the event 0x%x 0x%x 0x%x 0x%x",
                             dvb_event_ref->event_id,
                             service_ref.service_id,
                             service_ref.transport_stream_id,
                             service_ref.original_network_id))

                if(NULL != event_ptr->synopsis_mem_block.tag)
                {
                    /* Copy event synopsis */
                    CopyStringFromSourceToDestBuffer((UBYTE *)event_ptr->synopsis_mem_block.ptr,
                                                     event_description,
                                                     event_ptr->synopsis_length,
                                                     max_size);

                    ret_status = OK;
                }
            }
        }

        EVENT_LIST_SEM_POST();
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
    return g_sch_handle.no_of_service ;
}


/****************************************************************************
*
*  Function Name:  Eitsc_GetServiceRef
*  Description   :Get service reference of a service
*  Parameters    :
*  Returns       : service reference
*
*****************************************************************************/
SERVICE_REF *Eitsc_GetServiceRef(USHORT service_index)
{
    return &g_sch_handle.eit_service_list[service_index].service_ref ;
}


/****************************************************************************
*
*  Function Name:  Eitsc_GetNumEvents
*  Description   : Get number of events
*  Parameters    :
*  Returns       : number of events
*
*****************************************************************************/
static ULONG Eitsc_GetNumEvents(USHORT service_index)
{
    return g_sch_handle.eit_service_list[service_index].num_of_events ;
}


/****************************************************************************
*
*  Function Name:  Eitsc_PrintServiceDetails
*  Description   : Print service information
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
static void Eitsc_PrintServiceDetails(USHORT service_index)
{

    PRINT_SERVICE_REF(g_sch_handle.eit_service_list[service_index].service_ref);
    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Eitsc_PrintServiceDetails",
             "EIT arrived for the service with mem_tag 0x%x",
             g_sch_handle.eit_service_list[service_index].mem_block_log.tag));
}


/****************************************************************************
*
*  Function Name:  Eitsc_IsServiceScheduled
*  Description   : Check if service is scheduled for EIT acquisition
*  Parameters    :
*  Returns       : TRUE if service is scheduled for EIT acquisition,else FALSE
*
*****************************************************************************/
static BOOLEAN Eitsc_IsServiceScheduled(USHORT service_index)
{
    return (CAL_SCHEDULE_EITSC == g_sch_handle.eit_service_list[service_index].schedule_status) ? TRUE : FALSE;
}

/****************************************************************************
*
*  Function Name:  Eitsc_IsScheduleResponseFailed
*  Description   : Check if service has failed response
*  Parameters    :
*  Returns       : TRUE if service has failed schedule status,else FALSE
*
*****************************************************************************/
/*ULive01912975*/
static BOOLEAN Eitsc_IsScheduleResponseFailed(USHORT service_index)
{
	return (CAL_SCHEDULE_EITSC_RESPONSE_FAILED == g_sch_handle.eit_service_list[service_index].schedule_status)? TRUE: FALSE;
}

/****************************************************************************
*
*  Function Name:  Eitsc_IsScheduleRequestFailed
*  Description   : Check if service has failed request
*  Parameters    :
*  Returns       : TRUE if service has failed schedule status,else FALSE
*
*****************************************************************************/
/*ULive01912975*/
static BOOLEAN Eitsc_IsScheduleRequestFailed(USHORT service_index)
{
	return (CAL_SCHEDULE_EITSC_REQUEST_FAILED == g_sch_handle.eit_service_list[service_index].schedule_status)? TRUE : FALSE;
}

/****************************************************************************
*
*  Function Name:  Eitsc_GetEITCacheRetryCount   
*  Description   : Get the Eitsc Cache Retry Count
*  Parameters    :        
*  Returns       : Retruns the number of times retry happened for eit cache.
*    
*****************************************************************************/
UBYTE Eitsc_GetEITCacheRetryCount(void)
{
	return (g_sch_handle.cache_retry_count);
}

/****************************************************************************
*
*  Function Name:  Eitsc_GetServiceEITCacheRetryCount
*  Description   : Get the Eitsc Cache Retry Count for a service for which EITSC acquisition has
*                       failed due to server error or some problem with communication with server.
*  Parameters    :        
*  Returns       : Retruns the number of times retry happened for eit cache.
*    
*****************************************************************************/
UBYTE Eitsc_GetServiceEITCacheRetryCount(void)
{
	return (g_sch_handle.service_etisc_cache_retry_count);
}

/****************************************************************************
*
*  Function Name:  Eitsc_GetEitServiceList
*  Description   : Get EIT service list from inband cache
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static CAL_EITSC_SERVICE *Eitsc_GetEitServiceList(USHORT service_index)
{
    return &g_sch_handle.eit_service_list[service_index];
}


/****************************************************************************
*
*  Function Name:  Eitsc_GetEitInfo
*  Description   :Get event information of a service from inband cache
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static CAL_EVENT_INFO *Eitsc_GetEitInfo(USHORT service_index)
{
    CAL_EVENT_INFO *event_info = NULL;

    if ( (NULL != g_sch_handle.eit_service_list[service_index].mem_block_log.tag) &&
         (NULL != g_sch_handle.eit_service_list[service_index].mem_block_log.ptr) )
    {
        event_info = (CAL_EVENT_INFO *)g_sch_handle.eit_service_list[service_index].mem_block_log.ptr ;
    }
    return event_info;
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
    ULONG num_of_events;
    CAL_EVENT_INFO *event_info = NULL;
    ULONG stored_event_start_time = 0;
    SERVICE_REF service_ref = {0};
    ULONG indx = 0;
    UBYTE err = OS_TIMEOUT;

    service_ref.service_id = cal_event_data->service_id;
    service_ref.transport_stream_id = cal_event_data->transport_stream_id;
    service_ref.original_network_id = cal_event_data->original_network_id;

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        event_info = GetInbandEitService(&service_ref,&num_of_events);
        if ((event_info != NULL) && (event_indx != NULL))
        {
            for(indx = *event_indx; indx < num_of_events; indx++)
            {
                /* ULive01720658: [Astro]Avoiding Duplicate events. */
                stored_event_start_time = GetEventStartTime(&event_info[indx]);

                if ((stored_event_start_time >= event_start_time) &&
                (TRUE == CalCheckForCRIDINFO(&event_info[indx])))
                {
                    status = OK;
                    cal_event_data->start_time.time = stored_event_start_time;
                    CopyToCALCREventData(cal_event_data,&event_info[indx]);
                    *event_indx = indx + 1;
                    break;
                }
            }
        }

        EVENT_LIST_SEM_POST();
    }

    return (status);
}

static ULONG GetEventStartTime(CAL_EVENT_INFO *event_info)
{
    NDS_TIME nds_time;

    nds_time.mjd = event_info->event_start_day;
    nds_time.mutc = event_info->event_start_time;

    return ConvertNdsTimeToTimeStamp(&nds_time);
}

static void CopyToCALCREventData(CAL_CR_EVENT_DATA* cal_event_data, CAL_EVENT_INFO *event_info)
{

    cal_event_data->series_id = event_info->crid_info.series_id;
    cal_event_data->push_id = event_info->push_info.push_id;
    cal_event_data->event_id = event_info->event_id;
    cal_event_data->duration = event_info->event_duration;
    cal_event_data->ucrid = event_info->crid_info.upid;
    cal_event_data->upid_exp_time.time =(XULONG)ConvertExpiryDateToXTime(event_info->crid_info.upid_exp_date);
    cal_event_data->upid_exp_time.milli = 0;

    cal_event_data->start_time.milli = 0;

    cal_event_data->series_exp_time.time = (XULONG)ConvertExpiryDateToXTime(event_info->crid_info.series_exp_date);
    cal_event_data->series_exp_time.milli = 0;

    cal_event_data->push_exp_time.time = (XULONG)ConvertExpiryDateToXTime(event_info->push_info.push_exp_date);
    cal_event_data->push_exp_time.milli = 0;

}



