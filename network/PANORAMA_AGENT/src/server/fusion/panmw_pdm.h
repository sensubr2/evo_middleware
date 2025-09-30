/*
Copyright (c) NDS Limited 2013

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef _PANMW_PDM_H_
#define _PANMW_PDM_H_

SYSTEM_STATUS PANMW_PDM_Init(void);
void PANMW_PDM_Term(void);

PANMW_STAT PANMW_PDM_GetParam(PANMW_REQ_H reqH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);
PANMW_STAT PANMW_PDM_GetIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances);

#endif /*_PANMW_PDM_H_*/
