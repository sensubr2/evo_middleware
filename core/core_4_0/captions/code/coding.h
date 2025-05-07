/*
Copyright (c) 2002	: NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y	 &	  C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:		Coding.h
Purpose:	This module processes the byte stream to parse caption commands 
            and data bytes. The bytes processed by this module is defined in 
            section 7 of EIA-708 document.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.1  $$Author:   powerd  $$Date:   Sep 19 2006 17:48:04  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_CODINGLAYER_H
#define CCM_CODINGLAYER_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/*==========================================================================
Header files.
=========================================================================*/

/* Implimentation Headers. */

/* Module-scope Headers. */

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

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_Open
Description:   Opens the DTVCC Coding layer.
Parameters:    None.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CodingLayer_Open(void);

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_Close
Description:   Closes the DTVCC Coding layer.
Parameters:    None.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CodingLayer_Close(void);

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_Reset
Description:   Resets the DTVCC Coding layer.
Parameters:    None.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CodingLayer_Reset(void);

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_ProcessCaptionData
Description:   Process DTVCC service block and interpret CC service commands.
               The CC data is then processed and rendered utilising client GFX functions.
Parameters:    ptCaptionDataBuffer  - Buffer containing DTVCC service blocks.
Returns:       eSuccess             - Command successfully done.
               eErrorBadParameter   - Invalid parameter detected.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CodingLayer_ProcessCaptionData(CCS_UtilitiesByteBufferDataT ptCaptionDataBuffer);

/*--------------------------------------------------------------------------
Function Name: CCM_CodingLayer_TimerExpired
Description:   When the timer expires, this function clears down internal data
Parameters:    None
Returns:       eSuccess             - Command successfully done.
               eErrorCommandNotDone - Internal error.
*/
CCS_ReturnT CCM_CodingLayer_TimerExpired(void);
/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif  /* CCM_CODINGLAYER_H */

/*==========================================================================
End of File.
=========================================================================*/

