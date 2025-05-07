/*
    Copyright (c) CISCO Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    CISCO Limited and may not be used except in accordance with the terms
    of the license that you have entered into with CISCO Limited.
    Use of this material without an express license from CISCO Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _HNSM_SRV_BMS_H_
#define _HNSM_SRV_BMS_H_

#include "hnsm_srv_svm.h"

void HNSMS_BMS_HandleSVMEventServiceListUpdate( _HNSM_IN_ HNSMS_SVM_SERVICE_LIST_UPDATE_PAYLOAD *payload);
LONG HNSM_GetBMSInstanceID( void );
HNSM_INT_STATUS HNSMS_BMS_GetServiceListUpdate(_HNSM_IN_   const HNSM_XML_Action *action_request,
                                _HNSM_OUT_  HNSM_XML_Results *action_response,
                                _HNSM_OUT_  LONG *error_code,
                                _HNSM_OUT_  BYTE **error_text);

#endif
