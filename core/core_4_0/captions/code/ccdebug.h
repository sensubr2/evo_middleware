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
*  Task/Module Name:        ClosedCaptionStack
*  File Name:               CCDebug.c
*  Author:                  Andy Bolt
*  Creation Date:           21 March 2005
*
*  Description:
*  Debug functions for Closed Caption Stack.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.9  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:16  $
*  1.0                bolta            18/03/05  First version created
*
******************************************************************************/

#ifndef CCM_DEBUG_H
#define CCM_DEBUG_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \file
 */

/**
 * \defgroup ClosedCaptionDebug Closed Caption Debug
 * \ingroup ClosedCaptionStack
 * \brief Debug functions for closed caption stack
 */

/*==========================================================================
Constant definitions.
=========================================================================*/


/*==========================================================================
Public macros.
=========================================================================*/

#ifdef CC_DEBUG

#ifdef _WIN32

#include <crtdbg.h>
#include "guiheap.h"
#define CC_DEBUG_MEMCHECK() /*{ _ASSERT(_CrtCheckMemory()); GUIFree(GUIMalloc(1)); }*/
extern void* _GUIMallocDebug(size_t len, char *file, int line);
#define GUIMalloc(size)     _GUIMallocDebug(size, __FILE__, __LINE__)

#else /* _WIN32 */

#define CC_DEBUG_MEMCHECK()

#endif /* _WIN32 */

#else /* CC_DEBUG */

#define CCM_DEBUG_PRINT(msg)
#define CC_DEBUG_MEMCHECK() 

#endif


/*==========================================================================
Public function prototypes.
=========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* CCM_DEBUG_H */


