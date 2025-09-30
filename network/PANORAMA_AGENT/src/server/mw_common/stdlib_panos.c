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

#include <stdlib.h>
#include "pan_common.h"

static size_t __size_with_minimum(size_t size)
{
	return ((size>=8) ? size : 8);
}
static size_t __nelems_with_minimum(size_t nelems)
{
	return ((nelems>=8) ? nelems : 8);
}


void* _PANOS_Alloc_imp(uint32_t size PANOS_MEM_ARG_D)
{
    return malloc(__size_with_minimum(size));
}

void* _PANOS_Realloc_imp(void* ptr, uint32_t size PANOS_MEM_ARG_D)
{
    return realloc(ptr,__size_with_minimum(size));
}

void* _PANOS_CAlloc_imp(uint32_t nb, uint32_t size PANOS_MEM_ARG_D)
{
    return calloc(__nelems_with_minimum(nb),__size_with_minimum(size));
}

SYSTEM_STATUS _PANOS_Free_imp(void *ptr)
{
    if(ptr){
	free(ptr);
    }
    return PAN_STATUS_OK;
}

