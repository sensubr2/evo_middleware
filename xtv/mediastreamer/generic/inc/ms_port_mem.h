/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: MS_PORT_MEM H file.
  Defines memory management functions (malloc and free).
  The implementation of this interface is platform specific. 
  On some platforms this function can call the os malloc function (core).
  On other platforms this function may call a library function (fusion 2
  memory manager)
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: Ybarros $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#ifndef MS_PORT_MEM_H
#define MS_PORT_MEM_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
    \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC void* MS_PORT_MEM_Alloc(XULONG size);
/*!<
  \Description: allocates size bytes and returns a pointer to the allocated 
                memory. The memory is not cleared.
  \Temporal Properties: Synchronous, Long
  \Returns: a pointer to the allocated memory, or NULL if the request fails.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void MS_PORT_MEM_Free(void *ptr);
/*!<
  \Description: allocates size bytes and returns a pointer to the allocated 
                memory. The memory is not cleared.
  \Temporal Properties: Synchronous, Long
  \Returns: a pointer to the allocated memory, or NULL if the request fails.
\*===========================================================================*/

#endif /* MS_PORT_MEM_H */ 


