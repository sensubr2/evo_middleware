/*
Copyright (c) NDS Limited 2006-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "pan_common.h"
#include "memman_api.h"

extern MEMMAN_API_MemoryPoolHandle* PANORAMA_MWFPool;

void* _PANOS_Alloc_imp(uint32_t size PANOS_MEM_ARG_D)
{
#if defined MEMMAN_FORCE_ALLOC_DEBUG && defined PAN_CC_MEM_DBG && !(defined PAN_CC_MW_evo) /* TODO E temp workaround, as MEMMAN_FORCE_ALLOC_DEBUG is forced */
    return MEMMAN_API_AllocStaticPDebug(PANORAMA_MWFPool, size, (const char*)0  PANOS_MEM_ARG_P);
#else
    return MEMMAN_API_AllocStaticP(PANORAMA_MWFPool, size);
#endif
}

void* _PANOS_Realloc_imp(void* ptr, uint32_t size PANOS_MEM_ARG_D)
{
#if defined MEMMAN_FORCE_ALLOC_DEBUG && defined PAN_CC_MEM_DBG && !(defined PAN_CC_MW_evo) /* TODO E temp workaround, as MEMMAN_FORCE_ALLOC_DEBUG is forced */
    return MEMMAN_API_ReallocStaticPDebug(PANORAMA_MWFPool, ptr, size, (const char*)0 PANOS_MEM_ARG_P);
#else
    return MEMMAN_API_ReallocStaticP(PANORAMA_MWFPool, ptr, size);
#endif
}

void* _PANOS_CAlloc_imp(uint32_t nb, uint32_t size PANOS_MEM_ARG_D)
{
#if (defined MEMMAN_FORCE_ALLOC_DEBUG) && (defined PAN_CC_MEM_DBG) && !(defined PAN_CC_MW_evo) /* TODO E temp workaround, as MEMMAN_FORCE_ALLOC_DEBUG is forced */
    return MEMMAN_API_CallocStaticPDebug(PANORAMA_MWFPool, nb, size, (const char*)0 PANOS_MEM_ARG_P);
#else
    return MEMMAN_API_CallocStaticP(PANORAMA_MWFPool, nb, size);
#endif
}

SYSTEM_STATUS _PANOS_Free_imp(void *ptr)
{
    return MEMMAN_API_FreeStaticP(PANORAMA_MWFPool, ptr);
}

