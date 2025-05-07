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
*  Project Name             :    A3
*  Task/Module Name    :    ClosedCaptionSubtitleTask
*  File Name                  :    CCTask.h
*  Author                      :     Andy Bolt
*  Creation Date            :    1 April 2005
*
*  Description                :    Subtitle main task
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:45:08  $
*
******************************************************************************/

#ifndef CCS_TASK_INCLUDED
#define CCS_TASK_INCLUDED                 

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionMainTask
 * \ingroup ClosedCaptionStack
 * \brief Main control block for closed caption stack and processing/decoding closed caption commands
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

/*-------------------------------------------------------------------------*/
/**
 * Obtains messages using OSQPend and despatches them to the relevant service routine.
 * @param data - pointer to task data
 */
void CCSTask (void *data);

/*---------------------------------------------------------------------------*/
/**
 * Select Disable All Closed Caption Overides.
 */
CCS_ReturnT CCS_DisableOverides(void);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Window Border Style
 * @param borderStyle - border style
 */
CCS_ReturnT CCS_ConfigureBorderStyle(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Foreground Opacity
 * @param cfg_opacity Foreground Opacity
 */
CCS_ReturnT CCS_ConfigureFGOpacity(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Foreground Opacity
 * @param cfg_opacity Background Opacity
 */
CCS_ReturnT CCS_ConfigureBGOpacity(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Window Opacity
 * @param params - override params
 */
CCS_ReturnT CCS_ConfigureWindowOpacity(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Foreground Opacity
 * @param cfg_colour Foreground Colour
 */
CCS_ReturnT CCS_ConfigureFGColour(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Background Colour
 * @param cfg_col Background Colour
 */
CCS_ReturnT CCS_ConfigureBGColour(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Window Colour
 * @param params - override params
 */
CCS_ReturnT CCS_ConfigureWindowColour(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure PenSize
 * @param cfg_pen - Pen Size
 */
CCS_ReturnT CCS_ConfigurePenSize(APICC_CONFIG_PARAMS * params);

/*---------------------------------------------------------------------------*/
/**
 * Select Configure Font Style
 * @param cfg_font - Font Style
 */
CCS_ReturnT CCS_ConfigureFontStyle(APICC_CONFIG_PARAMS * params);

#endif /* not defined CCS_TASK_INCLUDED */
