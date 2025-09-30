#ifdef IP_REF_SI_CLIENT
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
*  Task/Module Name : RAL
*  File Name        : ral.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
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
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "system_common.h"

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
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coresock.h"
#include "coreid.h"
#include "enqutils.h"
#include "nwplbsi.h"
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

#include "netutils.h"

#include "dp_api.h"
#include "service_api.h"
#include "dp_internal.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"

#include "sqlite3.h"

#include <systemutil_thread.h>

/* Intramodule includes */
#include "ref_client_api.h"
#include "ral.h"

/***************************/
/*  Macro defines  */
/***************************/

/***************************/
/*  Global variable declarations  */
/***************************/

extern OS_EVENT* RAL_EV_QUEUE;

typedef void (*REF_SERVICE_LIST_CLASS)(RAL_REQ_TYPE);

typedef void (*RAL_IP_STATUS_HANDLER)(void);
typedef struct ral_ip_status_handler_list
{
    NU_IP_STATUS ip_status;
    RAL_IP_STATUS_HANDLER ral_ip_status_handler;
} RAL_IP_STATUS_HANDLER_LIST;

typedef enum
{
    INDX_IP_ADDRESS_ACQUIRED = 0,
    INDX_BOUQUET_ID_REGISTERED,
    INDX_REF_SERVER_ADDRESS_SET,
    MAX_SERVICE_LIST_HANDLERS
}SERVICE_LIST_HANDLER_INDX;

/* Timer id for ip ref service list */
static ULONG f_service_list_timer_id = INVALID_TIMER_ID;

static RAL_IP_STATUS_HANDLER_LIST ral_ip_status_handler[] =
{
    {NU_IP_EV_CARRIER_LOST,         RalHandleCarrierLostNotification},
    {NU_IP_EV_IPADDR_RENEWED,       RalHandleIpAddressAcquiredNotification},
    {NU_IP_EV_IPADDR_NEW_IP,        RalHandleIpAddressAcquiredNotification},
    {NU_IP_EV_IPADDR_NEW_STATIC_IP, RalHandleIpAddressAcquiredNotification}
};

BOOLEAN bRalServiceListAcquiredOnBootup = FALSE;

/***************************/
/*  Static function declarations  */
/***************************/
static void UpdateRefSiServicelist(void);
static void HandleServiceListTimeOut(void);

/******************************************************************************
 *
 *  Function Name : Ral_SetServiceListUpdateTimer
 *  Description   : Sets timer for servicelist update
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Ral_SetServiceListUpdateTimer(ULONG time_ticks)
{
    static ULONG delay0 = 0;
    static ULONG delay1 = RAL_SERVICE_LIST_DEFAULT_TIMEOUT_INCREMENT;
    ULONG max_time = RAL_SERVICELIST_UPDATE_ON_FAILURE;

    if(bRalServiceListAcquiredOnBootup == FALSE)
    {
        delay0 = delay1;
        delay1 = delay0 + delay1;

        if(delay1 > max_time)
        {
            delay0 = 0;
            delay1 = RAL_SERVICE_LIST_DEFAULT_TIMEOUT_INCREMENT;
        }

        time_ticks = delay1;
    }
    else
    {
        /* The idea of adding some random time (between 0 to 10) is to ensure, when thausands of boxes
        gets launched at a same time, server should not be flooded with the service
        list requests followed by event list request, this logic reduces the probability
        of encountering such problems */

        time_ticks+= ((rand()%10) * 50 ) ;

    }

    RAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "Ral_SetServiceListUpdateTimer",
             "delay %u", time_ticks));

    SetRalServiceListTimer(time_ticks, RAL_EV_SERVICE_LIST_UPDATE_TIMER_EXPIRED);

}

/****************************************************************************
 *
*  Function Name : RefServiceListRequest
*  Description   : Service list request
*  Parameters    :
 *  Returns       :
*  Note          : This should be called in ral context only
 *
*****************************************************************************/
STATUS RefServiceListRequest(const RAL_INFO_REQ *ral_info_req )
{
    RAL_SESSION *ral_session_obj = NULL;
    RAL_SESSION *previous_service_list = NULL;
    STATUS status = NOT_OK;

    if(OK == RequestRalSessionObj(ral_info_req, &ral_session_obj))
    {
        RAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "RefServiceListRequest",
            "Ral Request Id is %d",ral_info_req->ral_req_id));

        if(NULL != (previous_service_list = IsRalServiceListAcquisitionInProgress(
                                                ral_session_obj,
                                                ral_session_obj->ral_info_request.req_type)))
        {
            Ral_CancelServiceListReqInProgress(previous_service_list);
        }

        Ral_RequestServiceList(ral_session_obj);

        status = OK;
    }

    return status;
}

/****************************************************************************
*
*  Function Name :  PostPayloadToRAL
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void PostPayloadToRAL(REF_API_Notify_Response_t *response, ULONG event)
{
    RAL_REF_RESPONSE_PL ref_response_pl = {0};

    ref_response_pl.request_handle = response->request_handle;
    ref_response_pl.response_handle = response->response_handle;
    ref_response_pl.user_tag = response->user_tag;
    ref_response_pl.status = response->status;
    ref_response_pl.error_response = response->error_response;
    ref_response_pl.total = response->total ;
    ref_response_pl.response_tag.service_list_response = response->response_tag.service_list_response;

    if (OS_NO_ERR != OSQEasyPost((void *)&ref_response_pl,
                                sizeof(ref_response_pl),
                                RAL_EV_QUEUE,
                                OSGetTaskID(),
                                RAL_TASK,
                                event))
    {
        RAL_MSG((CORE_SEVERITY_NONE,
        INS_FILE_LINE,
        "PostPayloadToRAL",
        "OSQEasyPost failed"));
    }

}

/****************************************************************************
*
*  Function Name:  RAL_RefServiceListResponseCb
*  Description   :Service List Callback
*  Parameters    :REF_Notify_Response_t *response
*  Returns       : void
*
*****************************************************************************/
void RAL_RefServiceListResponseCb(REF_API_Notify_Response_t *response)
{
    PostPayloadToRAL(response, RAL_EV_SERVICE_LIST_RESPONSE);
}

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
        RAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHandleIpStatusNotification", "Ip status[%d]", ip_status_notif->ip_status));
        for(; loop_idx < (sizeof(ral_ip_status_handler)/sizeof(RAL_IP_STATUS_HANDLER_LIST)); loop_idx++)
        {
            if((NU_IP_STATUS)(ip_status_notif->ip_status) == ral_ip_status_handler[loop_idx].ip_status)
            {
                if(ral_ip_status_handler[loop_idx].ral_ip_status_handler != NULL)
                {
                    ral_ip_status_handler[loop_idx].ral_ip_status_handler();
                }
                break;
            }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : ActionRalServiceListTimedOut
 *  Description   : Handles service list acquisition from ref timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void ActionRalServiceListTimedOut(void *payload)
{
    payload = payload;

    RAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionRalServiceListTimedOut", "Service list timed out"));

    HandleServiceListTimeOut();
}

/****************************************************************************
*
*  Function Name : ActionRalServiceListUpdate
*  Description   : Service list needs to be updated
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionRalServiceListUpdate(void *payload)
{
    payload = payload;

    RAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionRalServiceListUpdate", "Service list update !!"));

    UpdateRefSiServicelist();
}

/****************************************************************************
*
*  Function Name : ActionRalSetServiceListTimer
*  Description   : Set service list timer
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionRalSetServiceListTimer(void *payload)
{
    payload = payload;

    RAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionRalSetServiceListTimer", "Service list Timer is set with [%d]seconds !!",RAL_SERVICE_LIST_TIMEOUT));

    SetRalServiceListTimer(RAL_SERVICE_LIST_TIMEOUT, RAL_EV_SERVICE_LIST_TIMED_OUT);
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
static void HandleServiceListTimeOut()
{
    USHORT bouquet_id;

    if(OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))
    {
        RAL_ServicelistTimedout(bouquet_id);
    }
}

/******************************************************************************
 *
 *  Function Name : UpdateRefSiServicelist
 *  Description   : Refresh service list acquired
 *
 *  Params        : void
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void UpdateRefSiServicelist(void)
{
    USHORT bouquet_id = 0xffff;

    if(OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))
    {
        RAL_MSG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "UpdateRefSiServicelist",
                  "Triggering REF SI acquisition update"));

        /* Reset Service List Timer after expiry*/
        ResetRalServiceListTimerId();

        /* ip service list request */
        RAL_ServiceListRequest(IP_SERVICE_LIST_REQ);
    }
    else
    {
        RAL_MSG((CORE_SEVERITY_CAUTION,
                  INS_FILE_LINE,
                  "UpdateRefSiServicelist",
                  "ERROR: REF SI acquisition update did not trigger"));
    }
}

/****************************************************************************
*
*  Function Name : RalHandleCarrierLostNotification
*  Description   : Handle carrier lost notification
*                  This has to be executed from RAL task context only
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void RalHandleCarrierLostNotification(void)
{
    RAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "RalHandleCarrierLostNotification", "IP aacquistion failed !!"));
}

/****************************************************************************
*
*  Function Name : RalHandleIpAddressAcquiredNotification
*  Description   : Handle ip address acquired notification, service list can
*                  be requested from ref. This has to be executed from RAL task
*                  context only
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void RalHandleIpAddressAcquiredNotification(void)
{
    USHORT bouquet_id;

    /*Check Bouquet for IP FRONTEND before IP Service List Request*/
    if(OK == GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id))
    {
        /* Request IP ServiceList */
        RAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "RalHandleIpAddressAcquiredNotification", "Triggering service list request"));
        /* The logic ensures, servicelist(from ref) is requested
              only when, the ip is up and the bouquet id is registered */
        RAL_ServiceListRequest(IP_SERVICE_LIST_REQ);

        /*ServiceList Timer should be set after sending service list request*/
        SetRalServiceListTimer(RAL_SERVICE_LIST_TIMEOUT, RAL_EV_SERVICE_LIST_TIMED_OUT);
    }
    else
    {
        RAL_MSG((CORE_SEVERITY_CAUTION,
                  INS_FILE_LINE,
                  "RalHandleIpAddressAcquiredNotification",
                  "ERROR: REF SI acquisition update did not trigger"));
    }
}

/****************************************************************************
*
*  Function Name:  IsServiceAvailableInRAL
*  Description   :Checks if service is available in nwf database
*  Parameters    : SERVICE_REF *this_service_ref
*  Returns       : STATUS
*
*****************************************************************************/
STATUS IsServiceAvailableInRAL(const SERVICE_REF *this_service_ref)
{
    bool is_ip_service = DBS_DB_IsServiceTypeMatched(
                            this_service_ref, DBS_DB_SERVICE_TYPE_IP);

    return ((is_ip_service == TRUE) ? OK : NOT_OK);
}

/******************************************************************************
 *
 *  Function Name : SetRalServiceListTimer
 *  Description   : Checks and Resets the timer set for service list acquisition
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *  Comments      : Should be executed only in ral context
 ******************************************************************************/
void SetRalServiceListTimer(ULONG delay, ULONG msg_ev)
{
    ULONG timer_id = INVALID_TIMER_ID;

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "SetRalServiceListTimer", "Setting service List Timer"));

    if(INVALID_TIMER_ID != f_service_list_timer_id)
    {
        /* Reset service list timer, if already set */
        (void)TimerClearTimerEx(GetRalTaskSourceId(), f_service_list_timer_id);
    }

    timer_id = SetRefSiTimer(delay, msg_ev);

    SetRalServiceListTimerId(timer_id);

}

/******************************************************************************
 *
 *  Function Name : ClearRalServiceListTimer
 *  Description   : Clear service List Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ClearRalServiceListTimer(void)
{
    if (INVALID_TIMER_ID != f_service_list_timer_id)
    {
        TimerClearTimerEx(OSGetTaskID(), f_service_list_timer_id);

        ResetRalServiceListTimerId();
    }
}

/******************************************************************************
 *
 *  Function Name : GetRalServiceListTimerId
 *  Description   : Get service List Timer
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
ULONG GetRalServiceListTimerId(void)
{
    return f_service_list_timer_id;
}

/******************************************************************************
 *
 *  Function Name : SetRalServiceListTimerId
 *  Description   : Sets service list timer id
 *
 *  Params        : [IN] ULONG timer_id
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void SetRalServiceListTimerId(ULONG timer_id)
{
    f_service_list_timer_id = timer_id;
}

/******************************************************************************
 *
 *  Function Name : ResetRalServiceListTimerId
 *  Description   : Resets service list timer id
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void ResetRalServiceListTimerId(void)
{
    f_service_list_timer_id = INVALID_TIMER_ID;
}

/******************************************************************************
 *
 *  Function Name : SetRefSiTimer
 *  Description   : Sets timer
 *
 *  Params        : [IN] ULONG delay    time delay to be set
 *                  [IN] ULONG msg_ev   event to be posted on timeout
 *  Changes       : none
 *  Returns       : timer id
 *
 ******************************************************************************/
ULONG SetRefSiTimer(ULONG delay, ULONG msg_ev)
{
    ULONG timerId = 0;

    if(OK != TimerSetTimerEx(&timerId,
                           delay,
                           RAL_EV_QUEUE,
                           GetRalTaskSourceId(),
                           GetRalTaskSourceId(),
                           msg_ev))
    {
        RAL_MSG((CORE_SEVERITY_CAUTION,
                 INS_FILE_LINE,
                 "SetRefSiTimer",
                 "ERROR: in setting timer"));
    }
    return timerId;
}

/****************************************************************************
*
*  Function Name : GetRalTaskSourceId
*  Description   : Returns Ral task source id
*  Parameters    : none
*  Returns       : source id of Ral task
*
*****************************************************************************/
UBYTE GetRalTaskSourceId(void)
{
    return ((UBYTE)RAL_TASK);
}

/******************************************************************************
 *
 *  Function Name : Ral_HandleNewIpAddress
 *  Description   : Will be called, when box gets ip address first time,
 *                  if bouquet id is already registered and REF server address, servicelist will be
 *                  requested immediately.
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Ral_HandleNewIpAddress(void)
{
    PL_RAL_NOTIFICATION pld = {RAL_IP_ADDRESS_ACQUIRED};

    RAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Ral_HandleNewIpAddress", "IP address acquired"));

    if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                (UBYTE)sizeof(pld),
                                RAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetRalTaskSourceId(),
                                RAL_EV_NEW_EVENT_NOTIFICATION))
    {
        RAL_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Ral_HandleNewIpAddress", "ERROR: OSQEasyPost failed"));
    }
}

/****************************************************************************
*
*  Function Name : Ral_SetServiceListTimer
*  Description   : Request ral task to set service list timer
*  Parameters    : none
*  Returns       : none
*  Comments      : If service list timer has to be set from outside ral context
*                  this api cal api has to be used
*****************************************************************************/
void Ral_SetServiceListTimer(void)
{
    if(OS_NO_ERR != OSQEasyPost(NULL,
                                0,
                                RAL_EV_QUEUE,
                                OSGetTaskID(),
                                GetRalTaskSourceId(),
                                RAL_EV_SET_SERVICE_LIST_TIMER))
    {
        RAL_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "Ral_SetServiceListTimer", "ERROR: OSQEasyPost failed"));
    }
}


/****************************************************************************
*
*  Function Name : GetSystemStringByteLength
*  Description   : Gets byte length of system string
*  Parameters    : [In] SYSTEMSTRING_Handle handle
*  Returns       : ULONG byte length
*
*****************************************************************************/
ULONG GetSystemStringByteLength(SYSTEMSTRING_Handle handle)
{
    ULONG byte_length = 0;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&byte_length))
    {
        byte_length = 0;
    }

    return byte_length;
}

/******************************************************************************
 *
 *  Function Name : Ral_SystemStringGetBytes
 *  Description   : Gets string from system string handle
 *
 *  Params        : [IN]  SYSTEMSTRING_Handle handle
 *                : [IN]  USHORT buffer_len
 *                : [OUT] UBYTE *buffer
 *                : [OUT] USHORT *actual_len
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Ral_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                 UBYTE *buffer,
                                 ULONG buffer_len,
                                 ULONG *actual_len)
{
    STATUS ret_status = NOT_OK;
    ULONG byte_len = 0;


    if(NULL != handle)
    {
        if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&byte_len))
        {
            if(byte_len >= buffer_len)
            {
                byte_len = (buffer_len - 1);
            }

            if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(handle,
                                                           SYSTEMSTRING_ENCODING_UTF8,
                                                           byte_len,
                                                           (uint32_t*)actual_len,
                                                           buffer))
            {
                *(buffer + byte_len) = '\0';

                ret_status = OK;
            }
        }
    }

    if(OK != ret_status)
    {
        RAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Ral_SystemStringGetBytes",
                 "ERROR: string retrieval failure"));
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Ral_SystemStringDestroy
 *  Description   : Destroys system string
 *
 *  Params        : [IN] SYSTEMSTRING_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Ral_SystemStringDestroy(SYSTEMSTRING_Handle handle)
{
    if((SYSTEMSTRING_NULL_HANDLE != handle)&&
       (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(handle)))
    {
        RAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Ral_SystemStringDestroy",
                 "SYSTEMSTRING_Destroy failed"));
    }

    return;
}

#endif /* IP_REF_SI_CLIENT */
