/*
 * Copyright (c) NDS Limited 2006
 * 
 * PROPRIETARY & CONFIDENTIAL
 * 
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/* 
 * Written by J. Dubost 
 * March 2006
 */

#ifndef _MEMMAN_UPSETMEMORY_H
#define _MEMMAN_UPSETMEMORY_H

#include <upset/initupset.h>

extern HTTPUpsetMallocCallback_t Upset_malloc;
extern HTTPUpsetFreeCallback_t Upset_free;
extern HTTPUpsetReallocCallback_t Upset_realloc;


#undef malloc
#define malloc(size) Upset_malloc(size)

#undef realloc
#define realloc(ptr,size) Upset_realloc(ptr, size)

#undef free
#define free(ptr) Upset_free(ptr)

#endif                          /* _MEMMAN_UPSETMEMORY_H */
