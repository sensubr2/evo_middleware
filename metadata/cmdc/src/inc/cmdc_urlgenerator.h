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


#ifndef CMDC_URL_GENERATOR_H_
#define CMDC_URL_GENERATOR_H_

#define MAX_TAG_LEN                 (255)


/******************************************************************************
 *
 *  Function Name : CMDC_URLG_GenerateRequestURL
 *
 ******************************************************************************/
 /*!
   *  \brief Generates the URL by using filter and sort parameters of the request
   *          It will allocate the memory required for URL string and the client of URLG
   *          should free the memory once they are done with the URL
   *  \param[in]  cmdcReqDataInstance pointer to request data strucuture
   *  \param[inout]  requestURL pointer to a charcater pointer, in which request URL will be stored
   *
   *  \return #CMDC_API_STATUS_OK on successful execution.
   *  \return Other #CMDC_API_STATUS_FAILED value if an error occured.
   *  \return #CMDC_API_STATUS_INVALID_PARAMETER, invalid parameters
   *  \return #CMDC_API_STATUS_MEMORY_UNAVAILABLE if insufficient memory
   *
******************************************************************************/

SYSTEM_STATUS CMDC_URLG_GenerateRequestURL(const CMDC_Request_Data_Instance *cmdcReqDataInstance,
                                           uint8_t                          **requestURL);

SYSTEM_STATUS CMDC_URLG_GenerateRequestURL_test(CMDC_API_Request_Handle request_handle,
                                                uint8_t                 **pRequestURL);

SYSTEM_STATUS CMDC_URLG_FreeRequestURL_test(uint8_t                 *pRequestURL);

#endif
