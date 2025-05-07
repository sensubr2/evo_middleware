/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef _HNSM_SRV_TRANSFER_H_
#define _HNSM_SRV_TRANSFER_H_

#if (defined ENABLE_SYNC_AND_GO)

/**************************************************************************************
 *	 Function: HNSMS_Transfer_Initialize
 *
 *	 Description: Initialization function for Sync and go transfer Session module.
 *
 *	 Returns:
 *	   void.                      .
 *
 *	 Parameters:
 *		void.
 *
 ***************************************************************************************/
void HNSMS_Transfer_Initialize(void);

/**************************************************************************************
 *	 Function: HNSMS_Transfer_UnInitialize
 *
 *	 Description: Un Initialization function for Sync and go transfer Session module.
 *
 *	 Returns:
 *	   void.                      .
 *
 *	 Parameters:
 *		void.
 *
 ***************************************************************************************/
void  HNSMS_Transfer_UnInitialize(void);


/**************************************************************************************
 *	 Function: HNSMS_Transfer_ProcessTransferStartRequest
 *
 *	 Description: This function will START all the sessions of a particular session type
 *                
 *
 *	 Returns:
 *	   HNSM_INT_STATUS
 *
 *	 Parameters:
 *		 payload to be transfer
 *
 ***************************************************************************************/
HNSM_INT_STATUS HNSMS_Transfer_ProcessTransferStartRequest( PL_REQUEST_START_CONTENT_TRANSFER *payload);
#endif /* (ENABLE_SYNC_AND_GO) */


#endif  /*_HNSM_SRV_TRANSFER_H_*/

