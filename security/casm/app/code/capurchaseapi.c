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
*  File Name           :  capurchaseapi.c
*  Author              :  Vasundhara Kamat
*  Originated          :  31 October 2013
*
*  Description         :  API C file for purchase related interfaces
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    31.10.13 - v1.0        Initial version.
*
*  $Revision:   1.15  $$Author:   vasundharak  $$Date:   Oct 31 2013 17:25:56  $
*
******************************************************************************/

/* General includes */
#include <stdio.h>
#include <string.h>
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "xt_t048.h"

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#include "sac_support.h"
#include "vg_drm.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */
#include "ca_core.h"
#include "casm_ev.h"
#include "caoshndl.h"
#ifdef ENABLE_HEP_SUPPORT
#include "systemstring.h"
/*lint -e10*/
/*lint -e19*/
#include "cmdc_hep_api.h"
/*lint +e19*/
/*lint +e10*/
#include "hepc_session.h"
#include "hepc_common.h"
#include "hepc_authorize.h"
#include "hepc_purchase.h"
#include "capurchase.h"
#include "ca_crypto.h"
#endif /*ENABLE_HEP_SUPPORT*/


#ifdef ENABLE_HEP_SUPPORT
static GCA_STATUS ExtractCaHepViewedReportRequestParams(_in_ CASM_PURCHASE_VIEW_REPORT_PARAM *ViewReportParam,
                                                                _in_ ULONG num_params,
                                                                _out_ ULONG *offer_id,
                                                                _out_ HEP_METADATA_TAG_VALUE *hep_metadata);

static GCA_STATUS ExtractHepcAuthorizationRequestParams(_in_ CASM_PURCHASE_AUTHORIZE_CHECK_PARAM *auth_param,
                                                        _in_ ULONG num_params,
                                                        _out_ HEPC_AUTHORIZATION_REQUEST *req_param);
static GCA_STATUS ExtractHepcPurchaseRequestParams(_in_ CASM_PURCHASE_REQUEST_PARAM *purchase_param,
                                                   _in_ ULONG num_params,
                                                   _out_ CA_HEP_PURCHASE_REQUEST_PL *payload);
static GCA_STATUS PerformHepPurchase(_in_ const CASM_PURCHASE_REQ_BUY *pur_req_info,
                                     _in_ CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER call_back,
                                     _in_ ULONG *request_tag);
static GCA_STATUS PerformHepReportViewed(_in_ const CASM_PURCHASE_VIEWED_INFO *view_report,
                             _in_ CASM_API_VIEWED_REPORT_RESPONSE_LISTENER call_back,
                                     _in_ ULONG *request_tag);
static GCA_STATUS ExtractHepcViewedRequestParams(_in_ CASM_PURCHASE_VIEW_REPORT_PARAM  *viewed_param,
                                                   _in_ ULONG num_params,
                                                   _out_ CA_HEP_CONTENT_VIEWED_REQUEST_PL *payload);

static GCA_STATUS ExtractMetaInfo(_in_ PURCHASE_METADATA_INFO *viewed_hep_metadata,
                                            _out_ HEPC_VIEWED_REQUEST *payload_request);

#endif /* ENABLE_HEP_SUPPORT */

static void ExtractSCPurchaseRequestParams(_in_ CASM_PURCHASE_REQUEST_PARAM *purchase_param,
                                           _in_ ULONG num_params,
                                           _out_ DVB_EVENT_REF *event_ref,
                                           _out_ TAG option_tag,
                                           _out_ CA_PURCHASE_INFO *ca_purchase_data);
static void ExtractCaHepPurchaseRequestParams(_in_ CASM_PURCHASE_REQUEST_PARAM *purchase_param,
                                              _in_ ULONG num_params,
                                              _out_ DVB_EVENT_REF *event_ref,
                                              _out_ TAG option_tag,
                                              _out_ CA_PURCHASE_INFO *ca_purchase_data);
static void SetPurchasecallback(_in_ CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER callback);
static CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER f_purchase_cb;

/***************************************************************************************************
*
*  Function Name    : APICasmCheckAuthorization
*  Description      : Requests for the authorization status of an array of offer IDS
*  param            : [IN] authorize_data- authorization request data
*                     [IN] call_back- callback for the authorization response
*                     [OUT] request_tag- tag for this request
*  Return           : GCA_OK
*                     GCA_ACTION_FAILED
*                     GCA_INVALID_PARAMETERS
*                     GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICasmCheckAuthorization(_in_ const CASM_AUTHORIZATION_CHECK_REQUEST *authorize_data,
                                     _in_ CASM_API_AUTHORIZATION_RESPONSE_LISTENER call_back,
                                     _out_ CASM_REQUEST_TAG *request_tag)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    CASM_REQUEST_TAG req_tag = CASM_INVALID_REQUEST_TAG;
    CA_HEP_AUTHORIZATION_REQUEST_PL payload = {0};

    if ((authorize_data != NULL) && (request_tag != NULL) && (call_back != NULL))
    {
        GenerateRequestID(&req_tag);
        switch (authorize_data->purchase_type)
        {
#ifdef ENABLE_HEP_SUPPORT
            case CASM_PURCHASE_TYPE_HEP_PURCHASE:
                if (GCA_OK == ExtractHepcAuthorizationRequestParams(authorize_data->param,
                                                                   authorize_data->number_of_params,
                                                                   &(payload.req_param)))
                {
                    *request_tag = req_tag;
                    payload.req_id = req_tag;
                    payload.call_back = call_back;
                    status = CaOsEventSendToCasm(CA_EV_HEP_AUTHORIZATION_REQUEST, &payload, sizeof(payload));
                }
                break;
#endif /* ENABLE_HEP_SUPPORT */
            case CASM_PURCHASE_TYPE_SMART_CARD:
            case CASM_PURCHASE_TYPE_CA_HEP_PURCHASE:
                status = GCA_NOT_SUPPORTED;
                break;

            default:
                break;
        }
    }
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICasmCheckAuthorization",
                  "FAIL status = %u", status));
    }
    return status;
}


/***************************************************************************************************
*
*  Function Name    : APICasmGetAuthorizationStatus
*  Description      : Requests for the authorization status of an array of offer IDS
*  param            : [IN] request_tag- tag for this request
*                     [IN] type- offer id request type
*                     [IN] req_list- of offer IDS status of which is required
*                     [OUT] authorize_status- authorization status 
*  Return           : GCA_OK
*                     GCA_ACTION_FAILED
*                     GCA_INVALID_PARAMETERS
****************************************************************************************************/
GCA_STATUS APICasmGetAuthorizationStatus(_in_ const CASM_REQUEST_TAG request_tag,
                                         _in_ const CASM_OFFERID_LIST_REQUEST_TYPE type,
                                         _in_ const OFFER_ID_LIST *req_list,
                                         _out_ CASM_GET_AUTHORIZATION_STATUS *authorize_status)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    CA_HEPC_SESSION *session = NULL;
    HEPC_RESPONSE_OBJECT response_Object = {0};

    /* To remove pclint warning */
    req_list = req_list;

    if (authorize_status != NULL)
    {
        switch (authorize_status->purchase_type)
        {
#ifdef ENABLE_HEP_SUPPORT
            case CASM_PURCHASE_TYPE_HEP_PURCHASE:
                if (type == CASM_OFFERID_LIST_REQUEST_TYPE_ALL)
                {
                    if (GCA_OK == GetCaHepcSessionObjByReqId(request_tag, &session))
                    {
                        if(session->response_handle != CMDC_HEP_API_INVALID_HANDLE)
                        {
                            response_Object.response_handle = session->response_handle;
                            status = HepcGetAuthorizationResponse(&response_Object, &authorize_status->number_of_params,
                                                                  authorize_status->param);
                        }
                        else
                        {
                            status = GCA_ACTION_FAILED;
                        }
                    }
                }
                break;
#endif /* ENABLE_HEP_SUPPORT */
            case CASM_PURCHASE_TYPE_SMART_CARD:
            case CASM_PURCHASE_TYPE_CA_HEP_PURCHASE:
                status = GCA_NOT_SUPPORTED;
                break;

            default:
                break;
        }
    }
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICasmGetAuthorizationStatus",
                  "FAIL status = %u", status));
    }
    return status;
}


/***************************************************************************************************
*
*  Function Name    : APICasmDestoryAuthorizationStatus
*  Description      : Requests for destroying the authorization status
*  param            : [IN] request_tag- tag for this request
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
****************************************************************************************************/
GCA_STATUS APICasmDestoryAuthorizationStatus(_in_ const CASM_REQUEST_TAG request_tag)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
#ifdef ENABLE_HEP_SUPPORT
    CASM_REQUEST_TAG req_tag = request_tag;

    status = CaOsEventSendToCasm(CA_EV_HEP_DESTROY_AUTHORIZATION_STATUS, &req_tag, sizeof(CASM_REQUEST_TAG));
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICasmDestoryAuthorizationStatus",
                  "FAIL status = %u", status));
    }
#endif /* ENABLE_HEP_SUPPORT */
    return status;
}


/***************************************************************************************************
*
*  Function Name    : APICasmDoPurchase
*  Description      : Requests for purchase
*  param            : [IN] pur_req_info- purchase request data
*                     [IN] call_back- callback for the purchase response
*                     [OUT] request_tag- tag for this request
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
*                     GCA_ACTION_FAILED
****************************************************************************************************/
GCA_STATUS APICasmDoPurchase(_in_ const CASM_PURCHASE_REQ_BUY *pur_req_info,
                             _in_ CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER call_back,
                             _out_ CASM_REQUEST_TAG *request_tag)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    CASM_REQUEST_TAG req_tag = CASM_INVALID_REQUEST_TAG;
    TAG option_tag = NULL;
    DVB_EVENT_REF event_ref = {0};
    CA_PURCHASE_INFO ca_purchase_data = {0};

    if ((pur_req_info != NULL) && (request_tag != NULL) && (call_back != NULL))
    {
        GenerateRequestID(&req_tag);
        switch (pur_req_info->purchase_type)
        {
#ifdef ENABLE_HEP_SUPPORT
            case CASM_PURCHASE_TYPE_HEP_PURCHASE:
                status = PerformHepPurchase(pur_req_info, call_back, &req_tag);
                if (status == GCA_OK)
                {
                    *request_tag = req_tag;
                }
                break;
#endif /* ENABLE_HEP_SUPPORT */

            case CASM_PURCHASE_TYPE_SMART_CARD:
                ExtractSCPurchaseRequestParams(pur_req_info->param, pur_req_info->number_of_params,
                                               &event_ref, option_tag, &ca_purchase_data);
                status = APICaEventPurchaseEx(&event_ref, option_tag, &ca_purchase_data);
                if (status == GCA_OK)
                {
                    SetPurchasecallback(call_back);
                }
                break;

            case CASM_PURCHASE_TYPE_CA_HEP_PURCHASE:
                ExtractCaHepPurchaseRequestParams(pur_req_info->param, pur_req_info->number_of_params,
                                                  &event_ref, option_tag, &ca_purchase_data);
                status = APICaEventPurchaseEx(&event_ref, option_tag, &ca_purchase_data);
                if (status == GCA_OK)
                {
                    SetPurchasecallback(call_back);
                }
                break;

            default:
                break;
        }
    }
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICasmDoPurchase",
                  "FAIL status = %u", status));
    }
    return status;
}

/*********************************************************************
 * Function: APICasmPerformCrypto
 *
 * Description: API to perform encryption and decryption on
 *                  given data
 *
 * Parameters:
 * VERIFIER_OPERATION_TYPE - CA Operation required
 * VERIFIER_OPERATION_CRYPTO_KEY_DATA - encryption key information
 * input_data                        -  Input to be encrypted/decrypted
 * input_data_size                  - Size of input data
 * output_data                      - Output data
 * output_data_size               - Size of output (bytes)
 *
 * Returns:
 *   GCA_OK                  - on successful completion
 *   GCA_INVALID_PARAMETERS   - if one of the parameters was incorrect.
*********************************************************************/
GCA_STATUS APICasmPerformCrypto(_in_ const CASM_CRYPTO_CONTROL_INFO *ctrl_msg,
                                        _out_ CASM_CRYPTO_DATA_INFO *data_buffer)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    VERIFIER_OPERATION_CRYPTO_KEY_DATA cry_data = {0};

#ifdef HEP_BILL_ON_VIEW_USED
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"-> APICasmPerformCrypto",
                                            "ctrl_msg = %p data_buffer = %p", ctrl_msg, data_buffer));

    if((NULL != ctrl_msg) && (NULL != data_buffer))
    {

        CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"-> APICasmPerformCrypto",
                                                "operation_type = %u", ctrl_msg->operation_type));

        cry_data.key_type = (VERIFIER_OPERATION_CRYPTO_TYPE)ctrl_msg->key_data->key_type;
        cry_data.key_length = ctrl_msg->key_data->key_length;
        cry_data.key_data = ctrl_msg->key_data->key_data;

        status = CA_PerformVerifierOperation(((VERIFIER_OPERATION_TYPE)ctrl_msg->operation_type),
                                            &cry_data,
                                            data_buffer->input_data,
                                            data_buffer->input_data_size,
                                            data_buffer->output_data,
                                            data_buffer->output_data_size);
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"<- APICasmPerformCrypto",
                                            "status = %d", status));
#endif/*HEP_BILL_ON_VIEW_USED*/

    return status;
}

/***************************************************************************************************
*
*  Function Name    : APICasmSetContentViewStatus
*  Description      : update the content viewed status to remote server (HEP)
*  param            : [IN] view_report- purchase request data
*                     [IN] call_back- callback for the update response
*                     [OUT] request_tag- tag for this request
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
*                     GCA_ACTION_FAILED
****************************************************************************************************/
GCA_STATUS APICasmSetContentViewStatus(_in_ const CASM_PURCHASE_VIEWED_INFO *view_report,
                             _in_ CASM_API_VIEWED_REPORT_RESPONSE_LISTENER call_back,
                             _out_ CASM_REQUEST_TAG *request_tag)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    CASM_REQUEST_TAG req_tag = CASM_INVALID_REQUEST_TAG;
    HEP_METADATA_TAG_VALUE hep_metadata = {NULL, NULL};
    ULONG offer_id;

    CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICasmSetContentViewStatus",
              "Entry status = %u", 0));

#ifdef HEP_BILL_ON_VIEW_USED
    if ((view_report != NULL) && (request_tag != NULL) && (call_back != NULL))
    {
        GenerateRequestID(&req_tag);
        switch (view_report->purchase_type)
        {
#ifdef ENABLE_HEP_SUPPORT
            case CASM_PURCHASE_TYPE_HEP_PURCHASE:
                status = PerformHepReportViewed(view_report, call_back, &req_tag);
                if (status == GCA_OK)
                {
                    *request_tag = req_tag;
                }
                break;
#endif /* ENABLE_HEP_SUPPORT */

            case CASM_PURCHASE_TYPE_CA_HEP_PURCHASE:
                status = ExtractCaHepViewedReportRequestParams(view_report->param, view_report->number_of_params,
                                                  &offer_id, &hep_metadata);
                status = APICASetContentViewStatus(offer_id, 1, &hep_metadata);
                break;

            case CASM_PURCHASE_TYPE_SMART_CARD:
            default:
                status = GCA_NOT_SUPPORTED;
                break;
        }
    }
#endif/*HEP_BILL_ON_VIEW_USED*/

    CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "APICasmSetContentViewStatus",
              "Exit status = %u", status));
    return status;
}

#ifdef ENABLE_HEP_SUPPORT
/***************************************************************************************************
*
*  Function Name    : ExtractHepcAuthorizationRequestParams
*  Description      : Extracts the HEP authorization request params
*  param            : [IN] auth_param- HEP authorization request data
*                     [IN] num_params- number of params
*                     [OUT] req_param- request params
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
****************************************************************************************************/
static GCA_STATUS ExtractHepcAuthorizationRequestParams(_in_ CASM_PURCHASE_AUTHORIZE_CHECK_PARAM *auth_param,
                                                        _in_ ULONG num_params,
                                                        _out_ HEPC_AUTHORIZATION_REQUEST *req_param)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    ULONG param_count = 0;
    ULONG id_index = 0;
    ULONG request_param_mask = PARAM_TYPE_NONE;
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM *param = NULL;

    if ((auth_param != NULL) && (req_param != NULL))
    {
        param = auth_param;
        for (param_count = 0; param_count < num_params; param_count++, param++)
        {
            switch (param->param_type)
            {
                case AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO:
                    req_param->device_info = param->data.device_info;
                    request_param_mask |= AUTH_PARAM_TYPE_DEVICE_INFO;
                    break;

                case AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST:
                    req_param->id_type = HEPC_ID_TYPE_OFFERID;
                    if ((param->data.oid_list.offer_id != NULL) && (param->data.oid_list.num_of_offer_id <= MAX_AUTH_ID))
                    {
                        req_param->num_of_ids = param->data.oid_list.num_of_offer_id;
                        for (id_index = 0; id_index < (req_param->num_of_ids); id_index++)
                        {
                            /* Do deep copy of the offer ID list as this memory shall be released
                               by engine once the control returns back */
                            req_param->id.offerid_list[id_index] = *(param->data.oid_list.offer_id);
                            (param->data.oid_list.offer_id)++;
                        }
                        request_param_mask |= AUTH_PARAM_TYPE_OFFERID_LIST;
                    }
                    break;

               default:
                    break;
            }
        }
        if (request_param_mask == (AUTH_PARAM_TYPE_DEVICE_INFO | AUTH_PARAM_TYPE_OFFERID_LIST))
        {
            status = GCA_OK;
        }
    }
    return status;
}


/***************************************************************************************************
*
*  Function Name    : ExtractHepcPurchaseRequestParams
*  Description      : Extracts the HEP purchase request params
*  param            : [IN] purchase_param- HEP purchase request data
*                     [IN] num_params- number of params
*                     [OUT] payload- purchse request payload
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
****************************************************************************************************/
static GCA_STATUS ExtractHepcPurchaseRequestParams(_in_ CASM_PURCHASE_REQUEST_PARAM *purchase_param,
                                                   _in_ ULONG num_params,
                                                   _out_ CA_HEP_PURCHASE_REQUEST_PL *payload)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    ULONG param_count = 0;
    ULONG request_param_mask = PARAM_TYPE_NONE;
    CASM_PURCHASE_REQUEST_PARAM *param = NULL;
    HANDLE memory_tag = NULL;
    UBYTE *household_id = NULL;
    UBYTE *product_name = NULL;
    UBYTE *product_price = NULL;

    param = purchase_param;

    /*Initialise the payload payment type with Invalid value to handle projects which do not pass payment type*/
    payload->req_param.payment_type = HEPC_PAYMENT_TYPE_INVALID;

    for ( ;param_count < num_params; param_count++, param++)
    {
        switch (param->param_type)
        {
            case CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID:
                payload->req_param.dev_id_type = HEPC_DEV_ID_TYPE_HOUSEHOLD_ID;
                if (param->data.household.ptr != NULL)
                {
                    memory_tag = NULL;
                    memory_tag = CORE_MAlloc((param->data.household.length)+1);
                    if (memory_tag != NULL)
                    {
                        household_id = (UBYTE *)CORE_MLock((const HANDLE) memory_tag);
                        if (household_id != NULL)
                        {
                            memcpy(household_id, param->data.household.ptr, param->data.household.length);
                            household_id[(param->data.household.length) + 1] = '\0';
                            CORE_MUnlock((const HANDLE)memory_tag);
                            payload->req_param.dev_id.household_id = memory_tag;
                            request_param_mask |= PURCHASE_PARAM_TYPE_HOUSEHOLD_ID;
                        }
                        else
                        {
                            CORE_MFree((const HANDLE)memory_tag);
                        }
                    }
                }
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_DEVICE_INFO:
                payload->req_param.dev_id_type = HEPC_DEV_ID_TYPE_DEVICE_INFO;
                payload->req_param.dev_id.device_info = param->data.device_info;
                request_param_mask |= PURCHASE_PARAM_TYPE_DEVICE_INFO;
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID:
                payload->req_param.offer_id = param->data.offer_id;
                request_param_mask |= PURCHASE_PARAM_TYPE_OFFER_ID;
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_PRODUCT_NAME:
                if (param->data.product_name.ptr != NULL)
                {
                    memory_tag = NULL;
                    memory_tag = CORE_MAlloc((param->data.product_name.length)+1);
                    if (memory_tag != NULL)
                    {
                        product_name = (UBYTE *)CORE_MLock((const HANDLE) memory_tag);
                        if (product_name != NULL)
                        {
                            memcpy(product_name, param->data.product_name.ptr, param->data.product_name.length);
                            product_name[(param->data.product_name.length)] = '\0';
                            CORE_MUnlock((const HANDLE)memory_tag);
                            payload->req_param.product_name_tag = memory_tag;
                        }
                        else
                        {
                            CORE_MFree((const HANDLE)memory_tag);
                        }
                    }
                }
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_PRODUCT_PRICE:
                if (param->data.product_price.ptr != NULL)
                {
                    memory_tag = NULL;
                    memory_tag = CORE_MAlloc((param->data.product_price.length)+1);
                    if (memory_tag != NULL)
                    {
                        product_price = (UBYTE *)CORE_MLock((const HANDLE) memory_tag);
                        if (product_price != NULL)
                        {
                            memcpy(product_price, param->data.product_price.ptr, param->data.product_price.length);
                            product_price[(param->data.product_price.length)] = '\0';
                            CORE_MUnlock((const HANDLE)memory_tag);
                            payload->req_param.product_price_tag = memory_tag;
                        }
                        else
                        {
                            CORE_MFree((const HANDLE)memory_tag);
                        }
                    }
                }
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_PAYMENT_TYPE:
                payload->req_param.payment_type = param->data.payment_type;
                break;

           default:
                break;
        }
    }
    if ((request_param_mask == (PURCHASE_PARAM_TYPE_HOUSEHOLD_ID | PURCHASE_PARAM_TYPE_OFFER_ID)) ||
        (request_param_mask == (PURCHASE_PARAM_TYPE_DEVICE_INFO | PURCHASE_PARAM_TYPE_OFFER_ID)))
        /*Product name and Product price are not checked since these are optional objects*/
    {
        status = GCA_OK;
    }
    return status;
}


/***************************************************************************************************
*
*  Function Name    : PerformHepPurchase
*  Description      : Perform the HEP purchase request
*  param            : [IN] pur_req_info- HEP purchase request data
*                     [IN] call_back- callback for this request
*                     [IN] request_tag- tag of this request
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
*                     GCA_ACTION_FAILED
****************************************************************************************************/
static GCA_STATUS PerformHepPurchase(_in_ const CASM_PURCHASE_REQ_BUY *pur_req_info,
                                     _in_ CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER call_back,
                                     _in_ ULONG *request_tag)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    CA_HEP_PURCHASE_REQUEST_PL payload = {0};

    if (GCA_OK == ExtractHepcPurchaseRequestParams(pur_req_info->param,
                                                  pur_req_info->number_of_params,
                                                  &payload))
    {
        payload.req_id = *request_tag;
        payload.call_back = call_back;
        status = CaOsEventSendToCasm(CA_EV_HEP_PURCHASE_REQUEST, &payload, sizeof(payload));
    }
    return status;
}

#ifdef HEP_BILL_ON_VIEW_USED

/***************************************************************************************************
*
*  Function Name    : ExtractMetaInfo
*  Description      : Extracts the HEP purchase metadata information
*  param            : [IN] metadata_info- HEP purchase metadata info
*                     [OUT] payload_request- purchse viewed request
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
****************************************************************************************************/
static GCA_STATUS ExtractMetaInfo(_in_ PURCHASE_METADATA_INFO *metadata_info,
                                   _out_ HEPC_VIEWED_REQUEST *payload_request)
{
    GCA_STATUS status = GCA_OK;
    HANDLE memory_tag = NULL;
    UBYTE *asset_title = NULL;
    ULONG value_len = 0, param_count = 0;

    for (; (param_count < metadata_info->number_of_params) && (GCA_OK == status); param_count++)
    {
        switch(metadata_info[param_count].meta_data_value->metadata_type)
        {
            case CASM_PURCHASE_METADATA_TYPE_ASSET_TITLE:
                {
                    value_len = strlen((const char*)metadata_info->meta_data_value->value);
                    memory_tag = (UBYTE *)CORE_MAlloc(value_len + 1);
                    if (NULL != memory_tag)
                    {
                        asset_title = (UBYTE *)CORE_MLock((const HANDLE)memory_tag);
                        if (NULL != asset_title)
                        {
                            memcpy(asset_title, metadata_info->meta_data_value->value, value_len);
                            asset_title[value_len] = '\0';
                            CORE_MUnlock((const HANDLE)memory_tag);
                            payload_request->purchase_metadata.asset_title = memory_tag;
                            status = GCA_OK;
                        }
                        else
                        {
                            CORE_MFree((const HANDLE)memory_tag);
                        }
                    }
                }
                break;

            default:
                status = GCA_INVALID_PARAMETERS;
                break;
        
}
    }

    return status;
}

/***************************************************************************************************
*
*  Function Name    : ExtractHepcViewedRequestParams
*  Description      : Extracts the HEP purchase request params
*  param            : [IN] purchase_param- HEP purchase request data
*                     [IN] num_params- number of params
*                     [OUT] payload- purchse request payload
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
****************************************************************************************************/
static GCA_STATUS ExtractHepcViewedRequestParams(_in_ CASM_PURCHASE_VIEW_REPORT_PARAM  *viewed_param,
                                                   _in_ ULONG num_params,
                                                   _out_ CA_HEP_CONTENT_VIEWED_REQUEST_PL *payload)
{
    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    ULONG param_count = 0;
    ULONG request_param_mask = PARAM_TYPE_NONE;
    CASM_PURCHASE_VIEW_REPORT_PARAM *param = NULL;
    HANDLE memory_tag = NULL;
    UBYTE *household_id = NULL;

    CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ExtractHepcViewedRequestParams",
                            "Entry num_params = %u", num_params));

    param = viewed_param;
    for ( ;param_count < num_params; param_count++, param++)
    {
        switch (param->param_type)
        {
            case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_HOUSE_HOLD_ID:
                payload->req_param.dev_id_type = HEPC_DEV_ID_TYPE_HOUSEHOLD_ID;
                if (param->data.household.ptr != NULL)
                {
                    memory_tag = CORE_MAlloc((param->data.household.length)+1);
                    if (memory_tag != NULL)
                    {
                        household_id = (UBYTE *)CORE_MLock((const HANDLE) memory_tag);
                        if (household_id != NULL)
                        {
                            memcpy(household_id, param->data.household.ptr, param->data.household.length);
                            household_id[(param->data.household.length) + 1] = '\0';
                            CORE_MUnlock((const HANDLE)memory_tag);
                            payload->req_param.dev_id.household_id = memory_tag;
                            request_param_mask |= PURCHASE_PARAM_TYPE_HOUSEHOLD_ID;
                        }
                        else
                        {
                            CORE_MFree((const HANDLE)memory_tag);
                        }
                    }
                }
                break;

            case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_DEVICE_INFO:
                payload->req_param.dev_id_type = HEPC_DEV_ID_TYPE_DEVICE_INFO;
                payload->req_param.dev_id.device_info = param->data.device_info;
                request_param_mask |= PURCHASE_PARAM_TYPE_DEVICE_INFO;
                break;

            case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_OFFER_ID:
                payload->req_param.content.offer_id = param->data.offer_id;
                request_param_mask |= PURCHASE_PARAM_TYPE_OFFER_ID;
                break;

            case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_PURCHASE_METADATA:
                status = ExtractMetaInfo(&(param->data.meta_data), &(payload->req_param));
                /* metadata is optional property, don't set request_param_mask */
                break;

           default:
                break;
        }
    }
    if ((request_param_mask == (PURCHASE_PARAM_TYPE_HOUSEHOLD_ID | PURCHASE_PARAM_TYPE_OFFER_ID)) ||
        (request_param_mask == (PURCHASE_PARAM_TYPE_DEVICE_INFO | PURCHASE_PARAM_TYPE_OFFER_ID)))
    {
        status = GCA_OK;
    }

    if (GCA_OK != status)
    {
        /* Free assigned memory, if any */
        if (NULL != payload->req_param.dev_id.household_id)
            CORE_MFree((const HANDLE)payload->req_param.dev_id.household_id);
        if (NULL != payload->req_param.purchase_metadata.asset_title)
            CORE_MFree((const HANDLE)payload->req_param.purchase_metadata.asset_title);
    }

    CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ExtractHepcViewedRequestParams",
                            "Exit status = %u", status));

    return status;
}


/***************************************************************************************************
*
*  Function Name    : PerformHepReportViewed
*  Description      : Perform the HEP purchase request
*  param            : [IN] view_report- HEP purchase viewed content data
*                     [IN] call_back- callback for this request
*                     [IN] request_tag- tag of this request
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
*                     GCA_ACTION_FAILED
****************************************************************************************************/


static GCA_STATUS PerformHepReportViewed(_in_ const CASM_PURCHASE_VIEWED_INFO *view_report,
                             _in_ CASM_API_VIEWED_REPORT_RESPONSE_LISTENER call_back,
                                     _in_ ULONG *request_tag)
{

    GCA_STATUS status = GCA_INVALID_PARAMETERS;
    CA_HEP_CONTENT_VIEWED_REQUEST_PL payload = {0};

        if (GCA_OK == ExtractHepcViewedRequestParams(view_report->param,
                                                      view_report->number_of_params,
                                                      &payload))
        {
            payload.req_id = *request_tag;
            payload.call_back = call_back;
            status = CaOsEventSendToCasm(CA_EV_HEP_VIEWED_REQUEST, &payload, sizeof(payload));
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "PerformHepReportViewed",
                                    "Posted CA_EV_HEP_VIEWED_REQUEST status = %u", status));
        }
        return status;
}
#endif/*HEP_BILL_ON_VIEW_USED*/
#endif /* ENABLE_HEP_SUPPORT */

#ifdef HEP_BILL_ON_VIEW_USED
/***************************************************************************************************
*
*  Function Name    : ExtractCaHepViewedReportRequestParams
*  Description      : Extracts the HEP Viewded Report request params
*  param            : [IN] ViewReportParam- HEP View Report param
*                     [IN] num_params- number of params
*                     [OUT] offer_id- Offer ID
*                     [OUT] hep_metadata- HEP Metadata tag value
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
****************************************************************************************************/

static GCA_STATUS ExtractCaHepViewedReportRequestParams(_in_ CASM_PURCHASE_VIEW_REPORT_PARAM *ViewReportParam,
                                                                _in_ ULONG num_params,
                                                                _out_ ULONG *offer_id,
                                                                _out_ HEP_METADATA_TAG_VALUE *hep_metadata)
{
    GCA_STATUS                      status              = GCA_INVALID_PARAMETERS;
    ULONG                           param_count         = 0;
    CASM_PURCHASE_VIEW_REPORT_PARAM *param              = NULL;
    ULONG                           request_param_mask  = PARAM_TYPE_NONE; /*TBD*/

    if (ViewReportParam != NULL)
    {
        param = ViewReportParam;
        for (param_count = 0; param_count < num_params; param_count++, param++)
        {
            switch (param->param_type)
            {
                case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_OFFER_ID:
                    if (NULL != offer_id)
                    {
                        *offer_id = ViewReportParam->data.offer_id;
                        request_param_mask |= PURCHASE_PARAM_TYPE_OFFER_ID;
                    }
                    break;

                case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_VIEW_REPORT_META_INFO:
                    if (NULL != hep_metadata )
                    {
                        hep_metadata->tag = (UBYTE*)ViewReportParam->data.content_details.params_data.tag;
                        hep_metadata->value = (UBYTE*)ViewReportParam->data.content_details.params_data.value;
                        request_param_mask |= PURCHASE_PARAM_TYPE_HEP_METADATA_TAG_VALUE;
                    }
                    break;

                default:
                     break;
            }
        }
        if (request_param_mask == (PURCHASE_PARAM_TYPE_OFFER_ID | PURCHASE_PARAM_TYPE_HEP_METADATA_TAG_VALUE))
        {
            status = GCA_OK;
        }
    }
    return status;
}
#endif/*HEP_BILL_ON_VIEW_USED*/

/***************************************************************************************************
*
*  Function Name    : ExtractSCPurchaseRequestParams
*  Description      : Extracts the smart card purchase params
*  param            : [IN] purchase_param- smart card purchase request data
*                     [IN] num_params- number of params
*                     [IN] event_ref- dvb event reference
*                     [IN] option_tag- option tag
*                     [IN] ca_purchase_data- ca purchase data
*  Return           : None
*
****************************************************************************************************/
static void ExtractSCPurchaseRequestParams(_in_ CASM_PURCHASE_REQUEST_PARAM *purchase_param,
                                           _in_ ULONG num_params,
                                           _out_ DVB_EVENT_REF *event_ref,
                                           _out_ TAG option_tag,
                                           _out_ CA_PURCHASE_INFO *ca_purchase_data)
{
    ULONG param_count = 0;
    CASM_PURCHASE_REQUEST_PARAM *param = NULL;

    param = purchase_param;
    for ( ;param_count < num_params; param_count++, param++)
    {
        switch (param->param_type)
        {
            case CASM_PURCHASE_OPTION_PARAM_TYPE_DVB_EVENT_REF:
                memcpy((void *)event_ref, (void *)&(purchase_param->data.event_ref),sizeof(DVB_EVENT_REF));
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_CA_OPTION_TAG:
                option_tag = purchase_param->data.option_tag;
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_CA_SC_PUR_INFO:
                ca_purchase_data->tag = SMARTCARD_PURCHASE_TAG;
                ca_purchase_data->info.sc_purchase_info = purchase_param->data.sc_purchase_info;
                break;

            default:
                break;
        }
    }
    /* To remove pclint warning */
    option_tag = option_tag;
}


/***************************************************************************************************
*
*  Function Name    : ExtractCaHepPurchaseRequestParams
*  Description      : Extracts the CaHep purchse request params
*  param            : [IN] purchase_param- ca hep purchase request data
*                     [IN] num_params- number of params
*                     [IN] event_ref- dvb event reference
*                     [IN] option_tag- option tag
*                     [IN] ca_purchase_data- ca purchase data
*  Return           : None
*
****************************************************************************************************/
static void ExtractCaHepPurchaseRequestParams(_in_ CASM_PURCHASE_REQUEST_PARAM *purchase_param,
                                              _in_ ULONG num_params,
                                              _out_ DVB_EVENT_REF *event_ref,
                                              _out_ TAG option_tag,
                                              _out_ CA_PURCHASE_INFO *ca_purchase_data)
{
    ULONG param_count = 0;
    CASM_PURCHASE_REQUEST_PARAM *param = NULL;

    param = purchase_param;
    for ( ;param_count < num_params; param_count++, param++)
    {
        switch (param->param_type)
        {
            case CASM_PURCHASE_OPTION_PARAM_TYPE_DVB_EVENT_REF:
                memcpy((void *)event_ref, (void *)&(purchase_param->data.event_ref),sizeof(DVB_EVENT_REF));
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_CA_OPTION_TAG:
                option_tag = purchase_param->data.option_tag;
                break;

            case CASM_PURCHASE_REQ_PARAM_TYPE_CA_HE_PUR_INFO:
                ca_purchase_data->tag = HEADEND_PURCHASE_TAG;
                ca_purchase_data->info.hep_info = purchase_param->data.ca_hep_info;
                break;

            default:
                break;
        }
    }
    /* To remove pclint warning */
    option_tag = option_tag;
}


/*******************************************************************************
 *
 *  Function Name : GenerateRequestID
 *  Description   : This function gives a request id
 *
 *  Parameters    : [OUT]- request ID
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void GenerateRequestID(ULONG *request_id)
{
    static ULONG req_identifier = 1;

    if (req_identifier == CASM_INVALID_REQUEST_TAG)
    {
        req_identifier = 1;
    }
    *request_id = req_identifier++;
}


/******************************************************************************
*
*  Function Name : GetPurchasecallback
*  Description   : Returns purchase callback function 
*  Params        : None
*  Changes       : None
*  Returns       : purchase cb funtion 
*
******************************************************************************/
CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER GetPurchasecallback()
{
    return (f_purchase_cb);
}


/******************************************************************************
*
*  Function Name : SetPurchasecallback
*  Description   : Sets the purchase callback function
*  Params        : [IN] callback: purchase callback function
*  Changes       : callback function
*  Returns       : None
*
******************************************************************************/
static void SetPurchasecallback(_in_ CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER callback)
{
    f_purchase_cb = callback;
}


