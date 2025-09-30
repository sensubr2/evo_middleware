/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/
#ifndef _CMDC_HEP_RESPONSE_PB_H
#define _CMDC_HEP_RESPONSE_PB_H

#include <system_common.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @brief
 *  Initialize CMDC_HEP Response Manager Module
 *  This should be called when CMDC_HEP client is initialized.
 *
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_ResponseMgr_Init() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_ResponseMgr_Init() failed
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_Init(void);

/*!
 * @brief
 *  Terminate CMDC_HEP Response module
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_ResponseMgr_Terminate() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_ResponseMgr_Terminate() failed
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_Terminate(void);

/*!
 * @brief Destroys response handle
 *
 * @param[in]
 * response_handle - response handle to be destroyed
 *
 * @retval CMDC_HEP_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_Response_Destroy(CMDC_HEP_API_ObjectHandle_t response_handle);

/*!
 * @brief Destroys response handles related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose response list need to be destroyed
 *
 * @retval CMDC_HEP_API_STATUS_OK - if response is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the response is already destroyed
 *                                or if a response handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_ClientResponseList_Destroy(CMDC_HEP_API_ClientHandle_t clientHdl);



/*!
 * @brief Destroys object handle
 *
 * @param[in]
 * clientHdl - client handle to which this object is belonged
 * @param[in]
 * object_handle - object handle to be destroyed
 *
 * @retval CMDC_HEP_API_STATUS_OK - if object is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the object is already destroyed
 *                                or if a object handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_ResponseMgr_Destroy_Object(CMDC_HEP_API_ClientHandle_t clientHdl, CMDC_HEP_API_ObjectHandle_t object_handle);


SYSTEM_STATUS CMDC_HEP_HandleResponse(   CMDC_HEP_Request_Data_Instance *pReqDataInfo,
                                    uint8_t                    *buffer,
                                    CMDC_HEP_API_NotifyResponse_t *pNotifyResponse,
                                    uint32_t                   http_code);


void CMDC_HEP_Free_Error_Response(CMDC_HEP_API_ErrorResponse_t  *error_response);

SYSTEM_STATUS CMDC_HEP_ResponseMgr_GetPurchaseResponse(
                                CMDC_HEP_API_ObjectHandle_t  response_handle,
                                CMDC_HEP_API_PurchaseTransactionResponse_t     *purchase_response);

#ifdef __cplusplus
}
#endif

#endif
