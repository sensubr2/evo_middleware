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
*  File Name           :  hepc_authorize.c
*  Author              :  Vasundhara Kamat
*  Originated          :  26 September 2013
*
*  Description         :  Implements the authorization request response 
*                         functionality for HEP purchase type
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
#include "sysutils.h"

/* CMCF Inc */
#include "systemstring.h"

/* HEPC Includes */
/*lint -e10*/
/*lint -e19*/
#include "cmdc_hep_api.h"
/*lint +e19*/
/*lint +e10*/

/* Intramodule includes */
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "hepc_session.h"
#include "hepc_common.h"
#include "hepc_authorize.h"
#include "ca_core.h"
#include "casm_ev.h"
#include "caoshndl.h"

static GCA_STATUS HepcAuthorizationREQUESTRequestor(HEPC_REQUEST_CLASS *this_request);
static GCA_STATUS HepcAuthorizationREQUESTSetDeviceInfo(HEPC_AUTHORIZATION_REQUEST *request_info);
static GCA_STATUS HepcAuthorizationREQUESTSetFilterParams(HEPC_REQUEST_CLASS *this_request,
                                                             HEPC_AUTHORIZATION_REQUEST *request_info);
static GCA_STATUS HepcAuthorizationREQUESTSetConfigParams(HEPC_REQUEST_CLASS *this_request);
static GCA_STATUS HepcAuthorizationREQUESTPerformRequest(HEPC_REQUEST_CLASS *this_request);
static GCA_STATUS HEPCAuthorisationCreateOfferIdList(ULONG num_ids, ULONG *offer_id_list,
                                                        SYSTEMSTRING_Handle *str_handle);
static GCA_STATUS HepcAuthorizationRESPONSEIsAuthorized(CASM_AUTHORIZE_STATUS_DATA *data,
                                                     HEPC_RESPONSE_OBJECT *current_response);
static GCA_STATUS HepcAuthorizationRESPONSEExpirationDate(CASM_AUTHORIZE_STATUS_DATA *data,
                                                       HEPC_RESPONSE_OBJECT *current_response);
static GCA_STATUS HepcAuthorizationRESPONSEOfferId(CASM_AUTHORIZE_STATUS_DATA *data, HEPC_RESPONSE_OBJECT *current_response);
static void HepcRetrieveAuthStatusProperties(CASM_AUTHORIZE_STATUS_DATA *auth_status,
                                             HEPC_RESPONSE_OBJECT *current_response);
static ULONG HepcRetrieveAuthorizationStatus(HEPC_RESPONSE_OBJECT *current_response, ULONG num_items,
                                             CASM_PURCHASE_AUTHORIZE_STATUS_PARAM *param);

/******************************************************************************
 *
 *  Function Name : HepcCheckAuthorizationRequest
 *  Description   : Sends the authorization request to HEPC
 *
 *  Params        : [IN_OUT] this_request- HEP request class
 *                : [IN] req_param- HEP authorization request params
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS HepcCheckAuthorizationRequest(HEPC_REQUEST_CLASS *this_request, HEPC_AUTHORIZATION_REQUEST *req_param)
{
    GCA_STATUS retStatus = GCA_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcCheckAuthorizationRequest","Entry"));
    /* Initialize the request handle to invalid */
    this_request->request_handle = CA_HEPC_INVALID_HANDLE;
    /*lint -e717*/
    do
    {
        retStatus = HepcAuthorizationREQUESTRequestor(this_request);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcAuthorizationREQUESTSetDeviceInfo(req_param);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcAuthorizationREQUESTSetFilterParams(this_request, req_param);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcAuthorizationREQUESTSetConfigParams(this_request);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcAuthorizationREQUESTPerformRequest(this_request);
        if (retStatus != GCA_OK)
        {
            break;
        }
    }while (0);
    /*lint +e717*/
    if ((retStatus != GCA_OK) && (this_request->request_handle != CA_HEPC_INVALID_HANDLE))
    {
        /* Destroy the request handle as request failed */
        if (CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_DestroyRequest(this_request->request_handle))
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcCheckAuthorizationRequest",
                      "CMDC_HEP_API_DestroyRequest fail"));
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcCheckAuthorizationRequest",
            "Exit status=%d", retStatus));

    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : HepcAuthorizationREQUESTRequestor
 *  Description   : Creates the authorization request handle
 *
 *  Params        : [IN_OUT] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcAuthorizationREQUESTRequestor(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;

    hepc_status = CMDC_HEP_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_REQUEST_Requestor", 
                  "CMDC_HEP_API_Create_RequestHandle FAIL status = %u", retStatus));
    }
    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : HepcAuthorizationREQUESTSetDeviceInfo
 *  Description   : Sets the device info to HEPC
 *
 *  Params        : [IN] request_info- Authorization request info
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcAuthorizationREQUESTSetDeviceInfo(HEPC_AUTHORIZATION_REQUEST *request_info)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_params = 0;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    HEPC_AUTHORIZATION_REQUEST *param = NULL;
    CMDC_HEP_API_DeviceInfo_t dev_info;
    UBYTE device_id[HEP_DEVICE_ID_MAX_SIZE] = {0};

    param = request_info;
    /* Create the device info system string handle */
    (void)snprintf((char *)device_id, (size_t)HEP_DEVICE_ID_MAX_SIZE, "%lu", param->device_info);
    retStatus = CasmCreateSystemString(device_id, (UBYTE)strlen((const BYTE*)device_id), &sys_str_handle);
    if (retStatus == GCA_OK)
    {
        dev_info.device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
        dev_info.num_of_device_values = 1;
        dev_info.device_property_value.str_handles = &sys_str_handle;
        num_params = 1;

        hepc_status = CMDC_HEP_API_SetDeviceInfo(num_params, &dev_info);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        /* Destroy the device info system string handle */
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle))
        {
            retStatus = GCA_ACTION_FAILED;
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_REQUEST_SetDeviceInfo",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_REQUEST_SetDeviceInfo", 
                    "FAIL status = %u", retStatus));
    }
    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : HepcAuthorizationREQUESTSetFilterParams
 *  Description   : Sets the filter params to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *                : [IN] request_info- Authorization request info
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcAuthorizationREQUESTSetFilterParams(HEPC_REQUEST_CLASS *this_request,
                                                             HEPC_AUTHORIZATION_REQUEST *request_info)
{
    USHORT indx = 0;
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    HEPC_AUTHORIZATION_REQUEST *param = NULL;
    CMDC_HEP_API_Filter_Info_t filter_info;
    SYSTEMSTRING_Handle sys_str_handle[MAX_AUTH_ID] = {NULL};

    param = request_info;
    if (param->id_type == HEPC_ID_TYPE_OFFERID)
    {
        /* Create the offer id list system string handles */
        retStatus = HEPCAuthorisationCreateOfferIdList(param->num_of_ids, &(param->id.offerid_list[0]), &sys_str_handle[0]);
        if (retStatus == GCA_OK)
        {
            filter_info.filter_param_id = CMDC_HEP_API_FILTER_S_OFFER_ID;
            filter_info.num_of_values = param->num_of_ids;
            filter_info.value.str_handle = &sys_str_handle[0];
            hepc_status = CMDC_HEP_API_Set_FilterParam(this_request->request_handle, &filter_info);
            retStatus  = ConvertHEPCtoGCAError(hepc_status);
        }
        /* Destroy all system string handles */
        for (indx = 0; indx < (param->num_of_ids); indx++)
        {
            if (sys_str_handle[indx] != NULL)
            {
                if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle[indx]))
                {
                    retStatus = GCA_ACTION_FAILED;
                    CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_REQUEST_SetFilterParams",
                              "SYSTEMSTRING_Destroy failed"));
                }
            }
        }
    }
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_REQUEST_SetFilterParams", 
                    "FAIL status = %u", retStatus));
    }
    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : HepcAuthorizationREQUESTSetConfigParams
 *  Description   : Sets the configuration params to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcAuthorizationREQUESTSetConfigParams(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param = {CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF, 0, NULL};

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION;
    config_param.user_tag = this_request->user_tag;
    config_param.callback = this_request->callback;

    hepc_status = CMDC_HEP_API_Configure_Request(this_request->request_handle,
                                                 CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                                 &config_param);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_REQUEST_SetConfigParams",
                    "FAIL status = %u", retStatus));
    }
    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : HepcAuthorizationREQUESTPerformRequest
 *  Description   : Performs the authorization request to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcAuthorizationREQUESTPerformRequest(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;

    hepc_status = CMDC_HEP_API_PerformRequest(this_request->request_handle);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_REQUEST_PerformRequest",
                    "FAIL status = %u", retStatus));
    }
    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : HEPCAuthorisationCreateOfferIdList
 *  Description   : Provide array system string handles to offer ID list
 *
 *  Params        : [IN] num_ids- number of offer IDS
 *                  [IN] offer_id_list- array of offer IDS
 *                  [OUT] str_handle- array of system string handles
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HEPCAuthorisationCreateOfferIdList(ULONG num_ids, ULONG *offer_id_list, SYSTEMSTRING_Handle *str_handle)
{
    USHORT indx = 0;
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    UBYTE offer_id[HEP_OFFER_ID_MAX_SIZE] = {0};

    for (indx = 0; indx < (num_ids); indx++)
    {
        (void)snprintf((char *)offer_id, (size_t)HEP_OFFER_ID_MAX_SIZE, "%lu", offer_id_list[indx]);
        retStatus = CasmCreateSystemString(offer_id, (UBYTE)strlen((const BYTE*)offer_id), &str_handle[indx]);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HEPC_Authorisation_Create_Offer_Id_List",
                        "FAIL status = %u", retStatus));
            break;
        }
    }
    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : CAHepcAuthorizationResponseCb
 *  Description   : Callback for the HEPC authorization request
 *
 *  Params        : [IN] response- HEPC response for authorization request
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void CAHepcAuthorizationResponseCb(CMDC_HEP_API_NotifyResponse_t *response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = CaOsEventSendToCasm(CA_EV_HEP_AUTHORIZATION_RESPONSE, response, sizeof(CMDC_HEP_API_NotifyResponse_t));
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CAHepcAuthorizationResponseCb", 
                    "status = %u", status));
    }
}


/******************************************************************************
 *
 *  Function Name : HepcGetAuthorizationResponseCount
 *  Description   : Gives the number of authorization status
 *
 *  Params        : [IN] current_response- HEPC response object
 *  Changes       : None
 *  Returns       : ULONG numResultElems
 *
 ******************************************************************************/
ULONG HepcGetAuthorizationResponseCount(HEPC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t numResultElems = 0;

    hepc_status = CMDC_HEP_API_Get_PropertyCount(current_response->response_handle,
                                                 CMDC_HEP_API_RESPONSE_PROPERTY_CHECK_AUTHORIZATION_RESPONSE_OBJECT_AUTHORIZATION_ITEM,
                                                 &numResultElems);
    if (hepc_status != CMDC_HEP_API_STATUS_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcGetAuthorizationResponseCount",
                    "CMDC_HEP_API_Get_PropertyCount FAIL hepc_status %u", hepc_status));
    }
    return numResultElems;
}


/******************************************************************************
 *
 *  Function Name : HepcGetAuthorizationResponse
 *  Description   : Gives the authorization status from HEP response handle
 *
 *  Params        : [IN] current_response- HEPC response object
 *                  [IN_OUT] num_results- number of status
 *                  [OUT] param- authorization status
 *  Changes       : None
 *  Returns       : GCA_ACTION_FAILED- failure
 *                  GCA_OK- success
 *
 ******************************************************************************/
GCA_STATUS HepcGetAuthorizationResponse(HEPC_RESPONSE_OBJECT *current_response, ULONG *num_results,
                                    CASM_PURCHASE_AUTHORIZE_STATUS_PARAM *param)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    ULONG num_status_retrieved = 0;
    uint32_t numResultElems = 0;

    hepc_status = CMDC_HEP_API_Get_PropertyCount(current_response->response_handle,
                                                CMDC_HEP_API_RESPONSE_PROPERTY_CHECK_AUTHORIZATION_RESPONSE_OBJECT_AUTHORIZATION_ITEM,
                                                &numResultElems);

    if ((hepc_status == CMDC_HEP_API_STATUS_OK) && (numResultElems > 0))
    {
        if ((*num_results) > numResultElems)
        {
            *num_results = numResultElems;
        }
        num_status_retrieved = HepcRetrieveAuthorizationStatus(current_response, *num_results, param);
    }
    /* Update the actual number of results retrieved */
    *num_results = num_status_retrieved;
    retStatus = ConvertHEPCtoGCAError(hepc_status);

    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcGetAuthorizationResponse",
                    "FAIL status = %u", retStatus));
    }
    return retStatus;
}


/******************************************************************************
 *
 *  Function Name : HepcRetrieveAuthorizationStatus
 *  Description   : Retrieves the authorization status for HEP response handle
 *
 *  Params        : [IN] current_response- HEPC response object
 *                  [IN] num_items- number of authorization items
 *                  [OUT] data- authorization status
 *  Changes       : None
 *  Returns       : num_status - number of authorization status retrieved
 *
 ******************************************************************************/
static ULONG HepcRetrieveAuthorizationStatus(HEPC_RESPONSE_OBJECT *current_response, ULONG num_items,
                                   CASM_PURCHASE_AUTHORIZE_STATUS_PARAM *param)
{
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    ULONG num_status = 0;
    ULONG idx = 0;
    uint32_t numResultElems = 1;
    HEPC_RESPONSE_OBJECT subObject = {0};

    for (idx = 0; idx < num_items; idx++)
    {
        hepc_status = CMDC_HEP_API_Get_PropertyObject(current_response->response_handle,
                                                      CMDC_HEP_API_RESPONSE_PROPERTY_CHECK_AUTHORIZATION_RESPONSE_OBJECT_AUTHORIZATION_ITEM,
                                                      idx,
                                                      &numResultElems,
                                                      &subObject.object_handle);
        if ((hepc_status == CMDC_HEP_API_STATUS_OK) && (numResultElems > 0))
        {
            param->param_type = AUTHORIZATION_STATUS_PARAM_TYPE_HEP_DATA;
            HepcRetrieveAuthStatusProperties(&(param->data.hep), &subObject);
            num_status++;
            param++;
        }
        numResultElems = 1;
    }
    return num_status;
}


/****************************************************************************
*
*  Function Name    : HepcRetrieveAuthStatusProperties
*  Description      : Retrieves the properties from HEPC
*  Parameters       : [IN]auth_status- casm authorization status data
*                     [IN]current_response- HEPC response object
*  Returns          : None
*
*****************************************************************************/
static void HepcRetrieveAuthStatusProperties(CASM_AUTHORIZE_STATUS_DATA *auth_status, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = HepcAuthorizationRESPONSEIsAuthorized(auth_status, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrieveAuthStatusProperties",
                 "HepcAuthorizationRESPONSEIsAuthorized FAIL status %u", status));
    }
    status = HepcAuthorizationRESPONSEExpirationDate(auth_status, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrieveAuthStatusProperties",
                 "HepcAuthorizationRESPONSEExpirationDate FAIL status %u", status));
    }
    status = HepcAuthorizationRESPONSEOfferId(auth_status, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrieveAuthStatusProperties",
                 "HepcAuthorizationRESPONSEOfferId FAIL status %u", status));
    }
}


/****************************************************************************
*
*  Function Name    : HepcAuthorizationRESPONSEIsAuthorized
*  Description      : Retrieves the authorization status
*  Parameters       : [IN]data- casm authorization status data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcAuthorizationRESPONSEIsAuthorized(CASM_AUTHORIZE_STATUS_DATA *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    CMDC_HEP_API_BooleanType_t value = CMDC_HEP_API_BOOLEAN_UNDEF;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;

    hepc_api_status = CMDC_HEP_API_Get_PropertyBool(current_response->object_handle,
                                                    CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_B_AUTHORIZED,
                                                    0,
                                                    &num_req_objects,
                                                    &value);
    status = ConvertHEPCtoGCAError(hepc_api_status);
    if (hepc_api_status == CMDC_HEP_API_STATUS_OK)
    {
        if (value == CMDC_HEP_API_BOOLEAN_TRUE)
        {
            data->status = CASM_OFFER_ID_AUTHORIZATION_STATUS_AUTHORIZED;
        }
        else if (value == CMDC_HEP_API_BOOLEAN_FALSE)
        {
            data->status = CASM_OFFER_ID_AUTHORIZATION_STATUS_NOT_AUTHORIZED;
        }
        else
        {
            data->status = CASM_OFFER_ID_AUTHORIZATION_STATUS_UNKNOWN;
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_RESPONSE_IsAuthorized",
                    "CMDC_HEP_API_Get_PropertyBool FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}


/****************************************************************************
*
*  Function Name    : HepcAuthorizationRESPONSEExpirationDate
*  Description      : Retrieves the expiration date
*  Parameters       : [IN]data- casm authorization status data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcAuthorizationRESPONSEExpirationDate(CASM_AUTHORIZE_STATUS_DATA *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    SYSTEMTIME_TIMEDATE systime = 0;

    hepc_api_status = CMDC_HEP_API_Create_PropertyTime(current_response->object_handle,
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_SYSTIME_EXPIRATION_DATE,
                                                       0,
                                                       &num_req_objects,
                                                       &systime);
    status = ConvertHEPCtoGCAError(hepc_api_status);
    if (hepc_api_status == CMDC_HEP_API_STATUS_OK)
    {
        data->expiration_date = (ULONG)systime;
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_RESPONSE_ExpirationDate",
                "CMDC_HEP_API_Create_PropertyTime FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}


/****************************************************************************
*
*  Function Name    : HepcAuthorizationRESPONSEOfferId
*  Description      : Retrieves the offer ID
*  Parameters       : [IN]data- casm authorization status data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcAuthorizationRESPONSEOfferId(CASM_AUTHORIZE_STATUS_DATA *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    SYSTEMSTRING_Handle systring_handle = NULL;
    ULONG actual_length = 0;
    UBYTE offer_id[HEP_OFFER_ID_MAX_SIZE] = {0};

    hepc_api_status = CMDC_HEP_API_Create_PropertyString(current_response->object_handle,
                                                         CMDC_HEP_API_RESPONSE_PROPERTY_AUTHORIZATION_ITEM_S_OFFER_ID, 
                                                         0,
                                                         &num_req_objects,
                                                         &systring_handle);
    status = ConvertHEPCtoGCAError(hepc_api_status);
    if ((hepc_api_status == CMDC_HEP_API_STATUS_OK) && (systring_handle != NULL))
    {
        status = CasmSystemStringGetBytes(systring_handle,
                                          offer_id,
                                          HEP_OFFER_ID_MAX_SIZE,
                                          &actual_length);
        if (status == GCA_OK)
        {
            data->offer_id = ConvertAsciiToUnsignedint(offer_id);
        }
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(systring_handle))
        {
            status = GCA_ACTION_FAILED;
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_RESPONSE_OfferId",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Authorization_RESPONSE_OfferId",
                "CMDC_HEP_API_Create_PropertyString FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}


