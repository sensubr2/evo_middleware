/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef ASM_MEMMAN_H
#define ASM_MEMMAN_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "memman_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASM_MEMMAN_InitAsmMemoryPool(const char *configFileSectionName,
										   char * defaultPoolName,
										   uint32_t defaultPoolflags,
										   uint32_t defaultPoolSize,
										   uint32_t defaultChunkSize);
/*!<
  \Description: inits the ASM memory pool
  \Parameters:
		\-configFileSectionName - the name of the section in the config file
									 that contain the memory pool params
		\-defaultPoolName - the name of the pool in case file or section was not found.
		\-defaultPoolflags - the pool creation flags in case file or section was not found.
		\-defaultPoolSize - the size of the pool in case file or section was not found.
		\-defaultChunkSize - the chunk size of the pool in case file or section was not found.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
MEMMAN_API_MemoryPoolHandle* ASM_MEMMAN_GetAsmMemoryPoolHandle(void);
/*!<
  \Description: get the ASM memory pool handle
  \Parameters:
  \Returns: the ASM memory pool handle
\*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS ASM_MEMMAN_TermAsmMemoryPool(void);
/*!<
  \Description: term the ASM memory pool
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
SYSTEM_STATUS ASM_MEMMAN_FreeStaticP(void *ptr);
/*!<
  \Description: frees memory from ASM memman pool
  \Parameters:
		\-ptr - pointer to memory to free
  \Returns:
\*===========================================================================*/


#endif  /* ASM_MEMMAN_H */
