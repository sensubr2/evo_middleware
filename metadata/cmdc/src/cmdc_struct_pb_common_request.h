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


#ifndef _CMDC_STRUCT_PB_COMMON_REQUEST_H
#define _CMDC_STRUCT_PB_COMMON_REQUEST_H


#if 0
void Cmdc_GetHttpRequestMethod(CMDC_API_Retrieval_Type_t requestType, Cmdc_Http_Request_Method_t *httpRequestMethod);
#endif
SYSTEM_STATUS Cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle *channels, uint32_t number_of_channels, uint8_t **string);
SYSTEM_STATUS Cmdc_AppendSysStringToUrl(SYSTEMSTRING_Handle sysStrHandle, const uint8_t *preStr, uint8_t *url);
SYSTEM_STATUS Cmdc_AppendSysLocStringToUrl(SYSTEMLOCATOR_Handle sysLocHandle,SYSTEMLOCATOR_Propid property_id,const uint8_t *preStr,uint8_t *url);
SYSTEM_STATUS Cmdc_FormClientId(SYSTEMSTRING_Handle profileId, uint8_t *clientId, uint32_t maxLength);


#endif

