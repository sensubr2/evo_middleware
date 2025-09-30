/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CASM
*  File Name           :  hepc_common.c
*  Author              :  Vasundhara Kamat
*  Originated          :  26 September 2013
*
*  Description         :  Implements the purchase functionality for HEP purchase type
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*   26.09.2013 - v1.0       Initial version.
*
*  $Revision:   1.0  $$Author:   VasuindharaK $$Date:   Sep 26 2013 18:04:40  $
*
******************************************************************************/

/* General includes */
#include <string.h>
#include <stdlib.h>
#include "type.h"

/*API includes*/
#include "apitype.h"
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* CMCF Inc */
#include "systemstring.h"

/* HEPC Includes */
/*lint -e10*/
/*lint -e19*/
#include "cmdc_hep_api.h"
/*lint +e19*/
/*lint +e10*/

/* Intramodule includes */
#ifdef ENABLE_DRMSAC_SUPPORT
#include "vgc_drm.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#endif /*ENABLE_DRMSAC_SUPPORT*/
#include "ca_core.h"
#include "hepc_session.h"
#include "hepc_common.h"
#include "hepc_authorize.h"
#include "hepc_purchase.h"
#include "casm_ev.h"

static CMDC_HEP_API_ClientHandle_t f_hepc_client_handle;
#define GET_HEPC_CLIENT_HANDLE()            (f_hepc_client_handle)
#define SET_HEPC_CLIENT_HANDLE(handle)      (f_hepc_client_handle = (handle))
#define HEP_URL_HEADER "http://"
#define HEP_URL_FOOTER "?securityscheme=DRM_SCHEME"


/* As of now the HEP server is used from project configuration define only. Later it can be set from the OCT table */
#ifdef PROJECT_DEFINED_HEP_SERVER_LOCATION
static UBYTE f_HepServerLocation[HEP_MAX_SERVER_URL_LEN] = PROJECT_DEFINED_HEP_SERVER_LOCATION;
#else
static UBYTE f_HepServerLocation[HEP_MAX_SERVER_URL_LEN] = {'\0'};
#endif

static ULONG GetHepErrorResponse(uint32_t error_reason);

#ifdef PULL_EMM
#define TICK_PER_ONE_SECOND 50
static HEPC_PULLEMM_DATA f_pullemm_data = {0};
void HepcPullEMM_TimerCallback(void *handle);
#endif
/******************************************************************************
*
*  Function Name : HepcInit
*  Description   : Initializes HEPC. Registers client and sets the server location
*  Params        : None
*  Changes       : none
*  Returns       : GCA_ACTION_FAILED\ GCA_OK
*
******************************************************************************/
GCA_STATUS HepcInit()
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcInit","ENTRY"));
    (void)SYSTEMSTRING_Init();
    InitCaHepcSession();
    status = HepcRegisterClient();
#ifdef PROJECT_DEFINED_HEP_SERVER_LOCATION
    if (status == GCA_OK)
    {
        status = HepcSetServer_location(f_HepServerLocation);
    }
#endif

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcInit","status %d EXIT",status));
    return status;
}

/******************************************************************************
*
*  Function Name : HepcUpdateServer_location
*  Description   : Updates the HEP Server location, obtained from OCT to the HEPC.
*
*  Params        : payload - containing the SGW IP and port
*  Changes       : none
*  Returns       : GCA_ACTION_FAILED\ GCA_OK
*
******************************************************************************/
GCA_STATUS HepcUpdateServer_location(void * payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_SGW_SERVER_INFORMATION_EX * sgw_uri = (CA_SGW_SERVER_INFORMATION_EX *)payload;
    UBYTE HepServerLocation[HEP_MAX_SERVER_URL_LEN] = {'\0'};

    strncat(HepServerLocation, HEP_URL_HEADER, sizeof(HEP_URL_HEADER));
    strncat(HepServerLocation, sgw_uri->server, sizeof(sgw_uri->server));
    strncat(HepServerLocation, ":", sizeof(":"));
    strncat(HepServerLocation, sgw_uri->port, sizeof(sgw_uri->port));
    strncat(HepServerLocation, HEP_URL_FOOTER, sizeof(HEP_URL_FOOTER));

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcUpdateServer_location","HepServerLocation %s ",HepServerLocation));
    status = HepcSetServer_location(HepServerLocation);
    if(GCA_OK == status)
    {
        strncpy(f_HepServerLocation, HepServerLocation, sizeof(HepServerLocation));
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcUpdateServer_location","status %d EXIT",status));
    return status;
}

/******************************************************************************
*
*  Function Name : HepcRegisterClient
*  Description   : Registers HEPC
*  Params        : None
*  Changes       : None
*  Returns       : GCA_ACTION_FAILED\ GCA_OK
*
******************************************************************************/
GCA_STATUS HepcRegisterClient()
{
    UBYTE component_name[] = COMPONENT_NAME;
    CMDC_HEP_API_ClientHandle_t client_handle = 0;
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;

    if (CMDC_HEP_API_STATUS_OK == (hepc_status = CMDC_HEP_API_Init()))
    {
        hepc_status = CMDC_HEP_API_RegisterClient((char*)component_name,
                                                   &client_handle);
        status  = ConvertHEPCtoGCAError(hepc_status);
        if (status == GCA_OK)
        {
            SET_HEPC_CLIENT_HANDLE(client_handle);
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "HepcRegisterClient",
                      "CMDC_HEP_API_RegisterClient Failed = %d ",status));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "HepcRegisterClient",
                      "CMDC_HEP_API_Init Failed = %d ",status));
    }
    return status;
}


/******************************************************************************
*
*  Function Name : HepcSetServer_location
*  Description   : Sets the HEP server location
*  Params        : [IN] hep_server_url: HEP server URL
*  Changes       : None
*  Returns       : GCA_ACTION_FAILED/ GCA_OK
*
******************************************************************************/
GCA_STATUS HepcSetServer_location(const UBYTE *hep_server_url)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMSTRING_Handle server_location = NULL;
    /*lint -e64*/
    if (hep_server_url != NULL)
    {
        if (GCA_OK == CasmCreateSystemString(hep_server_url, (UBYTE)strlen(hep_server_url), &server_location))
        {
            hepc_status = CMDC_HEP_API_SetServerLocation(server_location);
            status  = ConvertHEPCtoGCAError(hepc_status);
            if (status != GCA_OK)
            {
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "HepcSetServer_location",
                          "CMDC_HEP_API_SetServerLocation Failed = %d ",status));
            }
            if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(server_location))
            {
                status = GCA_ACTION_FAILED;
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcSetServer_location",
                          "SYSTEMSTRING_Destroy failed"));
            }
        }
    }
    /*lint +e64*/
    return status;
}


/*******************************************************************************
 *
 *  Function Name : ActionHepcAuthorizationRequest
 *  Description   : This handles the event to create HEP authorization request
 *
 *  Parameters    : [IN]: payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionHepcAuthorizationRequest(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_HEPC_SESSION *session = NULL;
    CA_HEP_AUTHORIZATION_REQUEST_PL *payload_data = (CA_HEP_AUTHORIZATION_REQUEST_PL*)payload;
    CASM_CHECK_AUTHORIZATION_RESPONSE response;
    HEPC_REQUEST_CLASS hepc_request = {0};

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcAuthorizationRequest",
            "Entry"));

    memset(&response, 0x00, sizeof(CASM_CHECK_AUTHORIZATION_RESPONSE));
    if (payload_data != NULL)
    {
        hepc_request.client_handle = GET_HEPC_CLIENT_HANDLE();
        hepc_request.user_tag = (CMDC_HEP_API_UserTag_t)payload_data->req_id;
        hepc_request.callback = CAHepcAuthorizationResponseCb;

        if (GCA_OK == RequestCaHepcSessionObj(&session, CA_HEPC_REQUEST_TYPE_AUTHORIZATION))
        {
            session->request_id = payload_data->req_id;
            session->callback.cb.auth_cb = payload_data->call_back;

            status = HepcCheckAuthorizationRequest(&hepc_request, &(payload_data->req_param));
            if (status == GCA_OK)
            {
                /* Update the request handle in the corresponding session */
                session->request_handle = hepc_request.request_handle;
            }
            else
            {
                /* Release the session and inform application as request failed */
                response.param_type = CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE_HEP;
                response.data.hep.num_of_results = 0;
                response.data.hep.status = CASM_REQUEST_STATUS_NOT_OK;
                (session->callback.cb.auth_cb)(session->request_id, NULL, &response);
                ReleaseCaHepcSessionObj(session);
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcAuthorizationRequest",
                          "HepCheckAuthorizationRequest Failed"));
            }
        }
        else
        {
            /* Inform application no sessions available and request failed */
            response.param_type = CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE_HEP;
            response.data.hep.num_of_results = 0;
            response.data.hep.status = CASM_REQUEST_STATUS_SESSION_UNAVAILABLE;
            (payload_data->call_back)(payload_data->req_id, NULL, &response);
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcAuthorizationRequest",
            "status = %d", status));
}



/*******************************************************************************
 *
 *  Function Name : ActionHepcPurchaseRequest
 *  Description   : This handles the event to create HEP purchase request
 *
 *  Parameters    : [IN]: payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionHepcPurchaseRequest(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_HEPC_SESSION *session = NULL;
    CA_HEP_PURCHASE_REQUEST_PL *payload_data = (CA_HEP_PURCHASE_REQUEST_PL*)payload;
    HEPC_REQUEST_CLASS hepc_request = {0};
    CASM_PURCHASE_RESPONSE response;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcPurchaseRequest",
              "Entry"));

    memset(&response, 0x00, sizeof(CASM_PURCHASE_RESPONSE));
    if (payload_data != NULL)
    {
        hepc_request.client_handle = GET_HEPC_CLIENT_HANDLE();
        hepc_request.user_tag = (CMDC_HEP_API_UserTag_t)payload_data->req_id;
        hepc_request.callback = CAHepcPurchaseResponseCb;

        if (GCA_OK == RequestCaHepcSessionObj(&session, CA_HEPC_REQUEST_TYPE_PURCHASE))
        {
            session->request_id = payload_data->req_id;
            session->callback.cb.pur_cb = payload_data->call_back;
            status = HepcPurchaseRequest(&hepc_request, &(payload_data->req_param));
            if (status == GCA_OK)
            {
                /* Update the request handle in the corresponding session */
                session->request_handle = hepc_request.request_handle;
            }
            else
            {
                /* Inform the application and release the session as request failed */
                response.param_type = CASM_PURCHASE_RESPONSE_PARAM_TYPE_HEP;
                response.data.hep.error_code = (ULONG)status;
                response.data.hep.request_tag = session->request_id;
                (session->callback.cb.pur_cb)(session->request_id, NULL, &response);
                ReleaseCaHepcSessionObj(session);
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcPurchaseRequest",
                          "HepcPurchaseRequest Failed"));
            }
        }
        else
        {
            /* Inform application no sessions available and request failed */
            response.param_type = CASM_PURCHASE_RESPONSE_PARAM_TYPE_HEP;
            response.data.hep.error_code = (ULONG)status;
            response.data.hep.request_tag = payload_data->req_id;
            (payload_data->call_back)(payload_data->req_id, NULL, &response);
        }
        /* Free the household ID CMI memory */
        if (payload_data->req_param.dev_id_type == HEPC_DEV_ID_TYPE_HOUSEHOLD_ID)
        {
            CORE_MFree((const HANDLE)payload_data->req_param.dev_id.household_id);
        }
        /* Free the product name CMI memory */
        if (payload_data->req_param.product_name_tag != NULL)
        {
            CORE_MFree((const HANDLE)payload_data->req_param.product_name_tag);
        }
        /* Free the product price CMI memory */
        if (payload_data->req_param.product_price_tag != NULL)
        {
            CORE_MFree((const HANDLE)payload_data->req_param.product_price_tag);
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcPurchaseRequest",
              "status = %d", status));
}


/*******************************************************************************
 *
 *  Function Name : ActionHepcAuthorizationResponse
 *  Description   : This handles the event to get HEP authorization response
 *
 *  Parameters    : [IN]: payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionHepcAuthorizationResponse(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_HEPC_SESSION *session = NULL;
    HEPC_RESPONSE_OBJECT response_object = {0};
    CASM_CHECK_AUTHORIZATION_RESPONSE response;
    CMDC_HEP_API_NotifyResponse_t *payload_data = (CMDC_HEP_API_NotifyResponse_t*)payload;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcAuthorizationResponse",
            "Entry"));

    memset(&response, 0x00, sizeof(CASM_CHECK_AUTHORIZATION_RESPONSE));
    if (payload_data != NULL)
    {
        status = GetCaHepcSessionObjByReqId(payload_data->user_tag, &session);
        if (NULL == session)
        {
            if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_DestroyResponse(payload_data->response_handle))
            {
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHepcAuthorizationResponse",
                          "CMDC_HEP_API_DestroyResponse fail"));
            }
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHepcAuthorizationResponse", "Not valid response"));
        }
        else
        {
            /* Update the response handle in the session */
            session->response_handle = payload_data->response_handle;
            /* Validate the HEPC resonse */
            status = ValidateHepcResponseHandle(&session, payload_data);
            response.data.hep.status = GetAuthorizationResponseStatus(status);
            response.param_type = CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE_HEP;
            if (GCA_OK == status)
            {
                /* Get the count of number of elements in the rseponse */
                response_object.response_handle = payload_data->response_handle;
                response.data.hep.num_of_results = HepcGetAuthorizationResponseCount(&response_object);
                (session->callback.cb.auth_cb)(session->request_id, NULL,&response);
            }
            else
            {
                response.data.hep.num_of_results = 0;
                (session->callback.cb.auth_cb)(session->request_id, NULL, &response);
                /* Free the purchase session in case of error*/
                status = CaHepcSessionfree(session);
            }
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcAuthorizationResponse",
                "status = %d", status));
}

#ifdef PULL_EMM
/*******************************************************************************
 *
 *  Function Name : ActionHepcPullEMMTimerExpired
 *  Description   : 
 *
 *  Parameters    : IN:  handle to identify the timer
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void ActionHepcPullEMMTimerExpired(void *payload)
{
    GCA_STATUS  status= GCA_ACTION_FAILED;
    CA_PURCHASE_DATA_REQ_PL purchase_data = {0};
    
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcPullEMMTimerExpired", "Entry"));

    f_pullemm_data.pullEMM_timer = (HANDLE)NULL;
    payload = payload;

    if(f_pullemm_data.responseInUse == TRUE)
    {
        purchase_data.req_type = CA_PURCHASE_REQ_TYPE_HEP_AUTHORIZATION_DATA;
        purchase_data.offer_id = HepcGetPullEmmOfferId();
        purchase_data.price_tag = NULL;
        status = ActionRequestPurchaseData(&purchase_data);
        if(GCA_OK != status)
        {	
            HepcPullEmmReportErrorToApp();
            HepcSetPullEMMdataInUse(FALSE);
        }
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcPullEMMTimerExpired",
            "status = %d", status));
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "ActionHepcPullEMMTimerExpired",
          "PULLEMM case Failed :PULLEMM response data is not in USE with TIMER ACTIVE"));
    }

}


/*******************************************************************************
 *
 *  Function Name : HepcPullEMM_TimerCallback
 *  Description   : Callback method for Timer Handle to invoke Pull EMM
 *
 *  Parameters    : IN:  handle to identify the timer
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void HepcPullEMM_TimerCallback(void *handle)
{
        GCA_STATUS status = GCA_NOT_SUPPORTED;
        CA_PULLEMM_TIMER_EXPIRY_PL payload;
        
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcPullEMM_TimerCallback","Entry"));
        payload.timer_handle = handle;

        status = CaOsEventSendToCasm(CA_EV_HEP_PULL_EMM_TIMER_EXPIRED, &payload, sizeof(CA_PULLEMM_TIMER_EXPIRY_PL));
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcPullEMM_TimerCallback",
            "Post event to casm task = %d", status));

 }

/*******************************************************************************
 *
 *  Function Name : HepcSetPullEMMdataInUse
 *  Description   : Set the flag to indicate purchase response is in use or not
 *
 *  Parameters    : IN: BOOLEAN purchaseInUse
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void HepcSetPullEMMdataInUse(BOOLEAN responseInUse)
{
    f_pullemm_data.responseInUse= responseInUse;
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcSetPullEMMdataInUse", "Set responseInUse = %d", responseInUse));
}

/*******************************************************************************
 *
 *  Function Name : HepcGetPurchaseResponse
 *  Description   : Fills the response backup, application callback and purchase_i_tag
 *
 *  Parameters    : [OUT]response_data
                    [OUT]response_pur_cb
                    [OUT]purchase_id_tag
 *  Changes       : None
 *  Returns       : casm purchase response
 *
 ******************************************************************************/
void HepcGetPurchaseResponse(CASM_PURCHASE_RESPONSE *response_data,CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER *callback,TAG *purchase_id_tag)
{
    memcpy(response_data,&f_pullemm_data.response.purchase_response,sizeof(CASM_PURCHASE_RESPONSE));
    *callback = f_pullemm_data.listener_callback.response_pur_cb;
    *purchase_id_tag = f_pullemm_data.purchase_id_tag;
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcGetPurchaseResponse", 
        "callback = %lu, purchase_id_tag = %d", *callback, *purchase_id_tag));
}

/*******************************************************************************
 *
 *  Function Name : HepcGetPullEmmResponse
 *  Description   : Fills the response backup for pullemm and application callback
 *
 *  Parameters    : [OUT]response_data
                    [OUT]response_pur_cb
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void HepcGetPullEmmResponse(CASM_PULLEMM_RESPONSE *response_data,CASM_API_PULLEMM_RESPONSE_LISTENER *callback)
{
    memcpy(response_data,&f_pullemm_data.response.pullemm_response,sizeof(CASM_PULLEMM_RESPONSE)); /* change*/
    *callback = f_pullemm_data.listener_callback.pullemm_response_cb;
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcGetPullEmmResponse","callback = %lu", *callback));    
}

/****************************************************************************
*
*  Function Name : HepcGetPullEmmOfferId
*  Description   : Get the pullemm offerId based on the pullemm type used
*  Parameters    : NA
*  Returns       : The offerId
*
*****************************************************************************/
ULONG HepcGetPullEmmOfferId(void)
{
    ULONG offer_id = 0;
    if( HepcGetPullEmmType() == HEPC_PULL_EMM_AFTER_PURCHASE )
    {
        offer_id = f_pullemm_data.response.purchase_response.data.hep.offer_id;
    }
    else if( HepcGetPullEmmType() == HEPC_PULL_EMM_FROM_APP )
    {
        offer_id = f_pullemm_data.response.pullemm_response.offer_id;
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcGetPullEmmOfferId","offer_id = %lu", offer_id));  
    return offer_id;
}

/****************************************************************************
*
*  Function Name : HepcGetPullEmmType
*  Description   : Get the pullemm type used
*  Parameters    : NA
*  Returns       : pullemm type
*
*****************************************************************************/
HEPC_PULLEMM_TYPE HepcGetPullEmmType(void)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcGetPullEmmType",
        "f_pullemm_data.pullemm_type = %d", f_pullemm_data.pullemm_type));  
    return f_pullemm_data.pullemm_type;
}

/****************************************************************************
*
*  Function Name : HepcPullEmmReportErrorToApp
*  Description   : Reports the error to app task
*  Parameters    : NA
*  Returns       : NA
*
*****************************************************************************/
void HepcPullEmmReportErrorToApp(void)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcPullEmmReportErrorToApp", "Entry"));  

    if( f_pullemm_data.pullemm_type == HEPC_PULL_EMM_AFTER_PURCHASE )
    {
        f_pullemm_data.response.purchase_response.data.hep.error_code = GCA_ACTION_FAILED;
        if(f_pullemm_data.listener_callback.response_pur_cb)
        {
            (f_pullemm_data.listener_callback.response_pur_cb)(f_pullemm_data.response.purchase_response.data.hep.request_tag, NULL, &f_pullemm_data.response.purchase_response);
        }
        if (f_pullemm_data.purchase_id_tag != NULL)
        {
            /* Free the purchase ID CMI memory allocated */
            CORE_MFree((const HANDLE)f_pullemm_data.purchase_id_tag);
        }
    }
    else if( f_pullemm_data.pullemm_type == HEPC_PULL_EMM_FROM_APP )
    {
        f_pullemm_data.response.pullemm_response.error_code = GCA_ACTION_FAILED;
        if(f_pullemm_data.listener_callback.pullemm_response_cb)
        {
            (f_pullemm_data.listener_callback.pullemm_response_cb)(NULL, &f_pullemm_data.response.pullemm_response);
        }
    }
}

/****************************************************************************
*
*  Function Name : ActionHepcRequestPullEmm
*  Description   : Release the Ca Session and releases HEPC request response handles
*  Parameters    : [IN]ca_session- CA hep session handle
*  Returns       : NONE
*
*****************************************************************************/

void ActionHepcRequestPullEmm(void* payload)
{
    ULONG pullemm_timer = 0 ;
    CASM_PULLEMM_RESPONSE pullemm_response;
    CA_PULLEMM_REQUEST_PL *pullemm_req_pl = (CA_PULLEMM_REQUEST_PL *)payload;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcRequestPullEmm", "Entry"));

    if(!f_pullemm_data.responseInUse)
    {
        pullemm_timer = CLIENT_GetTimerDelayForPullEmm() * TICK_PER_ONE_SECOND;
        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcRequestPullEmm", 
            "Timer Delay : %d sec(s)", (pullemm_timer/TICK_PER_ONE_SECOND)));
        memset(&f_pullemm_data, 0x00, sizeof(HEPC_PULLEMM_DATA));
        HepcSetPullEMMdataInUse(TRUE);
        f_pullemm_data.response.pullemm_response.offer_id = pullemm_req_pl->offer_id;
        f_pullemm_data.listener_callback.pullemm_response_cb = pullemm_req_pl->call_back;
        f_pullemm_data.pullemm_type = HEPC_PULL_EMM_FROM_APP;

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcRequestPullEmm", 
            "Offer_id = %d, callback = %lu, pullemm_type = %d", 
            f_pullemm_data.response.pullemm_response.offer_id,
            f_pullemm_data.listener_callback.pullemm_response_cb,
            f_pullemm_data.pullemm_type));
        
        /*
         * In HeadEnd after purchase transaction is done, it takes some time to generate the
         * EMM, so setting a timer for pullemm_timer secs, and calling PullEMM on timer expiry.
         */
        f_pullemm_data.pullEMM_timer = CORE_SetAlarm(pullemm_timer, HepcPullEMM_TimerCallback);
    
        if(f_pullemm_data.pullEMM_timer == NULL)
        {
            HepcPullEmmReportErrorToApp();
            memset(&f_pullemm_data, 0x00, sizeof(HEPC_PULLEMM_DATA));
        }
    }
    else
    {
        pullemm_response.error_code = GCA_ACTION_FAILED;
        pullemm_response.offer_id = pullemm_req_pl->offer_id;
        pullemm_req_pl->call_back(NULL, &pullemm_response);
    }
}

#endif
/*******************************************************************************
 *
 *  Function Name : ActionHepcPurchaseResponse
 *  Description   : This handles the event to get HEP purchase response
 *
 *  Parameters    : [IN]: payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionHepcPurchaseResponse(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_HEPC_SESSION *session = NULL;
    HANDLE purchase_id_tag = NULL;
    HEPC_RESPONSE_OBJECT response_object = {0};
    CASM_PURCHASE_RESPONSE response;
    CMDC_HEP_API_NotifyResponse_t *payload_data = (CMDC_HEP_API_NotifyResponse_t*)payload;
    uint32_t error_reason;

#ifdef PULL_EMM
    ULONG pullemm_timer = CLIENT_GetTimerDelayForPullEmm() * TICK_PER_ONE_SECOND;
#endif

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcPurchaseResponse", "Entry"));

    memset(&response, 0x00, sizeof(CASM_PURCHASE_RESPONSE));
    if (payload_data != NULL)
    {
        status = GetCaHepcSessionObjByReqId(payload_data->user_tag, &session);
        if (NULL == session)
        {
            if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_DestroyResponse(payload_data->response_handle))
            {
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHepcPurchaseResponse",
                          "CMDC_HEP_API_DestroyResponse fail"));
            }
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHepcPurchaseResponse", "Not valid response"));
        }
        else
        {
            /* Update the response handle in the session */
            session->response_handle = payload_data->response_handle;
            /* Validate the HEPC resonse */
            status = ValidateHepcResponseHandle(&session, payload_data);
            response.param_type = CASM_PURCHASE_RESPONSE_PARAM_TYPE_HEP;
            response.data.hep.request_tag = session->request_id;
            if (GCA_OK == status)
            {
                response.data.hep.error_code = (ULONG)status;
                response_object.response_handle = payload_data->response_handle;
                HepcRetrievePurchaseStatus(&response_object, &response, &purchase_id_tag);
            }
            else if(status == GCA_ACTION_FAILED)
            {
                if(payload_data->error_response!=NULL)
                {
                    error_reason = payload_data->error_response->error_id;
                    response.data.hep.error_code = GetHepErrorResponse(error_reason);
                }
                else
                {
                   response.data.hep.error_code = GCA_ACTION_FAILED;
                }
            }
            else
            {
                response.data.hep.error_code = (ULONG)status;
            }
#ifdef PULL_EMM
            /*
             * In case of HEP purchase through MW, and content is CA encrypted,
             * the ca_service_id need to be updated with card.
             * If the broadcast EMM's reaches late, or the box is not connected to RF,
             * the PDL content fails to playback. To avoid this scenario, we pull the EMM through IP path .
             */
             
            if((GCA_OK == status)&&(!f_pullemm_data.responseInUse))
            {
                memset(&f_pullemm_data, 0x00, sizeof(HEPC_PULLEMM_DATA));
                
                HepcSetPullEMMdataInUse(TRUE);
                f_pullemm_data.response.purchase_response.param_type = response.param_type;
                f_pullemm_data.response.purchase_response.data.hep.error_code = response.data.hep.error_code;
                f_pullemm_data.response.purchase_response.data.hep.offer_id = response.data.hep.offer_id;
                f_pullemm_data.response.purchase_response.data.hep.purchase_id.length = response.data.hep.purchase_id.length;
                f_pullemm_data.response.purchase_response.data.hep.purchase_id.ptr = response.data.hep.purchase_id.ptr;
                f_pullemm_data.response.purchase_response.data.hep.rental_period = response.data.hep.rental_period;
                f_pullemm_data.response.purchase_response.data.hep.request_tag = response.data.hep.request_tag;
                f_pullemm_data.response.purchase_response.data.hep.expiration_date = response.data.hep.expiration_date;
                f_pullemm_data.purchase_id_tag = purchase_id_tag;
                f_pullemm_data.listener_callback.response_pur_cb = session->callback.cb.pur_cb;
                f_pullemm_data.pullemm_type = HEPC_PULL_EMM_AFTER_PURCHASE;

                /*
                 * In HeadEnd after purchase transaction is done, it takes some time to generate the
                 * EMM, so setting a timer as per configuration, and calling PullEMM on timer expiry.
                 */
                f_pullemm_data.pullEMM_timer = CORE_SetAlarm(pullemm_timer, HepcPullEMM_TimerCallback);

                if(f_pullemm_data.pullEMM_timer == NULL)
                {
                    memset(&f_pullemm_data, 0x00, sizeof(HEPC_PULLEMM_DATA));
                    response.data.hep.error_code = GCA_ACTION_FAILED;
                    /*
                     *Error code is set to 'GCA_ACTION_FAILED' and'f_pullemm_data.responseInUse
                     * is set to 'FALSE' and purchase_id_tag will be  freed in below loop.
                     */
                }
            }

            if((GCA_OK != status) ||( f_pullemm_data.responseInUse == FALSE))
            {
               (session->callback.cb.pur_cb)(session->request_id, NULL, &response);
                /* Free the purchase ID CMI memory allocated */
                if (purchase_id_tag != NULL)
                {
                    CORE_MFree((const HANDLE)purchase_id_tag);
                }
            }
#else
            (session->callback.cb.pur_cb)(session->request_id, NULL, &response);
            /* Free the purchase ID CMI memory allocated */
            if (purchase_id_tag != NULL)
            {
                CORE_MFree((const HANDLE)purchase_id_tag);
            }
#endif
            /* Free the purchase session */
            status = CaHepcSessionfree(session);
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcPurchaseResponse",
                "status = %d", status));
}

/*******************************************************************************
 *
 *  Function Name : GetHepErrorResponse
 *  Description   : This function will map reason code of hep to Epg error code
 *
 *  Parameters    : [IN]: HEP_ERROR_REASON
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static ULONG GetHepErrorResponse(uint32_t error_reason)
{
    ULONG status = GCA_ACTION_FAILED;

    switch (error_reason)
    {
        case HEPC_ERROR_REASON_CREDIT_LIMIT_EXCEEDED:
            status = VIEWING_STATUS_INSUFFICIENT_CREDIT;
            break;
        case HEPC_ERROR_REASON_OFFER_NOT_FOUND:
            status = VIEWING_STATUS_BAD_OFFER;
            break;
        case HEPC_ERROR_REASON_ACCOUNT_NOT_IN_SERVICE:
            status = VIEWING_STATUS_ACCOUNT_NOT_IN_SERVICE;
            break;
        case HEPC_ERROR_REASON_PARAM_VALUE_INVALID:
            status = VIEWING_STATUS_INVALID_PACKET;
            break;
        case HEPC_ERROR_REASON_DEVICE_NOT_AUTHORIZED:
            status = VIEWING_STATUS_REGISTRATION_PROBLEM;
            break;
        /* SMS related error, project customizable */
        case HEPC_ERROR_REASON_SMS_ERROR1:
            status = VIEWING_STATUS_SMS_ERROR1;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR2:
            status = VIEWING_STATUS_SMS_ERROR2;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR3:
            status = VIEWING_STATUS_SMS_ERROR3;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR4:
            status = VIEWING_STATUS_SMS_ERROR4;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR5:
            status = VIEWING_STATUS_SMS_ERROR5;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR6:
            status = VIEWING_STATUS_SMS_ERROR6;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR7:
            status = VIEWING_STATUS_SMS_ERROR7;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR8:
            status = VIEWING_STATUS_SMS_ERROR8;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR9:
            status = VIEWING_STATUS_SMS_ERROR9;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR10:
            status = VIEWING_STATUS_SMS_ERROR10;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR11:
            status = VIEWING_STATUS_SMS_ERROR11;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR12:
            status = VIEWING_STATUS_SMS_ERROR12;
            break;
        case HEPC_ERROR_REASON_SMS_ERROR13:
            status = VIEWING_STATUS_SMS_ERROR13;
            break;
        /* the below listed enums was added for hep BOV response related */
        case HEPC_ERROR_REASON_ALREADY_UPDATED:
            status = VIEWING_STATUS_ALREADY_UPDATED;
            break;
        case HEPC_ERROR_REASON_COMMUNICATION_ERROR:
            status = VIEWING_STATUS_COMMUNICATION_ERROR;
            break;
        case HEPC_ERROR_REASON_SERVER_BUSY:
            status = VIEWING_STATUS_SYSTEM_BUSY;
            break;
        case HEPC_ERROR_REASON_TIMEOUT:
            status = VIEWING_STATUS_TIMEOUT;
            break;
        case HEPC_ERROR_REASON_ALREADY_EXPIRED:
            status = VIEWING_STATUS_CONTENT_ALREADY_EXPIRED;
            break;
        case HEPC_ERROR_REASON_UNKNOWN_ERROR:
        default:
            status = VIEWING_STATUS_UNKOWN_ERROR;
            break;

    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionHepcDestroyAuthorizationStatus
 *  Description   : This handles the event to destroy authorization status
 *
 *  Parameters    : [IN]: payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionHepcDestroyAuthorizationStatus(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_HEPC_SESSION *session = NULL;
    CASM_REQUEST_TAG *req_tag = (CASM_REQUEST_TAG *)payload;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcDestroyAuthorizationStatus", "Entry"));
    if (req_tag != NULL)
    {
        if (GCA_OK == GetCaHepcSessionObjByReqId(*req_tag, &session))
        {
            status = CaHepcSessionfree(session);
        }
    }

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcDestroyAuthorizationStatus",
                "status = %d", status));
}

/****************************************************************************
*
*  Function Name : ValidateHepcResponseHandle
*  Description   : Checks for the request handle match and error status
*  Parameters    : [IN] session- ca hep session handle
*                  [IN] payload- HEPC response
*  Returns       : GCA_STATUS
*
*****************************************************************************/
GCA_STATUS ValidateHepcResponseHandle(CA_HEPC_SESSION **session, CMDC_HEP_API_NotifyResponse_t *payload)
{
    GCA_STATUS status = GCA_OK;

    /* Check for payload status */
    if (CMDC_HEP_API_STATUS_OK != payload->status)
    {
        status = ConvertHEPCtoGCAError(payload->status);
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateHepcResponseHandle",\
            "Error in response payload->status = 0x%X status = 0x%X", payload->status, status));
    }
    /* Check for request handle match */
    else if ((*session)->request_handle != payload->request_handle)
    {
        status = GCA_ACTION_FAILED;
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ValidateHepcResponseHandle", "Request handle mismatch"));
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name : ConvertHEPCtoGCAError
 *  Description   : Converts HEP error to GCA error
 *  Params        : [IN] hep_err: hep error status
 *  Changes       : none
 *  Returns       : status: GCA status
 *
 ******************************************************************************/
GCA_STATUS ConvertHEPCtoGCAError(SYSTEM_STATUS hepc_status)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    switch(hepc_status)
    {
        case CMDC_HEP_API_STATUS_OK:
            status = GCA_OK;
        break;

        case CMDC_HEP_API_STATUS_INVALID_PARAMETER:
            status = GCA_INVALID_PARAMETERS;
        break;

        case CMDC_HEP_API_STATUS_NOT_SUPPORTED:
            status = GCA_NOT_SUPPORTED;
        break;

        case CMDC_HEP_API_STATUS_TIMEOUT:
            status = GCA_TIMEOUT;
        break;

        case CMDC_HEP_API_STATUS_FAILED:
            status = GCA_ACTION_FAILED;
        break;

        case CMDC_HEP_API_STATUS_PARTIAL:
            status = GCA_PARTIAL_RESPONSE;
        break;

        case CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE:
            status = GCA_MEMORY_UNAVAILABLE;
        break;

        case CMDC_HEP_API_STATUS_REQUEST_IN_PROGRESS:
            status = GCA_REQUEST_IN_PROGRESS;
        break;

        default:
        break;
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name : GetAuthorizationResponseStatus
 *  Description   : Converts GCA status to authorization response status
 *  Params        : [IN] gca_status: gca status
 *  Changes       : none
 *  Returns       : status: authorization response status
 *
 ******************************************************************************/
CASM_AUTHORIZATION_REPONSE_STATUS GetAuthorizationResponseStatus(GCA_STATUS gca_status)
{
    CASM_AUTHORIZATION_REPONSE_STATUS status = CASM_REQUEST_STATUS_NOT_OK;

    switch(gca_status)
    {
        case GCA_OK:
            status = CASM_REQUEST_STATUS_OK;
        break;

        case GCA_ACTION_FAILED:
            status = CASM_REQUEST_STATUS_NOT_OK;
        break;

        case GCA_TIMEOUT:
            status = CASM_REQUEST_STATUS_TIMEOUT;
        break;

        case GCA_PARTIAL_RESPONSE:
            status = CASM_REQUEST_STATUS_PARTIAL;
        break;

        case GCA_MEMORY_UNAVAILABLE:
            status = CASM_REQUEST_STATUS_MEMORY_UNAVAILABLE;
        break;

        case GCA_INVALID_PARAMETERS:
            status = CASM_REQUEST_STATUS_INVALID_PARMETER;
        break;

        default:
        break;
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : CasmCreateSystemString
 *  Description   : Creates system string handle from string
 *
 *  Params        : [IN] string: Input string
 *                : [IN] string_len: Length of the input string
 *                : [OUT] handle: Handle of the system string
 *  Changes       : none
 *  Returns       : GCA_OK/ GCA_ACTION_FAILED
 *
 ******************************************************************************/
GCA_STATUS CasmCreateSystemString(const UBYTE *string,
                                  UBYTE string_len,
                                  SYSTEMSTRING_Handle *handle)
{
    GCA_STATUS status = GCA_OK;
    SYSTEMLANG_ISO639 def_lang = 0;
    ISO639 pref_lang = {{'e','n','g'}};

    def_lang = (SYSTEMLANG_ISO639)SYSTEMLANG_TO_NUMBER(pref_lang.lang[0],
                                                       pref_lang.lang[1],
                                                       pref_lang.lang[2]);

    if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create(string,
                                                     string_len,
                                                     SYSTEMSTRING_ENCODING_UTF8,
                                                     def_lang,
                                                     (bool)TRUE,
                                                     handle))
    {
        status = GCA_ACTION_FAILED;
        CASM_DBG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "CasmCreateSystemString",
                 "SYSTEMSTRING_Create failed"));
    }
    return status;
}


/******************************************************************************
 *
 *  Function Name : CasmSystemStringGetBytes
 *  Description   : Gets string from system string handle
 *
 *  Params        : [IN] handle
 *                : [IN] buffer_len
 *                : [OUT] buffer
 *                : [OUT] actual_len
 *  Changes       : none
 *  Returns       : STATUS GCA_OK - success
 *                         GCA_ACTION_FAILED - Failure
 *
 ******************************************************************************/
GCA_STATUS CasmSystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                     UBYTE *buffer,
                                     ULONG buffer_len,
                                     ULONG *actual_len)
{
    GCA_STATUS ret_status = GCA_ACTION_FAILED;
    ULONG byte_len = 0;

    if (NULL != handle)
    {
        if (SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&byte_len))
        {
            if (byte_len >= buffer_len)
            {
                byte_len = (buffer_len - 1);
            }

            if (SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(handle,
                                                               SYSTEMSTRING_ENCODING_UTF8,
                                                               byte_len,
                                                               (uint32_t*)actual_len,
                                                               buffer))
            {
                *(buffer + (*actual_len)) = '\0';
                ret_status = GCA_OK;
            }
        }
    }

    if (GCA_OK != ret_status)
    {
        CASM_DBG((CORE_SEVERITY_WARNING,
                 INS_FILE_LINE,
                 "Cal_SystemStringGetBytes",
                 "ERROR: string retrieval failure"));
    }

    return ret_status;
}


/******************************************************************************
 *
 *  Function Name : CasmGetSystemStringByteLength
 *  Description   : Gets system string byte length
 *
 *  Params        : [IN] handle- system string handle
 *  Changes       : none
 *  Returns       : byte_length
 *
 ******************************************************************************/
ULONG CasmGetSystemStringByteLength(SYSTEMSTRING_Handle handle)
{
    ULONG byte_length = 0;

    if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&byte_length))
    {
        byte_length = 0;
    }
    return byte_length;
}


/****************************************************************************
*
*  Function Name : CaHepcSessionfree
*  Description   : Release the Ca Session and releases HEPC request response handles
*  Parameters    : [IN]ca_session- CA hep session handle
*  Returns       : GCA_STATUS
*
*****************************************************************************/
GCA_STATUS CaHepcSessionfree(CA_HEPC_SESSION *ca_hepc_session)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;

    if (NULL != ca_hepc_session)
    {
        /* Destroy the HEPC request and response handles correspoding to this session */
        hepc_api_status = CMDC_HEP_API_DestroyRequest(ca_hepc_session->request_handle);
        status = ConvertHEPCtoGCAError(hepc_api_status);
        if (CMDC_HEP_API_STATUS_OK != hepc_api_status)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CaHepcSessionfree",
                      "CMDC_HEP_API_DestroyRequest fail"));
        }
        hepc_api_status = CMDC_HEP_API_DestroyResponse(ca_hepc_session->response_handle);
        status = ConvertHEPCtoGCAError(hepc_api_status);
        if (CMDC_HEP_API_STATUS_OK != hepc_api_status)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CaHepcSessionfree",
                      "CMDC_HEP_API_DestroyResponse fail"));
        }
        /* Release the session */
        ReleaseCaHepcSessionObj(ca_hepc_session);
    }
    return status;
}

#ifdef HEP_BILL_ON_VIEW_USED
/*******************************************************************************
 *
 *  Function Name : ActionHepcContentViewRequest
 *  Description   : This handles the event to create HEP view request
 *
 *  Parameters    : [IN]: payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionHepcContentViewedRequest(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_HEPC_SESSION *session = NULL;
    CA_HEP_CONTENT_VIEWED_REQUEST_PL *payload_data = (CA_HEP_CONTENT_VIEWED_REQUEST_PL*)payload;
    HEPC_REQUEST_CLASS hepc_request = {0};
    CASM_VIEW_REPORT_RESPONSE response = {0};

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcContentViewedRequest",
              "Entry"));

    memset(&response, 0x00, sizeof(CASM_VIEW_REPORT_RESPONSE));
    if (payload_data != NULL)
    {
        hepc_request.client_handle = GET_HEPC_CLIENT_HANDLE();
        hepc_request.user_tag = (CMDC_HEP_API_UserTag_t)payload_data->req_id;
        hepc_request.callback = CAHepcViewReportResponseCb;

        if (GCA_OK == RequestCaHepcSessionObj(&session, CA_HEPC_REQUEST_TYPE_VIEWED))
        {
            session->request_id = payload_data->req_id;
            session->callback.cb.viewed_cb = payload_data->call_back;

            status = HepcViewedEventRequest(&hepc_request, &(payload_data->req_param));
            if (status == GCA_OK)
            {
                /* Update the request handle in the corresponding session */
                session->request_handle = hepc_request.request_handle;
            }
            else
            {
                /* Inform the application and release the session as request failed */
                response.param_type = CASM_VIEW_REPORT_RESP_PARAM_TYPE_HEP;
                response.data.hep.request_tag = session->request_id;

                response.data.hep.msg_info.view_report_update_status = VIEW_REPORT_UPDATE_STATUS_SUCCESS_FAILED;
                response.data.hep.msg_info.view_report_error_code = (ULONG)status;

               /*
                *If there is request error, then give a small delay (CASM priority > APP priority)
                *before notifies Engine call back function. So that APPTASK request call-flow completed fully.
                */
                OSTimeDly(20);
                (session->callback.cb.viewed_cb)(session->request_id, NULL, &response);

                ReleaseCaHepcSessionObj(session);
                CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcContentViewedRequest",
                          "HepcViewedEventRequest Failed"));
            }
        }
        else
        {
            /* Inform application no sessions available and request failed */
            response.param_type = CASM_VIEW_REPORT_RESP_PARAM_TYPE_HEP;
            response.data.hep.request_tag = session->request_id;

            response.data.hep.msg_info.view_report_update_status = VIEW_REPORT_UPDATE_STATUS_SUCCESS_FAILED;
            response.data.hep.msg_info.view_report_error_code = (ULONG)status;

            (payload_data->call_back)(payload_data->req_id, NULL, &response);
        }
        /* Free the household ID CMI memory */
        if (payload_data->req_param.dev_id_type == HEPC_DEV_ID_TYPE_HOUSEHOLD_ID)
        {
            CORE_MFree((const HANDLE)payload_data->req_param.dev_id.household_id);
        }
        if (NULL != payload_data->req_param.purchase_metadata.asset_title)
        {
            CORE_MFree((const HANDLE)payload_data->req_param.purchase_metadata.asset_title);
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcContentViewedRequest",
              "Exit status = %u request_handle = %u", status, hepc_request.request_handle));
}

/*******************************************************************************
 *
 *  Function Name : ActionHepcContentViewedResponse
 *  Description   : This handles the event to get HEP viewed response
 *
 *  Parameters    : [IN]: payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionHepcContentViewedResponse(void *payload)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CA_HEPC_SESSION *session = NULL;
    CASM_VIEW_REPORT_RESPONSE response;
    HEPC_RESPONSE_OBJECT response_object = {0};
    CMDC_HEP_API_NotifyResponse_t *payload_data = (CMDC_HEP_API_NotifyResponse_t*)payload;
    uint32_t error_reason = 0;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcContentViewedResponse", "Entry"));

    memset(&response, 0x00, sizeof(CASM_VIEW_REPORT_RESPONSE));
    if (payload_data != NULL)
    {
        status = GetCaHepcSessionObjByReqId(payload_data->user_tag, &session);
        if (NULL == session)
        {
            if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_DestroyResponse(payload_data->response_handle))
            {
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHepcContentViewedResponse",
                          "CMDC_HEP_API_DestroyResponse fail"));
            }
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHepcContentViewedResponse", "Not valid response"));
        }
        else
        {
            /* Update the response handle in the session */
            session->response_handle = payload_data->response_handle;

            response.param_type = CASM_VIEW_REPORT_RESP_PARAM_TYPE_HEP;
            response.data.hep.request_tag = session->request_id;
            /* Validate the HEPC resonse */
            status = ValidateHepcResponseHandle(&session, payload_data);
            if(status == GCA_OK)
            {
                response.data.hep.msg_info.view_report_update_status =VIEW_REPORT_UPDATE_STATUS_SUCCESS;
                response.data.hep.msg_info.view_report_error_code = VIEWING_STATUS_UPDATED;
                response_object.response_handle = payload_data->response_handle;
                HepcViewedEventResponse(&response_object,&response);
                (session->callback.cb.viewed_cb)(session->request_id, NULL, &response);
            }
            else
            {
                if(NULL != payload_data->error_response)
                {
                    error_reason = payload_data->error_response->error_id;
                }
                response.data.hep.msg_info.view_report_error_code = GetHepErrorResponse(error_reason);
                response.data.hep.msg_info.view_report_update_status =VIEW_REPORT_UPDATE_STATUS_SUCCESS_FAILED;
               /*
                *when eth is removed, then response is posted immediately by HEPC, give a small delay
                *before notifies Engine call back function. So that APPTASK request call-flow completed fully.
                */
                OSTimeDly(20);
                (session->callback.cb.viewed_cb)(session->request_id, NULL, &response);
            }

            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionHepcContentViewedResponse",
                      "calling CaHepcSessionfree"));
            /* Free the viewed event session */
            status = CaHepcSessionfree(session);
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionHepcContentViewedResponse",
                "Exit status = %d", status));
}
#endif/*HEP_BILL_ON_VIEW_USED*/

