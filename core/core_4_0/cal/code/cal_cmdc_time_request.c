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
*  File Name        : cal_cmdc_time_request.c
*  Author           : Rohit Ballurgi
*  Originated       : 04/24/2013
*
*  Description      : Contains the implementation of tot request with cmdc
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
/*Intermodule Includes*/
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "cmdc_property.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "cmdc_filter_sort.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "crcommon.h"
#include "cal_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "tot_req_resp.h"


STATUS CAL_Perform_TimeRequest(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CAL_Time_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CAL_Time_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CAL_Time_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request);
static void GetCountryCodeAsSystemStringHandle(SYSTEMSTRING_Handle *countryCodeHandle);
static STATUS CAL_Time_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CAL_Time_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CAL_Time_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request);
static void RequestTimeOffset(CAL_SESSION *cal_session) ;
static void ResetCalTotData(void);


static CMDC_REQUESTOR_CHAIN f_cmdc_time_request[] = {   CAL_Time_REQUEST_Constructor,
                                                        CAL_Time_REQUEST_Requestor,
                                                        CAL_Time_REQUEST_SetRequestParams,
                                                        CAL_Time_REQUEST_SetFilterParams,
                                                        CAL_Time_REQUEST_SetConfigParams,
                                                        CAL_Time_REQUEST_PerformRequest,
                                                        NULL
                                                    } ;

typedef void (*CAL_TOT_TRIGGER)(RTC_CAL_TOT_CALL_BACK rtcCalTotCBFn, ULONG pollTime);

typedef enum
{
    INDX_SNTPC_INITIALIZED = 0,
    INDX_TDT_ARRIVED,
    INDX_REGION_CODE_INITIALIZED,
    MAX_TOT_HANDLERS
}F_CAL_TOT_INDX;

static CAL_TOT_TRIGGER f_cal_tot[MAX_TOT_HANDLERS] = {NULL, NULL,NULL};

static CAL_TOT_GLOBAL_DATA_t f_cal_tot_data = {FALSE, 0, 0, NULL};

#define CAL_TOT_REQ_TIME_OUT            (6 * 50)
#define CAL_TOT_REQ_TIME_OUT_ERROR      (25)
#define CAL_TOT_MAX_RETRIES             (5)
#define RTC_CAL_TOT_POLL_TIME_IN_SEC    (30 * 60 * 50) /* 30 mins, in future this should be made project configurable */
#define CAL_TOT_UPDATE_RANDOM_VALUE_RANGE          (10)



#define CMDC_TIME_PROPERTY_REQUEST  {CMDC_API_PROPERTY_TIME_OFFSET_OBJECT,\
                    CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY,\
                    CMDC_API_PROPERTY_TIME_OFFSET_I_COUNTRY_REGION,\
                    CMDC_API_PROPERTY_TIME_OFFSET_I_LOCAL_TIME_OFFSET,\
                                     CMDC_API_PROPERTY_TIME_OFFSET_SYSTIME_TIME_OF_CHANGE}

typedef STATUS (*TIME_FILTER_REQUESTOR_CHAIN)(CAL_CMDC_REQUEST_CLASS *this_request) ;
static STATUS CAL_SetFilterParam_CountryCode(CAL_CMDC_REQUEST_CLASS * this_request) ;
static STATUS CAL_SetFilterParam_RegionCode(CAL_CMDC_REQUEST_CLASS * this_request) ;
static TIME_FILTER_REQUESTOR_CHAIN f_time_filter_request[] = {  CAL_SetFilterParam_CountryCode,
                                                                CAL_SetFilterParam_RegionCode,
                                                                NULL
                                                             } ;
static void CAL_TotAcquisitionInit(RTC_CAL_TOT_CALL_BACK rtcCalTotCBFn, ULONG pollTime);
static void SetWaitTimerForTot(CAL_SESSION *cal_session, STATUS status);
static ULONG GetCmdcReqTimeoutValForTot(STATUS status);
static void FrameRequest(CAL_INFO_REQ *req);
static BOOLEAN CheckIfCalTotInitialized(void);
static void InitCalTot(CAL_TOT_REQ* payload);
/*ULive01931672*/
/****************************************************************************
*
*  Function Name : Cal_RegionCodeInitialized
*  Description   : To notify cal if REGIUON Code is initialised
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_RegionCodeInitialized(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_REGION_CODE_INITIALIZED};

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_RegionCodeInitialized","REGION_CODE initialized"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_RegionCodeInitialized", "ERROR: OSQEasyPost failed"));
    }
}
/****************************************************************************
*
*  Function Name : Cal_SntpInitialised
*  Description   : To notify cal if SNTP is initialised
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_SntpcInitialised(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_SNTPC_INITIALIZED};

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_SntpcInitialised","SNTPC initialized"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_SntpcInitialised", "ERROR: OSQEasyPost failed"));
    }
}
/*ULive01931672*/
/****************************************************************************
*
*  Function Name : HandleRegionCodeInitialized
*  Description   : Region code is initialized, tot can be requested from CMDC now.
*  Parameters    : none
*  Returns       : none
*  Comments      : This function has to be executed in cal context only
*****************************************************************************/
void HandleRegionCodeInitialized(void)
{
    f_cal_tot[INDX_REGION_CODE_INITIALIZED] = CAL_TotAcquisitionInit;

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleRegionCodeInitialized", "Region Code triggered"));

    if((NULL != f_cal_tot[INDX_TDT_ARRIVED])&&(NULL != f_cal_tot[INDX_SNTPC_INITIALIZED]))
    {
        CAL_TotAcquisitionInit(RtcCalTotCallback, RTC_CAL_TOT_POLL_TIME_IN_SEC);
    }
}
/****************************************************************************
*
*  Function Name : HandleSntpcInitializedNotification
*  Description   : Sntpc is initialized, tot can be requested from CMDC now.
*  Parameters    : none
*  Returns       : none
*  Comments      : This function has to be executed in cal context only
*****************************************************************************/
void HandleSntpcInitializedNotification(void)
{
    f_cal_tot[INDX_SNTPC_INITIALIZED] = CAL_TotAcquisitionInit;

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSntpcInitializedNotification", "SNTP triggered"));

    if((NULL != f_cal_tot[INDX_TDT_ARRIVED])&& (NULL != f_cal_tot[INDX_REGION_CODE_INITIALIZED]))
    {
        CAL_TotAcquisitionInit(RtcCalTotCallback, RTC_CAL_TOT_POLL_TIME_IN_SEC);
    }
}

/****************************************************************************
*
*  Function Name : Cal_SntpStopped
*  Description   : Is called when sntp is stopped
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_SntpcStopped(void)
{
    PL_CAL_NOTIFICATION pld = {CAL_SNTPC_STOPPED};

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_SntpStopped", "Sntp has been stopped"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_SntpStopped", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : ActionSntpStopped
*  Description   : Since Sntp is stopped reset cal tot data.
*  Parameters    : none
*  Returns       : none
*  Comments      : This function has to be executed in cal context only
*****************************************************************************/
void HandleSntpcStoppedNotification(void)
{
    f_cal_tot[INDX_SNTPC_INITIALIZED] = NULL;

    ResetCalTotData();
}

/****************************************************************************
*
*  Function Name : ResetCalTotData
*  Description   : Reset cal tot data
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void ResetCalTotData(void)
{
    f_cal_tot_data.totInitialized = FALSE;
    f_cal_tot_data.totRetries     = 0;
    f_cal_tot_data.totAlarmTime   = 0;
    f_cal_tot_data.rtcCalTotCBFn  = NULL;
}

/****************************************************************************
*
*  Function Name : IsCalTotInitialized
*  Description   : Checks whether cal tot is initialized or not
*  Parameters    : none
*  Returns       : BOOLEAN
*
*****************************************************************************/
BOOLEAN IsCalTotInitialized(void)
{
    return (f_cal_tot_data.totInitialized);
}

/****************************************************************************
*
*  Function Name : TriggerTotReq
*  Description   : Update handler for tot req, if sntpc is already up, issue
*                  tot request
*  Parameters    : none
*  Returns       : none
*  Comments      : This function should be executed in cal context only
*****************************************************************************/
void TriggerTotReq(void)
{
    f_cal_tot[INDX_TDT_ARRIVED] = CAL_TotAcquisitionInit;

    if((NULL != f_cal_tot[INDX_SNTPC_INITIALIZED])&&(NULL != f_cal_tot[INDX_REGION_CODE_INITIALIZED]))
    {
        CAL_TotAcquisitionInit(RtcCalTotCallback, RTC_CAL_TOT_POLL_TIME_IN_SEC);
    }
}

/******************************************************************************
 *
 *  Function Name : CAL_TotAcquisitionInit
 *  Description   : Used for Initiating the TOT Acquisition from RTC.
 *                  If this has already been done, this call will not affect things
 *
 *  Params        : Input: RTC_CAL_TOT_CALL_BACK RtcCalTotCBFn
 *                         Call back to be called to notify RTC about acquistion.
 *                         ULONG pollTime
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void CAL_TotAcquisitionInit(RTC_CAL_TOT_CALL_BACK rtcCalTotCBFn, ULONG pollTime)
{
    CAL_TOT_REQ cal_tot_req = {0};

    cal_tot_req.pollTime = pollTime;
    cal_tot_req.rtcCalTotCBFn = rtcCalTotCBFn;

    CAL_MSG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,"CAL_TotAcquisitionInit","CAL_EV_INIT_TOT_INIT_REQUEST"));

    (void)OSQEasyPost((void *)&cal_tot_req,
                      sizeof(CAL_TOT_REQ),
                      CAL_EV_QUEUE,
                      OSGetTaskID(),
                      GetCalTaskSourceId(),
                      CAL_EV_INIT_TOT_INIT_REQUEST);
}

/****************************************************************************
*
*  Function Name : CheckIfCalTotInitialized
*  Description   : Checks if TOT initialization is done in CAL
*  Parameters    : none
*  Returns       : BOOLEAN: TRUE-Yes FALSE-No
*
*****************************************************************************/
static BOOLEAN CheckIfCalTotInitialized(void)
{
    return ((f_cal_tot_data.rtcCalTotCBFn == NULL)?FALSE:TRUE);
}

/****************************************************************************
*
*  Function Name : GetRtcCallBackFn
*  Description   : Gives the callback function registered by CAL
*  Parameters    : none
*  Returns       : RTC_CAL_TOT_CALL_BACK
*
*****************************************************************************/
RTC_CAL_TOT_CALL_BACK GetRtcCallBackFn(void)
{
    return (f_cal_tot_data.rtcCalTotCBFn);
}

/****************************************************************************
*
*  Function Name : InitCalTot
*  Description   : Initialise TOT datastructures in CAL
*  Parameters    : [Out] CAL_TOT_REQ* payload
*  Returns       : none
*
*****************************************************************************/
static void InitCalTot(CAL_TOT_REQ* payload)
{
    f_cal_tot_data.totInitialized = TRUE;
    f_cal_tot_data.rtcCalTotCBFn = payload->rtcCalTotCBFn;
    f_cal_tot_data.totAlarmTime  = payload->pollTime;
    f_cal_tot_data.totRetries    = CAL_TOT_MAX_RETRIES;
}

/****************************************************************************
*
*  Function Name    :   CAL_Time_REQUEST_Constructor
*  Description      :   Initialises handles
*  Parameters       :
*  Returns          :   OK
*
*****************************************************************************/
static STATUS CAL_Time_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS * this_request)
{
    STATUS retStatus = OK ;

    this_request->request_handle = CMDC_API_INVALID_HANDLE ;
    this_request->prop_coll_req_handle = 0 ;

    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   CAL_Time_REQUEST_Requestor
*  Description      :   Create CMDC request handle
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    return retStatus ;
}

/****************************************************************************
*
*  Function Name : ActionCmdcInitTotRequest
*  Description   : Init tot request, this request would go only if tot request
*                  has not yet been made
*  Parameters    : void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionCmdcInitTotRequest(void *payload)
{
    /* If TOT Data not initied, init */
    if(FALSE == CheckIfCalTotInitialized())
    {
        InitCalTot((CAL_TOT_REQ*)payload);

        /* Then do the actual request*/
        ActionCmdcTotRequest(payload);
    }
}

/* This frames the TOT requests, gets a cal session, starts the wait timer and sends the request */
/* The outcome of this function is either the wait timer expires or the call back from CMDC is received */
/* If the wait timer expires, CAL_EV_TOT_REQ_TIMEOUT is posted to CAL TASK */
/* If the call back is received, CAL_EV_TOT_RESPONSE is SYNC posted to CAL TASK for handling the response*/

/****************************************************************************
*
*  Function Name:  RequestTimeOffset
*  Description   : Request Time Offset
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
static void RequestTimeOffset(CAL_SESSION *cal_session)
{
    CAL_CMDC_REQUEST_CLASS cal_request = {0};
    STATUS status = NOT_OK;

    cal_request.client_handle = GetCmdcClientRegisteredHandle();
    cal_request.user_tag = cal_session->cal_info_request.cal_req_id;
    cal_request.callback = cal_session->cal_info_request.callback;

    status = CAL_Perform_TimeRequest(&cal_request);

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestTimeOffset", "CAL_Perform_TimeRequest return status [%d]",status));

    if (OK == status)
    {
        cal_session->cmdc_req_handle = cal_request.request_handle;
        cal_session->prop_coll_handle = cal_request.prop_coll_req_handle ;
    }
}

/****************************************************************************
*
*  Function Name : ActionCmdcTotRequest
*  Description   : Request tot from cmdc
*  Parameters    : void *payload
*  Returns       : None
*
*****************************************************************************/
void ActionCmdcTotRequest(void *payload)
{
    CAL_INFO_REQ cal_info_req;
    CAL_SESSION *cal_session = NULL;
    STATUS status = NOT_OK;

    payload = payload;

    (void)memset((void*)&cal_info_req, 0, sizeof(cal_info_req));

    FrameRequest(&cal_info_req);

    if(OK == (status = RequestCalSessionObj(&cal_info_req, &cal_session)))
    {
        SetWaitTimerForTot(cal_session, status);

        RequestTimeOffset(cal_session);
    }
}

/****************************************************************************
*
*  Function Name : ActionCmdcTotReqTimeout
*  Description   : Tot request timedout
*  Parameters    : void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionCmdcTotReqTimeout(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    EV_PL_TIMER_TIMEOUT *timeout_pld = payload;

    /* check if cmdc session for this rqeuest is still active */
    /* this is because we may already have processed the response for this request */

    if(OK == GetCalSessionObjByTimerId(timeout_pld->TimerId, &cal_session))
    {
        ScheduleNextTot(NOT_OK);/* Since its a timeout case we are passing error status as not_ok */

        /* Destroy the current CAL session */
        ReleaseCalSessionObj(cal_session);
    }
}

/****************************************************************************
*
*  Function Name : ScheduleNextTot
*  Description   : This function will check if it has to set a poll timer for
*                  next query or to shoot next query immediately
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ScheduleNextTot(STATUS error_status)
{
    if(TRUE == IsCalTotInitialized())
    {
        /* See if we can retry once more within this POLL TIME cycle */
        /* If tot is timed out or if there is any problem with cmdc response,
           this errro_status will not be set to ok */
        if((0 == f_cal_tot_data.totRetries)||(OK == error_status))
        {
            /* Reset the retries and start the POLL TIMER for the next request to be made */
            SetTotPollTimer();
        }
        else    /* we can try once more */
        {
            --f_cal_tot_data.totRetries;

            /* This will call ActionCmdcTotRequest */
            if(OK != OSQEasyPost(NULL,
                                 0,
                                 CAL_EV_QUEUE,
                                 OSGetTaskID(),
                                 GetCalTaskSourceId(),
                                 CAL_EV_TOT_REQUEST))
            {
                CAL_MSG((CORE_SEVERITY_CRITICAL,
                         INS_FILE_LINE,
                         "ScheduleNextTot",
                         "ERROR: OSQEasyPost failed"));

            }
        }
    }
}

/****************************************************************************
*
*  Function Name : SetTotPollTimer
*  Description   : Schedule TOT again
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void SetTotPollTimer(void)
{
    ULONG timer_id = 0;

    f_cal_tot_data.totRetries = CAL_TOT_MAX_RETRIES;

    /* Set TOT poll timer */
    if(OK != TimerSetTimerEx(&timer_id,
                             f_cal_tot_data.totAlarmTime,
                             CAL_EV_QUEUE,
                             GetCalTaskSourceId(),
                             GetCalTaskSourceId(),
                             CAL_EV_TOT_REQUEST))
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                 INS_FILE_LINE,
                 "ScheduleNextTotRequest",
                 "ERROR: TimerSetTimer failed"));
    }
}

/****************************************************************************
*
*  Function Name : SetWaitTimerForTot
*  Description   : Set request timer
*  Parameters    : [Out] CAL_SESSION *cal_session
*  Returns       : none
*
*****************************************************************************/
static void SetWaitTimerForTot(CAL_SESSION *cal_session, STATUS status)
{
    ULONG time_out = GetCmdcReqTimeoutValForTot(status);

    Cal_SetTimer(time_out, CAL_EV_TOT_REQ_TIMEOUT, cal_session);
}

/****************************************************************************
*
*  Function Name : GetCmdcReqTimeoutValForTot
*  Description   : Gets time out value for TOT request with CMDC
*  Parameters    : none
*  Returns       : ULONG time_out
*
*****************************************************************************/
static ULONG GetCmdcReqTimeoutValForTot(STATUS status)
{
    ULONG time_out = 0;
    ULONG random_number = 0;

    if((TRUE == IsIpAddressAcquired())&&(OK == status))
    {
        random_number = (GenerateRandomTimeFromBase(CAL_TOT_UPDATE_RANDOM_VALUE_RANGE) * 50);

        /* Value of CAL_TOT_REQ_TIME_OUT is 6, and random number can be 10 maximum.
           With the below logic we ensure that timeout value returned will be between
           6 to 10 */
        if(CAL_TOT_REQ_TIME_OUT < random_number)
        {
            random_number = random_number - CAL_TOT_REQ_TIME_OUT;
        }

        time_out = (ULONG)(CAL_TOT_REQ_TIME_OUT + random_number);
    }
    else
    {
        time_out = CAL_TOT_REQ_TIME_OUT_ERROR;
    }

    return time_out;
}

/****************************************************************************
*
*  Function Name : FrameRequest
*  Description   : Frame tot request
*  Parameters    : [Out] CAL_INFO_REQ *req
*  Returns       : none
*
*****************************************************************************/
static void FrameRequest(CAL_INFO_REQ *req)
{
    req->synch = FALSE;
    req->callback = CAL_CmdcTotResponseCb;
}

/****************************************************************************
*
*  Function Name    :   CAL_Time_REQUEST_SetRequestParams
*  Description      :   Create CMDC property collection handle, required properties in response
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t property_collection[] = CMDC_TIME_PROPERTY_REQUEST ;

    cmdcApiStatus = CMDC_API_Create_PropertyCollection(this_request->client_handle,
                            sizeof(property_collection)/sizeof(uint32_t),
                            property_collection,
                            &this_request->prop_coll_req_handle) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   GetCountryCodeAsSystemStringHandle
*  Description      :   Create system string handle for Country Code
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void GetCountryCodeAsSystemStringHandle(SYSTEMSTRING_Handle *countryCodeHandle)
{
    COUNTRY_CODE countryCode ;
    ISO639 prefLang;

    countryCode = GetCountryCode() ;
    GetPreferredLanguage(&prefLang);

    Cal_CreateSystemStringLong((uint8_t *)countryCode.country,
                                3U,
                                &prefLang,
                                countryCodeHandle);

}

/****************************************************************************
*
*  Function Name    :   CAL_SetFilterParam_CountryCode
*  Description      :   Set Country Code, in filter params for Time offset request from CMDC
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_SetFilterParam_CountryCode(CAL_CMDC_REQUEST_CLASS * this_request)
{
    CMDC_API_Filter_Info_t filterParams = {CMDC_API_FILTER_LAST, 0, };
    SYSTEMSTRING_Handle countryCodeHandle = SYSTEMSTRING_NULL_HANDLE;
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t)) ;

    filterParams.filter_param_id = CMDC_API_FILTER_S_COUNTRY ;
    filterParams.num_of_values = 1 ;
    GetCountryCodeAsSystemStringHandle(&countryCodeHandle) ;
    filterParams.value.str_handle = &countryCodeHandle ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                1,
                                                &filterParams);
    Cal_SystemStringDestroy(countryCodeHandle);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   CAL_SetFilterParam_RegionCode
*  Description      :   Set Region Code, in filter params for Time offset request from CMDC
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_SetFilterParam_RegionCode(CAL_CMDC_REQUEST_CLASS * this_request)
{
    CMDC_API_Filter_Info_t filterParams;
    STATUS retStatus = NOT_OK ;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t regionCode = 0 ;

    memset((void *)&filterParams, 0, sizeof(CMDC_API_Filter_Info_t)) ;

    regionCode = (uint32_t)GetRegionCode() ;
    filterParams.filter_param_id = CMDC_API_FILTER_I_TIME_REGION ;
    filterParams.num_of_values = 1 ;
    filterParams.value.int_value = &regionCode ;

    cmdcApiStatus = CMDC_API_Set_FilterParams(this_request->request_handle,
                                                1,
                                                &filterParams);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   CAL_Time_REQUEST_SetFilterParams
*  Description      :   Calls the chain of functions to set required filter params for time offset request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = OK ;
    TIME_FILTER_REQUESTOR_CHAIN *timeFilterRequestChain = f_time_filter_request ;

    while(*timeFilterRequestChain != NULL && retStatus == OK)
    {
        retStatus = (*timeFilterRequestChain++)(this_request) ;
    }

    return retStatus;
}

/****************************************************************************
*
*  Function Name    :   CAL_Time_REQUEST_SetConfigParams
*  Description      :   Set CMDC config params, configure request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Request_Config_Params_t  configParams = {0};

    memset((void *)&configParams, 0, sizeof(CMDC_API_Request_Config_Params_t));

    configParams.reqId = CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO ;
    configParams.prop_collection_handle = this_request->prop_coll_req_handle;
    configParams.prop_set_id = NULL;
    configParams.user_tag = this_request->user_tag;
    configParams.callback = this_request->callback;

    cmdcApiStatus = CMDC_API_Configure_Request(this_request->request_handle,
                                                 CMDC_API_REQUEST_CONFIG_PARAMS,
                                                 (void *)&configParams);

    GetStatusFromCMDCStatus(cmdcApiStatus,&retStatus,INS_FILE_LINE);
    return retStatus;
}

/****************************************************************************
*
*  Function Name    :   CAL_Time_REQUEST_PerformRequest
*  Description      :   Perform CMDC request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Time_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Perform_Request(this_request->request_handle);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    return retStatus;
}

/****************************************************************************
*
*  Function Name    :   CAL_Perform_TimeRequest
*  Description      :   Invoke visitor chain to perform time offset request to CMDC
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS CAL_Perform_TimeRequest(CAL_CMDC_REQUEST_CLASS *this_request)
{
    STATUS retStatus = OK ;
    CMDC_REQUESTOR_CHAIN *timeRequestChain = f_cmdc_time_request ;
     BYTE indx = -1;

    while( *timeRequestChain != NULL  &&  retStatus == OK )
    {
        retStatus = (*timeRequestChain++)(this_request) ;
     indx++;
    }

    if (NOT_OK == retStatus)
    {
     CAL_Release_Individual_Handles(this_request, indx);
    }

    return retStatus ;
}


