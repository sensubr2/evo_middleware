/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_REQ_PERF_H
#define _CMDC_HEP_REQ_PERF_H

#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include <system_common.h>
#include <systemstring.h>
#include <systemlang.h>
#include <systemtime.h>
#include <systemlocator.h>


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
@if STANDALONE_ICD
@mainpage CMDC_HEP ICD Main Page
@par Misc Libraies
    @ref CMDC_HEP
@endif
*/


/**
 * @defgroup CMDC_HEP   CMDC_HEP: CMDC_HEP REQ_PERF Functions
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Frames the CMDC_HEP formatted URL 
 * 1) Calls CMDC_HEP_RDM_CloneRequestInfo() to fetch info associated to the request
 * 2) Generates the URL based on the info from (1)
 * 3) Updates the request info by calling CMDC_HEP_RDM_UpdateRequestInfo().
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 * @param[out]
 * request_url - CMDC_HEP formatted URL
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if generating the request URL is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if generation is failed due to non-availability of memory . */

SYSTEM_STATUS CMDC_HEP_Request_Perfomer_Frame_URL(CMDC_HEP_API_RequestHandle_t request_handle, 
                                              SYSTEMSTRING_Handle *request_url);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Passes the CMDC_HEP formatted URL to Communicator to initiate the HTTP request
 * Associates the generated HTTP session handle to the request  handle for receiving the response further.
 * Updates the request info by calling CMDC_HEP_RDM_UpdateRequestInfo().
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 * request_url - CMDC_HEP formatted URL
 *
 * @param[out]
 * httpSessionHdl -HTTP session handle associated to the request.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if generating the request URL is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if generation is failed due to non-availability of memory . */

SYSTEM_STATUS CMDC_HEP_Request_Perfomer_Send_Request(CMDC_HEP_API_RequestHandle_t request_handle, 
                                                   SYSTEMSTRING_Handle request_url,
                                                   HTTP_API_Handle_t *httpSessionHdl);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Causes tha actual request to be performed.
 * 1) CMDC_HEP-C takes all the properties associated in the CMDC_HEP_RCM_Request_Configure()
 * 2) CMDC_HEP-C gets filter and sort params associated to the request handle.
 * 3) Validate all the above parameters at each API level and here as well - if required
 * 4) Build the request string for CMDC_HEP Server using the above (1) to (3)
 * 5) Perform the request - which is: Send the request to CMDC_HEP Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is performed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request is failed, because if parameters are not good or if CMDC_HEP is sleeping
 *                                or if a request is already going on for the same request_handle.
 * @retval CMDC_HEP_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */
SYSTEM_STATUS CMDC_HEP_Request_Perfomer_Request_Perform(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Cancels a created/performed request.
 *
 * 1) Canceling the request can be done - only if 'Perform' is failed.
 * 2) After CMDC_HEP Client notified of the response, Cancelling the request does not make any sense, so Cancel will be failed.
 * 3) Cancelling the performed 'In Progress' request_handle will eventually free up the response being received / processed in the CMDC_HEP Client.
 *  So, CMDC_HEP Client will not notify (CMDC_HEP_API_ResponseListenerCb) any response, if Cancel is done.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is cancelled successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if cancellation is failed, because if the request is not yet performed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_Request_Perfomer_Request_Cancel(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */


#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_HEP_REQ_PERF_H */

