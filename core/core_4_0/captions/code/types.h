/*
Copyright (c) 2002  : NDS - News Digital Systems
---------------------------------------------------------------------------
P R O P R I E T A R Y    &    C O N F I D E N T I A L
---------------------------------------------------------------------------
The copyright of this document is vested in DigiMedia Vision Ltd. without
whose prior written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.
*/

/*
---------------------------------------------------------------------------
File:       CCM_CCTypes.h
Purpose:    Declaration of types used by the close caption.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.0  $$Author:   bolta  $$Date:   Apr 25 2005 10:46:50  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCM_CCTYPES_H
#define CCM_CCTYPES_H

/*==========================================================================
Global 'lint' directives.
*=========================================================================*/

/** \file */

/**
 * \defgroup ClosedCaptionStack Closed Caption Module
 */
/*==========================================================================
Header files.
=========================================================================*/

/* Implementation Headers. */

/* Module-scope Headers. */

/*==========================================================================
Constant definitions.
=========================================================================*/

/*==========================================================================
Public macros.
=========================================================================*/

#define CCS_RGB222(red,green,blue)         (((red)<<4) | ((green)<<2) | (blue)) /**< macro to convert R,G,B colour to UBYTE */

/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/** Closed Captions common return codes. */
typedef enum CCS_Return_tag
{
    eSuccess = 0, /**< action was successful */
    eErrorBadParameter = 1, /**< associated parameter was invalid */
    eErrorCommandNotDone = 2, /**< command was not completed */
    eErrorNoMemory = 3, /**< no memory left */
    eErrorTimeOut = 4, /**< error, timed out */
    eTranscoderSuccess = 5, /**< transcoder was successful */
    eTranscoderFail = 6 /**< transcoder failue */
} CCS_ReturnT;

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif		/* CCS_GLOBALTYPES_H */

/*==========================================================================
End of File.
=========================================================================*/

