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
*  File Name           :  hepc_purchase.c
*  Author              :  Vasundhara Kamat
*  Originated          :  26 September 2013
*
*  Description         :  Implements the purchase request response 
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
#include "ca_core.h"
#include "casm_ev.h"
#include "caoshndl.h"
#include "hepc_session.h"
#include "hepc_common.h"
#include "hepc_authorize.h"
#include "hepc_purchase.h"


UBYTE g_purchase_id[MAX_PURCHASEID_LENGTH];

static GCA_STATUS HepcPurchaseREQUESTRequestor(HEPC_REQUEST_CLASS *this_request);
static GCA_STATUS HepcPurchaseREQUESTSetDeviceInfo( HEPC_PURCHASE_REQUEST *request_info);
static GCA_STATUS HepcPurchaseREQUESTSetRequestParams(HEPC_REQUEST_CLASS *this_request,
                                                         HEPC_PURCHASE_REQUEST *request_info);
static GCA_STATUS HepcPurchaseREQUESTSetConfigParams(HEPC_REQUEST_CLASS *this_request);
static GCA_STATUS HepcPurchaseREQUESTPerformRequest(HEPC_REQUEST_CLASS *this_request);

static GCA_STATUS HepcPurchaseRESPONSEOfferID(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response);
static GCA_STATUS HepcPurchaseRESPONSEPurchaseID(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data,
                                                 HEPC_RESPONSE_OBJECT *current_response,
                                                 HANDLE *purchaseID_tag);
static GCA_STATUS HepcPurchaseRESPONSERentalPeriod(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response);

static GCA_STATUS HepcPurchaseRESPONSEExpirationDate(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response);

static void HepcRetrievePurchaseStatusProperties(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *purchase_status,
                                                 HEPC_RESPONSE_OBJECT *current_response,
                                                 HANDLE *purchaseID_tag);

#ifdef HEP_BILL_ON_VIEW_USED
static GCA_STATUS HepcViewREQUESTRequestor(HEPC_REQUEST_CLASS *this_request);
static GCA_STATUS HepcViewREQUESTSetDeviceInfo(HEPC_VIEWED_REQUEST *request_info);
static GCA_STATUS HepcViewREQUESTSetRequestParams(HEPC_REQUEST_CLASS *this_request,
                                                         HEPC_VIEWED_REQUEST *request_info);
static GCA_STATUS HepcViewREQUESTSetConfigParams(HEPC_REQUEST_CLASS *this_request);
static GCA_STATUS HepcViewREQUESTPerformRequest(HEPC_REQUEST_CLASS *this_request);

static void HepcRetrieveViewedEventResponseProperties(CASM_EV_VIEWED_RESPONSE_DATA_HEP *viewed_event_response,
                                                 HEPC_RESPONSE_OBJECT *current_response);

static GCA_STATUS HepcViewedEventRESPONSEOfferID(CASM_EV_VIEWED_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response);

static GCA_STATUS HepcViewedEventRESPONSEExpirationDate(CASM_EV_VIEWED_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response);
#endif /*HEP_BILL_ON_VIEW_USED*/

/******************************************************************************
 *
 *  Function Name : HepcPurchaseRequest
 *  Description   : Sends the purchase request to HEPC
 *
 *  Params        : [IN_OUT] this_request- HEP request class
 *                : [IN] req_param- HEP purchase request params
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS HepcPurchaseRequest(HEPC_REQUEST_CLASS *this_request, HEPC_PURCHASE_REQUEST *req_param)
{
    GCA_STATUS retStatus = GCA_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcPurchaseRequest","Entry"));
    /* Initialize the request handle to invalid */
    this_request->request_handle = CA_HEPC_INVALID_HANDLE;
    /*lint -e717*/
    do
    {
        retStatus = HepcPurchaseREQUESTRequestor(this_request);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcPurchaseREQUESTSetDeviceInfo(req_param);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcPurchaseREQUESTSetRequestParams(this_request, req_param);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcPurchaseREQUESTSetConfigParams(this_request);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcPurchaseREQUESTPerformRequest(this_request);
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
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcPurchaseRequest",
                      "CMDC_HEP_API_DestroyRequest fail"));
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcPurchaseRequest", "Exit status=%d", retStatus));

    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcPurchaseREQUESTRequestor
 *  Description   : Creates the purchase request handle
 *
 *  Params        : [IN_OUT] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcPurchaseREQUESTRequestor(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;

    hepc_status = CMDC_HEP_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcPurchaseREQUESTRequestor",
                  "CMDC_HEP_API_Create_RequestHandle FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcPurchaseREQUESTSetDeviceInfo
 *  Description   : Sets the device id/household id to HEPC
 *
 *  Params        : [IN] request_info- purchase request info
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcPurchaseREQUESTSetDeviceInfo(HEPC_PURCHASE_REQUEST *request_info)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_params = 0;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    HEPC_PURCHASE_REQUEST *param = NULL;
    UBYTE *household_id = NULL;
    CMDC_HEP_API_DeviceInfo_t dev_info;
    UBYTE device_id[HEP_DEVICE_ID_MAX_SIZE] = {0};

    param = request_info;
    if (param->dev_id_type == HEPC_DEV_ID_TYPE_DEVICE_INFO)
    {
        /* Create the device ID system string handle */
        (void)snprintf((char *)device_id, (size_t)HEP_DEVICE_ID_MAX_SIZE, "%lu", param->dev_id.device_info);
        retStatus = CasmCreateSystemString(device_id, (UBYTE)strlen((const BYTE*)device_id), &sys_str_handle);
        dev_info.device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
        num_params = 1;
    }
    else if (param->dev_id_type == HEPC_DEV_ID_TYPE_HOUSEHOLD_ID)
    {
        /* Create the household ID system string handle */
        household_id = (UBYTE *)CORE_MLock((const HANDLE)param->dev_id.household_id);
        retStatus = CasmCreateSystemString(household_id, (UBYTE)strlen((const BYTE*)household_id), &sys_str_handle);
        CORE_MUnlock((const HANDLE)param->dev_id.household_id);
        dev_info.device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
        num_params = 1;
    }
    if (retStatus == GCA_OK)
    {
        dev_info.num_of_device_values = 1;
        dev_info.device_property_value.str_handles = &sys_str_handle;
        hepc_status = CMDC_HEP_API_SetDeviceInfo(num_params, &dev_info);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        /* Destroy the device info system string handle */
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle))
        {
            retStatus = GCA_ACTION_FAILED;
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetDeviceInfo",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetDeviceInfo", 
                  "FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcPurchaseREQUESTSetRequestParams
 *  Description   : Sets the request params to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *                : [IN] request_info- purchase request info
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcPurchaseREQUESTSetRequestParams(HEPC_REQUEST_CLASS *this_request,
                                                         HEPC_PURCHASE_REQUEST *request_info)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    HEPC_PURCHASE_REQUEST *param = NULL;
    CMDC_HEP_API_ObjectHandle_t lroot_handle = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t lObject_handle = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t lMetadata_handle = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t lPaymentType_handle = CMDC_HEP_API_INVALID_HANDLE;
    UBYTE offer_id[HEP_OFFER_ID_MAX_SIZE] = {0};
    UBYTE *product_name = NULL;
    UBYTE *product_price = NULL;
    UBYTE payment_type[HEP_PAYMENT_TYPE_MAX_SIZE] = {0};
    param = request_info;
    /*lint -e717*/
    do
    {
        hepc_status = CMDC_HEP_API_Create_Object(this_request->request_handle,
                                                 (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                                 CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                                 1,
                                                 &lroot_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
            "CMDC_HEP_API_Create_Object: CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE FAIL "));
            break;
        }
        hepc_status = CMDC_HEP_API_Create_Object(this_request->request_handle,
                                                 lroot_handle,
                                                 CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                                 1,
                                                 &lObject_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
            "CMDC_HEP_API_Create_Object: CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE FAIL "));
            break;
        }
        hepc_status = CMDC_HEP_API_Create_Object(this_request->request_handle,
                                                 lObject_handle,
                                                 CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                                 1,
                                                 &lOffer_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
            "CMDC_HEP_API_Create_Object: CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT FAIL "));
            break;
        }
        (void)snprintf((char *)offer_id, (size_t)HEP_OFFER_ID_MAX_SIZE, "%lu", param->offer_id);
        retStatus = CasmCreateSystemString(offer_id, (UBYTE)strlen((const BYTE*)offer_id), &sys_str_handle);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
                         "OFFER ID CreateSystemString FAIL = %u", retStatus));
            break;
        }
        hepc_status = CMDC_HEP_API_Set_String(lOffer_handle,
                                              CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                              1,
                                              &sys_str_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
            "CMDC_HEP_API_Set_String: CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID FAIL "));
            break;
        }
        /*lint +e717*/
        /* Destroy the system string if created before reuse, to avoid memleaks*/
        if (sys_str_handle != NULL)
        {
            if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle))
            {
                retStatus = GCA_ACTION_FAILED;
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams",
                          "SYSTEMSTRING_Destroy failed"));
                break;
            }
        }

        sys_str_handle = NULL;
        product_name = (UBYTE *)CORE_MLock((const HANDLE)param->product_name_tag);
        retStatus = CasmCreateSystemString(product_name, (UBYTE)strlen((const BYTE*)product_name), &sys_str_handle);
        CORE_MUnlock((const HANDLE)param->product_name_tag);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams",
            "PRODUCT NAME CreateSystemString FAIL = %u", retStatus));
            break;
        }
        hepc_status = CMDC_HEP_API_Create_Object(this_request->request_handle,
                                                 lObject_handle,
                                                 CMDC_HEP_API_ENCODE_PROPERTY_METADATA_OBJECT,
                                                 1,
                                                 &lMetadata_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
            "CMDC_HEP_API_Create_Object: CMDC_HEP_API_ENCODE_PROPERTY_METADATA_OBJECT FAIL "));
            break;
        }
        hepc_status = CMDC_HEP_API_Set_String(lMetadata_handle,
                                              CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_PRODUCT_NAME,
                                              1,
                                              &sys_str_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
            "CMDC_HEP_API_Set_String: CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_PRODUCT_NAME FAIL "));
            break;
        }

        product_price = (UBYTE *)CORE_MLock((const HANDLE)param->product_price_tag);
        hepc_status = CMDC_HEP_API_Set_Decimal(lObject_handle,
                                              CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_D_PRICE,
                                              1,
                                              product_price);
        CORE_MUnlock((const HANDLE)param->product_price_tag);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
            "CMDC_HEP_API_Set_Decimal: CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_D_PRICE FAIL status [%d]",retStatus));
            break;
        }
        /*lint +e717*/
        /* Destroy the system string if created before reuse, to avoid memleaks*/
        if (sys_str_handle != NULL)
        {
            if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle))
            {
                retStatus = GCA_ACTION_FAILED;
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams",
                          "SYSTEMSTRING_Destroy failed"));
                break;
            }
        }
        if(param->payment_type != HEPC_PAYMENT_TYPE_INVALID)/*Check if the payment type is valid then only create the objects*/
        {
            sys_str_handle = NULL;
            (void)snprintf((char *)payment_type, (size_t)HEP_PAYMENT_TYPE_MAX_SIZE, "%lu", param->payment_type);
            retStatus = CasmCreateSystemString(payment_type, (UBYTE)strlen((const BYTE*)payment_type), &sys_str_handle);
            hepc_status = CMDC_HEP_API_Create_Object(this_request->request_handle,
                                                     lObject_handle,
                                                     CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_OBJECT,
                                                     1,
                                                     &lPaymentType_handle);
             retStatus  = ConvertHEPCtoGCAError(hepc_status);
             if (retStatus != GCA_OK)
             {
                 CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
                 "CMDC_HEP_API_Create_Object: CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_OBJECT FAIL "));
                 break;
             }
             hepc_status = CMDC_HEP_API_Set_String(lPaymentType_handle,
                                                   CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_S_PAYMENT_TYPE,
                                                   1,
                                                   &sys_str_handle);
             retStatus  = ConvertHEPCtoGCAError(hepc_status);
             if (retStatus != GCA_OK)
             {
                 CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams", 
                 "CMDC_HEP_API_Set_String: CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_S_PAYMENT_TYPE FAIL "));
                 break;
             }
            /*lint +e717*/
            /* Destroy the system string if created before reuse, to avoid memleaks*/
            if (sys_str_handle != NULL)
            {
                if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle))
                {
                    retStatus = GCA_ACTION_FAILED;
                    CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetRequestParams",
                              "SYSTEMSTRING_Destroy failed"));
                }
            }
        }
    }while (0);

    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcPurchaseREQUESTSetConfigParams
 *  Description   : Sets the configuration params to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcPurchaseREQUESTSetConfigParams(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param = {CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF, 0, NULL};

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.user_tag = this_request->user_tag;
    config_param.callback = this_request->callback;

    hepc_status = CMDC_HEP_API_Configure_Request(this_request->request_handle,
                                                 CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                                 &config_param);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_SetConfigParams", 
                  "FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcPurchaseREQUESTPerformRequest
 *  Description   : Performs the purchase request to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcPurchaseREQUESTPerformRequest(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;

    hepc_status = CMDC_HEP_API_PerformRequest(this_request->request_handle);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_REQUEST_PerformRequest", 
                  "FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : CAHepcPurchaseResponseCb
 *  Description   : Callback for the HEPC purchase request
 *
 *  Params        : [IN] response- HEPC response for purchase request
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void CAHepcPurchaseResponseCb(CMDC_HEP_API_NotifyResponse_t *response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = CaOsEventSendToCasm(CA_EV_HEP_PURCHASE_RESPONSE, response, sizeof(CMDC_HEP_API_NotifyResponse_t));
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CAHepcPurchaseResponseCb", 
            "status = %u", status));
    }
}


/******************************************************************************
 *
 *  Function Name : CAHepcViewReportResponseCb
 *  Description   : Callback for the HEPC purchase request
 *
 *  Params        : [IN] response- HEPC response for purchase request
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void CAHepcViewReportResponseCb(CMDC_HEP_API_NotifyResponse_t *response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = CaOsEventSendToCasm(CA_EV_HEP_VIEWED_RESPONSE, response, sizeof(CMDC_HEP_API_NotifyResponse_t));
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "CAHepcViewReportResponseCb",
            "status = %u", status));
    }
}



/******************************************************************************
 *
 *  Function Name : HepcRetrievePurchaseStatus
 *  Description   : Retrieves the purchase status for HEP response handle
 *
 *  Params        : [IN] current_response- HEPC response object
 *                  [OUT] response_data- purchase response
 *                  [OUT] purchaseID_tag- purchase ID tag
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void HepcRetrievePurchaseStatus(HEPC_RESPONSE_OBJECT *current_response,
                                CASM_PURCHASE_RESPONSE *response_data,
                                HANDLE *purchaseID_tag)
{
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t numResultElems = 1;

    hepc_status = CMDC_HEP_API_Get_PropertyObject(current_response->response_handle,
                                                  CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_RESPONSE_OBJECT_PURCHASE_TRANSACTION,
                                                  0,
                                                  &numResultElems,
                                                  &current_response->object_handle);
    
    if ((hepc_status == CMDC_HEP_API_STATUS_OK) && (numResultElems > 0))
    {
        HepcRetrievePurchaseStatusProperties(&(response_data->data.hep), current_response, purchaseID_tag);
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrievePurchaseStatus",
                "CMDC_HEP_API_Get_PropertyObject FAIL: num_elements: %u", numResultElems));
    }
}

/****************************************************************************
*
*  Function Name    : HepcRetrievePurchaseStatusProperties
*  Description      : Retrieving properties of status from HEPC
*  Parameters       : [IN] purchase_status- casm purchase status data
*                     [IN] current_response- HEPC response object
*                     [OUT] purchaseID_tag- purchase ID tag
*  Returns          : None
*
*****************************************************************************/
static void HepcRetrievePurchaseStatusProperties(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *purchase_status,
                                                 HEPC_RESPONSE_OBJECT *current_response,
                                                 HANDLE *purchaseID_tag)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = HepcPurchaseRESPONSEOfferID(purchase_status, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrievePurchaseStatusProperties",
                 "HepcPurchaseRESPONSEOfferID FAIL status %u", status));
    }
    status = HepcPurchaseRESPONSEPurchaseID(purchase_status, current_response, purchaseID_tag);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrievePurchaseStatusProperties",
                 "HepcPurchaseRESPONSEPurchaseID FAIL status %u", status));
    }
    status = HepcPurchaseRESPONSERentalPeriod(purchase_status, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrievePurchaseStatusProperties",
                 "HepcPurchaseRESPONSERentalPeriod FAIL status %u", status));
    }
    status = HepcPurchaseRESPONSEExpirationDate(purchase_status, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrievePurchaseStatusProperties",
                 "HepcPurchaseRESPONSEExpirationDate FAIL status %u", status));
    }
}


/****************************************************************************
*
*  Function Name    : HepcPurchaseRESPONSEExpirationDate
*  Description      : Retrieves the purchase response expiration date
*  Parameters       : [IN]data- casm purchase response data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcPurchaseRESPONSEExpirationDate(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    SYSTEMTIME_TIMEDATE systime = 0;

    hepc_api_status = CMDC_HEP_API_Create_PropertyTime(current_response->object_handle,
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_SYSTIME_EXPIRATION_DATE,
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
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcPurchaseRESPONSEExpirationDate",
                "CMDC_HEP_API_Create_PropertyTime FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}




/****************************************************************************
*
*  Function Name    : HepcPurchaseRESPONSERentalPeriod
*  Description      : Retrieves the rental period
*  Parameters       : [IN]data- casm purchase status data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcPurchaseRESPONSERentalPeriod(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    uint32_t value = 0;

    hepc_api_status = CMDC_HEP_API_Get_PropertyInt(current_response->object_handle,
                                                   CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_I_RENTAL_PERIOD,
                                                   0,
                                                   &num_req_objects,
                                                   &value);
    status = ConvertHEPCtoGCAError(hepc_api_status);
    if (hepc_api_status == CMDC_HEP_API_STATUS_OK)
    {
        data->rental_period = (ULONG)value;
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_RESPONSE_RentalPeriod",
                "CMDC_HEP_API_Get_PropertyInt FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}


/****************************************************************************
*
*  Function Name    : HepcPurchaseRESPONSEPurchaseID
*  Description      : Retrieves the purchase ID
*  Parameters       : [IN]data- casm purchase status data
*                     [IN]current_response- HEPC response object
*                     [OUT]purchaseID_tag- purchase ID tag
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcPurchaseRESPONSEPurchaseID(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data,
                                                 HEPC_RESPONSE_OBJECT *current_response,
                                                 HANDLE *purchaseID_tag)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    SYSTEMSTRING_Handle systring_handle = NULL;
    ULONG actual_len = 0;
    ULONG byte_len = 0;
    HANDLE tag = NULL;
    UBYTE *purchase_id = NULL;

    hepc_api_status = CMDC_HEP_API_Create_PropertyString(current_response->object_handle,
                                                         CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_PURCHASE_ID,
                                                         0,
                                                         &num_req_objects,
                                                         &systring_handle);
    status = ConvertHEPCtoGCAError(hepc_api_status);
    if (hepc_api_status == CMDC_HEP_API_STATUS_OK)
    {
        byte_len = CasmGetSystemStringByteLength(systring_handle);
        /* 1 byte for null terminator character */
        byte_len+=1;
        if (byte_len <= MAX_PURCHASEID_LENGTH)
        {
            memset(&g_purchase_id[0], 0x00, MAX_PURCHASEID_LENGTH);
            data->purchase_id.ptr = &g_purchase_id[0];
        }
        else
        {
            /* Allocate the CMI memory for purchase ID as length is greater than MAX_PURCHASEID_LENGTH */
            tag = CORE_MAlloc(byte_len);
            if (tag != NULL)
            {
                purchase_id = CORE_MLock((const HANDLE)tag);
                if (purchase_id != NULL)
                {
                    *purchaseID_tag = tag;
                    data->purchase_id.ptr = purchase_id;
                }
                else
                {
                    status = GCA_ACTION_FAILED;
                    CORE_MFree((const HANDLE)tag);
                    CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcPurchaseRESPONSEPurchaseID", 
                    "CORE_MFree"));
                }
            }
        }
        if (data->purchase_id.ptr != NULL)
        {
            data->purchase_id.length = (USHORT)byte_len;
            status = CasmSystemStringGetBytes(systring_handle,
                                              data->purchase_id.ptr,
                                              data->purchase_id.length,
                                              &actual_len);
            if (status == GCA_OK)
            {
                data->purchase_id.length = (USHORT)actual_len;
            }
        }
        if (purchase_id != NULL)
        {
            CORE_MUnlock((const HANDLE)tag);
        }
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(systring_handle))
        {
            status = GCA_ACTION_FAILED;
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_RESPONSE_PurchaseID",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_RESPONSE_PurchaseID",
                "CMDC_HEP_API_Create_PropertyString FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}


/****************************************************************************
*
*  Function Name    : HepcPurchaseRESPONSEOfferID
*  Description      : Retrieves the offer ID
*  Parameters       : [IN]data- casm purchase status data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcPurchaseRESPONSEOfferID(CASM_EV_PURCHASE_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    SYSTEMSTRING_Handle systring_handle = NULL;
    ULONG actual_length = 0;
    UBYTE offer_id[HEP_OFFER_ID_MAX_SIZE] = {0};

    hepc_api_status = CMDC_HEP_API_Create_PropertyString(current_response->object_handle,
                                                         CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_TRANSACTION_S_OFFER_ID, 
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
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_RESPONSE_OfferID",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_RESPONSE_OfferID",
                "CMDC_HEP_API_Create_PropertyString FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}

#ifdef HEP_BILL_ON_VIEW_USED
/******************************************************************************
 *
 *  Function Name : HepcViewREQUESTRequestor
 *  Description   : Creates the purchase request handle
 *
 *  Params        : [IN_OUT] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcViewREQUESTRequestor(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;

    hepc_status = CMDC_HEP_API_Create_RequestHandle(this_request->client_handle, &this_request->request_handle);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTRequestor",
                  "CMDC_HEP_API_Create_RequestHandle FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcViewREQUESTSetDeviceInfo
 *  Description   : Sets the device id/household id to HEPC
 *
 *  Params        : [IN] request_info- purchase request info
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcViewREQUESTSetDeviceInfo(HEPC_VIEWED_REQUEST *request_info)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_params = 0;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    HEPC_VIEWED_REQUEST *param = NULL;
    UBYTE *household_id = NULL;
    CMDC_HEP_API_DeviceInfo_t dev_info;
    UBYTE device_id[HEP_DEVICE_ID_MAX_SIZE] = {0};

    param = request_info;
    if (param->dev_id_type == HEPC_DEV_ID_TYPE_DEVICE_INFO)
    {
        /* Create the device ID system string handle */
        (void)snprintf((char *)device_id, (size_t)HEP_DEVICE_ID_MAX_SIZE, "%lu", param->dev_id.device_info);
        retStatus = CasmCreateSystemString(device_id, (UBYTE)strlen((const BYTE*)device_id), &sys_str_handle);
        dev_info.device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
        num_params = 1;
    }
    else if (param->dev_id_type == HEPC_DEV_ID_TYPE_HOUSEHOLD_ID)
    {
        /* Create the household ID system string handle */
        household_id = (UBYTE *)CORE_MLock((const HANDLE)param->dev_id.household_id);
        retStatus = CasmCreateSystemString(household_id, (UBYTE)strlen((const BYTE*)household_id), &sys_str_handle);
        CORE_MUnlock((const HANDLE)param->dev_id.household_id);
        dev_info.device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
        num_params = 1;
    }
    if (retStatus == GCA_OK)
    {
        dev_info.num_of_device_values = 1;
        dev_info.device_property_value.str_handles = &sys_str_handle;
        hepc_status = CMDC_HEP_API_SetDeviceInfo(num_params, &dev_info);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        /* Destroy the device info system string handle */
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle))
        {
            retStatus = GCA_ACTION_FAILED;
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetDeviceInfo",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetDeviceInfo",
                  "FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcViewREQUESTSetRequestParams
 *  Description   : Sets the request params to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *                : [IN] request_info- purchase request info
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcViewREQUESTSetRequestParams(HEPC_REQUEST_CLASS *this_request,
                                                         HEPC_VIEWED_REQUEST *request_info)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMSTRING_Handle sys_str_handle = NULL;
    HEPC_VIEWED_REQUEST *param = NULL;
    CMDC_HEP_API_ObjectHandle_t lroot_handle = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t lMetadata_handle = CMDC_HEP_API_INVALID_HANDLE;
    UBYTE offer_id[HEP_OFFER_ID_MAX_SIZE] = {0};
    UBYTE *asset_title = NULL;

    param = request_info;
    /*lint -e717*/
    do
    {
        (void)snprintf((char *)offer_id, (size_t)HEP_OFFER_ID_MAX_SIZE, "%lu", param->content.offer_id);
        retStatus = CasmCreateSystemString(offer_id, (UBYTE)strlen((const BYTE*)offer_id), &sys_str_handle);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetRequestParams",
                         "OFFER ID CreateSystemString FAIL = %u", retStatus));
            break;
        }

        hepc_status = CMDC_HEP_API_Create_Object(this_request->request_handle,
                                                 (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                                 CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_OBJECT,
                                                 1,
                                                 &lroot_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetRequestParams",
            "CMDC_HEP_API_Create_Object: CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_OBJECT FAIL "));
            break;
        }

        hepc_status = CMDC_HEP_API_Set_String(lroot_handle,
                                              CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                              1,
                                              &sys_str_handle);
        retStatus  = ConvertHEPCtoGCAError(hepc_status);
        if (retStatus != GCA_OK)
        {
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetRequestParams",
            "CMDC_HEP_API_Set_String: CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID FAIL "));
            break;
        }

        if (NULL != param->purchase_metadata.asset_title)
        {
            SYSTEMSTRING_Destroy(sys_str_handle);
            sys_str_handle = NULL;
            asset_title = (UBYTE *)CORE_MLock((const HANDLE)param->purchase_metadata.asset_title);
            retStatus = CasmCreateSystemString(asset_title, (UBYTE)strlen((const BYTE*)asset_title), &sys_str_handle);
            CORE_MUnlock((const HANDLE)param->purchase_metadata.asset_title);
            if (retStatus != GCA_OK)
            {
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetRequestParams",
                            "Asset title CreateSystemString FAIL = %u", retStatus));
                break;
            }
            hepc_status = CMDC_HEP_API_Create_Object(this_request->request_handle,
                    lroot_handle,
                    CMDC_HEP_API_ENCODE_PROPERTY_METADATA_OBJECT,
                    1,
                    &lMetadata_handle);
            retStatus  = ConvertHEPCtoGCAError(hepc_status);
            if (retStatus != GCA_OK)
            {
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetRequestParams", 
                            "CMDC_HEP_API_Create_Object: CMDC_HEP_API_ENCODE_PROPERTY_METADATA_OBJECT FAIL "));
                break;
            }
            hepc_status = CMDC_HEP_API_Set_String(lMetadata_handle,
                    CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_ASSET_TITLE,
                    1,
                    &sys_str_handle);
            retStatus  = ConvertHEPCtoGCAError(hepc_status);
            if (retStatus != GCA_OK)
            {
                CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetRequestParams", 
                            "CMDC_HEP_API_Set_String: CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_ASSET_TITLE FAIL "));
                break;
            }
        }

    }while (0);
    /*lint +e717*/
    /* Destroy the system string if created */
    if (sys_str_handle != NULL)
    {
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(sys_str_handle))
        {
            retStatus = GCA_ACTION_FAILED;
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetRequestParams",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcViewREQUESTSetConfigParams
 *  Description   : Sets the configuration params to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcViewREQUESTSetConfigParams(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param = {CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF, 0, NULL};

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.user_tag = this_request->user_tag;
    config_param.callback = this_request->callback;

    hepc_status = CMDC_HEP_API_Configure_Request(this_request->request_handle,
                                                 CMDC_HEP_API_REQUEST_CONFIG_PARAMS,
                                                 &config_param);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTSetConfigParams",
                  "FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcViewREQUESTPerformRequest
 *  Description   : Performs the purchase request to HEPC
 *
 *  Params        : [IN] this_request- HEP request class
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
static GCA_STATUS HepcViewREQUESTPerformRequest(HEPC_REQUEST_CLASS *this_request)
{
    GCA_STATUS retStatus = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_status = CMDC_HEP_API_STATUS_FAILED;

    hepc_status = CMDC_HEP_API_PerformRequest(this_request->request_handle);
    retStatus = ConvertHEPCtoGCAError(hepc_status);
    if (retStatus != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewREQUESTPerformRequest",
                  "FAIL status = %u", retStatus));
    }
    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcViewedEventRequest
 *  Description   : Sends the View request to HEPC
 *
 *  Params        : [IN_OUT] this_request- HEP request class
 *                : [IN] req_param- HEP View request params
 *  Changes       : None
 *  Returns       : GCA_STATUS
 *
 ******************************************************************************/
GCA_STATUS HepcViewedEventRequest(HEPC_REQUEST_CLASS *this_request, HEPC_VIEWED_REQUEST *req_param)
{
    GCA_STATUS retStatus = GCA_OK;

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcViewedEventRequest","Entry"));
    /* Initialize the request handle to invalid */
    this_request->request_handle = CA_HEPC_INVALID_HANDLE;
    /*lint -e717*/
    do
    {
        retStatus = HepcViewREQUESTRequestor(this_request);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcViewREQUESTSetDeviceInfo(req_param);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcViewREQUESTSetRequestParams(this_request, req_param);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcViewREQUESTSetConfigParams(this_request);
        if (retStatus != GCA_OK)
        {
            break;
        }
        retStatus = HepcViewREQUESTPerformRequest(this_request);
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
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewedEventRequest",
                      "CMDC_HEP_API_DestroyRequest fail"));
        }
    }
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcViewedEventRequest", "Exit status=%d", retStatus));

    return retStatus;
}

/******************************************************************************
 *
 *  Function Name : HepcViewedEventResponse
 *  Description   : Retrieves the viewed event response from HEP
 *
 *  Params        : [IN] current_response- HEPC response object
 *                  [OUT] response_data- viewed event response
 *                  [OUT] purchaseID_tag- purchase ID tag
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void HepcViewedEventResponse(HEPC_RESPONSE_OBJECT *current_response,
                                CASM_VIEW_REPORT_RESPONSE *response_data)
{
    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcViewedEventResponse","Entry"));

    /* As per the latest HEP ICD, For HEP based purchase there is no intermittent object available for viewed event response 
     *  Currently, response_handle is used inistead of object handle.
     *  The provision is given here such that in future if any intermittent object is introduced,
     *  object handle could be utilized
     */
    current_response->object_handle = current_response->response_handle;
    HepcRetrieveViewedEventResponseProperties(&(response_data->data.hep), current_response);

    CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HepcViewedEventResponse","Exit"));
}

/****************************************************************************
*
*  Function Name    : HepcRetrieveViewedEventResponseProperties
*  Description      : Retrieving properties of viewed report reponse from HEPC
*  Parameters       : [IN] purchase_status- casm viewed reponse data
*                     [IN] current_response- HEPC response object
*                     [OUT] purchaseID_tag- purchase ID tag
*  Returns          : None
*
*****************************************************************************/
static void HepcRetrieveViewedEventResponseProperties(CASM_EV_VIEWED_RESPONSE_DATA_HEP *viewed_event_response,
                                                 HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    status = HepcViewedEventRESPONSEOfferID(viewed_event_response, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrievePurchaseStatusProperties",
                 "HepcPurchaseRESPONSEOfferID FAIL  handle %u, status %u",current_response->response_handle, status));
    }
    status = HepcViewedEventRESPONSEExpirationDate(viewed_event_response, current_response);
    if (status != GCA_OK)
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcRetrievePurchaseStatusProperties",
                 "HepcPurchaseRESPONSEExpirationDate FAIL  handle %u status %u",current_response->response_handle, status));
    }
}

/****************************************************************************
*
*  Function Name    : HepcViewedEventRESPONSEOfferID
*  Description      : Retrieves the offer ID from  viewed report reponse
*  Parameters       : [IN]data- casm  viewed reponse status data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcViewedEventRESPONSEOfferID(CASM_EV_VIEWED_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    SYSTEMSTRING_Handle systring_handle = NULL;
    ULONG actual_length = 0;
    UBYTE offer_id[HEP_OFFER_ID_MAX_SIZE] = {0};

    hepc_api_status = CMDC_HEP_API_Create_PropertyString(current_response->object_handle,
                                                         CMDC_HEP_API_RESPONSE_PROPERTY_VIEWED_EVENT_RESPONSE_S_OFFER_ID, 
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
            data->msg_info.offer_id = ConvertAsciiToUnsignedint(offer_id);
        }
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(systring_handle))
        {
            status = GCA_ACTION_FAILED;
            CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewedEventRESPONSEOfferID",
                      "SYSTEMSTRING_Destroy failed"));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Hepc_Purchase_RESPONSE_OfferID",
                "CMDC_HEP_API_Create_PropertyString FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}

/****************************************************************************
*
*  Function Name    : HepcViewedEventRESPONSEExpirationDate
*  Description      : Retrieves the expiration date from viewed report reponse
*  Parameters       : [IN]data- casm viewed response data
*                     [IN]current_response- HEPC response object
*  Returns          : GCA_STATUS
*    
*****************************************************************************/
static GCA_STATUS HepcViewedEventRESPONSEExpirationDate(CASM_EV_VIEWED_RESPONSE_DATA_HEP *data, HEPC_RESPONSE_OBJECT *current_response)
{
    GCA_STATUS status = GCA_ACTION_FAILED;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
    uint32_t num_req_objects = 1;
    SYSTEMTIME_TIMEDATE systime = 0;

    hepc_api_status = CMDC_HEP_API_Create_PropertyTime(current_response->object_handle,
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_VIEWED_EVENT_RESPONSE_SYSTIME_EXPIRATION_DATE,
                                                       0,
                                                       &num_req_objects,
                                                       &systime);
    status = ConvertHEPCtoGCAError(hepc_api_status);
    if (hepc_api_status == CMDC_HEP_API_STATUS_OK)
    {
        data->msg_info.expiration_date = (ULONG)systime;
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HepcViewedEventRESPONSEExpirationDate",
                "CMDC_HEP_API_Create_PropertyTime FAIL hepc_status %u", hepc_api_status));
    }
    return status;
}

#endif/*HEP_BILL_ON_VIEW_USED*/

