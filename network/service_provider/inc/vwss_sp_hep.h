/*****************************************************************************

*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    : SP HEP
*  File Name           : vwss_sp_hep.h
*  Author              : Pravallika Choudhary T
*  Originated          : 4-FEB-2014
*
*  Description         : This file provides the interfaces to interact
*                        with the serpvice provider[hep]
*
******************************************************************************/
#ifndef __SP_HEP_H__
#define __SP_HEP_H__

/* json constants */
#define HEP_REQ_OPTIONLIST              "resolvePurchaseOptions"
#define HEP_REQ_MAKEPURCHASE            "purchaseTransaction"

/*JSON FIELD NAMES */
#define JSON_FIELD_GET_PURCHASE_OPTION_RESPONSE     "getPurchaseOptionResponse"
#define JSON_FIELD_PURCHASE_TRANSACTION_RESPONSE    "makePurchaseTransactionResponse"
#define JSON_FIELD_PURCHASE_INFO                    "purchaseInfo"
#define JSON_FIELD_CONTENT_ID                       "contentId"
#define JSON_FIELD_STATUS                           "status"
#define JSON_FIELD_PURCHASE_OPTION                  "purchaseOption"
#define JSON_FIELD_ENTITLEMENT_STATUS               "entitlementStatus"
#define JSON_FIELD_OPTION_TAG                       "optionTag"

/*Others*/
#define OPTION_SIZE         16
#define OPTION_TYPE         32
#define TAG_SIZE            16
#define ENTITLEMENT_SIZE    16

/******************************************************************************
 *  Function Name : VWSS_SP_HEP_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process HEP request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_HEP_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);

/******************************************************************************
 *  Function Name : SP_JSON_HEP_PurchaseOption
 *****************************************************************************/
 /*!
 *  \brief          An interface to form JSON response of purchse options
 *
 *  \param[IN]      event_locator,option_list,content_identifier,json_resp,err_msg
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The purchse option is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS SP_JSON_HEP_PurchaseOption(LOCATOR event_locator,
                                         PURCHASE_OPTION_LIST option_list,
                                         VWS_JSON_Context_t *json_resp,
                                         UBYTE* content_identifier,
                                         UBYTE* err_msg);

/******************************************************************************
 *  Function Name : SP_JSON_HEP_PurchaseOption
 *****************************************************************************/
 /*!
 *  \brief          An interface to form JSON response of purchse transaction status
 *
 *  \param[IN]      json_status[status of purchase transaction],json_resp,err_msg
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The purchse transaction status is available as a JSON response
 *
 *****************************************************************************/
void SP_JSON_HEP_PurchaseTransaction (SYSTEM_STATUS json_status,
                                               VWS_JSON_Context_t* json_resp,
                                               UBYTE* err_msg);

#endif /* __SP_HEP_H__ */


