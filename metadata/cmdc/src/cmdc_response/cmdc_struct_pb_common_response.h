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


#ifndef _CMDC_STRUCT_PB_COMMON_RESPONSE_H
#define _CMDC_STRUCT_PB_COMMON_RESPONSE_H

SYSTEM_STATUS decode_Error_object(const void *object, CMDC_API_Error_Response_t *errorResponse, SYSTEMLANG_ISO639 lang);
SYSTEM_STATUS Cmdc_GetDvbTripletFromString(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid);
SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbTriplet(uint16_t onid, uint16_t tsid, uint16_t sid, SYSTEMLOCATOR_Handle *hdl);
SYSTEM_STATUS Cmdc_GetDvbQuadrupletFromString(const uint8_t *string, uint16_t *onid, uint16_t *tsid, uint16_t *sid, uint16_t *evtid);
SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_Type locatorType, uint16_t onid, uint16_t tsid, uint16_t sid, uint16_t evtid, SYSTEMLOCATOR_Handle *hdl);
void Free_Error_Response(const CMDC_API_Error_Response_t *error_response);

SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbTripletString(const uint8_t *string, SYSTEMLOCATOR_Handle *hdl);
SYSTEM_STATUS Cmdc_CreateSysLocHdlFromDvbQuadrupletString(const uint8_t *string, SYSTEMLOCATOR_Handle *hdl);
#endif

