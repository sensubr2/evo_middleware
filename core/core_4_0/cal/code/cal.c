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
/* Supress warnings from header file */
/*lint -e19 -e10*/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coresock.h"
#include "coreid.h"
#include "enqutils.h"
#include "nwplbsi.h"
#include "netutils.h"
#ifdef ENABLE_DRMSAC_SUPPORT
#include "dvb.h"
#endif /* ENABLE_DRMSAC_SUPPORT */
#include "mem_obj.h"
#include "crcommon.h"
#include "svmdiags.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_common.h"
/*lint +e19 +e10*/

BOOLEAN bServiceListAcquiredOnBootup = FALSE;

typedef void (*ENABLE_BOQUET_CMDC)(void);

typedef enum
{
    INDX_IP_ADDRESS_ACQUIRED = 0,
    INDX_BOUQUET_ID_REGISTERED,
    INDX_CMDC_SERVER_ADDRESS_SET,
    MAX_SERVICE_LIST_HANDLERS
}SERVICE_LIST_HANDLER_INDX;

static ENABLE_BOQUET_CMDC f_cal_service_list_class[MAX_SERVICE_LIST_HANDLERS]; /*One when ip comes first
                                                       second when boquet is set first
                                                       third when cmdc server address is set*/


static ULONG f_service_list_timer_id = INVALID_TIMER_ID;
static ULONG f_event_list_timer_id = INVALID_TIMER_ID;

static UBYTE f_service_list_update_count = 0;
static UBYTE f_event_list_update_count = 0;

/* Matches the 3-Letter country-code */
#define COUNTRY_MATCHING(country_code1, country_code2)  ((country_code1.country[0] == country_code2.country[0]) && \
                                                         (country_code1.country[1] == country_code2.country[1]) && \
                                                         (country_code1.country[2] == country_code2.country[2]))

#define REGION_MATCHING(region1, region2)               (region1 == region2)

#ifdef ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END
typedef void (*CAL_IP_STATUS_HANDLER)(void);
typedef struct cal_ip_status_handler_list
{
    NU_IP_STATUS ip_status;
    CAL_IP_STATUS_HANDLER cal_ip_status_handler;
} CAL_IP_STATUS_HANDLER_LIST;

static CAL_IP_STATUS_HANDLER_LIST cal_ip_status_handler[] =
{
    {NU_IP_EV_CARRIER_LOST,         HandleCarrierLostNotification},
    {NU_IP_EV_IPADDR_RENEWED,       HandleIpAddressAcquiredNotification},
    {NU_IP_EV_IPADDR_NEW_IP,        HandleIpAddressAcquiredNotification},
    {NU_IP_EV_IPADDR_NEW_STATIC_IP, HandleIpAddressAcquiredNotification}
};
#endif

static void SetGridWindowReqTimer(STATUS status,
                                  CAL_SESSION *cal_session_obj);

static ULONG SetGridWindowTimeoutValue(STATUS status);
/*1476313*/
static void ResetEventListTimer(ULONG delay, ULONG msg_ev);
static BOOLEAN IsServiceListRequestAllowed(void);
void PostPayloadToCAL(CMDC_API_Notify_Response_t *response, ULONG event);
extern BOOLEAN IsIpAddressAcquired(void);


/******************************************************************************
 *
 *  Function Name : UpdateCmdcSiServicelist
 *  Description   : Refresh service list acquired
 *
 *  Params        : void
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void UpdateCmdcSiServicelist(void)
{
    USHORT bouquet_id = 0xffff;

    if((OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))&&(TRUE == isCMDCReqAllowed()))
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "UpdateCmdcSiServicelist",
                  "Triggering CMDC SI acquisition update"));

        /* Reset Service List Timer after expiry*/
        ResetServiceListTimerId();

        /* service list request */
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
    }
    else
    {
#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
        /* Reset Service List Timer after expiry*/
        ResetServiceListTimerId();

        /* service list request */
        CAL_ServiceListRequest(SAT_SERVICE_LIST_REQ);
#else
        CAL_MSG((CORE_SEVERITY_CAUTION,
                  INS_FILE_LINE,
                  "UpdateCmdcSiServicelist",
                  "ERROR: CMDC SI acquisition update did not trigger"));
#endif
    }
}

/****************************************************************************
*
*  Function Name : ActionServiceListUpdate
*  Description   : Service list needs to be updated
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionServiceListUpdate(void *payload)
{
    payload = payload;

    UpdateCmdcSiServicelist();
}

/* TODO
better not to return UBYTE. */
/******************************************************************************
 *
 *  Function Name : GenerateRamdomTime
 *  Description   : Function generates a random number between 0 to 10,
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : UBYTE random_number
 *
 ******************************************************************************/
UBYTE GenerateRandomTime(void)
{
    UBYTE random_number = 0;

    /* The implementation for this function has been removed and the same has been made 
            generic and implemented in GenerateRandomTimeFromBase().
            Havent removed GenerateRandomTime() as the Data Provider module is including 
            the header file cal_sienq.h which has the prototype for GenerateRandomTime() */
            
    return random_number;
}

/******************************************************************************
 *
 *  Function Name : GenerateRandomTimeFromBase
 *  Description   : Function generates a random number.
 *
 *  Params        : [IN] ULONG base
 *  Changes       : none
 *  Returns       : ULONG random_number
 *
 ******************************************************************************/
ULONG GenerateRandomTimeFromBase(ULONG base)
{
    ULONG random_number = 0;   

/*
    In  Numerical Recipes in C: The Art of Scientific Computing (William H.
    Press, Brian P. Flannery, Saul A. Teukolsky, William T. Vetterling; New
    York:  Cambridge University Press, 1992 (2nd ed., p. 277)), the follow-
    ing comments are made:
           "If you want to generate a random integer between 1 and 10,  you
           should always do it by using high-order bits, as in

                  j = 1 + (int) (10.0 * (rand() / (RAND_MAX + 1.0)));

           and never by anything resembling

                  j = 1 + (rand() % 10);

           (which uses lower-order bits)."

    random_number = (1 + (int)(10 * (rand() / temp_random)));
*/
    
    random_number = rand()%base;

    return random_number;
}

/******************************************************************************
 *
 *  Function Name : SetCmdcSiTimer
 *  Description   : Sets timer
 *
 *  Params        : [IN] ULONG delay    time delay to be set
 *                  [IN] ULONG msg_ev   event to be posted on timeout
 *  Changes       : none
 *  Returns       : timer id
 *
 ******************************************************************************/
ULONG SetCmdcSiTimer(ULONG delay, ULONG msg_ev)
{
    ULONG timerId = 0;

    if(OK != TimerSetTimerEx(&timerId,
                           delay,
                           CAL_EV_QUEUE,
                           GetCalTaskSourceId(),
                           GetCalTaskSourceId(),
                           msg_ev))
    {
        CAL_MSG((CORE_SEVERITY_CAUTION,
                 INS_FILE_LINE,
                 "SetCmdcSiTimer",
                 "ERROR: in setting timer"));
    }

    return timerId;
}


/******************************************************************************
 *
 *  Function Name : Cal_SetServiceListUpdateTimer
 *  Description   : Sets timer for servicelist update
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetServiceListUpdateTimer(ULONG time_ticks)
{
    static ULONG delay0 = 0;
    static ULONG delay1 = CAL_SERVICE_LIST_DEFAULT_TIMEOUT_INCREMENT;
    ULONG max_time = CAL_SERVICELIST_UPDATE_ON_FAILURE;

    if(bServiceListAcquiredOnBootup == FALSE)
    {
        delay0 = delay1;
        delay1 = delay0 + delay1;

        if(delay1 > max_time)
        {
            delay0 = 0;
            delay1 = CAL_SERVICE_LIST_DEFAULT_TIMEOUT_INCREMENT;
        }

        time_ticks = delay1;
    }
    else
    {
        /* The idea of adding some random time is to ensure, when thausands of boxes
        gets launched at a same time, server should not be flooded with the service
        list requests followed by event list request, this logic reduces the probability
        of encountering such problems */
        if (!f_service_list_update_count)
        {
            time_ticks = GenerateRandomTimeFromBase(CAL_SERVICELIST_UPDATE_TIME);
        }

        f_service_list_update_count++;
    }

    CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_SetServiceListUpdateTimer",
             "delay %u", time_ticks));

    SetServiceListTimer(time_ticks, CAL_EV_SERVICE_LIST_UPDATE_TIMER_EXPIRED);
}

/******************************************************************************
 *
 *  Function Name : Cal_SetEventListUpdateTimer
 *  Description   : Sets timer for event list update
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetEventListUpdateTimer(void)
{
    /* The implementation for this function has been removed and the same has been made 
            generic and implemented in Cal_SetEventListUpdateTimer_Ex().
            Havent removed Cal_SetEventListUpdateTimer_Ex() as the Data Provider module is including 
            the header file cal_sienq.h which has the prototype for Cal_SetEventListUpdateTimer() */
}

/******************************************************************************
 *
 *  Function Name : Cal_SetEventListUpdateTimer_Ex
 *  Description   : Sets timer for event list update
 *
 *  Params        : _in_ ULONG delay
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetEventListUpdateTimer_Ex(ULONG delay)
{
    /*ULive01505070*/
    /*If Event List Timer is Invalid then only create a new Event List Timer!!*/    
    if (INVALID_TIMER_ID == GetEventListTimerId())
    {
        /* The idea of adding some random time is to ensure, when thausands of boxes
        gets launched at a same time, server should not be flooded with the service
        list requests followed event list requests, this logic reduces the probability
        of encountering such problems */
        if (!f_event_list_update_count)
        {
            delay = GenerateRandomTimeFromBase(CAL_EVENTLIST_UPDATE_TIME);
        }

        CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_SetEventListUpdateTimer_Ex",
             "delay %u", delay));

        ResetEventListTimer(delay, CAL_EV_SCH_INBAND_UPDATE_TIMER_EXPIRED);

        f_event_list_update_count++;
    }
}

/*ULive01745543*/
/******************************************************************************
 *
 *  Function Name : SetSeed
 *  Description   : Sets timer for event list update
 *
 *  Params        : UBYTE seed
 *  Returns       : none
 *
 ******************************************************************************/
void SetSeed(USHORT seed)
{
    srand(seed);
}

/******************************************************************************
 *
 *  Function Name : CmdcGridWindowRequest
 *  Description   : Dispatches cmdc info requests
 *
 *  Params        : [IN] CAL_INFO_REQ *cal_info_req     request structure
 *                : [IN] MEMORY_TAG cal_info_resp_tag    response tag
 *                : [IN] BOOLEAN oob    TRUE- on demand query
 *                                      FALSE- inband query
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CmdcGridWindowRequest(const CAL_INFO_REQ *cal_info_req)
{
    CAL_SESSION *cal_session_obj = NULL;
    PL_CAL_INFO_REQ pl_cal_info_req = {0};
    STATUS ret_status = NOT_OK;
    OS_STATUS os_status = OS_FAILURE;

    /* Create a CAL session */
    if(OK == RequestCalSessionObj(cal_info_req,
                                  &cal_session_obj ))
    {
        /* Set timer */
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CmdcGridWindowRequest","Cal Request Id is %d",cal_info_req->cal_req_id));

        SetGridWindowReqTimer(OK, cal_session_obj);

        pl_cal_info_req.cal_req_id = cal_info_req->cal_req_id;

        os_status = OSQEasyPost((void *)&pl_cal_info_req,
                                 sizeof(pl_cal_info_req),
                                 CAL_EV_QUEUE,
                                 OSGetTaskID(),
                                 CAL_TASK,
                                 CAL_EV_GRID_WINDOW_REQUEST);

        ret_status = ConvertOsStatusToCoreStatus(os_status);
    }

    PRINT_RETURN_STATUS(ret_status);

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : ConvertOsStatusToCoreStatus
 *  Description   :
 *
 *  Params        :
 *                :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertOsStatusToCoreStatus(OS_STATUS os_status)
{
    STATUS ret_status = NOT_OK;

    if(OS_NO_ERR == os_status)
    {
        ret_status = OK;
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : SetGridWindowReqTimer
 *  Description   :
 *
 *  Params        :
 *                :
 *                :
 *  Changes       : none
 *  Returns       :
 *
 ******************************************************************************/
static void SetGridWindowReqTimer(STATUS status,
                                  CAL_SESSION *cal_session_obj)
{
    ULONG time_out = SetGridWindowTimeoutValue(status);

    Cal_SetTimer(time_out,
                 CAL_EV_GRID_WINDOW_REQUEST_TIMEOUT,
                 cal_session_obj);
}


/******************************************************************************
 *
 *  Function Name : SetGridWindowTimeoutValue
 *  Description   :
 *
 *  Params        :
 *                :
 *                :
 *  Changes       : none
 *  Returns       :
 *
 ******************************************************************************/
static ULONG SetGridWindowTimeoutValue(STATUS status)
{
    ULONG time_out = CAL_GRID_WINDOW_REQUEST_TIMEOUT;

    if((TRUE != IsIpAddressAcquired()) ||
       (OK != status))
    {
        time_out = CAL_GRID_WINDOW_REQUEST_TIMEOUT_IN_ERROR_CASE;
    }

    return time_out;
}


/****************************************************************************
 *
*  Function Name : CmdcServiceListRequest
*  Description   : Service list request
*  Parameters    :
 *  Returns       :
*  Note          : This should be called in cal context only
 *
*****************************************************************************/
STATUS CmdcServiceListRequest(const CAL_INFO_REQ *cal_info_req )
{
    CAL_SESSION *cal_session_obj = NULL;
    CAL_SESSION *previous_service_list = NULL;
    STATUS status = NOT_OK;

    if(OK == RequestCalSessionObj(cal_info_req, &cal_session_obj))
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CmdcServiceListRequest","Cal Request Id is %d",cal_info_req->cal_req_id));

        if(NULL != (previous_service_list = IsServiceListAcquisitionInProgress(
                                                    cal_session_obj,
                                                    cal_session_obj->cal_info_request.req_type)))
        {
            /*Ulive1722071*/
            ClearUpdateArrayEntries();

            CancelServiceListReqInProgress(previous_service_list);
        }

        RequestServiceList(cal_session_obj);

        status = OK;
    }

    return status;
}


/****************************************************************************
*
*  Function Name :  PostPayloadToCAL
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void PostPayloadToCAL(CMDC_API_Notify_Response_t *response, ULONG event)
{
    CAL_CMDC_RESPONSE_PL cmdc_response_pl = {0};

    cmdc_response_pl.request_handle = response->request_handle;
    cmdc_response_pl.response_handle = response->response_handle;
    cmdc_response_pl.user_tag = response->user_tag;
    cmdc_response_pl.status = response->status;
    cmdc_response_pl.error_response = response->error_response;
    cmdc_response_pl.total = response->total ;

    if (OS_NO_ERR != OSQEasyPost((void *)&cmdc_response_pl,
                                sizeof(cmdc_response_pl),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                CAL_TASK,
                                event))
    {
        CAL_MSG((CORE_SEVERITY_NONE,
        INS_FILE_LINE,
        "PostPayloadToCAL",
        "OSQEasyPost failed"));
    }

}

/****************************************************************************
*
*  Function Name:  CAL_CmdcServiceListResponseCb
*  Description   :Service List Callback
*  Parameters    :CMDC_API_Notify_Response_t *response
*  Returns       : void
*
*****************************************************************************/
void CAL_CmdcServiceListResponseCb(CMDC_API_Notify_Response_t *response)
{
    PostPayloadToCAL(response, CAL_EV_SERVICE_LIST_RESPONSE);
}

/****************************************************************************
*
*  Function Name:  CAL_CmdcCridInfoResponseCb
*  Description   :Crid Info Calback
*  Parameters    : CMDC_API_Notify_Response_t *response
*  Returns       : void
*
*****************************************************************************/
/*ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC*/
void CAL_CmdcCridInfoResponseCb(CMDC_API_Notify_Response_t *response)
{
    PostPayloadToCAL(response, CAL_EV_CRID_INFO_RESPONSE);
}

/****************************************************************************
*
*  Function Name:  CAL_CmdcImmediateSearchResponseCb
*  Description   :Immediate Search Callback
*  Parameters    : CMDC_API_Notify_Response_t *response
*  Returns       : void
*
*****************************************************************************/
/*ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC*/
void CAL_CmdcImmediateSearchResponseCb(CMDC_API_Notify_Response_t *response)
{
	PostPayloadToCAL( response, CAL_EV_IMMEDIATE_SEARCH_RESPONSE);
}

/****************************************************************************
*
*  Function Name:  CAL_CmdcOOBExtendedEventInfo
*  Description   :Extended Info Callback
*  Parameters    : CMDC_API_Notify_Response_t *response
*  Returns       : void
*
*****************************************************************************/
/*ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC*/
void CAL_CmdcOOBExtendedEventInfo(CMDC_API_Notify_Response_t *response)
{
	PostPayloadToCAL( response, CAL_EV_EXTENDED_INFO_RESPONSE);
}

/******************************************************************************
 *
 *  Function Name : CAL_CmdcConfigDocResponseCb
 *  Description   : Is a callback function called by cmdc client as response to
 *                  config doc request
 *
 *  Params        :[IN] CMDC_API_Notify_Response_t    *response
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
#ifdef CAL_CONFIG_DOC_SUPPORT
 /*Config Doc Implementation not required as of now */
void CAL_CmdcConfigDocResponseCb (CMDC_API_Notify_Response_t *response)
{
    PostPayloadToCAL(response, CAL_EV_CONFIG_DOC_RESPONSE);
}
#endif

/******************************************************************************
 *
 *  Function Name : Cal_HandleNewIpAddress
 *  Description   : Will be called, when box gets ip address first time,
 *                  if bouquet id is already registered and cmdc server address, servicelist will be
 *                  requested immediately.
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_HandleNewIpAddress(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_IP_ADDRESS_ACQUIRED};

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_HandleNewIpAddress", "IP address acquired"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_HandleNewIpAddress", "ERROR: OSQEasyPost failed"));
    }
}

#ifdef ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END
/******************************************************************************
 *
 *  Function Name : ActionHandleIpStatusNotification
 *  Description   : Handles ip status notification
 *
 *  Params        : PL_IP_STATUS_NOTIF payload
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ActionHandleIpStatusNotification(void *payload)
{
    UBYTE loop_idx = 0;
    PL_IP_STATUS_NOTIF *ip_status_notif = (PL_IP_STATUS_NOTIF *)payload;
    if(ip_status_notif != NULL)
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHandleIpStatusNotification", "Ip status[%d]", ip_status_notif->ip_status));
        for(; loop_idx < (sizeof(cal_ip_status_handler)/sizeof(CAL_IP_STATUS_HANDLER_LIST)); loop_idx++)
        {
            if((NU_IP_STATUS)(ip_status_notif->ip_status) == cal_ip_status_handler[loop_idx].ip_status)
            {
                if(cal_ip_status_handler[loop_idx].cal_ip_status_handler != NULL)
                {
                    cal_ip_status_handler[loop_idx].cal_ip_status_handler();
                }
                break;
            }
        }
    }
}
#endif

/****************************************************************************
*
*  Function Name : HandleCarrierLostNotification
*  Description   : Handle carrier lost notification
*                  This has to be executed from CAL task context only
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleCarrierLostNotification(void)
{
    f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED] = NULL;
}
/****************************************************************************
*
*  Function Name : HandleIpAddressAcquiredNotification
*  Description   : Handle ip address acquired notification, service list can
*                  be requested from cmdc. This has to be executed from CAL task
*                  context only
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleIpAddressAcquiredNotification(void)
{
    f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED] = CAL_ServiceListRequest;

    /* Making sure, bouquet is registered or not */
    if(f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED]&&
       f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET]&&
       isCMDCReqAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleIpAddressAcquiredNotification", "Triggering service list request"));

        /* The logic ensures, servicelist(from cmdc) is requested
        only when, the ip is up and the bouquet id is registered */
#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
        CAL_ServiceListRequest(SAT_SERVICE_LIST_REQ);
#else
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
#endif

        /*CQ 1730525 */
        /*ServiceList Timer should be set after sending service list request*/

        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
}

/******************************************************************************
 *
 *  Function Name : ClearServiceListTimer
 *  Description   : Clear service List Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
/*CR 01476313*/
void ClearServiceListTimer(void)
{
    if (INVALID_TIMER_ID != f_service_list_timer_id)
    {
		TimerClearTimerEx(OSGetTaskID(), f_service_list_timer_id);

        ResetServiceListTimerId();
    }
}

/* ULive01721935 */
ULONG GetServiceListTimerId(void)
{
	return f_service_list_timer_id;
}

/****************************************************************************
*
*  Function Name : Cal_ClearEventListTimer
*  Description   : Clear Event List Timer
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_ClearEventListTimer(void)
{
    if(OS_NO_ERR != OSQEasyPost(NULL,
                                 0,
                                 CAL_EV_QUEUE,
                                 OSGetTaskID(),
                                 GetCalTaskSourceId(),
                                 CAL_EV_SCH_INBAND_CLEAR_TIMER))
    {
        CORE_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "Cal_ClearEventListTimer", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : ActionCmdcInbandClearTimer
*  Description   : Clear Event List Timer
*  Parameters    : void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionCmdcInbandClearTimer(void *payload)
{
    payload = payload;

    ClearEventListTimer();
}

/******************************************************************************
 *
 *  Function Name : ClearEventListTimer
 *  Description   : Clear Event List Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *  Comment       : Should be executed in cal context only
 ******************************************************************************/
void ClearEventListTimer(void)
{
    if (INVALID_TIMER_ID != f_event_list_timer_id)
    {
		TimerClearTimerEx(OSGetTaskID(), f_event_list_timer_id);

        ResetEventListTimerId();
    }
}

/******************************************************************************
 *
 *  Function Name : CalResetServiceListBouquetHandler
 *  Description   : Resets bouquet handler of service list
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *  Comments      : this has to be executed in cal task context
 ******************************************************************************/
void CalResetServiceListBouquetHandler(void)
{
     /*ULive01710531*/
    f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED] = NULL;
}

/******************************************************************************
 *
 *  Function Name : Cal_HandleNewBoquetID
 *  Description   : Will be called, when application registers bouquet id,
 *                  if box has got ip address and cmdc server address is set, servicelist will be
 *                  requested immediately.
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_HandleNewBoquetID(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_BOUQUET_ID_REGISTERED};

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_HandleNewBoquetID","Bouquet id registered"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_HandleNewBoquetID", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : HandleBouquetIdRegisteredNotification
*  Description   : Bouquet id is registered, service list can be requested
*                  from cmdc now.
*  Parameters    : none
*  Returns       : none
*  comment       : This function has to be executed from cal task context only
*
*****************************************************************************/
void HandleBouquetIdRegisteredNotification(void)
{
    f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED] = CAL_ServiceListRequest;

    /* Making sure, api manual tune is called or not */
    if(f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED]&&
       f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET]&&
       isCMDCReqAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleBouquetIdRegisteredNotification", "Triggering service list request"));

        /* The logic ensures, servicelist(from cmdc) is requested
        only when, the ip is up and the bouquet id is registered */
#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
        CAL_ServiceListRequest(SAT_SERVICE_LIST_REQ);
#else
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
#endif

        /*CQ 1730525 */
        /*ServiceList Timer should be set after sending service list request*/
        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
}

#ifdef ENABLE_DRMSAC_SUPPORT
/******************************************************************************
 *
 *  Function Name : Cal_HandleSacStatus
 *  Description   :
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_HandleSacStatus(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_SAC_STATUS_UPDATED};

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_HandleSacStatus", "Notify cal"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_HandleSacStatus", "ERROR: OSQEasyPost failed"));
        }
    }


#ifdef SGW_SAC_PROXY_FOR_CMDC
/****************************************************************************
*
*  Function Name :  PostSacTimeoutErrorToApp
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static void PostSacTimeoutErrorToApp(void)
{
    USHORT bouquet_id = 0;
    PL_SERVICE_LIST_ACQUIRED serv_list_acq_payload = {0};
    (void)GetBouquetIdBySourceType(IP_FRONTEND,&bouquet_id);
    /* In case of SAC failure post an event Engine if CMDC behanind SGW */
    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_HandleSacStatus", "SERVICE_LIST_ACQ_STATUS_SAC_TIMEOUT_ERROR"));

    serv_list_acq_payload.bouquet_id = bouquet_id;
    serv_list_acq_payload.frontend_delivery_tag = (UBYTE)DT_IP_DELIVERY_SYSTEM;
    serv_list_acq_payload.ip_delivery_stream_type = IP_STREAM_TYPE_CMDC_DATA;
    serv_list_acq_payload.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_SAC_TIMEOUT_ERROR;

    (void)OSQEasyPostDlyLoop(&serv_list_acq_payload,
                            sizeof(PL_SERVICE_LIST_ACQUIRED),
                            GetDestinationAppQueue(),
                            SVM_TASK,
                            DESTINATION_TASK,
                            EV_SERVICE_LIST_ACQUISITION_STATUS,
                            5,
                            3);
}
#endif /* SGW_SAC_PROXY_FOR_CMDC */

#endif /* ENABLE_DRMSAC_SUPPORT */

#if defined(ENABLE_DRM_ABR) || defined(ACQ_CMDC_SRV_ID_IN_NON_IP_FE)
STATUS CAL_GetCMDCServiceIDFromServiceRef(const SERVICE_REF *service_ref, UBYTE* cmdc_service_id, ULONG* size)
{
    STATUS ret_status = NOT_OK;
    MEMORY_OBJECT cmdc_mem_obj;

    /* Get the CMDC service ID from CAL for given service reference */
    ret_status = MapServiceRefToCmdcServiceId(&cmdc_mem_obj, service_ref);
    if (ret_status == OK)
    {
        memcpy(cmdc_service_id, (UBYTE*)cmdc_mem_obj.ptr, cmdc_mem_obj.size);
        *size = cmdc_mem_obj.size;
    }

    return ret_status;
}
#endif /* ENABLE_DRM_ABR */

/******************************************************************************
 *
 *  Function Name : Cal_HandleNewCMDCServer
 *  Description   : Will be called, when application registers cmdcserver address,
 *                  if box has got ip address and bouquet is set, servicelist will be
 *                  requested immediately.
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
 /*CR01476313*/
void Cal_HandleNewCMDCServer(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_CMDC_SERVER_ADDRESS_SET};

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_HandleNewCMDCServer","Cmdc server address set"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_HandleNewCMDCServer", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
 *
*  Function Name : HandleCmdcServerAddressSetNotification
*  Description   : Cmdc server ip address set, service list can be rerquested
*                  from cmdc now.
*  Parameters    : none
 *  Returns       : none
*  Comments      : This function has to be executed from cal task context only
 *
*****************************************************************************/
void HandleCmdcServerAddressSetNotification(void)
{
    f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET] = CAL_ServiceListRequest;

     /* Making sure, api manual tune is called or not */
    if(f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED]&&
       f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED]&&
       isCMDCReqAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleCmdcServerAddressSetNotification", "Triggering service list request"));

        /* The logic ensures, servicelist(from cmdc) is requested
        only when, the ip is up and the bouquet id is registered */
#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
        CAL_ServiceListRequest(SAT_SERVICE_LIST_REQ);
#else
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
#endif

        /*CQ 1730525 */
        /*ServiceList Timer should be set after sending service list request*/
        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
}
}

/******************************************************************************
 *
 *  Function Name : SetServiceListTimer
 *  Description   : Checks and Resets the timer set for service list acquisition
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *  Comments      : Should be executed only in cal context
 ******************************************************************************/
void SetServiceListTimer(ULONG delay, ULONG msg_ev)
{
    ULONG timer_id = INVALID_TIMER_ID;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetServiceListTimer", "Setting service List Timer"));

    if(INVALID_TIMER_ID != f_service_list_timer_id)
    {
        /* Reset service list timer, if already set */
        (void)TimerClearTimerEx(GetCalTaskSourceId(), f_service_list_timer_id);
    }

    timer_id = SetCmdcSiTimer(delay, msg_ev);

    SetServiceListTimerId(timer_id);

}

/****************************************************************************
*
*  Function Name : Cal_SetServiceListTimer
*  Description   : Request cal task to set service list timer
*  Parameters    : none
*  Returns       : none
*  Comments      : If service list timer has to be set from outside cal context
*                  this api cal api has to be used
*****************************************************************************/
void Cal_SetServiceListTimer(void)
{
    if(OS_NO_ERR != OSQEasyPost(NULL,
                                0,
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_SET_SERVICE_LIST_TIMER))
    {
        CORE_DBG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "Cal_SetServiceListTimer", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : ActionSetServiceListTimer
*  Description   : Set service list timer
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionSetServiceListTimer(void *payload)
{
    payload = payload;

    SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
}

/******************************************************************************
 *
 *  Function Name : ResetEventListTimer
 *  Description   : Checks and Resets the timer set for Event list acquisition
 *
 *  Params        : delay,msg_ev
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
 /*CR01476313*/
static void ResetEventListTimer(ULONG delay, ULONG msg_ev)
{
#ifdef FEATURE_DEBUG_DIAGNOSTICS
    SYSTEMTIME_TIMEDATE system_time = 0;
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar = {0};
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
    ULONG timer_id = INVALID_TIMER_ID;

    timer_id = SetCmdcSiTimer(delay, CAL_EV_SCH_INBAND_UPDATE_TIMER_EXPIRED);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
    if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_GetLocalTime(&system_time))
    {
        if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_ConvertTimeDateToClockCalendar(system_time, &clock_calendar))
        {
            Cal_SetLastInBandEventListCacheTime(&clock_calendar);
        }
    }
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

    SetEventListTimerId(timer_id);
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
SYSTEM_STATUS GetNextCacheUpdateTime(CAL_UPDATE_TYPE update_type, SYSTEMTIME_CLOCK_CALENDAR *next_update_time)
{
    SYSTEM_STATUS status = SYSTEMTIME_STATUS_FAILED;
    SYSTEMTIME_TIMEDATE system_time = 0;
    ULONG timer_id = 0;
    ULONG time_left = 0; /* In RTC ticks */
    ULONG no_of_seconds = 0;

    timer_id = ((update_type == EVENT_LIST_UPDATE) ? f_event_list_timer_id : f_service_list_timer_id);

    if (OK == TimerRequestTimeLeft(CAL_TASK, timer_id, &time_left))
    {
        no_of_seconds = time_left/50; /* 1 sec  = 50 RTC ticks */

        if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_GetLocalTime(&system_time))
        {
            if (SYSTEMTIME_STATUS_OK == SYSTEMTIME_AddSeconds(&system_time, no_of_seconds))
            {
                 status = SYSTEMTIME_ConvertTimeDateToClockCalendar(system_time, next_update_time);
            }
        }
    }

    return status;
}
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

/*******************************************************************************
 *
 *  Function Name : GetCurrentApplicableOffset for CMDC v2
 *  Description   : Given the current UTC time, this function gives the current
 *                  timeoffset to be applied for a given country and region
 *                  from the multiple offsets returned from CMDC server.
 *
 *  Params        : [IN]country_code : 3-character country code
 *                  [IN]region_code : region in country
 *                  [IN]current_time : current UTC time in seconds
 *                  [IN]Offsets : array of timeOffsets returned from CMDC server
 *                  [OUT]applicable_offset : Current applicable offset
 *                   if < 0, then local time is lagging behind UTC
 *                   if > 0, then local time is ahead of UTC
 *  Changes       : none
 *  Returns       : OK - When able to get timeOffset succesfully
 *                  NOT_OK - incase of error
 *
 ******************************************************************************/
STATUS GetCurrentApplicableTimeOffset(CAL_COUNTRY_REGION_CODES country_region_codes,
                                             ULONG current_time,
                                             CAL_TIME_OFFSET *current_time_offset,
                                             ULONG *minimum_time_diff,
                                             LONG *applicable_offset)
{
    STATUS status = NOT_OK;
    LONG offset = 0;
    ULONG diff;
    ULONG time_of_change;

    if(COUNTRY_MATCHING(country_region_codes.country_code, current_time_offset->countrycode)
       && REGION_MATCHING(country_region_codes.region, current_time_offset->region))
    {

        time_of_change = current_time_offset->timofchange;

        /** 'timeOfChange' filed tells when to apply the given offset value.
             * Current applicable offset is the one whose 'timeOfChange' value
             * is less than and nearest to the current time (UTC) time.
             */
        if(time_of_change <= current_time)
        {
            diff = current_time - time_of_change;
            if(diff < *minimum_time_diff)
            {
                *minimum_time_diff = diff;
                offset = (current_time_offset->localTimeOffset)/1000; /* CMDCv2 is returning in millisec */
                if(500 <= ((current_time_offset->localTimeOffset) % 1000))
                {
                    offset = offset + 1;
                }
                status = OK;
                /* don't break, check any further nearest available */
            }
        }
        /*else
            *{ This tells about the offset needs to be applied in future
            *}
            */
    }

    if(OK == status)
    {
        *applicable_offset = offset;
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "GetCurrentApplicableTimeOffset",
                 "Current applicable offset = %d secs", offset));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : CAL_CmdcTotResponseCb
 *  Description   : Callback function for time offset request from cmdc, called in cmdc context
 *
 *
 *  Params        :[IN] CMDC_API_Notify_Response_t *response
 *
 *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CAL_CmdcTotResponseCb(CMDC_API_Notify_Response_t *response)
{
    PostPayloadToCAL(response,CAL_EV_TOT_RESPONSE);
}

/******************************************************************************
 *
 *  Function Name : HandleServiceListTimeOut
 *  Description   : Handles service list acquisition from cmdc timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void HandleServiceListTimeOut()
{
    USHORT bouquet_id;
    if(OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))
    {
        ServicelistTimedout(bouquet_id);
    }
}

/******************************************************************************
 *
 *  Function Name : SetServiceListTimerId
 *  Description   : Sets service list timer id
 *
 *  Params        : [IN] ULONG timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetServiceListTimerId(ULONG timer_id)
{
    f_service_list_timer_id = timer_id;
}


/******************************************************************************
 *
 *  Function Name : ResetServiceListTimerId
 *  Description   : Resets service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ResetServiceListTimerId(void)
{
    f_service_list_timer_id = INVALID_TIMER_ID;
}

/******************************************************************************
 *
 *  Function Name : SetEventListTimerId
 *  Description   : Sets EventList Timer Id
 *
 *  Params        : [IN] ULONG timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetEventListTimerId(ULONG timer_id)
{
    f_event_list_timer_id = timer_id;
}


/******************************************************************************
 *
 *  Function Name : GetEventListTimerId
 *  Description   : Gets EventList Timer Id
 *
 *  Params        : void
 *  Changes       : none
 *  Returns       : UBYTE
 *
 ******************************************************************************/
/*ULive01505070*/
ULONG GetEventListTimerId(void)
{
    return f_event_list_timer_id;
}


/******************************************************************************
 *
 *  Function Name : ResetEventListTimerId
 *  Description   : Resets Event list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ResetEventListTimerId(void)
{
    f_event_list_timer_id = INVALID_TIMER_ID;
}

/******************************************************************************
 *
 *  Function Name : CAL_HandleServiceAcqTimedOut
 *  Description   : Handles service list acquisition from cmdc timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void ActionServiceListTimedOut(void *payload)
{
    payload = payload;

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionServiceListTimedOut", "Service list timed out"));

    HandleServiceListTimeOut();
}

/******************************************************************************
 *
 *  Function Name : CAL_CmdcInbandResponseCb
 *  Description   : Callback function for inband request to CMDCv2, called in cmdc context
 *
 *
 *  Params        :[IN] CMDC_API_Notify_Response_t *response
 *
 *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CAL_CmdcInbandResponseCb(CMDC_API_Notify_Response_t *response)
{

    PostPayloadToCAL(response,CAL_EV_SCH_INBAND_RESPONSE);
}


/******************************************************************************
 *
 *  Function Name : CAL_CmdcInbandResponseCb
 *  Description   : Callback function for inband request to CMDCv2, called in cmdc context
 *
 *
 *  Params        :[IN] CMDC_API_Notify_Response_t *response
 *
 *
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CAL_CmdcGridWindowResponseCb(CMDC_API_Notify_Response_t *response)
{
    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_CmdcGridWindowResponseCb", "grid window callback cal req id [%u]",response->user_tag));

    PostPayloadToCAL(response,CAL_EV_GRID_WINDOW_RESPONSE);
}


/******************************************************************************
 *
 *  Function Name : Cal_SetTimer
 *  Description   :
 *
 *  Params        :
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetTimer(ULONG delay, ULONG msg_ev, CAL_SESSION *cal_session)
{
    STATUS status = NOT_OK;
    ULONG  timer_id = 0;

     status = status; /*Shut Lint Warning*/

    /* set timer so that application doesn't wait indefinately */
    status = TimerSetTimerEx(&timer_id,
                               delay,
                               CAL_EV_QUEUE,
                               CAL_TASK,
                               CAL_TASK,
                               msg_ev);

    /* Update timer id with the cal session */
    status = Cal_SetSessionTimerId(cal_session, timer_id);

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "Cal_SetTimer",
                "status 0x%x",
                status));
}

/****************************************************************************
*
*  Function Name:  IsServiceAvailableInCAL
*  Description   :Checks if service is available in nwf database
*  Parameters    : SERVICE_REF *this_service_ref
*  Returns       : STATUS
*
*****************************************************************************/
STATUS IsServiceAvailableInCAL(const SERVICE_REF *this_service_ref)
{
    IP_DELIVERY_DESC_EX delivery_params ;

    (void)memset(&delivery_params, 0, sizeof(IP_DELIVERY_DESC_EX));

    return GetNwfDeliveryParams(this_service_ref, &delivery_params);
}

/****************************************************************************
*
*  Function Name:  Cal_SetPreferedLang
*  Description   : Posts an event to CAL task to store the Pref Language
*  Parameters    : ISO639 *language
*  Returns       : STATUS
*
*****************************************************************************/
STATUS Cal_SetPreferedLang(ISO639 *language)
{

    return OSQEasyPost((void *) language,
                             sizeof(ISO639),
                             CAL_EV_QUEUE,
                             OSGetTaskID(),
                             CAL_TASK,
                             CAL_EV_INFO_PREFERRED_LANGUAGE);

}

/****************************************************************************
*
*  Function Name:  IsServiceListRequestAllowed
*  Description   : Check if all the conditions for requesting service list is Set
*  Parameters    : NONE
*  Returns       : BOOLEAN
*
*****************************************************************************/
/*ULive01747308*/
static BOOLEAN IsServiceListRequestAllowed(void)
{
    BOOLEAN isallowed = FALSE;

    if (f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED] &&
        f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET] &&
        f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED] &&
        isCMDCReqAllowed())
    {
        isallowed = TRUE;
    }

    return isallowed;
}

/****************************************************************************
*
*  Function Name:  HandleLanguageChangeNotification
*  Description   : Triggers service list Request
*  Parameters    : NONE
*  Returns       : NONE
*
*****************************************************************************/
/*ULive01747308*/
void HandleLanguageChangeNotification(void)
{
    /*Check if all the conditions for requesting service list is Set*/
    if (IsServiceListRequestAllowed())
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleLanguageChangeNotification", "Triggering Service List"));

        /*Service List Request is done after IP Address, CMDC Server Address,Bouquet ID is registered
           and sac status is OK*/
#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
        CAL_ServiceListRequest(SAT_SERVICE_LIST_REQ);
#else
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
#endif

        /*Service List Timer should be set after sending service list request*/
        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
}

/****************************************************************************
*
*  Function Name:  Cal_setCountryRegion
*  Description   :Posts an event to CAL task to store the Country Code
*  Parameters    : DBM_PL_ENABLE_TOT *ev_pl, ULONG size
*  Returns       : STATUS
*
*****************************************************************************/
STATUS Cal_setCountryRegion(DBM_PL_ENABLE_TOT *ev_pl, ULONG size)
{
    return OSQEasyPost(ev_pl,
                       size,
                       CAL_EV_QUEUE,
                       OSGetTaskID(),
                       CAL_TASK,
                       CAL_EV_INFO_COUNTRY_REGION);
}
/******************************************************************************
 *
 *  Function Name : PrintDateTime
 *  Description   :
 *
 *  Params        :
 *  Returns       : none
 *
 ******************************************************************************/
void PrintDateTime(NDS_TIME *nds_time)
{
    struct tm ansi_time;

    ConvertNdsTimeToAnsiTime(nds_time, &ansi_time);

    CAL_MSG_L2((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "PrintDateTime",
                "h/m/s %u/%u/%u d/m/y %u/%u/%u",
                ansi_time.tm_hour,
                ansi_time.tm_min,
                ansi_time.tm_sec,
                ansi_time.tm_mday,
                ansi_time.tm_mon,
                ansi_time.tm_year));
}


/****************************************************************************
*
*  Function Name : GetCalTaskSourceId
*  Description   : Returns cal task source id
*  Parameters    : none
*  Returns       : source id of cal task
*
*****************************************************************************/
UBYTE GetCalTaskSourceId(void)
{
    return ((UBYTE)CAL_TASK);
}

/****************************************************************************
*
*  Function Name : GetSysLocHandlesFromServiceRef
*  Description   : Converts service reference to cmdc service id and creates
*                  system locaters
*  Parameters    : [In ] SERVICE_REF *service_ref,
*                  [Out] SYSTEMLOCATOR_Handle *sys_loc_handle
*                  [In]  ULONG num_of_services)
*  Returns       : none
*  CQ 1490697 - Change interpretation of CMDC service id from Int to string
*****************************************************************************/
void GetSysLocHandlesFromServiceRef(SERVICE_REF *service_ref,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    ULONG num_of_services)
{
    ULONG indx = 0;
    MEMORY_OBJECT cmdc_service_id = {0};

    for(indx = 0; indx < num_of_services; indx++)
    {
        if(OK == MapServiceRefToCmdcServiceId(&cmdc_service_id, &(service_ref[indx])))
        {
            Cal_CreateGenericSystemLocator((UBYTE *)cmdc_service_id.ptr, &(sys_loc_handle[indx]));
        }
    }
}

/* ULive01465880 */
/******************************************************************************
*
*  Function Name : DestroySysLocHandles
*  Description   : Destroys array of systemLocator handles.
*  Parameters    : [IN]numOfHdls - number of systemlocator handles passed
*                  [IN]sysLocHdls - array of SystemLocator handles
*  Returns       : void
*
*******************************************************************************/
void DestroySysLocHandles(ULONG numOfHdls,
                          SYSTEMLOCATOR_Handle *sysLocHdls)
{
    ULONG indx = 0U;

    for(indx = 0U; indx < numOfHdls; indx++)
    {
        if(0 != sysLocHdls[indx])
        {
            Cal_SystemLocatorDelete(sysLocHdls[indx]);
        }
    }

    return;
}

/*ULive01745543*/
void PostDefaultInterfaceEventToCal(void)
{
    (void)OSQEasyPost(NULL, 0, CAL_EV_QUEUE, OSGetTaskID(), GetCalTaskSourceId(),
          CAL_EV_DEFAULT_INTERFACE_SET);

}

/****************************************************************************
*
*  Function Name : HandleSacStatusNotification
*  Description   : If SAC is established service list can be requested with CMDC.
*                  This has to be executed in cal task context only.
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleSacStatusUpdatedNotification(void)
{
#ifdef ENABLE_DRMSAC_SUPPORT
    if(isCMDCReqAllowed())
    {
        if(f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED]&&
           f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED]&&
           f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET])
{
            /* The logic ensures, servicelist(from cmdc) is requested
            only when, the ip is up and the bouquet id is registered */

            CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSacStatusUpdatedNotification", "Triggering service list request"));
#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
            CAL_ServiceListRequest(SAT_SERVICE_LIST_REQ);
#else
            CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
#endif
            SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
        }
    }
#ifdef SGW_SAC_PROXY_FOR_CMDC
    else
    {
        PostSacTimeoutErrorToApp();
    }
#endif /* SGW_SAC_PROXY_FOR_CMDC */
#endif /* ENABLE_DRMSAC_SUPPORT */
}



