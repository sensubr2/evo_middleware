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
*  File Name:                 CCM_Packet.c
*  Author:                      Andy Bolt
*  Creation Date:           18 March 2005
*
*  Description:
* To decode the 708 closed caption triplets, and strip out packet headers passing on
* service packets to next layer.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.7  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:16  $
*  1.0                bolta            18/03/05  First version created
*
******************************************************************************/

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionDebug Closed Caption Debug
 * \ingroup ClosedCaptionStack
 * \brief Debug functions for closed caption stack
 */
 
/*=========================================================================
Header files.
=========================================================================*/

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "cctypes.h"
#include "ccdebug.h"

/*==========================================================================
File scope constant definitions.
=========================================================================*/ 

/*==========================================================================
File scope macros.
=========================================================================*/

/*=========================================================================
Private (i.e. file scope) structures/unions & typedef's.
NB. All structures/unions must be typedef'd.
=========================================================================*/

/*=========================================================================
File scope function prototypes.
=========================================================================*/

/*=========================================================================
Local (i.e. static ) variables.
=========================================================================*/

/*=========================================================================
Definitions of local (file scope) functions.
=========================================================================*/

/*=========================================================================
Definitions of external linkage (i.e. public) functions.
=========================================================================*/
#ifdef CC_DEBUG
BOOLEAN g_cc_debug_enabled     = TRUE; /* Trace logs enable/disable */
#endif

#ifdef CC_MEM_DEBUG
BOOLEAN g_cc_mem_debug_enabled = TRUE; /* Trace logs enable/disable */
#endif

#ifdef CC_GFX_DEBUG
BOOLEAN g_cc_gfx_debug_enabled = TRUE; /* Trace logs enable/disable */
#endif

#if CCIF_DEBUG
BOOLEAN g_ccif_debug_enabled   = TRUE; /* Trace logs enable/disable */
#endif

