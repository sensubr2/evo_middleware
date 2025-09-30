/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Common internal interfaces in the Campaign Manager component
\*****************************************************************************/

#ifndef _CAMPMAN_INGESTION_H_
#define _CAMPMAN_INGESTION_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "system_common.h"
#include "systemtime.h"

/* project include files */
#include "carman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief .
    @param[in] collections_set		
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ING_ProcessStart(CARMAN_DESCRIPTOR_HANDLE collections_set);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ING_ProcessNextCollection(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ING_ProcessComplete(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ING_ProcessRestart(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ING_ProcessCanceled(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ING_ProcessAbort(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .Retreive the second pass flag status
    @return true if secondpass flag true, false otherwise
*/
bool GetQMTSecondPassFlagStatus(void);
/*===========================================================================*/

#endif /*_CAMPMAN_INGESTION_H_*/

