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
#include <string.h> /* for memcpy */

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
#include "cmi_cmm.h"
#include "coretask.h"
#include "coredbg.h"
#include "rtc.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "mhcmwif.h"
#include "ca_core.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coreid.h"
#include "svmevent.h"
#include "mem_obj.h"
#include "dp_common.h"
#include "netutils.h"
#include "locator.h"
#include "service_common.h"

#include "db_client_api.h"
#include "event_internal.h"

#include "dp_api.h"
#include "service_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cmdc_api_common.h"
#include "cal.h"
#include "cal_cmdc_request.h"
#include "nwtype.h"
#include "nwapi.h"


/*lint +e19 +e10*/

#ifdef IP_CMDC_SI_CLIENT
OS_EVENT* CAL_EV_QUEUE = NULL;
/* CQ 1266623 */
static COUNTRY_CODE g_countrycode;
static UBYTE g_regioncode;

/* Stores the handle registered by CORE with CMDC */
static CMDC_ClientRegister_Handle f_client_registered_handle = {0};

static ISO639 pref_language;



/* Function Declaration */
static void CAL_Init(void);
static STATUS CAL_InitCmdcApi(void);
static SYSTEM_STATUS RegisterCmdcClientComponent(void);
static void RegisterCmdcClientHandle(ULONG handle);
static void SetSeedToGenerateRandomNumber(void);
static void ActionCmdcGridWindowRequestTimeout(void *payload);
#ifdef CAL_CONFIG_DOC_SUPPORT
static void RequestConfigDoc(CAL_SESSION *cal_session);
static void ActionCmdcConfigDocRequest(void *payload);
static void ActionCmdcConfigDocRequestForNextUpdate();
static void ActionCmdcConfigDocResponse(void *payload);
#endif
static void ActionCmdcServiceListResponse(void  *payload);
static void PopulateCALRequest(CAL_CMDC_REQUEST_CLASS *cal_request, CAL_SESSION *cal_session);
static void DestroyHandles(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *payload);
static void CalHandleRequestFailure(CAL_SESSION *cal_session);
static void CalHandleRequestTimeout(CAL_SESSION *cal_session);
static void ActionGetIfaceHwAddr(void *payload);
/* CQ1266623 */

extern USHORT RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn);


#if ((defined ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || (defined ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END))
static STATUS Cal_IpStatus_Handler(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status);
static BOOLEAN Cal_IPStatus_HandlingRequired(NU_IP_STATUS ip_status);
#endif


/* CQ 1266623 */
static void SetRegionCode(UBYTE region);
static void SetCountryCode(COUNTRY_CODE country );
static void ProcessCountryRegionCode(void *payload) ;
extern STATUS CAL_Perform_TimeRequest(CAL_CMDC_REQUEST_CLASS *this_request) ;
extern STATUS CAL_RESPONSE_TimeOffset(CAL_CMDC_RESPONSE_OBJECT * current_response) ;

static void ActionCmdcInbandResponse(void *payload);
static void ActionCmdcInbandRequest(void *payload);
static void RequestInbandSchedule(CAL_SESSION *cal_session);
static void ActionCmdcGridWindowRequest(void  *payload);
static void RequestGridWindow(CAL_SESSION *cal_session);
static void ActionCmdcGridWindowResponse(void *payload);
static void ActionCmdcDummyFunction(void *payload);
static void ActionSetPreferredLanguage(void *payload);

static void ServiceListAcquisitionError(CAL_SESSION *cal_session);
static void ProcessServiceListResponse(CAL_CMDC_RESPONSE_PL *cmdc_response_payload, CAL_SESSION *cal_session);
static void CheckDestroyCalSession(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cmdc_response_payload);
static void FillResponseObject(CAL_CMDC_RESPONSE_OBJECT *response_object, CAL_CMDC_RESPONSE_PL *cmdc_response_payload);
static void ActionCmdcCridInfoRequest(void *payload);
static void ActionCmdcCridInfoResponse(void *payload);
static void ActionImmediateSearchRequest(void *payload);
static void ActionImmediateSearchResponse(void *payload);
static void RequestCridInfo(CAL_SESSION *cal_session);
static void RequestImmediateSearchInfo(CAL_SESSION *cal_session);
static void ActionCmdcCridInfoReqTImeout(void *payload);
static void ActionImmediateSearchReqTimeout(void *payload);
static void ActionExtendedInfoRequest(void *payload);
static void ActionExtendedInfoResponse(void *payload);
static void ActionExtendedInfoReqTimeout(void *payload);
static void RequestExtendedEventInfo(CAL_SESSION *cal_session);
static void ActionOOBEventInfoRequest(void *payload);
static void ActionOOBEventInfoResponse(void *payload);
static void ActionOOBEventInfoReqTimeout(void *payload);
static void RequestOOBEventInfo(CAL_SESSION *cal_session);
static void CalResetTimer(CAL_SESSION *cal_session);
static void ActionInbandCacheRetry(void* payload);
static void ActionClearSIData(void *payload);
static void HandleGridWindowErr(CAL_SESSION *cal_session);
static void CalClearHandles(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cal_cmdc_response_pl, STATUS status);

static void ActionProcessNewEventNotification(void *payload);

extern STATUS GetDefaultIfaceName(UBYTE *iface_name);

/* Event handler structure */
typedef struct cal_event_handler
{
    ULONG event;
    void (*Handler)(void *payload);
}CAL_EVENT_HANDLER;

static CAL_EVENT_HANDLER cal_ev_handler[] =
{
    {CAL_EV_TOT_REQUEST,                    ActionCmdcTotRequest},
    {CAL_EV_TOT_RESPONSE,                   ActionCmdcTotResponse},
    {CAL_EV_INFO_COUNTRY_REGION,            ProcessCountryRegionCode},
    {CAL_EV_SERVICE_LIST_RESPONSE,          ActionCmdcServiceListResponse},
    {CAL_EV_SET_SERVICE_LIST_TIMER,         ActionSetServiceListTimer},
    {CAL_EV_SERVICE_LIST_TIMED_OUT,         ActionServiceListTimedOut},
    {CAL_EV_SERVICE_LIST_UPDATE_TIMER_EXPIRED, ActionServiceListUpdate},
    {CAL_EV_SCH_INBAND_REQUEST,             ActionCmdcInbandRequest},
    {CAL_EV_SCH_INBAND_RESPONSE,            ActionCmdcInbandResponse},
    {CAL_EV_SCH_INBAND_UPDATE_TIMER_EXPIRED, ActionCmdcInbandUpdateTimer},
    {CAL_EV_SCH_INBAND_CLEAR_TIMER,         ActionCmdcInbandClearTimer},
#ifdef CAL_CONFIG_DOC_SUPPORT
    {CAL_EV_CONFIG_DOC_REQUEST,             ActionCmdcConfigDocRequest},
    {CAL_EV_CONFIG_DOC_RESPONSE,            ActionCmdcConfigDocResponse},
    {CAL_EV_CONFIG_DOC_REQUEST_FOR_NEXT_UPDATE, ActionCmdcConfigDocRequestForNextUpdate},
#else
    {CAL_EV_CONFIG_DOC_REQUEST,             ActionCmdcDummyFunction},
    {CAL_EV_CONFIG_DOC_RESPONSE,            ActionCmdcDummyFunction},
#endif
    {CAL_EV_GRID_WINDOW_REQUEST,            ActionCmdcGridWindowRequest},
    {CAL_EV_GRID_WINDOW_RESPONSE,           ActionCmdcGridWindowResponse},
    {CAL_EV_GRID_WINDOW_REQUEST_TIMEOUT,    ActionCmdcGridWindowRequestTimeout},
    {CAL_EV_CONTENT_LIST_REQUEST,           ActionCmdcContentListRequest},
    {CAL_EV_CONTENT_LIST_RESPONSE,          ActionCmdcContentListResponse},
    {CAL_EV_CONTENT_LIST_REQ_TIMEOUT,       ActionCmdcContentListTimeout},
    {CAL_EV_INFO_PREFERRED_LANGUAGE,         ActionSetPreferredLanguage },
    {CAL_EV_EVENT_PROP_REQUEST,             ActionEventPropertyRequest},
    {CAL_EV_EVENT_PROP_RESPONSE,            ActionEventPropertyResponse},
    {CAL_EV_EVENT_PROP_TIMEOUT,             ActionEventPropertyTimeout},
    {CAL_EV_REGION_INFO_REQUEST,            ActionRegionInfoRequest},
    {CAL_EV_REGION_INFO_RESPONSE,           ActionRegionInfoResponse},
    {CAL_EV_CRID_INFO_REQUEST,			ActionCmdcCridInfoRequest},
    {CAL_EV_CRID_INFO_RESPONSE, 		ActionCmdcCridInfoResponse},
    {CAL_EV_CRID_INFO_REQ_TIMEOUT, 	ActionCmdcCridInfoReqTImeout},
    {CAL_EV_IMMEDIATE_SEARCH_REQUEST,  	ActionImmediateSearchRequest},
    {CAL_EV_IMMEDIATE_SEARCH_RESPONSE, 	ActionImmediateSearchResponse},
    {CAL_EV_IMMEDIATE_SEARCH_REQ_TIMEOUT,	ActionImmediateSearchReqTimeout},
    {CAL_EV_EXTENDED_INFO_REQUEST,		ActionExtendedInfoRequest},
    {CAL_EV_EXTENDED_INFO_RESPONSE,       ActionExtendedInfoResponse},
    {CAL_EV_EXTENDED_INFO_REQ_TIMEOUT, ActionExtendedInfoReqTimeout},
    {CAL_EV_CLEAR_SI_DATA,                  ActionClearSIData},
    {CAL_EV_INIT_TOT_INIT_REQUEST,          ActionCmdcInitTotRequest},
    {CAL_EV_TOT_REQ_TIMEOUT,                ActionCmdcTotReqTimeout},
    {CAL_EV_NEW_EVENT_NOTIFICATION,         ActionProcessNewEventNotification},
    {CAL_EV_DEFAULT_INTERFACE_SET,          ActionGetIfaceHwAddr},
    {CAL_EV_INBAND_CACHE_RETRY,             ActionInbandCacheRetry},
    {CAL_EV_SAT_SERVICE_LIST_REQUEST,       ActionSATServiceListRequest},
    {CAL_EV_SAT_SERVICE_LIST_TIMED_OUT,     ActionSATServiceListTimedOut},
#if defined(ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined (ENABLE_MULTI_IF_COEXISTENCE_SUPPORT) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
    {CAL_EV_HANDLE_IP_STATUS_NOTIF,         ActionHandleIpStatusNotification},
#endif
    {CAL_EV_BOOT_UP_SERVICE_LIST_TIMER_EXPIRED,     ActionServiceListRequest},
#ifdef CAL_CONFIG_DOC_SUPPORT
    {CAL_EV_BOOT_UP_CONFIG_DOC_TIMER_EXPIRED,       ActionConfigDocTimedRequestHandler},
    {CAL_EV_CONFIG_DOC_TIMED_OUT,                   ActionCMDCConfigDocRequestTimedOut},
    {CAL_EV_IPMC_SERVICE_LIST_TIMED_OUT,           ActionIPMCServiceListTimedOut},
#endif
    {CAL_EV_OOB_EVENT_INFO_REQUEST,         ActionOOBEventInfoRequest},
    {CAL_EV_OOB_EVENT_INFO_RESPONSE,        ActionOOBEventInfoResponse},
    {CAL_EV_OOB_EVENT_INFO_TIMEOUT,         ActionOOBEventInfoReqTimeout},

    {CAL_EV_NONE,                           NULL}
};
/*ULive01750017*/
/****************************************************************************
*
*  Function Name : ActionNotificationFromCore
*  Description   : CAL receives various notifications from CORE,
*                  based on the notification appropriate handler will be called
*  Parameters    : payload PL_CAL_NOTIFICATION
*  Returns       : none
*
*****************************************************************************/
static void ActionProcessNewEventNotification(void *payload)
{
    CAL_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "ActionProcessNewEventNotification", "Received: 0x%08X",
        ((PL_CAL_NOTIFICATION*)payload)->notification_type));

    switch(((PL_CAL_NOTIFICATION*)payload)->notification_type)
    {
        case CAL_BOUQUET_ID_REGISTERED:
            HandleBouquetIdRegisteredNotification(payload);
        break;

        case CAL_IP_ADDRESS_ACQUIRED:
            HandleIpAddressAcquiredNotification();
        break;

        case CAL_CMDC_SERVER_ADDRESS_SET:
            HandleCmdcServerAddressSetNotification();
        break;

        case CAL_SAC_STATUS_UPDATED:
            HandleSacStatusUpdatedNotification();
        break;

        case CAL_TDT_AVAILABLE:
            HandleTdtAvailableNotification();
        break;

        case CAL_EITSC_FINISH_SCHEDULE_ORDER:
            HandleEitscFinishSchedultOrderNotification();
        break;

        case CAL_SERVICE_LIST_ACQUIRED:
            HandleServiceListAcquiredNotification();
        break;

        case CAL_SNTPC_INITIALIZED:
            HandleSntpcInitializedNotification();
        break;

        case CAL_SNTPC_STOPPED:
            HandleSntpcStoppedNotification();
        break;

        case CAL_LANGUAGE_CHANGE:
            HandleLanguageChangeNotification();
        break;

        case CAL_REGION_CODE_INITIALIZED:
            HandleRegionCodeInitialized();
            break;

        case CAL_INVALID_NOTIFICATION:
        case CAL_NOTIFICATION_TYPE_LAST:
        default:
            CAL_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "ActionProcessNewEventNotification", "Unexpected"));
        break;
    }
}

/******************************************************************************
*
*  Function Name : RegisterCmdcClientComponent
*  Description   : Registers cmdc client component
*
*  Params        : none
*  Changes       : none
*  Returns       : SYSTEM_STATUS
*
******************************************************************************/
static SYSTEM_STATUS RegisterCmdcClientComponent(void)
{
    UBYTE component_name[] = "CAL";
    SYSTEM_STATUS cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Client_Handle cmdc_client_handle = 0;

    /*registering CMDC V2 client*/
    if (CMDC_API_STATUS_OK == (cmdc_status = CMDC_API_PB_Init()))
    {
        cmdc_status = CMDC_API_Register_Client((char*)component_name,
                                               &cmdc_client_handle);
    }
    RegisterCmdcClientHandle(cmdc_client_handle);

    return cmdc_status;
}


/******************************************************************************
*
*  Function Name : CAL_InitCmdcApi
*  Description   : Initialise cmdc apis
*
*  Params        : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static STATUS CAL_InitCmdcApi(void)
{
    SYSTEM_STATUS cmdc_status = CMDC_API_STATUS_FAILED;

    /* Get seed to generate random number */
    SetSeedToGenerateRandomNumber();

    /* Register client component with CMDC */
    if(CMDC_API_STATUS_OK != (cmdc_status = RegisterCmdcClientComponent()))
    {

        CAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "CAL_InitCmdcApi",
                 "ERROR: cmdc_status 0x%x", cmdc_status));
    }

    return ConvertCmdcStatusToCoreStatus(cmdc_status);
}

#if defined(ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined (ENABLE_MULTI_IF_COEXISTENCE_SUPPORT) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
static BOOLEAN Cal_IPStatus_HandlingRequired(NU_IP_STATUS ip_status)
{
    BOOLEAN return_value = FALSE;
    switch(ip_status)
    {
        case NU_IP_EV_CARRIER_LOST:
        case NU_IP_EV_IPADDR_RENEWED:
        case NU_IP_EV_IPADDR_NEW_IP:
        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            return_value = TRUE;
        break;
        default:
        break;
    }
    return(return_value);
}
static STATUS Cal_IpStatus_Handler(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status)
{
    BOOLEAN is_ip_status_handling_required;
    PL_IP_STATUS_NOTIF pld;

    if((ip_status >= NU_IP_EV_IPADDR_OK) && (ip_status <= NU_IP_STATUS_UNKNOWN))
    {
        is_ip_status_handling_required = Cal_IPStatus_HandlingRequired(ip_status);
        if(is_ip_status_handling_required)
        {
            pld.interface_type = (UBYTE)interface_type;
            pld.ip_status      = (UBYTE)ip_status;
            if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                        (UBYTE)sizeof(pld),
                                        CAL_EV_QUEUE,
                                        OSGetTaskID(),
                                        GetCalTaskSourceId(),
                                        CAL_EV_HANDLE_IP_STATUS_NOTIF))
            {
                CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Cal_IpStatus_Handler", "ERROR: OSQEasyPost failed"));
            }
        }
    }
}
#endif
/******************************************************************************
*
*  Function Name : CAL_Init
*  Description   : Initialize CAL
*
*  Params        : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void CAL_Init(void)
{
#if defined(ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined(ENABLE_MULTI_IF_COEXISTENCE_SUPPORT) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
    ULONG cb_handle;
#endif

    /* Initialise cal session object */
    InitCalSessionObj();

    /* Initialise cmdc-client apis */
    if(OK != CAL_InitCmdcApi())
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "CAL_Init",
                 "CAL_InitCmdcApi Error"));
    }

    /* Register callback with rtc, will be called once tdt is arrived */
    if(OK != RegisterNotifyTimeAvailable(Cal_TdtCb))
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "CAL_Init",
                 "RegisterNotifyTimeAvailable Error"));
    }
#if defined (ENABLE_NETWORK_LIVE_PAUSE_SUPPORT) || defined (ENABLE_MULTI_IF_COEXISTENCE_SUPPORT ) || defined (ENABLE_IP_INTERFACE_CALLBACKS_IN_NON_IP_FRONT_END)
    /* Register IP status callback with netutils */
    if(OK != NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, Cal_IpStatus_Handler, &cb_handle))
    {
        CAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "CAL_Init",
                 "NUGetIPInterfaceStatus Error"));
    }
#endif
     /*ULive01728230*/
    Cal_CreateSIProtectionSemaphores();

    /* Reset number of eit services */
    Cal_ResetEitServices();

    /* Create grid window memory */
    Cal_GridWindowInit();

#ifdef ENABLE_EVENT_PROPERTY_SUPPORT
    /* Initialise event property handlers */
    Cal_InitEventProperty();
#endif /* ENABLE_EVENT_PROPERTY_SUPPORT */

    /* Initialise linkage service list structures */
    InitLinkageServiceList();
}


/******************************************************************************
*
*  Function Name : CalTask
*  Description   : CAL task
*
*  Params        : [IN] void *pdata
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
void CalTask(void *pdata)
{
    OSMsg *msg = NULL;
    PL_CAL_REQ_SYNC_RETURN ret_pl;
    UBYTE err;
    BOOLEAN infinite_loop = TRUE;
    CAL_EVENT_HANDLER *ev_handler;

    pdata = pdata;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);

    /* Init cmdc abstraction layer */
    CAL_Init();

    (void)OSSemPost(task_sync_sem);

    while(infinite_loop)
    {
        /* get a message from the queue */
        msg = OSQPend(CAL_EV_QUEUE, 0, &err);

        if(NULL != msg)
        {
            ev_handler = cal_ev_handler;
            CAL_MSG_L2((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "CAL Task","Recd event 0x%x \n", msg->msg_ev));

            while(ev_handler->Handler)
            {
                if(msg->msg_ev == ev_handler->event) /* event match */
                {
                    /* call the appropraite handler */
                    (*ev_handler->Handler)(msg->msg_pl);
                    break;
                }
                else
                {
                    /* goto next handler */
                    ev_handler++;
                }
            }


            if(msg->mailbox)
            {
                /* Need to check this part */
                ret_pl.status = OK;
                (void)OSSyncResponse(&ret_pl, sizeof(ret_pl), msg->mailbox,
                                                 CAL_TASK, 0, CAL_EV_INFO_REQ_RESPONSE, msg->mb_count);
            }

            OSFreeMsgBuffer(msg);
        }
    }
}

/******************************************************************************
*
*  Function Name : ActionCmdcGridWindowRequestTimeout
*  Description   : When grid window request times out, application will be
*                  notified and cal session will be removed
*
*  Params        : [IN] void *payload        timer id
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void ActionCmdcGridWindowRequestTimeout(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    EV_PL_TIMER_TIMEOUT *timeout_pld = payload;

    CAL_MSG_L2((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "ActionCmdcRequestTimeout",
             "timer_id %u",
             timeout_pld->TimerId));

    (void)GetCalSessionObjByTimerId(timeout_pld->TimerId, &cal_session);

    if(NULL != cal_session)
    {
        if(cal_session->cal_timer_id != INVALID_TIMER_ID)
        {
            (void)TimerClearTimerEx(CAL_TASK, cal_session->cal_timer_id);
        }
        cal_session->cal_status = NOT_OK;
        (void)Cal_GridWindowRequestTimeout(cal_session);
    }
    CAL_MSG((CORE_SEVERITY_CAUTION,
             INS_FILE_LINE,
             "ActionCmdcGridWindowRequestTimeout",
             "timer_id %u cal_session 0x%x",
             timeout_pld->TimerId,
             cal_session));
}

/****************************************************************************
*
*  Function Name:  ActionCmdcCridInfoRequest
*  Description   :Triggers Crid Info Request
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionCmdcCridInfoRequest(void *payload)
{
	CAL_SESSION *cal_session = NULL;
	PL_CAL_INFO_REQ *pl_cal_info_req = (PL_CAL_INFO_REQ*)payload;

	if (OK == GetCalSessionObjByReqId(pl_cal_info_req->cal_req_id, &cal_session))
	{
		RequestCridInfo(cal_session);
	}
}

/****************************************************************************
*
*  Function Name:  ActionImmediateSearchRequest
*  Description   :Triggers Immediate Search Request
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionImmediateSearchRequest(void *payload)
{
	CAL_SESSION *cal_session = NULL;
	PL_CAL_INFO_REQ *pl_cal_info_req = (PL_CAL_INFO_REQ*)payload;

	if (OK == GetCalSessionObjByReqId(pl_cal_info_req->cal_req_id, &cal_session))
	{
		RequestImmediateSearchInfo(cal_session);
	}
}

/****************************************************************************
*
*  Function Name:  ActionExtendedInfoRequest
*  Description   :Triggers Extended Info Request
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionExtendedInfoRequest(void *payload)
{
	CAL_SESSION *cal_session;
	PL_CAL_INFO_REQ *pl_cal_info_req = (PL_CAL_INFO_REQ*)payload;

	if (OK == GetCalSessionObjByReqId(pl_cal_info_req->cal_req_id, &cal_session))
	{
		RequestExtendedEventInfo(cal_session);
	}
}

/****************************************************************************
*
*  Function Name:  ActionOOBEventInfoRequest
*  Description   :Triggers Event Info Request
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ActionOOBEventInfoRequest(void *payload)
{
    CAL_SESSION *cal_session;
    PL_CAL_INFO_REQ *pl_cal_info_req = (PL_CAL_INFO_REQ*)payload;

    if (OK == GetCalSessionObjByReqId(pl_cal_info_req->cal_req_id, &cal_session))
    {
        RequestOOBEventInfo(cal_session);
    }
}


/****************************************************************************
*
*  Function Name:  ActionCmdcServiceListResponse
*  Description   : Triggers the Parsing of the service List Response
*  Parameters    : void *payload
*  Returns       : void
*
*****************************************************************************/
/*ULive01466857*/
static void ActionCmdcServiceListResponse(void  *payload)
{
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = (CAL_CMDC_RESPONSE_PL *)payload;

    /*Check for the request handle match */
    if(OK == RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload))
    {
        ProcessServiceListResponse(cmdc_response_payload, cal_session);
    }
    else if(NULL != cal_session)
    {
        ServiceListAcquisitionError(cal_session);
    }

    CheckDestroyCalSession(cal_session, cmdc_response_payload);
}

/***********************************************************************************
*
*  Function Name:  CheckDestroyCalSession
*  Description   : Checks whether the cal session is to be destroyed or not
*  Parameters    : CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cmdc_response_payload
*  Returns       : void
*
***********************************************************************************/
/*ULive01466857*/
static void CheckDestroyCalSession(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cmdc_response_payload)
{
    USHORT last_acq_serv_index = 0 ;

    /* Non-zero last_acq_serv_index means service list is not fully acquired,
       acquisition will happen in this cal_session only. So do not destroy cal_session now */
    if (NULL != cal_session)
    {
        last_acq_serv_index = GetPresentServIndex(cal_session);

        if(last_acq_serv_index == 0)
        {
            CalSession_free(cal_session, cmdc_response_payload);
        }
    }
}

/***********************************************************************************
*
*  Function Name:  ServiceListAcquisitionError
*  Description   : Process Service List Acquisition Error
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
***********************************************************************************/
/*ULive01466857*/
static void ServiceListAcquisitionError(CAL_SESSION *cal_session)
{
    USHORT bouquet_id = 0;

#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    if(TRUE == CORE_IsBoxInIPMultiCastOTTMode())
    {
        bouquet_id = DBM_GetBouquetId();
        bouquet_id += CLIENT_GetBouquetOffsetForIPMCOTTMode();
    }
    else
    {
        GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id);
    }
#else
    GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id);
#endif
    (void)ServicelistTimedout(bouquet_id);

    DestroyServiceLocator(cal_session);

    Cal_SetServiceListUpdateTimer(CAL_SERVICELIST_UPDATE_ON_FAILURE);

    SetPresentServIndex(0, cal_session); /* Required so that cal_session is freed even in case of timeout of second part request */
}

/***********************************************************************************
*
*  Function Name:  ProcessServiceListResponse
*  Description   : Process Service List Response
*  Parameters    : CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cmdc_response_payload
*  Returns       : void
*
***********************************************************************************/
/*ULive01466857*/
static void ProcessServiceListResponse(CAL_CMDC_RESPONSE_PL *cmdc_response_payload, CAL_SESSION *cal_session)
{
    STATUS ret_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};

    ret_status = ret_status; /*Shut Lint Warning */

    FillResponseObject(&response_object, cmdc_response_payload);

    ret_status = SI_RESPONSE_Process_ServiceList(&response_object,cal_session);

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcServiceListResponse", "SI_RESPONSE_Process_ServiceList return status [%d]",ret_status));
}

/***********************************************************************************
*
*  Function Name:  FillResponseObject
*  Description   : Fills the Response Object structure
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
***********************************************************************************/
/*ULive01466857*/
static void FillResponseObject(CAL_CMDC_RESPONSE_OBJECT *response_object, CAL_CMDC_RESPONSE_PL *cmdc_response_payload)
{
    response_object->response_handle = cmdc_response_payload->response_handle;
    response_object->total = cmdc_response_payload->total ;
}

/****************************************************************************
*
*  Function Name:  PostDisableBouquetToCalTask
*  Description   : POsting disable bouquet to CAL Task
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
STATUS PostDisableBouquetToCalTask(void)
{
    STATUS ret_status = NOT_OK;

    ret_status = OSQEasyPost(NULL,0, CAL_EV_QUEUE,APP_TASK, CAL_TASK, CAL_EV_CLEAR_SI_DATA);

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "PostDisableBouquetToCalTask"," Return status is %d",ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name:  ActionClearSIData
*  Description   : Clearing up the CAL SI Data
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
/*CR01476313*/
static void ActionClearSIData(void *payload)
{
    /*ULive01750672*/

    ClearServiceListTimer();

    Cal_ResetServiceList();

    CalResetServiceListBouquetHandler();
}

/****************************************************************************
*
*  Function Name:  ActionCmdcCridInfoResponse
*  Description   : Handles Crid Info Response
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ActionCmdcCridInfoResponse(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_PL *cal_cmdc_response_pl = (CAL_CMDC_RESPONSE_PL *)payload;
    CAL_CMDC_RESPONSE_OBJECT cal_cmdc_response_object = {0};
    STATUS status = NOT_OK;

    status = RetrieveCMDCResponseHandle(&cal_session, cal_cmdc_response_pl);

    /*Clears the timer */
    CalResetTimer(cal_session);

    if (OK == status )
    {
        cal_cmdc_response_object.response_handle = cal_cmdc_response_pl->response_handle;

        status = Crid_Info_Process(&(cal_session->cal_info_request.info_req.cmdc_req.get_crid_info_req.crid_info),
                                        &cal_cmdc_response_object);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionCmdcCridInfoResponse"," status of Crid_Info_Process is %d\n",status));

        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcCridInfoResponse", "Releasing Semaphore %x cal req id %d", cal_session->cal_session_sem, cal_session->req_id));
    }

    CalClearHandles(cal_session, cal_cmdc_response_pl, status);
}

/****************************************************************************
*
*  Function Name:  ActionImmediateSearchResponse
*  Description   : Handles Immediate Search Response
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionImmediateSearchResponse(void *payload)
{
    /* TODO */
}

/****************************************************************************
*
*  Function Name:  CalPostSemaphore
*  Description   :Posts Semaphore after Updating the cal status
*  Parameters    : CAL_SESSION *cal_session, STATUS status
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CalPostSemaphore(CAL_SESSION *cal_session, STATUS status)
{
	/*Release cal sem*/
	cal_session->cal_status = status;

	if (OS_NO_ERR != OSSemPost(cal_session->cal_session_sem))
	{
		CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalPostSemaphore", "OSSemPost Failed"));
	}
	else
	{
		CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalPostSemaphore", "Posting Semaphore %x cal req id %d", cal_session->cal_session_sem, cal_session->req_id));
	}

}

/****************************************************************************
*
*  Function Name :  CalClearHandles
*  Description   : Destroys Handles and Posts the Semaphore
*  Parameters    : CAL_SESSION *cal_session,CAL_CMDC_RESPONSE_PL *cal_cmdc_response_pl, STATUS status
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CalClearHandles(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cal_cmdc_response_pl, STATUS status)
{
	if (NULL != cal_session)
	{
		DestroyHandles(cal_session, cal_cmdc_response_pl);

		CalPostSemaphore(cal_session, status);
	}
}

/****************************************************************************
*
*  Function Name:  ActionExtendedInfoResponse
*  Description   : Handles Immediate Search Response
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionExtendedInfoResponse(void *payload)
{
	STATUS status = NOT_OK;
	CAL_SESSION *cal_session = NULL;
	CAL_CMDC_RESPONSE_PL *cmdc_response_pl = (CAL_CMDC_RESPONSE_PL *)payload;
	CAL_CMDC_RESPONSE_OBJECT cal_cmdc_response_object = {0};

	status = RetrieveCMDCResponseHandle(&cal_session, cmdc_response_pl);

	/*Clears the timer*/
	CalResetTimer(cal_session);

	if (OK == status)
	{
		cal_cmdc_response_object.response_handle = cmdc_response_pl->response_handle;

		status = Extended_Info_Process(cal_session, &cal_cmdc_response_object);

		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionExtendedInfoResponse"," status ActionExtendedInfoResponse is [%d]",status));

		CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionExtendedInfoResponse", "Releasing Semaphore %x cal req id %d", cal_session->cal_session_sem, cal_session->req_id));
	}

	CalClearHandles(cal_session, cmdc_response_pl, status);
}


/****************************************************************************
*
*  Function Name:  ActionOOBEventInfoResponse
*  Description   : Handles Immediate Search Response
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ActionOOBEventInfoResponse(void *payload)
{
    STATUS status = NOT_OK;
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_PL *cmdc_response_pl = (CAL_CMDC_RESPONSE_PL *)payload;
    CAL_CMDC_RESPONSE_OBJECT cal_cmdc_response_object = {0};

    status = RetrieveCMDCResponseHandle(&cal_session, cmdc_response_pl);

    /*Clears the timer*/
    CalResetTimer(cal_session);

    if (OK == status)
    {
        cal_cmdc_response_object.response_handle = cmdc_response_pl->response_handle;

        status = OOB_Event_Info_Process(cal_session, &cal_cmdc_response_object);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionOOBEventInfoResponse"," status ActionExtendedInfoResponse is [%d]",status));

        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionOOBEventInfoResponse", "Releasing Semaphore %x cal req id %d", cal_session->cal_session_sem, cal_session->req_id));
    }

    CalClearHandles(cal_session, cmdc_response_pl, status);
}

/****************************************************************************
*
*  Function Name:  ActionCmdcCridInfoReqTImeout
*  Description   :Handles Crid Info Request Timeout
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionCmdcCridInfoReqTImeout(void *payload)
{
    /* TODO */
}


/****************************************************************************
*
*  Function Name:  ActionImmediateSearchReqTimeout
*  Description   :Handles Immediate Search Request Timeout
*  Parameters    : void*
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionImmediateSearchReqTimeout(void *payload)
{
    /* TODO */
}

/****************************************************************************
*
*  Function Name:  ActionExtendedInfoReqTimeout
*  Description   :Handles Extended Info Request Timeout
*  Parameters    : void*
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void ActionExtendedInfoReqTimeout(void *payload)
{
	EV_PL_TIMER_TIMEOUT *timeout_pld = (EV_PL_TIMER_TIMEOUT *)payload;
	CAL_SESSION *cal_session = NULL;
	STATUS ret_status = NOT_OK;

	ret_status = GetCalSessionObjByTimerId(timeout_pld->TimerId, &cal_session);

	if (OK == ret_status)
	{
		CalHandleRequestTimeout(cal_session);
	}

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionExtendedInfoReqTimeout","Extended Event request timeout!!!"));
}

/****************************************************************************
*
*  Function Name:  ActionOOBEventInfoReqTimeout
*  Description   : Handles Event Info Request Timeout
*  Parameters    : void*
*  Returns       : void
*
*****************************************************************************/
static void ActionOOBEventInfoReqTimeout(void *payload)
{
    EV_PL_TIMER_TIMEOUT *timeout_pld = (EV_PL_TIMER_TIMEOUT *)payload;
    CAL_SESSION *cal_session = NULL;
    STATUS ret_status = NOT_OK;

    ret_status = GetCalSessionObjByTimerId(timeout_pld->TimerId, &cal_session);

    if (OK == ret_status)
    {
        CalHandleRequestTimeout(cal_session);
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionOOBEventInfoReqTimeout","Extended Event request timeout!!!"));
}

/****************************************************************************
*
*  Function Name:  CalResetTimer
*  Description   :Resets the Timer
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CalResetTimer(CAL_SESSION *cal_session)
{
	if (NULL != cal_session)
	{
		(void)TimerClearTimerEx(CAL_TASK, cal_session->cal_timer_id);
	}
}

/****************************************************************************
*
*  Function Name:  CalHandleRequestTimeout
*  Description   :Handles the timeout case
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CalHandleRequestTimeout(CAL_SESSION *cal_session)
{
	cal_session->cal_status = NOT_OK;

	(void)CMDC_API_Cancel_Request(cal_session->cmdc_req_handle);

	DestroyHandles(cal_session, NULL);

	if (OS_NO_ERR != OSSemPost(cal_session->cal_session_sem))
	{
		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalHandleRequestTimeout", "OSSemPost Failed"));
	}
}

/****************************************************************************
*
*  Function Name:  ActionSetPreferredLanguage
*  Description   :Stores the Language set in a global variable
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ActionSetPreferredLanguage(void *payload)
{
    ISO639 *pref_lang = (ISO639 *)payload;
    PL_CAL_NOTIFICATION lang_payload = {CAL_LANGUAGE_CHANGE};

    pref_language = *pref_lang;

   /*ULive01744137*/
   /*Do a self post to CAL to acquire the service list on Language Change*/
   if (OS_NO_ERR != OSQEasyPost((void *)&lang_payload,
                                                sizeof(lang_payload),
                                                CAL_EV_QUEUE,
                                                GetCalTaskSourceId(),
                                                GetCalTaskSourceId(),
                                                CAL_EV_NEW_EVENT_NOTIFICATION))
   {
	CORE_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionSetPreferredLanguage","OSQEasyPost Failed!!!"));
}

}
/****************************************************************************
*
*  Function Name:  GetPreferredLanguage
*  Description   :Returns the Cached Language
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
 void GetPreferredLanguage(ISO639 *pref_lang)
{
    *pref_lang =  pref_language;
}

#ifdef CAL_CONFIG_DOC_SUPPORT
/*Config DOC Implementation is not required as of now*/
static void ActionCmdcConfigDocRequest(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    PL_CAL_INFO_REQ *pl_cal_info_req = (PL_CAL_INFO_REQ *)payload;

    if (OK == GetCalSessionObjByReqId(pl_cal_info_req->cal_req_id, &cal_session))
    {
        RequestConfigDoc(cal_session);
    }
    else
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionCmdcConfigDocRequest","ActionCmdcConfigDocRequest NOT OK"));
    }
}

/******************************************************************************
*
*  Function Name : ActionCmdcConfigDocResponse
*  Description   : When config doc is acquired, the processing of the received Config Doc is
*                       initiated
*  Params        : [IN] CAL_CMDC_RESPONSE_PL *payload
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void ActionCmdcConfigDocResponse(void *payload)
{
    STATUS ret_status = NOT_OK;
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = (CAL_CMDC_RESPONSE_PL *)payload;

        /*Check for the request handle match*/
    if (OK == RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload))
    {

        response_object.response_handle = cmdc_response_payload->response_handle;
        if (OK != (ret_status = Process_ConfigDoc(&response_object)))
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcConfigDocResponse", "Retrieve_ConfigDoc NOT OK"));
        }
        else if (response_object.total == 0)
        {
            cal_session->cal_status = ret_status;
            SetSIAndEMMInfoIfConfigDocResponseFails();
        }
        else
        {
            /* Set the status of CAL Session */
            cal_session->cal_status = ret_status;

            /*Posting event to SVM task for creation of NULL consumer xconn and request of service list*/
            (void)OSQEasyPost(NULL,
                            0,
                            SVM_EV_QUEUE,
                            OSGetTaskID(),
                            SVM_TASK,
                            SVM_EV_CMDC_NEW_CONFIG_DOC_ACQ);

            /* Clearing number of attemps for retrying config doc*/
            ClearNumberOfConfigDocRetries();
            /* Clear timeout set for config doc */
            ClearConfigDocTimer();
            SetConfigDocTimer(CORE_IP_CONFIG_DOC_QUERY_PERIOD, CAL_EV_CONFIG_DOC_REQUEST_FOR_NEXT_UPDATE);
        }
    }
    CalSession_free(cal_session, cmdc_response_payload);
}

static void RequestConfigDoc(CAL_SESSION *cal_session)
{
    CAL_CMDC_REQUEST_CLASS cal_request;

    PopulateCALRequest(&cal_request, cal_session);

    if (OK != Perform_ConfigDocRequest(&cal_request))
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestConfigDoc", "CMDC_API_ConfigDoc_Request Failed"));
    }
    else
    {
        cal_session->cmdc_req_handle = cal_request.request_handle;
        cal_session->prop_coll_handle = cal_request.prop_coll_req_handle;
    }
}

/******************************************************************************
*
*  Function Name : ActionCmdcConfigDocRequestForNextDay
*  Description   : When config doc is acquired, the processing of the received
                    Config Doc is initiated
*  Params        : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void ActionCmdcConfigDocRequestForNextUpdate()
{
    /* CMDC Config doc Request should be sent only after IP acquisition, Registering BAT and setting CMDC server address*/
    if (OK != CAL_ConfigDocRequest())
    {
        CAL_MSG_L2((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionCmdcConfigDocRequestForNewDay", "ERROR: CAL_ConfigDocRequest() Failed"));
    }
    /*Config doc request time out period timer should be set after invoking CAL_ConfigDocRequest*/
    SetConfigDocTimer(CAL_SERVICE_LIST_TIMEOUT, CAL_EV_CONFIG_DOC_TIMED_OUT);
}

#endif

/****************************************************************************
*
*  Function Name:  ActionCmdcDummyFunction
*  Description   :Dummy function for unhandled events
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ActionCmdcDummyFunction(void *payload)
{
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcDummyFunction", "No action"));
}

/****************************************************************************
*
*  Function Name:  CalSession_free
*  Description   :Release the Cal Session
*  Parameters    : CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *payload
*  Returns       : void
*
*****************************************************************************/
void CalSession_free(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *payload)
{
    if (NULL != cal_session)
    {
     DestroyHandles(cal_session, payload);

    (void)ReleaseCalSessionObj(cal_session);
    }
}

/****************************************************************************
*
*  Function Name:  DestroyHandles
*  Description   :Destroys the Handles
*  Parameters    : CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *payload
*  Returns       : void
*
*****************************************************************************/
static void DestroyHandles(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *payload)
{
    (void)CMDC_API_Destroy_PropertyCollection((uint32_t)GetCmdcClientRegisteredHandle(),
                                                cal_session->prop_coll_handle);

    (void)CMDC_API_Destroy_Request(cal_session->cmdc_req_handle);
     CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "DestroyHandles",
        "request handle is %d", cal_session->cmdc_req_handle));

    if(NULL != payload)/* This could be null, timeout case */
    {
        (void)CMDC_API_Destroy_Response((uint32_t)GetCmdcClientRegisteredHandle(),
                                        payload->response_handle);

     CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "DestroyHandles",
        "response handle is %d",payload->response_handle));
    }
}

/****************************************************************************
*
*  Function Name:  DestroyCMDCResponseHandle
*  Description   : Destroy CMDC response handle only.
*  Parameters    : CAL_CMDC_RESPONSE_OBJECT * current_response
*  Returns       : void
*
*****************************************************************************/
void DestroyCMDCResponseHandle(CAL_CMDC_RESPONSE_OBJECT * current_response)
{
    (void)CMDC_API_Destroy_Response((uint32_t)GetCmdcClientRegisteredHandle(),
                                    current_response->response_handle);
}

/****************************************************************************
*
*  Function Name:  RetrieveCMDCResponseHandle
*  Description   :Retrives the Cal session object and Check for error status
*  Parameters    :CAL_SESSION **cal_session,CAL_CMDC_RESPONSE_PL *payload
*  Returns       : STATUS
*
*****************************************************************************/
STATUS RetrieveCMDCResponseHandle(CAL_SESSION **cal_session,
                                                    CAL_CMDC_RESPONSE_PL *payload)
{
    STATUS status = NOT_OK;

    (void)GetCalSessionObjByReqId((CAL_REQ_ID)payload->user_tag, cal_session);

    if (NULL != *cal_session)
    {
       CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveCMDCResponseHandle"," (*cal_session)->cmdc_req_handle [%u]", (*cal_session)->cmdc_req_handle));
       CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveCMDCResponseHandle","Cal request id [%u]", (*cal_session)->req_id));
       CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveCMDCResponseHandle"," payload->request_handle [%u]", payload->request_handle));
       CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveCMDCResponseHandle"," Status [0x%x]", payload->status));

        if (((*cal_session)->cmdc_req_handle == payload->request_handle) &&
                    (CMDC_API_STATUS_OK == payload->status))
        {
            status = OK;
        }
        else
        {
            (void)CMDC_API_Destroy_Response((uint32_t)GetCmdcClientRegisteredHandle(),
                                    payload->response_handle);
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveCMDCResponseHandle", "Error in Response"));
        }
    }
    else
    {
        /* ULive01498847: Response has to be destroyed in case request id is not matching with any active session */
        (void)CMDC_API_Destroy_Response((uint32_t)GetCmdcClientRegisteredHandle(),
                                    payload->response_handle);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveCMDCResponseHandle","Cal Session NULL"));
    }

    return status;
}

/****************************************************************************
*
*  Function Name:  RequestServiceList
*  Description   :Triggers Service List Request
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
void RequestServiceList(CAL_SESSION *cal_session)
{
    CAL_CMDC_REQUEST_CLASS cal_request;
    STATUS status = NOT_OK;

    PopulateCALRequest(&cal_request, cal_session);

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "RequestServiceList", "req type : 0x%X",
                cal_session->cal_info_request.req_type));

    /* Based on request type schedule sat / ip service list request */
    if(cal_session->cal_info_request.req_type == IP_SERVICE_LIST_REQ)
    {
        /* In case of IP_SERVICE_LIST_REQ request old services are deleted and */
        /* EIT collection is disabled. However for SAT_SERVICE_LIST_REQ only   */
        /* CMDC service id is updated, any service addition / deletion has to  */
        /* handeled by BAT updates.                                            */
        /* Reset falgs are required to handle new service addition / deletion  */
        /* so not required for SAT_SERVICE_LIST_REQ                            */
        (void)DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE_IP,
                        IGNORE_SERVICE_TRIPLET, BIT_SERVICE_NEW, IGNORE_FLAG_SET);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "RequestServiceList",
                    "Reset IP new flag return status [%d]", status));

        Cal_CommenceScheduleOrder();

        status = PerformServiceListRequest(&cal_request);
    }
    else if(cal_session->cal_info_request.req_type == SAT_SERVICE_LIST_REQ)
    {
        status = PerformSATServiceListRequest(&cal_request);
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "RequestServiceList",
        "PerformServiceListRequest return status [%d]",status));

    if (OK == status)
    {
        cal_session->cmdc_req_handle = cal_request.request_handle;
        cal_session->prop_coll_handle = cal_request.prop_coll_req_handle;
    }
    else
    {
      (void)ReleaseCalSessionObj(cal_session);
    }
}

/****************************************************************************
*
*  Function Name:  RequestCridInfo
*  Description   :Triggers Crid Info Request
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void RequestCridInfo(CAL_SESSION *cal_session)
{
	CAL_CMDC_REQUEST_CLASS cal_request = {0};
	STATUS status = NOT_OK;

	PopulateCALRequest(&cal_request,cal_session);

	status = PerformCridInfoRequest(&cal_request);

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestCridInfo", "PerformCridInfoRequest status is [%d]", status));

	if (OK == status)
	{
		cal_session->cmdc_req_handle = cal_request.request_handle;
		cal_session->prop_coll_handle = cal_request.prop_coll_req_handle;
	}
	else
	{
		CalHandleRequestFailure(cal_session);
	}
}

/****************************************************************************
*
*  Function Name:  RequestImmediateSearchInfo
*  Description   :Triggers Immediate Search Request
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void RequestImmediateSearchInfo(CAL_SESSION *cal_session)
{
	STATUS status = NOT_OK;
	CAL_CMDC_REQUEST_CLASS cal_request;

	PopulateCALRequest(&cal_request, cal_session);

	status =  PerformImmediateSearchRequest(&cal_request);

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestImmediateSearchInfo", "Immediate Search Request status = [%d]", status));

	if (OK == status)
	{
		cal_session->cmdc_req_handle = cal_request.request_handle;
		cal_session->prop_coll_handle = cal_request.prop_coll_req_handle;
	}
	else
	{
		CalHandleRequestFailure(cal_session);
	}
}

/****************************************************************************
*
*  Function Name:  RequestExtendedEventInfo
*  Description   :Triggers Extended Info Request
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void RequestExtendedEventInfo(CAL_SESSION *cal_session)
{
	STATUS status = OK;
	CAL_CMDC_REQUEST_CLASS cal_request;

	PopulateCALRequest(&cal_request, cal_session);

	status = PerformExtendedInfoRequest(&cal_request);

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestExtendedEventInfo", "Extended Event InfoRequest status = [%d]", status));

	if (OK == status)
	{
		cal_session->cmdc_req_handle = cal_request.request_handle;
		cal_session->prop_coll_handle = cal_request.prop_coll_req_handle;
	}
	else
	{
		CalHandleRequestFailure(cal_session);
	}
}

/****************************************************************************
*
*  Function Name : RequestOOBEventInfo
*  Description   : Triggers Event Info Request
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
static void RequestOOBEventInfo(CAL_SESSION *cal_session)
{
    STATUS status = OK;
    CAL_CMDC_REQUEST_CLASS cal_request;

    PopulateCALRequest(&cal_request, cal_session);

    status = PerformOOBEventInfoRequest(&cal_request);

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestOOBEventInfo", "Extended Event InfoRequest status = [%d]", status));

    if (OK == status)
    {
        cal_session->cmdc_req_handle = cal_request.request_handle;
        cal_session->prop_coll_handle = cal_request.prop_coll_req_handle;
    }
    else
    {
        CalHandleRequestFailure(cal_session);
    }
}

/****************************************************************************
*
*  Function Name:  CalHandleRequestFailure
*  Description   :Handles Requet Failure
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CalHandleRequestFailure(CAL_SESSION *cal_session)
{
	CalResetTimer(cal_session);

	cal_session->cal_status = NOT_OK;

	if (OS_NO_ERR != OSSemPost(cal_session->cal_session_sem))
	{
		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_handleRequestFailure", "OSSemPost Failed"));
	}
}

/* ULive01721935 */
/****************************************************************************
*
*  Function Name:  CancelServiceListInProgress
*  Description   : Cancel ongoing service list request, session details held in IN parameter cal_session_serv_list
*  Parameters    : IN : CAL_SESSION *cal_session_serv_list
*  Returns       : void
*  Changes : global cal_session
*****************************************************************************/
void CancelServiceListReqInProgress(CAL_SESSION *cal_session_serv_list)
{

    (void)CMDC_API_Destroy_PropertyCollection((uint32_t)GetCmdcClientRegisteredHandle(),
                                                cal_session_serv_list->prop_coll_handle);

	/* If CMDC has already given callback then this cancel will fail after which we have to destroy response_handle */
    (void)CMDC_API_Destroy_Request(cal_session_serv_list->cmdc_req_handle);

	/* Release sys locator for service stored in cal_session */
	DestroyServiceLocator(cal_session_serv_list);

	/* Now release CAL session */
	(void)ReleaseCalSessionObj(cal_session_serv_list);
}

/****************************************************************************
*
*  Function Name:  PopulateCALRequest
*  Description   :Populates the fields of cal_request
*  Parameters    : CAL_CMDC_REQUEST_CLASS *cal_request, CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
static void PopulateCALRequest(CAL_CMDC_REQUEST_CLASS *cal_request, CAL_SESSION *cal_session)
{
    cal_request->client_handle = (uint32_t)GetCmdcClientRegisteredHandle();
    cal_request->user_tag = (CAL_REQ_ID)cal_session->cal_info_request.cal_req_id;
    cal_request->callback = cal_session->cal_info_request.callback;
}

/******************************************************************************
*
*  Function Name : ConvertCmdcStatusToCoreStatus
*  Description   : Converts cmdc client status to core status
*
*  Params        : [IN] SYSTEM_STATUS cmdc_status
*  Changes       : none
*  Returns       : STATUS    core status
*
******************************************************************************/
STATUS ConvertCmdcStatusToCoreStatus(SYSTEM_STATUS cmdc_status)
{
    STATUS core_status = NOT_OK;

    switch(cmdc_status)
    {
        case CMDC_API_STATUS_OK:
            core_status = OK;
        break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            core_status = INVALID_PARAMETER;
        break;

        case CMDC_API_STATUS_TIMEOUT:
        case CMDC_API_STATUS_FAILED:
            core_status = ERROR;
        break;

        case CMDC_API_STATUS_PARTIAL:
        case CMDC_API_STATUS_NOT_SUPPORTED:
            core_status = NOT_OK;
        break;
        default:
            core_status = NOT_OK;
        break;
    }

    return core_status;
}


/******************************************************************************
*
*  Function Name : GetCmdcClientRegisteredHandle
*  Description   : Returns cmdc client registered handle
*
*  Params        : none
*  Changes       : none
*  Returns       : ULONG     handle
*
******************************************************************************/
ULONG GetCmdcClientRegisteredHandle(void)
{
    return ((ULONG)f_client_registered_handle);
}


/******************************************************************************
*
*  Function Name : RegisterCmdcClientHandle
*  Description   : Registers cmdc client handle
*
*  Params        : [IN] ULONG handle
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void RegisterCmdcClientHandle(ULONG handle)
{
    f_client_registered_handle = handle;

    return;
}

/*ULive01745543*/
static void ActionGetIfaceHwAddr(void *payload)
{
    SetSeedToGenerateRandomNumber();
}
/******************************************************************************
*
*  Function Name : SetSeedToGenerateRandomNumber
*  Description   : Function gets the seed value, In order to generate a random
*                  number, need to pass some seed, using ird number as a seed here
*
*  Params        : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void SetSeedToGenerateRandomNumber(void)
{
    STATUS status = NOT_OK;
    NW_STATUS nw_status = NWS_NOT_OK;
    USHORT sum_hw_addr = 0;
    UBYTE i = 0;
    NW_IFACE_NAME if_name = {0};   /* Default Interface */
    NW_HW_ADDR hw_address;

    memset(&hw_address,0,sizeof(NW_HW_ADDR));

    status = GetDefaultIfaceName((UBYTE *)if_name);
    if(OK == status)
    {
       nw_status = NWGetIfaceHWAddr(if_name, &hw_address);

        if(NWS_OK == nw_status)
        {
            for ( i = 0; i < MAC_ADDR_SIZE; i++)
            {
                sum_hw_addr += hw_address.address.ethernet[i];
            }
            SetSeed(sum_hw_addr);
        }
    }
}
/*ULive01751045*/
/****************************************************************************
*
*  Function Name : ActionInbandCacheRetry
*  Description   : Triggers EIT Acquisition
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
static void ActionInbandCacheRetry(void* payload)
{
     payload = payload;

     CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInbandCacheRetry", "Triggering cal Eit"));

     ClearEventListTimer();
	 
     CheckAndScheduleServiceEitsc();

}

/****************************************************************************
*
*  Function Name:  ProcessCountryRegionCode
*  Description   :Sets the Country and Region Code
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ProcessCountryRegionCode(void *payload)
{
    CAL_COUNTRY_REGION_CODES* pCountryRegionCodes = payload ;

    /*Store the region and country code. To be used by CMDC for TOT fetching*/
    SetRegionCode(pCountryRegionCodes->region);
    SetCountryCode(pCountryRegionCodes->country_code);
    Cal_RegionCodeInitialized();
}

/*******************************************************************************
*
*  Function Name : SetRegionCode
*  Description   : Stores the region code
*
*  Parameters    : UBYTE region
*  Changes       :
*  Returns       : void
*
******************************************************************************/
static void SetRegionCode(UBYTE region)
{
    g_regioncode = region;
}

/*******************************************************************************
*
*  Function Name : SetCountryCode
*  Description   : Stores the country code
*
*  Parameters    : COUNTRY_CODE country
*  Changes       :
*  Returns       : void
*
******************************************************************************/
static void SetCountryCode(COUNTRY_CODE country )
{
    g_countrycode = country;
}


/*******************************************************************************
*
*  Function Name : GetRegionCode
*  Description   : Retreives the region code
*
*  Parameters    :
*  Changes       :
*  Returns       : UBYTE : region code
*
*****************************************************************************/
UBYTE GetRegionCode(void)
{
    return g_regioncode;
}


/*******************************************************************************
*
*  Function Name : GetCountryCode
*  Description   : Retreives the country code
*
*  Parameters    :
*  Changes       :
*  Returns       : COUNTRY_CODE : country code
*
*****************************************************************************/
COUNTRY_CODE GetCountryCode(void)
{
    return g_countrycode;
}

/****************************************************************************
*
*  Function Name:  ActionCmdcInbandRequest
*  Description   :TRiggers Inband Request
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ActionCmdcInbandRequest(void *payload)
{
    PL_CAL_INFO_REQ *plCalInfoReq = (PL_CAL_INFO_REQ *)payload ;
    CAL_SESSION *cal_session = NULL ;

    if (OK == GetCalSessionObjByReqId(plCalInfoReq->cal_req_id, &cal_session))
    {
        RequestInbandSchedule(cal_session);
    }
    else
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionCmdcInbandRequest","GetCalSessionObjByReqId NOT OK"));
    }
}


/****************************************************************************
*
*  Function Name:  RequestInbandSchedule
*  Description   :Triggers Inband Request
*  Parameters    : CAL_SESSION *
*  Returns       : void
*
*****************************************************************************/
static void RequestInbandSchedule(CAL_SESSION *cal_session)
{
    CAL_CMDC_REQUEST_CLASS cal_request = {0};

    cal_request.client_handle = GetCmdcClientRegisteredHandle();
    cal_request.user_tag = cal_session->cal_info_request.cal_req_id;
    cal_request.callback = cal_session->cal_info_request.callback;

    if (OK == CAL_Perform_InbandScheduleRequest(&cal_request))
    {
        cal_session->cmdc_req_handle = cal_request.request_handle;
        cal_session->prop_coll_handle = cal_request.prop_coll_req_handle ;

    }
    else
    {
        HandleInbandAcquisitionFailure(cal_session->cal_info_request.info_req.cmdc_req.get_inband_sch_req.service_ref,
            CDB_LD_CAL_EITSC_SCHEDULE_REQUEST_FAILED);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestInbandSchedule", "CAL_Perform_InbandScheduleRequest Failed"));
        (void)ReleaseCalSessionObj(cal_session);
    }

}


/******************************************************************************
*
*  Function Name : ActionCmdcInbandResponse
*  Description   : Validate cmdc request_handle ; validate cal_session
*             Process cmdc inband response
*
*  Params        : [IN] CAL_CMDC_RESPONSE_PL *payload
*  Output Params : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void ActionCmdcInbandResponse(void *payload)
{
    STATUS ret_status = NOT_OK;
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = payload;

     ret_status = ret_status ;/*Shut Lint Warning */

    /*Check for the request handle match*/
    if (OK == RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload))
    {
        response_object.response_handle = cmdc_response_payload->response_handle;

        ret_status = CAL_RESPONSE_InbandSchedule(&response_object);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcInbandResponse", "Return status is %d",ret_status));
    }
    else if(cal_session != NULL)
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcInbandResponse", "Inband Acquistion Failed for current Service, Proceeding with next service"));

        HandleInbandAcquisitionFailure(cal_session->cal_info_request.info_req.cmdc_req.get_inband_sch_req.service_ref,
                                            CDB_LD_CAL_EITSC_SCHEDULE_RESPONSE_FAILED);
    }
    else
    {
        /* WARNING: !!!This should NOT happen.
        *  Response failed for unknown service, hence can't mark accordingly in serviceDB.
        *  TODO:
        *  Way around is to query ServiceDB with IN_PROGRESS and set the same to FAILED.
        */
        CAL_MSG_L2((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionCmdcInbandResponse", "Inband Acquistion Failed and no reference to current service"));
    }
    /*ULive01715122*/

    (void)CalSession_free(cal_session, cmdc_response_payload);
}


/******************************************************************************
*
*  Function Name : ActionCmdcGridWindowRequest
*  Description   :
*
*  Params        :
*  Changes       : none
*  Returns       :
*
******************************************************************************/
static void ActionCmdcGridWindowRequest(void *payload)
{
    CAL_SESSION *cal_session = NULL;
    CAL_REQ_ID cal_request_id = ((PL_CAL_INFO_REQ *)payload)->cal_req_id;

    /* Get cal session object by request id */

    if( OK == GetCalSessionObjByReqId(cal_request_id, &cal_session))
    {
        RequestGridWindow(cal_session) ;
    }
    else
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionCmdcGridWindowRequest","GetCalSessionObjByReqId NOT OK"));
    }

}


/****************************************************************************
*
*  Function Name:  RequestGridWindow
*  Description   :Grid Window Request
*  Parameters    : CAL_SESSION *
*  Returns       : void
*
*****************************************************************************/
static void RequestGridWindow(CAL_SESSION *cal_session)
{
    CAL_CMDC_REQUEST_CLASS cal_request = {0};

    cal_request.client_handle = GetCmdcClientRegisteredHandle();
    cal_request.user_tag = cal_session->cal_info_request.cal_req_id ;
    cal_request.callback = cal_session->cal_info_request.callback ;

    if (OK == CAL_Perform_GridWindowRequest(&cal_request))
    {
        cal_session->cmdc_req_handle = cal_request.request_handle;
        cal_session->prop_coll_handle = cal_request.prop_coll_req_handle ;
        CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RequestGridWindow","User tag [%u] CAL Request ID [%d]", cal_request.user_tag, cal_session->req_id));
    }
    else
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RequestGridWindow", "CAL_Perform_GridWindowRequest Failed"));

    }

}


/******************************************************************************
*
*  Function Name : ActionCmdcGridWindowResponse
*  Description   : Validate cmdc request_handle ; validate cal_session
*                  Process grid window response
*
*  Params        : [IN] CAL_CMDC_RESPONSE_PL *payload
*  Output Params : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void ActionCmdcGridWindowResponse(void *payload)
{
    STATUS ret_status = NOT_OK;
    CAL_SESSION *cal_session = NULL;
    CAL_CMDC_RESPONSE_PL *cmdc_response_payload = payload;

    ret_status = ret_status ;/*Shut Lint Warning */

    /*Check for the request handle match*/
    if (OK == (ret_status = RetrieveCMDCResponseHandle(&cal_session, cmdc_response_payload)))
    {
        cal_session->cal_info_request.info_req.cmdc_req.grid_window_req.response_callback((void*)cal_session, cmdc_response_payload);
        cal_session->cal_status = ret_status;
    }
    else
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcGridWindowResponse", "Error in Grid Window Response"));
        HandleGridWindowErr(cal_session);
        /*1498849*/
    }
}

/******************************************************************************
*
*  Function Name : HandleGridWindowErr
*  Description   : Handles grid Window Error Scenario
*
*  Params        : [IN] CAL_SESSION *cal_session
*  Output Params : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
/*1498849*/
static void HandleGridWindowErr(CAL_SESSION *cal_session)
{
    if (NULL != cal_session)
    {
        TimerClearTimerEx(CAL_TASK, cal_session->cal_timer_id);

        cal_session->cal_status = NOT_OK;

        Cal_GridWindowRequestTimeout(cal_session);
    }
}

void SchNormal_response_callback(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cmdc_response_payload)
{
    CAL_CMDC_RESPONSE_OBJECT response_object = {0};
    STATUS ret_status = NOT_OK;

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SchNormal_response_callback",
                 "cmdc_request_handle = 0x%x cmdc_response_handle = 0x%x CAL Request %d",
                  cmdc_response_payload->request_handle, cmdc_response_payload->response_handle,
                  cal_session->req_id)) ;

        /* Clear timer */
        (void)TimerClearTimerEx(CAL_TASK, cal_session->cal_timer_id);

        response_object.response_handle = cmdc_response_payload->response_handle;
        ret_status = ExtractGridWindowResponse(&response_object);

        ret_status |= ProcessGridWindowResp(cal_session);

        (void)CalSession_free(cal_session, cmdc_response_payload);
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionCmdcGridWindowResponse", "ret status is %d",ret_status));

}

void SchCancel_response_callback(CAL_SESSION *cal_session,CAL_CMDC_RESPONSE_PL *cmdc_response_payload)
{

     CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "SchCancel_response_callback",
                      "cmdc_request_handle = 0x%x cmdc_response_handle = 0x%x CAL_Request %d",
                       cmdc_response_payload->request_handle, cmdc_response_payload->response_handle,
                       cal_session->req_id));

    if(cal_session->cal_timer_id != INVALID_TIMER_ID)
    {
        (void)TimerClearTimerEx(CAL_TASK, cal_session->cal_timer_id);
    }
    /* Release cal session object */
    (void)CalSession_free(cal_session, cmdc_response_payload);
}
#endif /* IP_CMDC_SI_CLIENT */

