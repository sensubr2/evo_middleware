



/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/* CORE DIAG interface file */

#ifndef COREDIAG_INTERFACES_H
#define COREDIAG_INTERFACSE_H

#include "corediag_params_api.h"
#include "panmw.h"

#define NUM_INSTANCES 1
PANMW_STAT MapCoreDiagToPanReturn(COREDIAG_API_STATUS status );

void COREDIAG_GetParamResponse(COREDIAG_API_REQ_H reqH, COREDIAG_API_ABSTRACT_DATA_STORAGE* pValue);
void COREDIAG_FailureResponse(COREDIAG_API_REQ_H reqH, COREDIAG_API_STATUS status);
void COREDIAG_SetParamResponse(COREDIAG_API_REQ_H reqH);
void COREDIAG_ActionParamResponse(COREDIAG_API_REQ_H reqH);
void COREDIAG_ListCreateResponse(COREDIAG_API_REQ_H reqH, uint32_t num);
void COREDIAG_NotifyValueChange(int param, int32_t instanceIndexes[], const COREDIAG_API_ABSTRACT_DATA_STORAGE* pNewVal);
void COREDIAG_NotifyDriverThreshholdCrossed(int param, int32_t instanceIndexes[]);
#endif
