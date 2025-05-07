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
*  Project Name:       A3   
*  Task/Module Name:   ClosedCaptionDataFilter
*  File Name:          service.h
*  Author:             Andy Bolt
*  Creation Date:      18 March 2005
*
*  Description:
* To decode the closed caption packets extracting the required service id
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   bolta  $$Date:   Jun 16 2005 07:27:14  $
*
******************************************************************************/

#ifndef CC_SERVICE_H
#define CC_SERVICE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionService Closed Captions Service Processing Layer
 * \ingroup ClosedCaptionDataFilter
 * \brief Processes closed captions services choosing required service id
 */

/*=========================================================================
Header files.
=========================================================================*/

/*==========================================================================
Constant definitions.
=========================================================================*/

#define CCM_SERVICE_ILLEGAL_SERVICE 0xFFFF /**< illegal service id */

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
*  Function Name : CCM_SERVICE_Reset
*  Description   : This function resets the service layer.
*
*  Arguments In  : None
*                  
*  Modifies      : Nothing
*  Returns       : Nothing
*    
******************************************************************************/
void CCM_SERVICE_Reset(void);

/****************************************************************************
*
*  Function Name : CCM_SERVICE_ProcessServicePackets
*  Description   : This function resets the service layer.
*
*  Arguments In  : ptInBuf - input buffer
*                  ulServiceA - first service to look for
*                  ulServiceB - second service to look for
*                  
*  Modifies      : ptOutBufA - output buffer for first service id
*                  ptOutBufB - output buffer for second service id
*  Returns       : eSuccess - all ok
*                  eErrorBadParameter - null pointer passed in with the args
*    
******************************************************************************/
CCS_ReturnT CCM_SERVICE_ProcessServicePackets(CCS_UtilitiesByteBufferDataT ptInBuf,
                                              ULONG ulServiceA,
                                              ULONG ulServiceB,
                                              CCS_UtilitiesByteBufferDataT ptOutBufA,
                                              CCS_UtilitiesByteBufferDataT ptOutBufB);



#ifdef __cplusplus
}
#endif

#endif /* CC_SERVICE_H */

