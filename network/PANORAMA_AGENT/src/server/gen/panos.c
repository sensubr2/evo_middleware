/*
	Copyright (c) NDS Limited 2011

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

#include "panos.h"
#include "pan_common.h"
#include "panmw.h"
#include <string.h>
#include "pan_mt.h"

#ifdef PAN_CC_SAFE_ALLOC
#define VALIDATE_ALLOC(size,ptr) if(size && !ptr){PAN_MT_Deactivate();}(void)0
#else
#define VALIDATE_ALLOC(size,ptr) (void)0
#endif

char* _PANOS_StrDup(const char* s PANOS_MEM_ARG_D)
{
	size_t len = 0u;
	char* new = NULL;

	len =  strlen (s) + 1U;
	new = (char*)_PANOS_Alloc(len PANOS_MEM_ARG_P);

	if (NULL != new)
	{
	    memcpy (new, s, len);
	}
	return new;
}

void* _PANOS_Alloc(uint32_t size PANOS_MEM_ARG_D)
{
    void* rv = _PANOS_Alloc_imp(size PANOS_MEM_ARG_P);
    VALIDATE_ALLOC(size,rv);
    return rv;
}

void* _PANOS_Realloc(void* ptr, uint32_t size PANOS_MEM_ARG_D)
{
    void* rv = _PANOS_Realloc_imp(ptr,size PANOS_MEM_ARG_P);
    VALIDATE_ALLOC(size,rv);
    return rv;
}
void* _PANOS_CAlloc(uint32_t nb, uint32_t size PANOS_MEM_ARG_D)
{
    void* rv = _PANOS_CAlloc_imp(nb,size PANOS_MEM_ARG_P);
    VALIDATE_ALLOC(nb*size,rv);
    return rv;
}

void* PANOS_AllocFuncPosix(size_t size)
{
	return PANOS_Alloc((uint32_t) size);
}

void* PANOS_ReallocFuncPosix(void* ptr, size_t size)
{
	return PANOS_Realloc(ptr, (uint32_t) size);
}

void PANOS_FreeFuncPosix(void* ptr)
{
	PANOS_VFree(ptr);
}

SYSTEM_STATUS PANOS_Free(void* ptr)
{
    SYSTEM_STATUS rv = PAN_STATUS_OK;
    if(NULL != ptr)
    {
	rv = _PANOS_Free_imp(ptr);
    }
    return rv;
}
