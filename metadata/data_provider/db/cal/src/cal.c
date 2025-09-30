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
#include "locator.h"
#include "service_common.h"
#include "content_util.h"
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
#ifdef ENABLE_DRMSAC_SUPPORT
#include "dvb.h"
#endif /* ENABLE_DRMSAC_SUPPORT */
#include "mem_obj.h"
#include "crcommon.h"
#include "svmdiags.h"

#include "dp_common.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "event_internal.h"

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
#include "netutils.h"
#include "dnsutil.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_common.h"

#include "system_common.h"
#include "dp_api.h"
#include "service_api.h"
#include "dp_internal.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "svmevent.h"
#include "sqlite3.h"
#include "coresock.h"

BOOLEAN is_configdoc_bootup_timer_required = TRUE;

/*lint +e19 +e10*/
#ifdef IP_CMDC_SI_CLIENT
static USHORT f_seed_for_random_no_generation = 0;
BOOLEAN bServiceListAcquiredOnBootup = FALSE;
BOOLEAN is_servicelist_bootup_timer_required = TRUE;

typedef void (*ENABLE_BOQUET_CMDC)(CAL_REQ_TYPE);

#if defined(ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
typedef void (*CAL_IP_STATUS_HANDLER)(void);
typedef struct cal_ip_status_handler_list
{
    NU_IP_STATUS ip_status;
    CAL_IP_STATUS_HANDLER cal_ip_status_handler;
} CAL_IP_STATUS_HANDLER_LIST;
#endif

typedef enum
{
    INDX_IP_ADDRESS_ACQUIRED = 0,
    INDX_BOUQUET_ID_REGISTERED,
    INDX_CMDC_SERVER_ADDRESS_SET,
    MAX_SERVICE_LIST_HANDLERS
}SERVICE_LIST_HANDLER_INDX;

static ULONG f_num_of_config_doc_retries = 0;
static UBYTE f_si_multicatst_ip_addr[CORE_MAX_IP_ADDRESS_LENGTH];
static UBYTE f_emm_multicatst_ip_addr[CORE_MAX_IP_ADDRESS_LENGTH];
static USHORT f_si_multicast_port = 0;
static USHORT f_emm_multicast_port = 0;

static ENABLE_BOQUET_CMDC f_cal_service_list_class[MAX_SERVICE_LIST_HANDLERS]; /*One when ip comes first
                                                       second when boquet is set first
                                                       third when cmdc server address is set*/
/* Timer id for ip cmdc service list */
static ULONG f_service_list_timer_id = INVALID_TIMER_ID;
/* Timer id for ip cmdc event list */
static ULONG f_event_list_timer_id = INVALID_TIMER_ID;
/* Timer id for satellite cmdc service list */
static ULONG f_sat_service_list_timer_id = INVALID_TIMER_ID;
/* Timer id for ip cmdc config doc */
static ULONG f_config_doc_timer_id = INVALID_TIMER_ID;

/* Acquistion status for sateeliete service list */
static CAL_SAT_SERV_LIST_ACQ_STATUS f_cal_sat_serv_list_acq_status = CAL_SAT_SERV_LIST_INITIAL;

/* flag to indicate BAT arrival */
static BOOLEAN  f_sat_bat_arrived = FALSE;

#if defined (ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
static CAL_IP_STATUS_HANDLER_LIST cal_ip_status_handler[] =
{
    {NU_IP_EV_CARRIER_LOST,         HandleCarrierLostNotification},
    {NU_IP_EV_IPADDR_RENEWED,       HandleIpAddressAcquiredNotification},
    {NU_IP_EV_IPADDR_NEW_IP,        HandleIpAddressAcquiredNotification},
    {NU_IP_EV_IPADDR_NEW_STATIC_IP, HandleIpAddressAcquiredNotification}
};
#elif defined ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
static CAL_IP_STATUS_HANDLER_LIST cal_ip_status_handler[] =
{
    {NU_IP_EV_CARRIER_LOST,         HandleCarrierLostNotification},
    {NU_IP_EV_IPADDR_RENEWED,       HandleIpAddressAcquiredNotificationForOTT},
    {NU_IP_EV_IPADDR_NEW_IP,        HandleIpAddressAcquiredNotificationForOTT},
    {NU_IP_EV_IPADDR_NEW_STATIC_IP, HandleIpAddressAcquiredNotificationForOTT}
};
#endif


/* Matches the 3-Letter country-code */
#define COUNTRY_MATCHING(country_code1, country_code2)  ((country_code1.country[0] == country_code2.country[0]) && \
                                                         (country_code1.country[1] == country_code2.country[1]) && \
                                                         (country_code1.country[2] == country_code2.country[2]))

#define REGION_MATCHING(region1, region2)               (region1 == region2)

static void SetGridWindowReqTimer(STATUS status,
                                  CAL_SESSION *cal_session_obj);

static ULONG SetGridWindowTimeoutValue(STATUS status);
/*1476313*/
static void ResetEventListTimer(ULONG delay, ULONG msg_ev);
static ULONG GetEventListTimerId(void);
static BOOLEAN IsSatServiceListRequestAllowed(void);
static BOOLEAN IsServiceListRequestAllowed(void);
#if defined (CAL_CONFIG_DOC_SUPPORT)
static BOOLEAN IsConfigDocRequestAllowed(void);
static STATUS RequestConfigDocIfAllowed(void);
static void ResolveSIMulticastHostNameUsingDNS(UBYTE *si_multicast_host_name);
static void ResolveEMMMulticastHostNameUsingDNS(UBYTE *emm_multicast_host_name);
static void SIMulticastIPAddressCallBack(ASYNC_DNS_STATUS dns_status, unsigned long  dns_cb_handle , PFHOSTENT *p_host);
static void EMMMulticastIPAddressCallBack(ASYNC_DNS_STATUS dns_status, unsigned long  dns_cb_handle , PFHOSTENT *p_host);
void SetSIAndEMMInfoIfConfigDocResponseFails(void);
static void SetSIAndEMMMulticastPortIds(USHORT si_multicast_port, USHORT emm_multicast_port);

#endif
static void RequestIPServiceListIfAllowed(void);
static void RequestIPandSATServiceListIfAllowed(void);

#if defined (ACQ_CMDC_SRV_ID_IN_NON_IP_FE)
static void RequestSATServiceListIfAllowed(void);
#endif

void PostPayloadToCAL(CMDC_API_Notify_Response_t *response, ULONG event);
extern BOOLEAN IsIpAddressAcquired(void);
extern BOOLEAN CORE_IsBoxInIPMultiCastOTTMode(void);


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

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "UpdateCmdcSiServicelist",
                  "Triggering CMDC SI acquisition update"));

        /* Reset Service List Timer after expiry*/
        ResetServiceListTimerId();

        /* ip service list request if permitted*/
        RequestIPServiceListIfAllowed();
    }
    else
    {
        if((OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))&&(TRUE == isCMDCReqAllowed()))
        {
            CAL_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      "UpdateCmdcSiServicelist",
                      "Triggering CMDC SI acquisition update"));

            /* Reset Service List Timer after expiry*/
            ResetServiceListTimerId();

            /* ip service list request */
            CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
        }
        else
        {
            CAL_MSG((CORE_SEVERITY_CAUTION,
                      INS_FILE_LINE,
                      "UpdateCmdcSiServicelist",
                      "ERROR: CMDC SI acquisition update did not trigger"));
        }
    }
#else
    if((OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))&&(TRUE == isCMDCReqAllowed()))
    {
        CAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "UpdateCmdcSiServicelist",
                  "Triggering CMDC SI acquisition update"));

        /* Reset Service List Timer after expiry*/
        ResetServiceListTimerId();

        /* ip service list request */
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_CAUTION,
                  INS_FILE_LINE,
                  "UpdateCmdcSiServicelist",
                  "ERROR: CMDC SI acquisition update did not trigger"));
    }
#endif /* FEATURE_UNIFIED_PROFILE_SUPPORT */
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

    /* TODO: SAT service list query will be fired on periodic refresh of IP
    similary this function will be invoked all TIMEOUT scenarios of SAT or IP
    service list fetching. This needs to be handled in separate functions to
    minimise CMDC query hit */

    UpdateCmdcSiServicelist();
    ActionSATServiceListRequest(payload);
}

/******************************************************************************
 *
 *  Function Name : ActionSATServiceListRequest
 *  Description   : Function request satelliete serv list
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ActionSATServiceListRequest(void *payload)
{
    payload = payload;

    f_sat_bat_arrived = TRUE;
    if(IsSatServiceListRequestAllowed())
    {
        CAL_Set_SATServiceListAcqStatus(CAL_SAT_SERV_LIST_REQ_IN_PROGRESS);

        /* request satelliete service list */
        CAL_ServiceListRequest(SAT_SERVICE_LIST_REQ);

        /* Set timer for the above request */
        SetSATServiceListTimer(CAL_SAT_SERVICE_LIST_TIMEOUT, CAL_EV_SAT_SERVICE_LIST_TIMED_OUT);
    }
    return;
}

/******************************************************************************
 *
 *  Function Name : CAL_Set_SATServiceListAcqStatus
 *  Description   : Function sets the satelliete serv list acq status
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void CAL_Set_SATServiceListAcqStatus(CAL_SAT_SERV_LIST_ACQ_STATUS serv_list_acq_status)
{
    f_cal_sat_serv_list_acq_status = serv_list_acq_status;
}

/******************************************************************************
 *
 *  Function Name : CAL_Get_SATServiceListAcqStatus
 *  Description   : Function gets the satelliete serv list acq status
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : CAL_SAT_SERV_LIST_ACQ_STATUS
 *
 ******************************************************************************/

CAL_SAT_SERV_LIST_ACQ_STATUS CAL_Get_SATServiceListAcqStatus()
{
    return f_cal_sat_serv_list_acq_status;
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

    /* Setting seed to ensure different boxes will generate
        some different random number*/
    srand(f_seed_for_random_no_generation);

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
 /*ULive01745543*/
    random_number = rand()%10;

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

        time_ticks+= (GenerateRandomTime() * 50 ) ;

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
    ULONG delay = 0lu;
    ULONG random_delay = 0lu;
    /* The idea of adding some random time is to ensure, when thausands of boxes
    gets launched at a same time, server should not be flooded with the service
    list requests followed event list requests, this logic reduces the probability
    of encountering such problems */

    /*ULive01505070*/
    /*If Event List Timer is Invalid then only create a new Event List Timer!!*/
    if (INVALID_TIMER_ID == GetEventListTimerId())
    {
        random_delay = GenerateRandomTimeFromBase(CAL_EVENTLIST_UPDATE_RANDOMIZATION_BASE);
        /*
         * Time resolution 20 milli seconds, 1 seconds equal to 20 milli seconds multilpied by 50.
         * With random_delay < 50 we are ensuring that delay always be in seconds, not in milli seconds.
         * If randmo_delay >= 50 then It will be in units of seconds.
         */
        if (random_delay < TIMER_TICKS_PER_SEC)
        {
             random_delay *= TIMER_TICKS_PER_SEC;
        }
        delay = ( random_delay + CAL_EVENTLIST_UPDATE_TIME);

        CAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Cal_SetEventListUpdateTimer",
             "delay %u", delay));

        ResetEventListTimer(delay, CAL_EV_SCH_INBAND_UPDATE_TIMER_EXPIRED);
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
    f_seed_for_random_no_generation = seed;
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
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "CmdcServiceListRequest",
            "Cal Request Id is %d",cal_info_req->cal_req_id));

        if(NULL != (previous_service_list = IsServiceListAcquisitionInProgress(
                                                cal_session_obj,
                                                cal_session_obj->cal_info_request.req_type)))
        {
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

/****************************************************************************
*
*  Function Name:  CAL_OOBEventInfoResponseCb
*  Description   :Crid Info Calback
*  Parameters    : CMDC_API_Notify_Response_t *response
*  Returns       : void
*
*****************************************************************************/
void CAL_OOBEventInfoResponseCb(CMDC_API_Notify_Response_t *response)
{
    PostPayloadToCAL(response, CAL_EV_OOB_EVENT_INFO_RESPONSE);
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

#if defined(ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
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
#endif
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

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
#if defined (CAL_CONFIG_DOC_SUPPORT)
        RequestConfigDocIfAllowed();
#endif
    }
    else
    {
        RequestIPandSATServiceListIfAllowed();
    }
#elif defined (CAL_CONFIG_DOC_SUPPORT)
    RequestConfigDocIfAllowed();
#elif defined (ACQ_CMDC_SRV_ID_IN_NON_IP_FE)
     /* Request for the Satilite services from CMDC to do the mapping
     for BAT satilite services Vs CMDC Satilite Services */
     RequestSATServiceListIfAllowed();
#else
    RequestIPandSATServiceListIfAllowed();
#endif /* FEATURE_UNIFIED_PROFILE_SUPPORT */
}

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/****************************************************************************
*
*  Function Name : HandleIpAddressAcquiredNotificationForOTT
*  Description   : Handle ip address acquired notification, for OTT in IPMC mode
*                  when co-existence of interfaces (eth and wifi) is enabled. 
*                  [Viasat requirement: IPMC traffic is to be handled only for ethernet interface
*                   and OTT on both. Therefore there is a split in notification handling where
*                   HandleIpAddressAcquiredNotification takes care of IPMC (and will be called
*                   only for ethernet) and HandleIpAddressAcquiredNotificationForOTT will be 
*                   received on both Eth and Wifi interfaces to handle OTT]
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleIpAddressAcquiredNotificationForOTT(void)
{
    f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED] = CAL_ServiceListRequest;

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
        RequestIPServiceListIfAllowed();
    }
#endif /* FEATURE_UNIFIED_PROFILE_SUPPORT */
}
#endif /* ENABLE_MULTI_IF_COEXISTENCE_SUPPORT */

/****************************************************************************
*
*  Function Name : ActionServiceListRequest
*  Description   : Once Box Boot up timer expired, go for service list request
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionServiceListRequest(void)
{
    is_servicelist_bootup_timer_required = FALSE;

    /* Making sure, bouquet is registered or not */
    if(IsServiceListRequestAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "ActionServiceListRequest",
            "Triggering service list request"));

        /* The logic ensures, servicelist(from cmdc) is requested
        only when, the ip is up and the bouquet id is registered */
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

#ifdef DP_CONFIG_BROADCAST_DATA_OVER_IP
        /* Post an event to CAL task for sat service list request */
        CAL_Request_SAT_ServiceList();
#endif /* DP_CONFIG_BROADCAST_DATA_OVER_IP */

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

/******************************************************************************
 *
 *  Function Name : GetServiceListTimerId
 *  Description   : Get service List Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
/* ULive01721935 */
ULONG GetServiceListTimerId(void)
{
	return f_service_list_timer_id;
}

/******************************************************************************
 *
 *  Function Name : ClearSATServiceListTimer
 *  Description   : Clear sat service List Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
/*CR 01476313*/
void ClearSATServiceListTimer(void)
{
    if (INVALID_TIMER_ID != f_sat_service_list_timer_id)
    {
        TimerClearTimerEx(OSGetTaskID(), f_sat_service_list_timer_id);

        ResetSATServiceListTimerId();
    }
}

/******************************************************************************
 *
 *  Function Name : GetSATServiceListTimerId
 *  Description   : Get sat service List Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

ULONG GetSATServiceListTimerId(void)
{
    return f_sat_service_list_timer_id;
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

#ifdef CAL_CONFIG_DOC_SUPPORT
USHORT cal_cfg_doc_bouquet_id = 0;
/******************************************************************************
 *
 *  Function Name : Cal_HandleNewBoquetIDForConfigDoc
 *  Description   : Will be called, when application registers bouquet id,
 *                  if box has got ip address and cmdc server address is set,
 *                  CMDC query will be sent immediately
 *                  to get the config doc response.
 *
 *  Params        : bouquet_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_HandleNewBoquetIDForConfigDoc(USHORT bouquet_id)
{
    PL_CAL_NOTIFICATION pld = {CAL_BOUQUET_ID_REGISTERED};
    pld.data.cal_bouquet_id = bouquet_id; /* cal_cfg_doc_bouquet_id needs to be updated from cal context. */

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"Cal_HandleNewBoquetIDForConfigDoc","Bouquet id registered"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                CAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetCalTaskSourceId(),
                                CAL_EV_NEW_EVENT_NOTIFICATION))
    {
        CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_HandleNewBoquetIDForConfigDoc", "ERROR: OSQEasyPost failed"));
    }
}

/******************************************************************************
 *
 *  Function Name : Cal_GetBouquetID
 *  Description   : Will be called, to get the bouquet id to be filled in the
 *                  CMDC query for config doc.
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : bouquet_id
 *
 ******************************************************************************/
USHORT Cal_GetBouquetID(void)
{
    return cal_cfg_doc_bouquet_id;
}
#endif

/****************************************************************************
*
*  Function Name : HandleBouquetIdRegisteredNotification
*  Description   : Bouquet id is registered, service list can be requested
*                  from cmdc now.
*  Parameters    : payload PL_CAL_NOTIFICATION
*  Returns       : none
*  comment       : This function has to be executed from cal task context only
*
*****************************************************************************/
void HandleBouquetIdRegisteredNotification(void *payload)
{
    f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED] = CAL_ServiceListRequest;

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    cal_cfg_doc_bouquet_id = ((PL_CAL_NOTIFICATION*)payload)->data.cal_bouquet_id;
    if (TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
#if defined (CAL_CONFIG_DOC_SUPPORT)
        RequestConfigDocIfAllowed();
#endif
        RequestIPServiceListIfAllowed();
    }
    else
    {
        RequestIPServiceListIfAllowed();
    }

#elif defined (CAL_CONFIG_DOC_SUPPORT)
    cal_cfg_doc_bouquet_id = ((PL_CAL_NOTIFICATION*)payload)->data.cal_bouquet_id;
    RequestConfigDocIfAllowed();  
#else
    RequestIPServiceListIfAllowed();
#endif /* FEATURE_UNIFIED_PROFILE_SUPPORT */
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

#ifdef ENABLE_DRM_ABR_LINEARTV
STATUS CAL_GetCMDCServiceIDFromServiceRef(const SERVICE_REF *service_ref, UBYTE* cmdc_service_id, ULONG* size)
{
    STATUS ret_status = NOT_OK;
    USHORT service_id_len = 0;
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    filter.serv_ref = *service_ref;

    svc_info.cmdc_service_id = cmdc_service_id;
    svc_info.cmdc_service_id_length = *size;
    if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
    {
        if (svc_info.cmdc_service_id_length > 0)
        {
            memcpy(cmdc_service_id,
                   svc_info.cmdc_service_id,
                   svc_info.cmdc_service_id_length);
        }
        *size = svc_info.cmdc_service_id_length;
        ret_status = OK;
    }
    return ret_status;
}
#endif /* ENABLE_DRM_ABR_LINEARTV */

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

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
#if defined (CAL_CONFIG_DOC_SUPPORT)
        RequestConfigDocIfAllowed();
#endif
        RequestIPServiceListIfAllowed();
    }
    else
    {
        /* Making sure, api manual tune is called or not */
        if(IsServiceListRequestAllowed())
        {
            CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleCmdcServerAddressSetNotification", "Triggering service list request"));

            /* The logic ensures, servicelist(from cmdc) is requested
                     only when, the ip is up and the bouquet id is registered */
            CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

#ifdef DP_CONFIG_BROADCAST_DATA_OVER_IP
            /* Post an event to CAL task for sat service list request */
            CAL_Request_SAT_ServiceList();
#endif
            /*CQ 1730525 */
            /*ServiceList Timer should be set after sending service list request*/
            SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
        }
    }
#elif defined (CAL_CONFIG_DOC_SUPPORT)
        RequestConfigDocIfAllowed();
    }
#else
     /* Making sure, api manual tune is called or not */
    if(IsServiceListRequestAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleCmdcServerAddressSetNotification", "Triggering service list request"));

        /* The logic ensures, servicelist(from cmdc) is requested
        only when, the ip is up and the bouquet id is registered */
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

#ifdef DP_CONFIG_BROADCAST_DATA_OVER_IP
        /* Post an event to CAL task for sat service list request */
        CAL_Request_SAT_ServiceList();
#endif

        /*CQ 1730525 */
        /*ServiceList Timer should be set after sending service list request*/
        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
#endif /* FEATURE_UNIFIED_PROFILE_SUPPORT */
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

/******************************************************************************
 *
 *  Function Name : SetSATServiceListTimer
 *  Description   : Checks and Resets the timer set for sat service list acquisition
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *  Comments      : Should be executed only in cal context
 ******************************************************************************/
void SetSATServiceListTimer(ULONG delay, ULONG msg_ev)
{
    ULONG timer_id = INVALID_TIMER_ID;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "SetSATServiceListTimer", "Setting service List Timer"));

    if(INVALID_TIMER_ID != f_sat_service_list_timer_id)
    {
        /* Reset service list timer, if already set */
        (void)TimerClearTimerEx(GetCalTaskSourceId(), f_sat_service_list_timer_id);
    }

    timer_id = SetCmdcSiTimer(delay, msg_ev);

    SetSATServiceListTimerId(timer_id);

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

#ifdef CAL_CONFIG_DOC_SUPPORT

/****************************************************************************
*
*  Function Name : ActionConfigDocTimedRequestHandler
*  Description   : Once Box Boot up timer expired, go for config doc request
*                  from CMDC.
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionConfigDocTimedRequestHandler(void)
{
    STATUS return_status = NOT_OK;
    MULTICAST_HOST_NAME_PORT multicatHostNameAndPortInfo[CORE_MAX_MULTICAST_HOSTS] = {{0}, {0}};

    is_configdoc_bootup_timer_required = FALSE;
    /* Making sure, bouquet is registered or not */
    if(IsConfigDocRequestAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "ActionConfigDocTimedRequestHandler",
                "Triggering CMDC Config doc request"));

        return_status = Client_GetDefaultMulticastHosts(multicatHostNameAndPortInfo);

        if (OK != return_status)
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionConfigDocTimedRequestHandler",
                "ERROR: Client_GetDefaultMulticastHosts() Failed"));
        }
        else
        {
            /*While STB is booting in IPMC mode if Config doc response fails then User is viewing blank screen.
            Instead of viewing blnak screen, STB able to get static multicast host name from config files
            then resolve the multicast host name usning DNS. After that STB shold receive multicast IP address
            then STB should Join to the multicast ip address so that user able to view the AV and receive EMMs 
            */
            ResolveSIMulticastHostNameUsingDNS(multicatHostNameAndPortInfo[0].multicast_host_name);
            ResolveEMMMulticastHostNameUsingDNS(multicatHostNameAndPortInfo[1].multicast_host_name);
            SetSIAndEMMMulticastPortIds(multicatHostNameAndPortInfo[0].port, multicatHostNameAndPortInfo[1].port);
        }

        /* CMDC Config doc Request should be sent only after IP acquisition, Registering BAT and setting CMDC server address*/
        return_status = CAL_ConfigDocRequest();
        if (OK != return_status)
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionConfigDocTimedRequestHandler",
                "ERROR: CAL_ConfigDocRequest() Failed"));
        }
        /*ServiceList Timer should be set after sending service list request*/
        SetConfigDocTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_CONFIG_DOC_TIMED_OUT);
    }
}

/******************************************************************************
 *
 *  Function Name : HandleCMDCConfigDocRequestTimeOut
 *  Description   : Handles cmdc config doc acquisition from cmdc timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void HandleCMDCConfigDocRequestTimeOut(void)
{
    USHORT bouquet_id;
    ULONG config_doc_query_period = 0;
    bouquet_id = Cal_GetBouquetID();
    if(f_num_of_config_doc_retries != 0)
    {
        /*Do not post serviceList Timeout on first time failure. Post the serviceList Timeout on second failure.
            As this will  give additional 5 seconds to acquire Config Doc */
        ServicelistTimedout(bouquet_id);
    }
    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleCMDCConfigDocRequestTimeOut", "f_num_of_config_doc_retries = %lu ", f_num_of_config_doc_retries));

    if(f_num_of_config_doc_retries <= CORE_IP_CONFIG_DOC_QUERY_RETRY_MAX_ATTEMPTS)
    {
        /* The frequency of reties should be more, at least for first few minutes(2 min) */
        config_doc_query_period = (ULONG)CORE_IP_CONFIG_DOC_QUERY_FREQUENCY_WITHIN_THRESHOLD;
    }
    else
    {
       config_doc_query_period = (ULONG)CORE_IP_CONFIG_DOC_QUERY_FREQUENCY_BEYOND_THRESHOLD;
    }
    f_num_of_config_doc_retries++;

    /* CMDC Config doc Request should be sent only after IP acquisition, Registering BAT and setting CMDC server address*/
    if (OK != CAL_ConfigDocRequest())
    {
        CAL_MSG_L2((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "HandleCMDCConfigDocRequestTimeOut", "ERROR: CAL_ConfigDocRequest() Failed"));
    }

    /*Config doc request time out period timer should be set after invoking CAL_ConfigDocRequest*/
    SetConfigDocTimer(config_doc_query_period, CAL_EV_CONFIG_DOC_TIMED_OUT);
}
/******************************************************************************
 *
 *  Function Name : ActionCMDCConfigDocRequestTimedOut
 *  Description   : Handles cmdc config doc acquisition from cmdc timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ActionCMDCConfigDocRequestTimedOut(void *payload)
{
    payload = payload;

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCMDCConfigDocRequestTimedOut",
        "CMDC config doc timed out"));
    /* While STB is booting, In first attepmt config doc response fails then we are
       setting multicast ip. address to get AV and EMMs.
    */
    if(!f_num_of_config_doc_retries)
    {
        SetSIAndEMMInfoIfConfigDocResponseFails();
    }
    HandleCMDCConfigDocRequestTimeOut();

    
}

/****************************************************************************
*
*  Function Name:  IsConfigDocRequestAllowed
*  Description   : Check if all the conditions for requesting Config Doc is Set
*  Parameters    : NONE
*  Returns       : BOOLEAN
*
*****************************************************************************/
/*ULive01747308*/
static BOOLEAN IsConfigDocRequestAllowed(void)
{
    ULONG   delay = 0U;
    BOOLEAN isallowed = FALSE;

    if (f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED]     &&
        f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED]   &&
        f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET] &&
        isCMDCReqAllowed() )
    {
        if(TRUE == is_configdoc_bootup_timer_required)
        {
            /* assign the base time value */
            delay = CAL_SERVICE_LIST_REQUEST_BASE_TIME_VALUE;

            /* add the randomized timer value to avoid more cmdc service hit */
            delay += (uint32_t)((uint32_t)rand() % CAL_MAX_SERVICE_LIST_REQUEST_RANDOM_VALUE);

            /* Service List Timer should be set after sending service list request */
            SetConfigDocTimer((delay * 50), CAL_EV_BOOT_UP_CONFIG_DOC_TIMER_EXPIRED);
        }
        else
        {
            isallowed = TRUE;
        }
    }
    return isallowed;
}

/****************************************************************************
*
*  Function Name:  ResolveSIMulticastHostNameUsingDNS
*  Description   : Resolve SI Multicast host name using DNS
*  Parameters    : [IN] si_multicast_host_name
*  Returns       : NONE
*
*****************************************************************************/
static void ResolveSIMulticastHostNameUsingDNS(UBYTE *si_multicast_host_name)
{
    SHORT status = UTIL_DNS_NOT_OK;
    ASYNC_DNS_QUERY async_dns_query = {0};
    async_dns_query.dns_resp_callback = SIMulticastIPAddressCallBack;
    status = gethostbynameAsync((BYTE *)si_multicast_host_name, &async_dns_query);
    if (UTIL_DNS_OK != status)
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "resolveSIMulticastHostNameUsingDNS",
            "SIMulticastAddressThruDNSServer is failed."));
    }
}

/****************************************************************************
*
*  Function Name:  ResolveEMMMulticastHostNameUsingDNS
*  Description   : Resolve EMM Multicast host name using DNS
*  Parameters    : [IN] emm_multicast_host_name
*  Returns       : NONE
*
*****************************************************************************/
static void ResolveEMMMulticastHostNameUsingDNS(UBYTE *emm_multicast_host_name)
{
    SHORT status = UTIL_DNS_NOT_OK;
    ASYNC_DNS_QUERY async_dns_query = {0};
    async_dns_query.dns_resp_callback = EMMMulticastIPAddressCallBack;
    status = gethostbynameAsync((BYTE *)emm_multicast_host_name, &async_dns_query);
    if (UTIL_DNS_OK != status)
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "resolveEMMMulticastHostNameUsingDNS",
            "EMMMulticastAddressThruDNSServer is failed."));
    }

}

/****************************************************************************
*
*  Function Name:  SIMulticastIPAddressCallBack
*  Description   : It will give SI multicast IP address after resolving given 
*                  SI multicast host name.
*  Parameters    : [IN] dns_status, dns_cb_handle, PFHOSTENT
*  Returns       : NONE
*
*****************************************************************************/
static void SIMulticastIPAddressCallBack(ASYNC_DNS_STATUS dns_status, 
                                                     unsigned long  dns_cb_handle ,
                                                     PFHOSTENT *p_host)
{
    if (UTIL_DNS_OK == dns_status)
    {
        ConvertInetToAscii((*p_host)->ip_addr.s_un.s_addr, f_si_multicatst_ip_addr);
    }
    else 
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SIMulticastIPAddressCallBack",
            "dns status is failed"));
    }
}

/****************************************************************************
*
*  Function Name:  EMMMulticastIPAddressCallBack
*  Description   : It will give EMM multicast IP address after resolving given 
*                  EMM multicast host name.
*  Parameters    : [IN] dns_status, dns_cb_handle, PFHOSTENT
*  Returns       : NONE
*
*****************************************************************************/
static void EMMMulticastIPAddressCallBack(ASYNC_DNS_STATUS dns_status, unsigned long  dns_cb_handle , PFHOSTENT *p_host)
{
    if (UTIL_DNS_OK == dns_status)
    {
        ConvertInetToAscii((*p_host)->ip_addr.s_un.s_addr, f_emm_multicatst_ip_addr);
    }
    else 
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "EMMMulticastIPAddressCallBack",
            "dns status is failed"));
    }
}

/****************************************************************************
*
*  Function Name:  SetSIAndEMMInfoIfConfigDocResponseFails
*  Description   : After failing config doc response this function sets the
                 : SI and EMM multicast ip address information.
*  Parameters    : NONE
*  Returns       : NONE
*
*****************************************************************************/
void SetSIAndEMMInfoIfConfigDocResponseFails(void)
{
    STATUS ret_status = NOT_OK;
    OOBTUNNEL oob_tunnel = {0};
    CA_ATTRIBUTE ca_attr = {0};

    if ((retrieve_CA_System_ID(&ca_attr) != OK))
    { 
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSIAndEMMInfoIfConfigDocResponseFails", 
            "Failed to fetch CA System Id"));
    }
    else
    {
        oob_tunnel.caSystemId = ca_attr.ca_system_id;
    }
    
    oob_tunnel.usage = CAL_OOB_TUNNEL_I_USAGE_EMM;
    oob_tunnel.mode = CAL_OOB_TUNNEL_I_MODE_IP;
    oob_tunnel.addr.dest_address.address_type = CAL_IPADDRESS_I_ADDRESSTYPE_IPV4;
    if (!ERR_IS_OK(strcpy_s((char *)oob_tunnel.addr.dest_address.address, CORE_MAX_IP_ADDRESS_LENGTH, (char *)f_emm_multicatst_ip_addr)))
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSIAndEMMInfoIfConfigDocResponseFails", 
            "Error Copying f_emm_multicast_port"));
    }
    oob_tunnel.addr.dest_address.addr_size = strlen((char *)f_emm_multicatst_ip_addr);
    oob_tunnel.addr.dest_address.port = f_emm_multicast_port;
    ret_status = set_si_emm_info(&oob_tunnel, PRIV_CA_IP_GROUP_TAG_INFO);

    memset(&oob_tunnel, 0, sizeof(OOBTUNNEL));
    
    if (ret_status != OK)
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSIAndEMMInfoIfConfigDocResponseFails",
            "Setting SI Multicast ip info failed"));
    }

    oob_tunnel.usage = CAL_OOB_TUNNEL_I_USAGE_SI;
    oob_tunnel.mode = CAL_OOB_TUNNEL_I_MODE_IP;
    oob_tunnel.caSystemId = ca_attr.ca_system_id;
    oob_tunnel.addr.dest_address.address_type = CAL_IPADDRESS_I_ADDRESSTYPE_IPV4;
    if (!ERR_IS_OK(strcpy_s((char *)oob_tunnel.addr.dest_address.address, CORE_MAX_IP_ADDRESS_LENGTH, (char *)f_si_multicatst_ip_addr)))
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSIAndEMMInfoIfConfigDocResponseFails", 
            "Error Copying f_si_multicatst_ip_addr"));
    }

    oob_tunnel.addr.dest_address.addr_size = strlen((char *)f_si_multicatst_ip_addr);
    oob_tunnel.addr.dest_address.port = f_si_multicast_port;
    ret_status = set_si_emm_info(&oob_tunnel, PRIV_SI_IP_GROUP_TAG_INFO);

    if (ret_status != OK)
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSIAndEMMInfoIfConfigDocResponseFails",
            "Setting EMM Multicast ip info failed"));
    }
    else
    {
    
    /*Posting event to SVM task for creation of NULL consumer xconn and request of service list*/
    
    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetSIAndEMMInfoIfConfigDocResponseFails",
        "Posting SVM_EV_CMDC_NEW_CONFIG_DOC_ACQ"));
        (void)OSQEasyPost(NULL,
                        0,
                        SVM_EV_QUEUE,
                        OSGetTaskID(),
                        SVM_TASK,
                        SVM_EV_CMDC_NEW_CONFIG_DOC_ACQ);
    }

    memset(&f_emm_multicatst_ip_addr, 0,CORE_MAX_IP_ADDRESS_LENGTH);
    memset(&f_si_multicatst_ip_addr, 0, CORE_MAX_IP_ADDRESS_LENGTH);
    f_si_multicast_port = 0;
    f_emm_multicast_port = 0;
}

/****************************************************************************
*
*  Function Name:  SetSIAndEMMMulticastPortIds
*  Description   : After failing config doc response this function sets the
                 : SI and EMM multicast port number.
*  Parameters    : [IN] si_multicast_port, emm_multicast_port
*  Returns       : MONE
*
*****************************************************************************/
static void SetSIAndEMMMulticastPortIds(USHORT si_multicast_port, USHORT emm_multicast_port)
{
    f_si_multicast_port = si_multicast_port;
    f_emm_multicast_port = emm_multicast_port;
}


/******************************************************************************
 *
 *  Function Name : ResetConfigDocTimerId
 *  Description   : Resets service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ResetConfigDocTimerId(void)
{
    f_config_doc_timer_id = INVALID_TIMER_ID;
}

/******************************************************************************
 *
 *  Function Name : SetConfigDocTimerId
 *  Description   : Sets service list timer id
 *
 *  Params        : [IN] ULONG timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetConfigDocTimerId(ULONG timer_id)
{
    f_config_doc_timer_id = timer_id;
}

/******************************************************************************
 *
 *  Function Name : SetConfigDocTimer
 *  Description   : Checks and Resets the timer set for service list acquisition
 *
 *  Params        : delay msg_ev
 *  Changes       : none
 *  Returns       : none
 *  Comments      : Should be executed only in cal context
 ******************************************************************************/
void SetConfigDocTimer(ULONG delay, ULONG msg_ev)
{
    ULONG timer_id = INVALID_TIMER_ID;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetConfigDocTimer", "Setting config doc Timer"));

    if(INVALID_TIMER_ID != f_config_doc_timer_id)
    {
        /* Reset service list timer, if already set */
        TimerClearTimerEx(GetCalTaskSourceId(), f_config_doc_timer_id);
    }

    timer_id = SetCmdcSiTimer(delay, msg_ev);

    SetConfigDocTimerId(timer_id);

}

/******************************************************************************
 *
 *  Function Name : ClearConfigDocTimer
 *  Description   : Clear config doc Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
/*CR 01476313*/
void ClearConfigDocTimer(void)
{
    if (INVALID_TIMER_ID != f_config_doc_timer_id)
    {
        TimerClearTimerEx(OSGetTaskID(), f_config_doc_timer_id);

        ResetConfigDocTimerId();
    }
}

/****************************************************************************
*
*  Function Name : RequestConfigDocIfAllowed
*  Description   : Check if Config Doc can be requested and request if allowed.
*  Parameters    : none
*  Returns       : OK on successful request.
*
*****************************************************************************/
static STATUS RequestConfigDocIfAllowed(void)
{
    STATUS return_status = NOT_OK;
    /* Making sure, api manual tune is called or not */
    if(IsConfigDocRequestAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestConfigDocIfAllowed", "Triggering CMDC config doc request"));
        /* CMDC Config doc Request should be sent only after IP acquisition, Registering BAT and setting CMDC server address*/
        return_status = CAL_ConfigDocRequest();
        if (OK != return_status)
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "RequestConfigDocIfAllowed", "ERROR: CAL_ConfigDocRequest() Failed"));
        }
        /*ServiceList Timer should be set after sending service list request*/
        SetConfigDocTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_CONFIG_DOC_TIMED_OUT);
    }
    return return_status;
}

/******************************************************************************
 *
 *  Function Name : ActionIPMCServiceListTimedOut
 *  Description   : Handles IPMC service list timeout during boot up when STB 
 *                  has no ethernet IP or ethernet cable isn't connected. 
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ActionIPMCServiceListTimedOut(void *payload)
{
    USHORT bouquet_id;
    payload = payload;

    bouquet_id = Cal_GetBouquetID();
    ServicelistTimedout(bouquet_id);

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionIPMCServiceListTimedOut", "IPMC service list timed out"));

}
#endif /* CAL_CONFIG_DOC_SUPPORT */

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
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
        bouquet_id = Cal_GetBouquetID() + CLIENT_GetBouquetOffsetForIPMCOTTMode();
        ServicelistTimedout(bouquet_id);
    }
    else
    {
        if(OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))
        {
            ServicelistTimedout(bouquet_id);
        }
    }
#elif defined (CAL_CONFIG_DOC_SUPPORT)
    bouquet_id = Cal_GetBouquetID();
    ServicelistTimedout(bouquet_id);
#else
    if(OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))
    {
        ServicelistTimedout(bouquet_id);
    }
#endif
}

/******************************************************************************
 *
 *  Function Name : HandleSATServiceListTimeOut
 *  Description   : Handles service list acquisition from cmdc timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void HandleSATServiceListTimeOut()
{
    USHORT bouquet_id;

    if(OK == GetBouquetIdBySourceType(SATELLITE_FRONTEND, &bouquet_id))
    {
        CAL_Set_SATServiceListAcqStatus(CAL_SAT_SERV_LIST_TIMED_OUT);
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
 *  Function Name : SetSATServiceListTimerId
 *  Description   : Sets sat service list timer id
 *
 *  Params        : [IN] ULONG timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetSATServiceListTimerId(ULONG timer_id)
{
    f_sat_service_list_timer_id = timer_id;
}


/******************************************************************************
 *
 *  Function Name : ResetSATServiceListTimerId
 *  Description   : Resets sat service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ResetSATServiceListTimerId(void)
{
    f_sat_service_list_timer_id = INVALID_TIMER_ID;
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
static ULONG GetEventListTimerId(void)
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
 *  Function Name : ActionServiceListTimedOut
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

#if defined(ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined (ENABLE_MULTI_IF_COEXISTENCE_SUPPORT) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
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


/******************************************************************************
 *
 *  Function Name : ActionSATServiceListTimedOut
 *  Description   : Handles service list acquisition from cmdc timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void ActionSATServiceListTimedOut(void *payload)
{
    EV_PL_TIMER_TIMEOUT *pTimerId = payload;

    if (f_sat_service_list_timer_id == pTimerId->TimerId)
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSATServiceListTimedOut", "Service list timed out"));
        HandleSATServiceListTimeOut();
    }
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
    bool is_ip_service = DBS_DB_IsServiceTypeMatched(
                            this_service_ref, DBS_DB_SERVICE_TYPE_IP);

    return ((is_ip_service == TRUE) ? OK : NOT_OK);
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
*  Function Name:  IsSatServiceListRequestAllowed
*  Description   : Check if all the conditions for requesting SAT service list is Set
*  Parameters    : NONE
*  Returns       : BOOLEAN
*
*****************************************************************************/
static BOOLEAN IsSatServiceListRequestAllowed(void)
{
    BOOLEAN isallowed = FALSE;
    if ( f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED]     &&
         f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET] &&
        (f_sat_bat_arrived  ||
         CAL_SAT_SERV_LIST_TIMED_OUT == CAL_Get_SATServiceListAcqStatus()) )
    {
        f_sat_bat_arrived = FALSE;
        isallowed = TRUE;
    }
    return isallowed;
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
    ULONG   delay = 0U;
    BOOLEAN isallowed = FALSE;
    
    if (f_cal_service_list_class[INDX_IP_ADDRESS_ACQUIRED]     &&
        f_cal_service_list_class[INDX_BOUQUET_ID_REGISTERED]   &&
        f_cal_service_list_class[INDX_CMDC_SERVER_ADDRESS_SET] &&
        isCMDCReqAllowed() )
    {
        if(TRUE == is_servicelist_bootup_timer_required)
        {
            /* assign the base time value */
            delay = CAL_SERVICE_LIST_REQUEST_BASE_TIME_VALUE;

            /* add the randomized timer value to avoid more cmdc service hit */
            delay += (uint32_t)((uint32_t)rand() % CAL_MAX_SERVICE_LIST_REQUEST_RANDOM_VALUE);

            /* Service List Timer should be set after sending service list request */
            SetServiceListTimer((delay * 50), CAL_EV_BOOT_UP_SERVICE_LIST_TIMER_EXPIRED);
        }
        else
        {
            isallowed = TRUE;
        }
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
#if !defined(IP_CMDC_EIT_CLIENT) || defined(FEATURE_UNIFIED_PROFILE_SUPPORT)
#ifdef FEATURE_UNIFIED_PROFILE_SUPPORT
  if(FALSE == CORE_IsBoxInIPMultiCastOTTMode())
#endif
  {
    /*Check if all the conditions for requesting service list is Set*/
    if (IsServiceListRequestAllowed())
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleLanguageChangeNotification", "Triggering Service List"));

        ProcessEventlistForUpdate();

        /*Service List Request is done after IP Address, CMDC Server Address,Bouquet ID is registered
           and sac status is OK*/
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

        /*Service List Timer should be set after sending service list request*/
        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
  }
#endif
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
STATUS GetSysLocHandlesFromServiceRef(SERVICE_REF *service_ref,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    ULONG num_of_services)
{
    STATUS  status = NOT_OK;
    ULONG valid_services = 0;
    ULONG indx = 0;
    UBYTE cmdc_serv_id[DP_MAX_CMDC_SERVICE_ID_LENGTH + 1] = {0};
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    svc_info.cmdc_service_id = (char *)cmdc_serv_id;
    for (indx = 0; indx < num_of_services; indx++)
    {
        filter.serv_ref = service_ref[indx];
        svc_info.cmdc_service_id_length = DP_MAX_CMDC_SERVICE_ID_LENGTH;
        memset(svc_info.cmdc_service_id, 0x00, (DP_MAX_CMDC_SERVICE_ID_LENGTH + 1));
        if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
        {
            if (svc_info.cmdc_service_id_length > 0)
            {
                valid_services++;

                memcpy(cmdc_serv_id,
                       svc_info.cmdc_service_id,
                       svc_info.cmdc_service_id_length);

                Cal_CreateGenericSystemLocator(&cmdc_serv_id[0], &(sys_loc_handle[indx]));
            }
        }
    }

    if(valid_services == 0)
    {
        /* None of services have valid cmdc service id */
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetSysLocHandlesFromServiceRef",
                    "num_of_services:%d valid_services:%d",num_of_services,valid_services));
        status = NOT_OK;
    }
    else
    {
        status = OK;
    }

    return status;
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
*  Function Name : CAL_Request_SAT_ServiceList
*  Description   : Request SAT service list
*
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
STATUS CAL_Request_SAT_ServiceList()
{

    return OSQEasyPost(NULL,
                     0,
                     CAL_EV_QUEUE,
                     OSGetTaskID(),
                     CAL_TASK,
                     CAL_EV_SAT_SERVICE_LIST_REQUEST);

}

/****************************************************************************
*
*  Function Name : CAL_Request_SAT_ServiceList
*  Description   : Request SAT service list
*
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
STATUS CAL_CheckAndRequest_SAT_ServiceList()
{
    STATUS status = OK;

    status = OSQEasyPost(NULL,
                     0,
                     CAL_EV_QUEUE,
                     OSGetTaskID(),
                     CAL_TASK,
                     CAL_EV_SAT_SERVICE_LIST_REQUEST);

    return status;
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
    if(IsServiceListRequestAllowed())
    {
            /* The logic ensures, servicelist(from cmdc) is requested
            only when, the ip is up and the bouquet id is registered */

            CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "HandleSacStatusUpdatedNotification", "Triggering service list request"));

            CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

            SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
#ifdef SGW_SAC_PROXY_FOR_CMDC
    else
    {
        PostSacTimeoutErrorToApp();
    }
#endif /* SGW_SAC_PROXY_FOR_CMDC */
#endif /* ENABLE_DRMSAC_SUPPORT */
}

/****************************************************************************
*
*  Function Name : ClearNumberOfRetries
*  Description   : Clearing number of attemps for retrying config doc.
*                  This has to be executed in cal task context only.
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/

void ClearNumberOfConfigDocRetries()
{
    f_num_of_config_doc_retries = 0;
}


/****************************************************************************
*
*  Function Name : RequestIPServiceListIfAllowed
*  Description   : Check if IP service list can be requested and request if allowed.
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/

static void RequestIPServiceListIfAllowed(void)
{
    /* Making sure, api manual tune is called or not */
    if(IsServiceListRequestAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestIPServiceListIfAllowed", "Triggering service list request"));
        /* The logic ensures, servicelist(from cmdc) is requested
              only when, the ip is up and the bouquet id is registered */
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

        /*CQ 1730525 */
        /*ServiceList Timer should be set after sending service list request*/
        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
}


/****************************************************************************
*
*  Function Name : RequestIPandSATServiceListIfAllowed
*  Description   : Check if both IP and SAT service list can be requested and request if allowed.
*  Parameters   : none
*  Returns       : none
*
*****************************************************************************/

static void RequestIPandSATServiceListIfAllowed(void)
{
    if(IsServiceListRequestAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "RequestIPandSATServiceListIfAllowed",
            "Triggering service list request"));

        /* The logic ensures, servicelist(from cmdc) is requested
              only when, the ip is up and the bouquet id is registered */
        CAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

        /* Post an event to CAL task for sat service list request */
        CAL_Request_SAT_ServiceList();

        /*CQ 1730525 */
        /*ServiceList Timer should be set after sending service list request*/

        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
}


/****************************************************************************
*
*  Function Name : RequestSATServiceListIfAllowed
*  Description   : Check SAT service list can be requested and request if allowed.
*  Parameters   : none
*  Returns       : none
*
*****************************************************************************/
#if defined (ACQ_CMDC_SRV_ID_IN_NON_IP_FE)

static void RequestSATServiceListIfAllowed(void)
{
    if(IsSatServiceListRequestAllowed())
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "RequestIPandSATServiceListIfAllowed",
            "Triggering service list request"));

        /* Post an event to CAL task for sat service list request */
        CAL_Request_SAT_ServiceList();

        /*CQ 1730525 */
        /*ServiceList Timer should be set after sending service list request*/

        SetServiceListTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_SERVICE_LIST_TIMED_OUT);
    }
}
#endif

#endif /* IP_CMDC_SI_CLIENT */

