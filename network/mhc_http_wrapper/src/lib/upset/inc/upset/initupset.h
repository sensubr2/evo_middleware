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

#ifndef	_UPSET_INITUPSET_H
#define	_UPSET_INITUPSET_H

#include <stdint.h>
#include <sys/types.h>

typedef void *(*HTTPUpsetMallocCallback_t)(size_t size);
typedef void (*HTTPUpsetFreeCallback_t)(void *ptr);
typedef void *(*HTTPUpsetReallocCallback_t)(void *ptr, size_t size);

#ifdef __cplusplus
extern "C"
{
#endif

extern int InitHTTPUpset(HTTPUpsetMallocCallback_t mymalloc,
                         HTTPUpsetFreeCallback_t myfree,
                         HTTPUpsetReallocCallback_t myrealloc);

#ifdef __cplusplus
}
#endif

#endif                          /* !_UPSET_INITUPSET_H */
