/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name:            A3   
*  Task/Module Name:        ClosedCaptionDataFilter
*  File Name:               datafilt.h
*  Author:                  Andy Bolt
*  Creation Date:           30th March 2005
*
*  Description:
*  Data Filter Task
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.3  $$Author:   kennedyl  $$Date:   Jul 15 2005 10:29:12  $
*
******************************************************************************/

#ifndef DATAFILT_H
#define DATAFILT_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionDataFilter Closed caption data filtering task
 * \ingroup ClosedCaptionStack
 * \brief Process user data from MPEG stream, extract required closed captions and pass to rendering task.
 */

/*=========================================================================
Header files.
=========================================================================*/

/*==========================================================================
Constant definitions.
=========================================================================*/

/*==========================================================================
Public macros.
=========================================================================*/

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*==========================================================================
Public function prototypes.
=========================================================================*/

/****************************************************************************
*
*  Function Name : CCS_VUD_Transfer
*  Description   : Transfers video user data to CC stack for filtering
*
*  Arguments In  : ptVUDBuffer     - video user data buffer
*                  ulVUDBufferSize - video user data size
*                  
*  Modifies      :
*  Returns       : eSuccess
*                  eErrorNoMemory
*    
******************************************************************************/
CCS_ReturnT CCS_VUD_Transfer(VIDEO_USER_DATA_BUFFER * ptVUDBuffer, ULONG ulVUDBufferSize);

/****************************************************************************
*
*  Function Name : DataFilter_InitialiseCCDecoder
*  Description   : Initialises the various buffers and objects needed for closed caption processing.
*
*  Arguments In  : none
*                 
*  Modifies      : none
*  Returns       : none
*    
******************************************************************************/
void DataFilter_InitialiseCCDecoder(void);

/*******************************************************************************
 *
 *  Function Name : DataFilterTask_FlagReset
 *  Description   :
 *                  CQ63617
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *    
 ******************************************************************************/
CCS_ReturnT DataFilter_SetResetFlag(void);

/*******************************************************************************
 *
 *  Function Name : DataFilter_HasResetOccured
 *  Description   :
 *                  CQ63617
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *    
 ******************************************************************************/
BOOLEAN DataFilter_HasResetOccured(void);


CCS_ReturnT DataFilter_FreeResetFlag(void);



#ifdef __cplusplus
}
#endif

#endif /* CCS_CONTROL_H */

