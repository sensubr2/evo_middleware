/*****************************************************************************\
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose: Memory allocator from a fixed buffer
The memory pool is provided by the configurator.
The allocator is _NOT_ thread safe.

The allocator only allocates memory and allocated memory cannot be released.

\*****************************************************************************/

#ifndef _RCM_MEM_ALLOCATOR_H_
#define _RCM_MEM_ALLOCATOR_H_

/*****************************************************************************\
\Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "xtvtypes.h"

/*****************************************************************************\
\Public Functions
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RCM_MEM_ALLOCATOR_Init(void);
/*!<
	\Description: Initializes the memory allocator module
	\Returns: X_OK on success, other value if error.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void* RCM_Malloc(_in_ int size);
/*!<
	\Description: Allocates aligned memory buffer with the requested size
	\Parameters:
		\- size - number of bytes to allocate
	\Returns: valid address if successful or NULL if error

	The alignment scheme of the allocator:
		The returned address will be aligned with the largest divisor between
		2, 4 and 8 or 1 if size is odd.
		Examples (for sizes in hexadecimal values) :
			0x13 - aligned to 1 (may be any value)
			0x232 - aligned to 2 (result%2 == 0)
			0x874 - aligned to 4
			0x600 - aligned to 8
		The logic behind this mechanism is that the result of sizeof operator is
		given in aligned size. In addition 8 is the largest known alignment 
		factor. In the worst case the allocator can waste 7 bytes.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void* RCM_Malloc_NoAlign(_in_ int size);
/*!<
	\Description: Allocates unaligned memory buffer with in the specified size
	\Parameters:
		\- size - number of bytes to allocate
	\Returns: valid address if successful or NULL if error
	
	This allocates memory from the pool which is not aligned and meant for
	optimizations. It may be used when the allocated buffer is not for a 
	specified data type (struct). This is typically the case when allocating
	memory for strings.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void RCM_MEM_ALLOCATOR_Dump(void);
/*!<
	\Description: Prints memory allocator information to XDEBUG
\*===========================================================================*/

#endif
