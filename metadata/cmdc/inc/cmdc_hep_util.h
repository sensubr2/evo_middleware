/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and may not be used except
   in accordance with the terms of the licence that
   you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_UTIL_H
#define _CMDC_HEP_UTIL_H

#ifdef __cplusplus
extern "C" {
#endif


/** @brief Purchase transaction response
*/
typedef struct
{
    uint32_t                cmdc_hep_offer_id;           /*!< @brief Offer Id */
    SYSTEMLOCATOR_Handle    cmdc_hep_purchase_id;        /*!< @brief Purchase Id */
    uint32_t                cmdc_hep_rental_period;      /*!< @brief Rental Period */
}CMDC_HEP_API_PurchaseTransactionResponse_t;

/* Utility Functions based on use case */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Create the purchase request.
 * @param[in]
 *  client_handle  :Client handle received from CMDC_HEP_API_Register_Client().
 * @param[in]
 *  config_param  : Config params for the purchase request.
 * @param[in]
 *  cmdc_hep_purchase_offer_Id Purchase Offer Id.
 * @param[out]
 *  request_handle The request handle for the purchase request from CMDC_HEP.
 * @retval CMDC_HEP_API_STATUS_OK     if the request configuration is successfull. To send the request to HEP server you have to call the CMDC_HEP_API_Perform_Request().
 * @retval CMDC_HEP_API_STATUS_FAILED if CMDC_HEP_API_CreatePurchaseRequest is Failed.
 */

SYSTEM_STATUS  CMDC_HEP_API_CreatePurchaseRequest(CMDC_HEP_API_ClientHandle_t                   client_handle,
                                                  const CMDC_HEP_API_RequestConfigParams_t      *config_param,
                                                  CMDC_HEP_API_RequestHandle_t                  *request_handle,
                                                  uint32_t                                      cmdc_hep_purchase_offer_Id);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  To get the purchase response information.
 *
 * @param[in]
 * response_handle - Handle to the response given to the caller during the callback(CMDC_HEP_API_ResponseListenerCb())
 * @param[out]
 * purchase_response-  Response data for the purchase (CMDC_HEP_API_PurchaseTransactionResponse_t)
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK     if purchase information is available.
 * @retval CMDC_HEP_API_STATUS_FAILED if the handle is invalid or unavailability of purchase information  */

SYSTEM_STATUS  CMDC_HEP_API_GetPurchaseResponse(CMDC_HEP_API_ObjectHandle_t                 response_handle,
                                                CMDC_HEP_API_PurchaseTransactionResponse_t  *purchase_response);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Create the viewed event request. During CMDC_HEP_API_Perform_Request() the client will get the original server status in the callback.
 * @param[in]
 *  client_handle Client handle.
 * @param[in]
 *  config_param Config params for the viewed event request.
 * @param[in]
 *  cmdc_hep_purchase_id Purchase Id of the viewed event.
 * @param[out]
 *  request_handle The request handle from CMDC_HEP for the viewed event request.
 * @retval  CMDC_HEP_API_STATUS_OK     if configuring the request is successful.
 * @retval  CMDC_HEP_API_STATUS_FAILED if configuring is failed due to invalid/NULL values for request_handle or config_param or cmdc_hep_purchase_id.
 */
SYSTEM_STATUS  CMDC_HEP_API_CreateViewedEventRequest(CMDC_HEP_API_ClientHandle_t              client_handle,
                                                     const CMDC_HEP_API_RequestConfigParams_t *config_param,
                                                     SYSTEMLOCATOR_Handle                     cmdc_hep_purchase_id,
                                                     CMDC_HEP_API_RequestHandle_t             *request_handle);
/** @endcond */

#ifdef __cplusplus
}
#endif

#endif /* _CMDC_HEP_UTIL_H */

