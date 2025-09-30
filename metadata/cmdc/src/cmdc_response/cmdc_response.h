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


#ifndef _CMDC_RESPONSE_H_
#define _CMDC_RESPONSE_H_

#include "cmdc_api.h"
#include "cmdc_request.h"

SYSTEM_STATUS Cmdc_HandleResponse(CMDC_API_Retrieval_Type_t     requestType,
                                  const Cmdc_Request_Params_t   *requestParams,
                                  const uint8_t                 *buffer,
                                  CMDC_API_Response_t           *response,
                                  uint32_t                      responseCode);

SYSTEM_STATUS decode_Error_object(const void *object, CMDC_API_Error_Response_t *errorResponse, SYSTEMLANG_ISO639 lang);
void decode_header(const void *object, uint32_t *total);


void CMDC_FreeResponse(CMDC_API_Response_t *cmdcResponse);
void Free_Recommended_Content_Response(const CMDC_API_Recommend_Content_Response_t *recommend_content_response);

SYSTEM_STATUS decode_Classification_Hierarchy_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);
SYSTEM_STATUS decode_Classification_Search_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);
SYSTEM_STATUS decode_Popular_Search_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t  *cmdcResponse);
SYSTEM_STATUS decode_Content_Detail_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);
SYSTEM_STATUS decode_Content_Search_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);
SYSTEM_STATUS decode_Content_List_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);
SYSTEM_STATUS decode_Content_Suggestion_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);
SYSTEM_STATUS decode_Recommendation_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t  *cmdcResponse);
SYSTEM_STATUS decode_Product_List_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t  *cmdcResponse);
SYSTEM_STATUS decode_Content_BookMark(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);
SYSTEM_STATUS decode_Product_Detail_Response(void * object, const Cmdc_Request_Params_t * requestParams, CMDC_API_Response_t * cmdcResponse);
SYSTEM_STATUS decode_Reserve_Product_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t  *cmdcResponse);
SYSTEM_STATUS decode_Facet_Object(void *object, CMDC_API_FacetValues_Per_FacetType_t *facetValuePerFacetField, SYSTEMLANG_ISO639 lang);


SYSTEM_STATUS decode_Keyword_object(void *object, CMDC_API_Contents_Per_Keyword_t *facetValuePerFacetField, SYSTEMLANG_ISO639 lang);
SYSTEM_STATUS decode_Get_Message_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse);

SYSTEM_STATUS decode_Service_List_Response(void *object,
                                           const Cmdc_Request_Params_t *requestParams,
                                           CMDC_API_Response_t *cmdcResponse);

SYSTEM_STATUS decode_Schedule_Response(void *object,
                                       const Cmdc_Request_Params_t *requestParams,
                                       CMDC_API_Response_t *cmdcResponse);

SYSTEM_STATUS decode_Time_Detail_Response(void *object,
                                          const Cmdc_Request_Params_t *requestParams,
                                          CMDC_API_Response_t *cmdcResponse);

SYSTEM_STATUS Cmdc_GetDvbTripletFromString(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid);
SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbTriplet(uint16_t onid, uint16_t tsid, uint16_t sid, SYSTEMLOCATOR_Handle *hdl);
SYSTEM_STATUS Cmdc_GetDvbQuadrupletFromString(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid, uint16_t *evtid);
SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_Type locatorType, uint16_t onid, uint16_t tsid, uint16_t sid, uint16_t evtid, SYSTEMLOCATOR_Handle *hdl);

void initErrorResponse(CMDC_API_Error_Response_t *errorResponse);

#ifdef EVOLUTION_CMCF_MUTEX_INIT_USED /*ULive01270895*/
SYSTEM_STATUS Cmdc_GetDvbQuadrupletFromStringDec(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid, uint16_t *evtid);
#endif
#endif /*_CMDC_RESPONSE_H_*/
