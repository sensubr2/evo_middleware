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
*  Task/Module Name:   ClosedCaptionDataFilter
*  File Name:                 CCS_Control.h
*  Author:                      Andy Bolt
*  Creation Date:           18 March 2005
*
*  Description:
*  Provides control functions for interacting across the CC stack and into core beyond.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.2  $$Author:   powerd  $$Date:   Sep 20 2006 10:05:40  $
*  1.0                bolta            18/03/05  First version created
*
******************************************************************************/

#ifndef CCS_CONTROL_H
#define CCS_CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionControl Closed Captions Control Functions
 * \ingroup ClosedCaptionDataFilter
 * \brief Provides control functions for interacting across the CC stack and into core beyond.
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

typedef enum CCS_CONTROL_ResetType_tag
{
    eCCS_CONTROL_RESET_COLD = 0,
    eCCS_CONTROL_RESET_WARM
} CCS_CONTROL_ResetTypeT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*-----------------------------------------------------------------*/
/**
 * Sets initialisation status of closed captions
 * @param bStatus - true means init succeeded, false means it failed
 */
void CCS_Control_SetClosedCaptionsInitStatus(BOOLEAN bStatus);

/*------------------------------------------------------------------------------*/
/**
 * Starts processing of closed captions
 */
void CCS_Control_EnableClosedCaptions(void);

/*--------------------------------------------------------------------------*/
/**
 * Stops processing of closed captions
 *
 ******************************************************************************/
void CCS_Control_DisableClosedCaptions(void);

/*-----------------------------------------------------------------------*/
/**
 * Sets fields of structure back to disabled values 
 * if bResetTransportLayer is true resets 'transport mux'
 */
void CCS_Control_ResetCCStatus(CCS_CONTROL_ResetTypeT tControlResetType, BOOLEAN bResetTransportLayer);


/*------------------------------------------------------------------------*/
/**
 * Sends an error message to service monitor
 */
void CCS_Control_SendCCErrorMessageToSVM(void);

/*--------------------------------------------------------------------------*/
/**
 * Notifies the client of the change in caption service.
 * @param tStatus              - Service status.
 * @param ubServiceId          - Service Id.
 * @param tServiceType         - Service type.
 * @return eSuccess             - Command successfully done.
*/
CCS_ReturnT CCS_Control_CaptionServiceNotification(CCS_DecoderCaptionServiceStatusT tStatus,
                                                          UBYTE                                ubServiceId,
                                                          CCS_DecoderCaptionServiceTypeT   tServiceType);

/*--------------------------------------------------------------------------*/
/**
 * Notifies the client of a decoding error.
 * @param ubServiceId          - Service Id.
 * @param tServiceType         - Service type.
 * @return eSuccess             - Command successfully done.
 */
 /* CQ 101542 - Reset is too viscious, causes CC to stop even on recoverable error */
CCS_ReturnT CCS_Control_CaptionErrorNotification(BOOLEAN bInformClient, UBYTE ubServiceId,
                                                        CCS_DecoderCaptionServiceTypeT tServiceType);

#ifdef __cplusplus
}
#endif

#endif /* CCS_CONTROL_H */

