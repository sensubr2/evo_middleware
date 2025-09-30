/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_API_H
#define _CMDC_HEP_API_H

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"

#include "cmdc_hep_api_common.h"
#include "cmdc_hep_device_config.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
@mainpage CMDC_HEP[Head End Purchase] ICD Main Page
@par Misc Libraries
    @ref CMDC_HEP 
*/


/**
 * @defgroup CMDC_HEP   CMDC_HEP: CMDC_HEP API Functions
 */


/**
    @addtogroup  CMDC_HEP

    @par Overview
    A library to handle Head End Purchase request and response.


    @par Usage
    Ensure that you call CMDC_HEP_API_Init() before any of the other methods in this interface.
    CMDC_HEP_API_Register_Client() needs to be called by each client to register themselves with
    CMDC_HEP client before making any CMDC_HEP request
 * @{
 */
 
#define CMDC_HEP_API_INVALID_HANDLE                             0xFFFFFFFFU  /*!< @brief Invalid Handle */

/*!
 * @brief
 * CMDC_HEP notificaiton structure- This would be filled by the CMDC_HEP client and notified to the used during the callback 
 */
typedef struct
{
    CMDC_HEP_API_RequestHandle_t    request_handle;       /*!< @brief Request handle - Unique identifier to track the request */
    CMDC_HEP_API_ObjectHandle_t     response_handle;      /*!< @brief * Response handle - Unique identifier to track the response.
                                                                            * Response handle is the list handle for the top level objects of the request type (eg., Purchase, etc.,) */
    CMDC_HEP_API_RetrievalType_t    response_type;         /*!< @brief type of CMDC_HEP Client Response Type */
    CMDC_HEP_API_UserTag_t          user_tag;             /*!< @brief Client user tag */
    SYSTEM_STATUS                   status;               /*!< @brief
                                                              status of the response
                                                              *  CMDC_HEP_API_STATUS_OK                     If response retrieval is successful
                                                              *  CMDC_HEP_API_STATUS_PARTIAL                If retrieval is partial, HEP server returns a top level error with partial response
                                                              *  CMDC_HEP_API_STATUS_TIMEOUT                If HTTP response times out
                                                              *  CMDC_HEP_API_STATUS_FAILED                 If response retrieval fails
                                                              *  CMDC_HEP_API_STATUS_INVALID_PARAMETER      If response retrieval fails due to bad requests
                                                              *  CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE     If response retrieval fails due to memory unavailability
                                                              */
    CMDC_HEP_API_ErrorResponse_t    *error_response;       /*!< @brief This is valid only when SYSTEM_STATUS returned in the response callback is CMDC_HEP_API_STATUS_FAILED or CMDC_HEP_API_STATUS_PARTIAL. 
                                                            *   The HEP server error schema will be mapped in  error_response structure */

}CMDC_HEP_API_NotifyResponse_t;

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize CMDC_HEP Client library
 *  This should be called before any call made from the CMDC_HEP client.
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_API_Init() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_API_Init() failed
 */

SYSTEM_STATUS CMDC_HEP_API_Init(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Terminate CMDC_HEP Client library
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_API_Terminate() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_API_Terminate() failed
 * @pre     CMDC_HEP_API_Init() must have been called before. 
 */

SYSTEM_STATUS CMDC_HEP_API_Terminate(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by client of CMDC_HEP to set server location
 *
 * @param[in]
 *  location Unique identifier to track the request
 * @retval  CMDC_HEP_API_STATUS_OK         CMDC_HEP_API_SetServerLocation() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED     CMDC_HEP_API_SetServerLocation() failed
 * @pre     CMDC_HEP_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_SetServerLocation(SYSTEMSTRING_Handle location);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is used to set the device config params.  
 *
 * @param[in]
 * num_config_params No of device config params.
 *
 * @param[in]
 * device_config_params It holds list of device config params.
 *
 * @retval  CMDC_HEP_API_STATUS_OK         CMDC_HEP_API_SetDeviceInfo() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED     CMDC_HEP_API_SetDeviceInfo() failed
 * @pre     CMDC_HEP_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_SetDeviceInfo(uint32_t num_config_params,
                                         CMDC_HEP_API_DeviceInfo_t *device_config_params);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is registration of client with CMDC_HEP client library. Before making any CMDC_HEP request client must register.
 *  And the registered handle should be passed to all the CMDC_HEP request creation API.
 *
 * @param[in]
 * component_name Name of the component: only used for debugging purposes
 *
 * @param[out]
 * client_handle The registered client handle will be returned from CMDC_HEP as output parameter
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK     if CMDC_HEP_API_Register_Client() is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED if CMDC_HEP_API_Register_Client() is Failed
 * @pre     CMDC_HEP_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_RegisterClient(char *component_name,
                                           CMDC_HEP_API_ClientHandle_t *client_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is unregistered the client from the CMDC_HEP client library.
 *  This will eventually release all the resources associated to the
 *  the client.
 *
 * @param[in]
 *  client_handle The registered client handle.
 *  @retval CMDC_HEP_API_STATUS_OK     if CMDC_HEP_API_UnRegisterClient is successful.
 *  @retval CMDC_HEP_API_STATUS_FAILED if CMDC_HEP_API_UnRegisterClient is Failed
  * @pre     CMDC_HEP_API_Init() & CMDC_HEP_API_Register_Client() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_UnRegisterClient(CMDC_HEP_API_ClientHandle_t client_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which CMDC_HEP client calls to indicate that the CMDC_HEP response is now available for retrieval by client
 *
 * @param[out]
 *  response A pointer to the response structure contains the response handle, usertag, status and hep error struture.
 *  CMDC_HEP Client library shall allocate & construct the structure as per the response.
 *  CMDC_HEP's client should copy the structure in its own memory based upon the response type.
 *  After the callback returns CMDC_HEP client library may deallocate the resources
 */
 
typedef void(*CMDC_HEP_API_ResponseListenerCb)(CMDC_HEP_API_NotifyResponse_t *response);
/** @endcond */


/*!
 * @brief
 * Parameters to configure the request.
 *
 */

typedef struct
{
    CMDC_HEP_API_RetrievalType_t             req_id;                      /*!< @brief As per spec: what sort of request: maps to the field set in the outgoing request from STB */
    CMDC_HEP_API_UserTag_t                   user_tag;                    /*!< @brief Client user tag */
    CMDC_HEP_API_ResponseListenerCb          callback;                    /*!< @brief Callback to invoke when the request is complete or response is received or timeout */
}CMDC_HEP_API_RequestConfigParams_t;

/** @cond PUBLIC_API */
/*!
 * @brief
 * Causes the actual request like purchase,createviewed event to be performed.
 * 1) Validate all the above parameters at each API level and here as well - if required
 * 2) Build the request string for HEP Server.
 * 3) Perform the request - which is: Send the request to HEP Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -  if perform successfull with valid request.The request will be send to the HTTP module, as it is asynchronous - there is still not sure request reached the HEP server. 
 *                                   But any notification will be via the registered callback.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request is failed, because if parameters are not good or if CMDC_HEP is sleeping
 *                                      or if a request is already going on for the same request_handle.
 * @retval CMDC_HEP_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */
 
SYSTEM_STATUS CMDC_HEP_API_PerformRequest(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Destroys a created/performed request.
 * 2) Releases all resources associated with the request_handle internally in CMDC_HEP.
 * 3) request_handle and response_handle are dependent entities.
 *   i) So, to receive the response, Client should retain the request - until it gets callback from CMDC_HEP.
 *   ii) If Caller destroys the request - before it receives callback, then CMDC_HEP will destroy - both the request and response.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */
 
SYSTEM_STATUS CMDC_HEP_API_DestroyRequest(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Destroy Response associated to the CMDC_HEP Client's response handle given to the caller
 *
 * 1) Destroying the response will clean up the response alone. It does not impact anything related to the request.
 * 2) request_handle and response_handle are dependent entities.
 *   i) So, to receive the response, Client should retain the request - until it gets callback from CMDC_HEP.
 *   ii) If caller destroys the request - before it receives callback, then CMDC_HEP will  destroy - both the request and response.
 *
 * @param[in]
 * response_handle - Handle to the response given to the caller in the CMDC_HEP_API_ResponseListenerCb()
 *
 * @retval  CMDC_HEP_API_STATUS_OK       CMDC_HEP_API_Destroy_Response() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_API_Destroy_Response() failed
 */
 
SYSTEM_STATUS CMDC_HEP_API_DestroyResponse(CMDC_HEP_API_ObjectHandle_t response_handle);
/** @endcond */

/* Utility Functions based on use case */

/** @brief Purchase transaction response 
*/
typedef struct
{
    uint32_t                cmdc_hep_offer_id;           /*!< @brief Offer Id */
    SYSTEMLOCATOR_Handle    cmdc_hep_purchase_id;        /*!< @brief Purchase Id */
    uint32_t                cmdc_hep_rental_period;      /*!< @brief Rental Period */
}CMDC_HEP_API_PurchaseTransactionResponse_t;           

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
/* @} */


#endif/* _CMDC_HEP_API_H */

