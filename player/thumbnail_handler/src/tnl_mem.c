/*
  Copyright (c) NDS Limited 2010

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/*
 * implements memory allocation routines used by AVCU component,
 * for fusion product
 */

#include <string.h>
#include <stdlib.h>
#include <malloc.h>

#include "system_common.h"
#include "tnl_common.h"

#define TNL_MEMALIGN_BYTES      (uint32_t)((uint32_t) 1U << 2U) /* Will result in 4 byte alignment */


/*===========================================================================*/
SYSTEM_STATUS TNL_MEM_Init(void)
{
	/*
	  No pool creation in MOR project, just using xmalloc routines
	*/
	return TNL_API_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS TNL_MEM_Term(void)
{
	/*
	  No pool termination in MOR project, just using xmalloc routines
	*/
	return TNL_API_STATUS_OK;
}

/*===========================================================================*/
void* TNL_MEM_mallocAligned(unsigned int    size, unsigned int alignment)
{
    return memalign(  alignment, size);
}

/*===========================================================================*/
void* TNL_MEM_malloc(unsigned int	size)
{
	return malloc(size);
}

/*===========================================================================*/
void TNL_MEM_free(void *ptr)
{
	free(ptr);
	return;
}

/*===========================================================================*/
void* TNL_MEM_realloc(void *ptr, unsigned int	size)
{
	return realloc(ptr, size);
}

