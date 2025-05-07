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
File:		CCTypes.h
Purpose:	Declaration of types used by the close caption.
---------------------------------------------------------------------------
Last Modification  (Ref. PVCS for Modification History)
$Revision:   1.3  $$Author:   bolta  $$Date:   Jun 24 2005 10:06:46  $
=========================================================================*/

/*==========================================================================
Conditional compilation directives.
*=========================================================================*/

#ifndef CCTYPES_H
#define CCTYPES_H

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

/*--------------------------------------------------------------------------
System macros.
*/

/* Macro: NULL */
#ifndef NULL
#define NULL                ((void*) 0)
#endif

/**Removed Already Defined In Types.h ******
    Macro: TRUE 
#ifndef TRUE
#define TRUE                (1 == 1)
#endif

    Macro: FALSE 
#ifndef FALSE
#define FALSE               (!TRUE)
#endif
*******************************************/
/*==========================================================================
Public error codes.
=========================================================================*/

/*==========================================================================
Public structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*--------------------------------------------------------------------------
System type definitions.
*/

/* Aligned structure types. */
typedef int                 CCM_CCBoolT;
typedef int                 CCM_CCInt32T;
typedef unsigned int        CCM_CCUInt32T;
typedef int                 CCM_CCInt16T;
typedef unsigned int        CCM_CCUInt16T;
typedef int                 CCM_CCInt8T;
typedef unsigned int        CCM_CCUInt8T;

/* Packed data types */
typedef signed char         CCM_CCByteT;
typedef unsigned char       CCM_CCUByteT;
typedef short int           CCM_CCDByteT;
typedef unsigned short int  CCM_CCDUByteT;

/** Closed Captions common return codes. */
typedef enum CCS_Return_tag
{
    eSuccess = 0, /**< action was successful */
    eErrorBadParameter = 1, /**< associated parameter was invalid */
    eErrorCommandNotDone = 2, /**< command was not completed */
    eErrorNoMemory = 3, /**< no memory left */
    eErrorTimeOut = 4 /**< error, timed out */
} CCS_ReturnT;


#define MW_LOG_FATAL_ERROR      (0u) /*!< LQ-Q350 fatal error */
#define MW_LOG_ERROR          		(1u) /*!< LQ-Q350 error */
#define MW_LOG_WARNING             (2u) /*!< LQ-Q350 warning */
#define MW_LOG_CAUTION             	(3u) /*!< LQ-Q350 caution */
#define MW_LOG_NOTICE                (4u) /*!< LQ-Q350 notice */
#define MW_LOG_DEBUG            	(5u) /*!< LQ-Q350 debug */
#define MW_LOG_API              		(6u) /*!< LQ-Q350 API tracing */
#define MW_LOG_OTHER            	(7u) /*!< LQ-Q350 other log */

/*==========================================================================
Public function prototypes.
=========================================================================*/

/*==========================================================================
End of conditional compilation directive.
==========================================================================*/

#endif      /* CCM_CCTYPES_H */

/*==========================================================================
End of File.
=========================================================================*/

