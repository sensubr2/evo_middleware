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
*  File Name        : ral_task.c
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

#ifdef IP_REF_SI_CLIENT
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include "system_common.h"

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
#include "mhcmwif.h"
#include "ca_core.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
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

#include <memman.h>
#include <memman_api.h>
#include <systemutil_thread.h>
#include <systemstring.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <http_api.h>
#include <http_api_async.h>

/* Intramodule includes */
#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ral.h"

/***************************/
/*  Macro defines  */
/***************************/

/***************************/
/*  Global variable declarations  */
/***************************/
OS_EVENT* RAL_EV_QUEUE = NULL;

/* Stores the handle registered by CORE with REF HE server */
static REF_ClientRegister_Handle f_ref_client_handle = {0};

/* Event handler structure */
typedef struct ral_event_handler
{
    ULONG event;
    void (*Handler)(void *payload);
}RAL_EVENT_HANDLER;


/***************************/
/*  Static function declarations  */
/***************************/
static STATUS RAL_InitRefApi(void);
static void RAL_Init(void);
static SYSTEM_STATUS RegisterRefClientComponent(void);
static void ActionRefServiceListResponse(void  *payload);
static void PopulateRALRequest(RAL_REF_REQUEST_CLASS *ral_request, RAL_SESSION *ral_session);
static void DestroyHandles(RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *payload);
static void ServiceListAcquisitionError(RAL_SESSION *ral_session);
static void CheckDestroyRalSession(RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *payload);
static void ActionClearSIData(void *payload);
static void ActionProcessNewEventNotification(void *payload);
static STATUS RAL_IpStatus_Handler(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status);
static STATUS ConvertRefStatusToCoreStatus(SYSTEM_STATUS ref_status);

#ifdef ENABLE_LP64_SUPPORT
void Ral_RequestServiceList(RAL_SESSION *ral_session);
#endif


static RAL_EVENT_HANDLER ral_ev_handler[] =
{
    {RAL_EV_SERVICE_LIST_RESPONSE,          ActionRefServiceListResponse},
    {RAL_EV_SET_SERVICE_LIST_TIMER,         ActionRalSetServiceListTimer},
    {RAL_EV_SERVICE_LIST_TIMED_OUT,         ActionRalServiceListTimedOut},
    {RAL_EV_SERVICE_LIST_UPDATE_TIMER_EXPIRED, ActionRalServiceListUpdate},
    {RAL_EV_CLEAR_SI_DATA,                  ActionClearSIData},
    {RAL_EV_NEW_EVENT_NOTIFICATION,         ActionProcessNewEventNotification},
    {RAL_EV_HANDLE_IP_STATUS_NOTIF,         ActionHandleIpStatusNotification},
    {RAL_EV_NONE,                           NULL}
};

/******************************************************************************
*
*  Function Name : RAL_InitRefApi
*  Description   : Initialise cmdc apis
*
*  Params        : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static STATUS RAL_InitRefApi(void)
{
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;

    if(REF_API_STATUS_OK != (ref_status = REF_API_Init()))
    {
        RAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "RAL_InitRefApi",
                 "ERROR: ref_status 0x%x", ref_status));
    }
    /* Register client component with REF */
    else if(REF_API_STATUS_OK != (ref_status = RegisterRefClientComponent()))
    {
        RAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "RAL_InitRefApi",
                 "ERROR: ref_status 0x%x", ref_status));

        if(REF_IsInitialized())
        {
            RAL_MSG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "RAL_InitRefApi",
                     "Uninitializing REF_API.."));
            if(REF_API_STATUS_OK == (ref_status = REF_API_Terminate()))
            {
                /* If Uninitialization is sucess, mark the status as FAILED to stop further processing */
                ref_status = REF_API_STATUS_FAILED;
            }
        }
    }
    else
    {
        RAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "RAL_InitRefApi",
                 "SUCCESS: ref_status 0x%x", ref_status));
    }

    return ConvertRefStatusToCoreStatus(ref_status);
}


/******************************************************************************
*
*  Function Name : RAL_Init
*  Description   : Initialize Ref Adaptation Layer (RAL)
*
*  Params        : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static void RAL_Init(void)
{
    ULONG cb_handle;

    RAL_MSG((CORE_SEVERITY_WARNING,
             INS_FILE_LINE,
             "RAL_Init",
             "Entering RAL_Init !!"));    /* Initialise RAL session object */

    InitRalSessionObj();

    /* Initialise REF-client apis */
    if(OK != RAL_InitRefApi())
    {
        RAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "RAL_Init",
                 "RAL_InitRefApi Error"));
    }
    /* Register IP status callback with netutils */
    else if(OK != NUGetIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0, RAL_IpStatus_Handler, &cb_handle))
    {
        RAL_MSG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "RAL_Init",
                 "NUGetIPInterfaceStatus Error"));
    }
    else
    {
        RAL_MSG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "RAL_Init",
                 "SUCCESS"));
    }

    return;

}

/******************************************************************************
*
*  Function Name : RalTask
*  Description   : RAL task
*
*  Params        : [IN] void *pdata
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
void RalTask(void *pdata)
{
    OSMsg *msg = NULL;
    UBYTE err;
    RAL_EVENT_HANDLER *ev_handler;

    pdata = pdata;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);

    /* Init REF abstraction layer */
    RAL_Init();

    (void)OSSemPost(task_sync_sem);

    while(TRUE)
    {
        /* get a message from the queue */
        msg = OSQPend(RAL_EV_QUEUE, 0, &err);

        if(NULL != msg)
        {
            ev_handler = ral_ev_handler;
            RAL_MSG_L2((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "RAL Task","Recd event 0x%x \n", msg->msg_ev));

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
            OSFreeMsgBuffer(msg);
        }
    }
}

/******************************************************************************
*
*  Function Name : RAL_IpStatus_Handler
*  Description   : Handle on unexpected IP status to retreive OTT services
*
*  Params        : [IN] NU_INTERFACE_TYPE interface_type
*                      [IN] NU_IP_STATUS ip_status
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static STATUS RAL_IpStatus_Handler(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS ip_status)
{
    PL_IP_STATUS_NOTIF pld;
    switch(ip_status)
    {
        case NU_IP_EV_CARRIER_LOST:
        case NU_IP_EV_IPADDR_RENEWED:
        case NU_IP_EV_IPADDR_NEW_IP:
        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            pld.interface_type = (UBYTE)interface_type;
            pld.ip_status      = (UBYTE)ip_status;
            if(OS_NO_ERR != OSQEasyPost((void*)&pld,
                                        (UBYTE)sizeof(pld),
                                        RAL_EV_QUEUE,
                                        OSGetTaskID(),
                                        GetRalTaskSourceId(),
                                        RAL_EV_HANDLE_IP_STATUS_NOTIF))
            {
                RAL_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "Ral_IpStatus_Handler", "ERROR: OSQEasyPost failed"));
            }
            break;
        default:
            break;
    }

    return OK;
}

/****************************************************************************
*
*  Function Name : ActionNotificationFromCore
*  Description   : RAL receives various notifications from CORE,
*                  based on the notification appropriate handler will be called
*  Parameters    : payload PL_RAL_NOTIFICATION
*  Returns       : none
*
*****************************************************************************/
static void ActionProcessNewEventNotification(void *payload)
{
    RAL_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "ActionProcessNewEventNotification", "Received: 0x%08X",
        ((PL_RAL_NOTIFICATION*)payload)->notification_type));

    switch(((PL_RAL_NOTIFICATION*)payload)->notification_type)
    {
        case RAL_IP_ADDRESS_ACQUIRED:
            RalHandleIpAddressAcquiredNotification();
        break;

        case RAL_REF_SERVER_ADDRESS_SET:
        case RAL_SERVICE_LIST_ACQUIRED:
        case RAL_BOUQUET_ID_REGISTERED:
        case RAL_INVALID_NOTIFICATION:
        case RAL_NOTIFICATION_TYPE_LAST:
        default:
            RAL_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "ActionProcessNewEventNotification", "Unexpected"));
        break;
    }
}

/****************************************************************************
*
*  Function Name:  ActionRefServiceListResponse
*  Description   : Triggers the Parsing of the service List Response
*  Parameters    : void *payload
*  Returns       : void
*
*****************************************************************************/
static void ActionRefServiceListResponse(void  *payload)
{
    RAL_SESSION *ral_session = NULL;
    RAL_REF_RESPONSE_PL *ref_response_payload = (RAL_REF_RESPONSE_PL *)payload;

    ref_response_payload->status = ConvertRefStatusToCoreStatus(ref_response_payload->status);

    /*Check for the request handle match */
    if(OK == RetrieveRefResponseHandle(&ral_session, ref_response_payload))
    {
        SI_RESPONSE_Process_ServiceList(ref_response_payload, ral_session);
    }
    else if(NULL != ral_session)
    {
        ServiceListAcquisitionError(ral_session);
    }

    CheckDestroyRalSession(ral_session, ref_response_payload);
}

/****************************************************************************
*
*  Function Name:  ActionClearSIData
*  Description   : Clearing up the RAL SI Data
*  Parameters    : void *
*  Returns       : void
*
*****************************************************************************/
static void ActionClearSIData(void *payload)
{

    ClearRalServiceListTimer();

    Ral_ResetServiceList();

    return;
}

/****************************************************************************
*
*  Function Name:  RalSession_free
*  Description   :Release the Ral Session
*  Parameters    : RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *payload
*  Returns       : void
*
*****************************************************************************/
void RalSession_free(RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *payload)
{
    if (NULL != ral_session)
    {
         DestroyHandles(ral_session, payload);

        (void)ReleaseRalSessionObj(ral_session);
    }
}

/****************************************************************************
*
*  Function Name:  DestroyHandles
*  Description   :Destroys the Handles
*  Parameters    : RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *payload
*  Returns       : void
*
*****************************************************************************/
static void DestroyHandles(RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *payload)
{
    (void)REF_API_Destroy_Request(ral_session->ref_req_handle);
     RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "DestroyHandles",
        "request handle is %d", ral_session->ref_req_handle));

	 /* TODO : Destroy Response handle also here */
}

/***********************************************************************************
*
*  Function Name:  CheckDestroyRalSession
*  Description   : Checks whether the ral session is to be destroyed or not
*  Parameters    : RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *ref_response_payload
*  Returns       : void
*
***********************************************************************************/
static void CheckDestroyRalSession(RAL_SESSION *ral_session, RAL_REF_RESPONSE_PL *ref_response_payload)
{
    USHORT last_acq_serv_index = 0 ;

    /* Non-zero last_acq_serv_index means service list is not fully acquired,
       acquisition will happen in this ral_session only. So do not destroy ral_session now */
    if (NULL != ral_session)
    {
        last_acq_serv_index = GetRalPresentServIndex(ral_session);

        if(last_acq_serv_index == 0)
        {
            RalSession_free(ral_session, ref_response_payload);
        }
    }
}

/***********************************************************************************
*
*  Function Name:  ServiceListAcquisitionError
*  Description   : Process Service List Acquisition Error
*  Parameters    : RAL_SESSION *ral_session
*  Returns       : void
*
***********************************************************************************/
static void ServiceListAcquisitionError(RAL_SESSION *ral_session)
{
    USHORT bouquet_id = 0;

    GetBouquetIdBySourceType(IP_FRONTEND, &bouquet_id);

    (void)RAL_ServicelistTimedout(bouquet_id);

    DestroyServiceLocator(ral_session);

    Ral_SetServiceListUpdateTimer(RAL_SERVICELIST_UPDATE_ON_FAILURE);

    /* Required so that ral_session is freed even in case of timeout of second part request */
    SetRalPresentServIndex(0, ral_session);
}

/****************************************************************************
*
*  Function Name:  RetrieveRefResponseHandle
*  Description   :Retrives the Ral session object and Check for error status
*  Parameters    :RAL_SESSION **ral_session,RAL_REF_RESPONSE_PL *payload
*  Returns       : STATUS
*
*****************************************************************************/
STATUS RetrieveRefResponseHandle(RAL_SESSION **ral_session,
                                                    RAL_REF_RESPONSE_PL *payload)
{
    STATUS status = NOT_OK;

    (void)GetRalSessionObjByReqId((RAL_REQ_ID)payload->user_tag, ral_session);

    if (NULL != *ral_session)
    {
       RAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveRefResponseHandle"," (*ral_session)->ref_req_handle [%u]", (*ral_session)->ref_req_handle));
       RAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveRefResponseHandle","Ral request id [%u]", (*ral_session)->req_id));
       RAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveRefResponseHandle"," payload->request_handle [%u]", payload->request_handle));
       RAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"RetrieveRefResponseHandle"," Status [0x%x]", payload->status));

        if (((*ral_session)->ref_req_handle == payload->request_handle) &&
                    (OK == payload->status))
        {
            status = OK;
        }
        else
        {
            /* TODO : Destroy Response handle also here */

            RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveRefResponseHandle", "Error in Response"));
        }
    }
    else
    {
        /* TODO : Destroy Response handle also here */

        RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "RetrieveRefResponseHandle","Ral Session NULL"));
    }

    return status;
}

/****************************************************************************
*
*  Function Name:  DestroyRefResponseHandle
*  Description   : Destroy REF response handle only.
*  Parameters    : RAL_REF_RESPONSE_OBJECT * current_response
*  Returns       : void
*
*****************************************************************************/
void DestroyRefResponseHandle(RAL_REF_RESPONSE_OBJECT * current_response)
{
     /* TODO : Destroy Response handle also here */
}

/****************************************************************************
*
*  Function Name:  Ral_CancelServiceListReqInProgress
*  Description   : Cancel ongoing service list request, session details held in IN parameter ral_session_serv_list
*  Parameters    : IN : RAL_SESSION *ral_session_serv_list
*  Returns       : void
*  Changes : global ral_session
*****************************************************************************/
void Ral_CancelServiceListReqInProgress(RAL_SESSION *ral_session_serv_list)
{

    /* If REF has already given callback then this cancel will fail after which we have to destroy response_handle */
    (void)REF_API_Destroy_Request(ral_session_serv_list->ref_req_handle);

    /* Release sys locator for service stored in ral_session */
    DestroyServiceLocator(ral_session_serv_list);

    /* Now release RAL session */
    (void)ReleaseRalSessionObj(ral_session_serv_list);
}

/****************************************************************************
*
*  Function Name:  PopulateRALRequest
*  Description   :Populates the fields of ral_request
*  Parameters    : RAL_REF_REQUEST_CLASS *ral_request, RAL_SESSION *ral_session
*  Returns       : void
*
*****************************************************************************/
static void PopulateRALRequest(RAL_REF_REQUEST_CLASS *ral_request, RAL_SESSION *ral_session)
{
    ral_request->client_handle = (uint32_t)GetRefClientRegisteredHandle();
    ral_request->user_tag = (RAL_REQ_ID)ral_session->ral_info_request.ral_req_id;
    ral_request->callback = ral_session->ral_info_request.callback;
}

/****************************************************************************
*
*  Function Name:  Ral_RequestServiceList
*  Description   :Triggers Service List Request
*  Parameters    : RAL_SESSION *ral_session
*  Returns       : void
*
*****************************************************************************/
void Ral_RequestServiceList(RAL_SESSION *ral_session)
{
    RAL_REF_REQUEST_CLASS ral_request;
    STATUS status = NOT_OK;

    PopulateRALRequest(&ral_request, ral_session);

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "Ral_RequestServiceList", "req type : 0x%X",
                ral_session->ral_info_request.req_type));

    /* Based on request type schedule sat / ip service list request */
    if(ral_session->ral_info_request.req_type == IP_SERVICE_LIST_REQ)
    {
        /* In case of IP_SERVICE_LIST_REQ request old services are deleted and */
        /* EIT collection is disabled.                                         */
        /* Reset flags are required to handle new service addition / deletion  */
        (void)DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE_IP,
                        IGNORE_SERVICE_TRIPLET, BIT_SERVICE_NEW, IGNORE_FLAG_SET);

        RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "Ral_RequestServiceList",
                    "Reset IP new flag return status [%d]", status));
        status = PerformServiceListRequest(&ral_request);
    }

    RAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "Ral_RequestServiceList",
        "PerformServiceListRequest return status [%d]",status));
    if (OK == status)
    {
        ral_session->ref_req_handle = ral_request.request_handle;
    }
    else
    {
      (void)ReleaseRalSessionObj(ral_session);
    }
}

/******************************************************************************
*
*  Function Name : RegisterRefClientComponent
*  Description   : Registers REF client component
*
*  Params        : none
*  Changes       : none
*  Returns       : SYSTEM_STATUS
*
******************************************************************************/
static SYSTEM_STATUS RegisterRefClientComponent(void)
{
    UBYTE component_name[] = "RAL";
    SYSTEM_STATUS ref_status = REF_API_STATUS_FAILED;
    REF_API_Client_Handle ref_client_handle = 0;

    /*registering RAL to REF client*/
    ref_status = REF_API_Register_Client((char*)component_name,
                                               &ref_client_handle);

    f_ref_client_handle = ref_client_handle;

    return ref_status;
}

/******************************************************************************
*
*  Function Name : GetRefClientRegisteredHandle
*  Description   : Returns REF client registered handle
*
*  Params        : none
*  Changes       : none
*  Returns       : ULONG     handle
*
******************************************************************************/
ULONG GetRefClientRegisteredHandle(void)
{
    return ((ULONG)f_ref_client_handle);
}

/******************************************************************************
*
*  Function Name : ConvertRefStatusToCoreStatus
*  Description   : Converts REF client status to core status
*
*  Params        : [IN] SYSTEM_STATUS ref_status
*  Changes       : none
*  Returns       : STATUS    core status
*
******************************************************************************/
static STATUS ConvertRefStatusToCoreStatus(SYSTEM_STATUS ref_status)
{
    STATUS core_status = NOT_OK;

    switch(ref_status)
    {
        case REF_API_STATUS_OK:
            core_status = OK;
        break;

        case REF_API_STATUS_INVALID_PARAMETER:
            core_status = INVALID_PARAMETER;
        break;

        case REF_API_STATUS_TIMEOUT:
        case REF_API_STATUS_FAILED:
            core_status = ERROR;
        break;

        case REF_API_STATUS_PARTIAL:
        case REF_API_STATUS_NOT_SUPPORTED:
            core_status = NOT_OK;
        break;
        default:
            core_status = NOT_OK;
        break;
    }
    return core_status;
}

#endif /* IP_REF_SI_CLIENT */

