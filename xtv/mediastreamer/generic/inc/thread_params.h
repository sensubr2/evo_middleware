/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Porting layer header file

  NOTE: Defines a function that resolves the piority and stack size that 
        need to be set when creating a thread via the X_NDS_OS porting 
        layer.
 
  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef MS_THREAD_PARAMS_H
#define MS_THREAD_PARAMS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_port.h" /* for MS_PORT_THREAD_TYPE enum */
#include "ms_types.h" /* for THREAD_POOL_TYPE enum */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void THREAD_PARAMS_GetThreadParams(
    MS_PORT_THREAD_TYPE  thread_type,
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t            *p_priority, 
    uintptr_t            *p_stack_size);
#else	
    int 	        *p_priority, 
    unsigned long       *p_stack_size);
#endif	
/*!<
  \Description: Gets the priority and stack size for the given thread type.
  \Parameters: 
  \- thread_type : Type of the thread (event manager, fs worker thread, etc.)
  \- p_priority : Will store the appropriate priority.
  \- p_stack_size : Will store the appropriate stack size.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void THREAD_PARAMS_GetThreadStackSize(
    MS_PORT_THREAD_TYPE  thread_type,
    unsigned long       *p_stack_size);
/*!<
  \Description: Gets the stack size for the given thread type.
  \Parameters: 
  \- thread_type : Type of the thread (event manager, fs worker thread, etc.)
  \- p_stack_size : Will store the appropriate stack size.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC void THREAD_PARAMS_GetThreadPriority(MS_PORT_THREAD_TYPE  thread_type,
#ifdef ENABLE_LP64_SUPPORT
                                                 uintptr_t        *p_priority);
#else
					     int 	        *p_priority);
#endif						 
/*!<
  \Description: Gets the priority size for the given thread type.
  \Parameters: 
  \- thread_type : Type of the thread (event manager, fs worker thread, etc.)
  \- p_priority : Will store the appropriate priority.
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC XULONG 	        THREAD_PARAMS_ResolveNumberOfThreadsInPool(THREAD_POOL_TYPE pool_id);
/*!<
  \Description: returns number of threads needed in the given pool
  \Parameters: 
  \- pool-id : Type of the thread pool
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS 	THREAD_PARAMS_GetTotalThreadMemory(void);
/*!<
  \Description: return total memory needed for all the threads MS uses
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS 	THREAD_PARAMS_LoadMaxConnectionsPerFeature(void);
/*!<
  \Description: Loads the maximum connections per feature MS supports from the CFG file
  \*===========================================================================*/

/*===========================================================================*/
PUBFUNC MS_STATUS 	THREAD_PARAMS_Init(void);
/*!<
  \Description: Initializes the thread params module
  \*===========================================================================*/

#endif /* MS_THREAD_PARAMS_H */


