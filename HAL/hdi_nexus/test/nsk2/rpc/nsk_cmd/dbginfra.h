/*****************************************************************************
*  Copyright (c) 2006  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  FUNCTIONAL MODULE   :    VERIFIER DEBUG
*  Unit type           :    INFRASTRUCTURE
*  Author              :    Julia Rabinovich
*  Creation Date       :    30/05/2010
*  Description         :    Exposes DBGINFRA module public interface. 
*  Document:           :    VERN3-DSN-ABC Verifier Debug Mechanism 
*
******************************************************************************/
#ifndef H_DBGINFRA
#define H_DBGINFRA

NDS_STATUS DBGINFRA_Init(void);
NDS_STATUS DBGINFRA_Shut(void);

#if defined(DEBUG_OUTPUT_ON) || defined(RELEASE_OUTPUT_ON)
NDS_STATUS DBGINFRA_SetFlowData(NDS_ULONG flow_id, NDS_ULONG debug_level_mask);

NDS_STATUS DBGINFRA_Enter(NDS_ULONG flow_id, NDS_ULONG level);
NDS_STATUS DBGINFRA_Exit(void);
NDS_STATUS DBGINFRA_Print(char *title,...);
NDS_STATUS DBGINFRA_PrintArray(char *title, void *buf, NDS_ULONG len);
NDS_STATUS DBGINFRA_CheckRV(NDS_ULONG flow_id, NDS_ULONG level, char *title, int rv, int expected_rv, NDS_ULONG fmt);
#endif /*defined(DEBUG_OUTPUT_ON) || defined(RELEASE_OUTPUT_ON)*/

#endif /* H_DBGINFRA*/

