/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef STANDARDMALLOC_H
#define STANDARDMALLOC_H

#include "AbrCommon.h"

#ifdef ABR_STANDARD_MALLOC

#include "MallocImpl.h"

#include <stdlib.h>

/** Implement to provide custom memory allocator. */
void *memalloc_impl(const size_t size) {
    void * ptr;

    ptr = malloc(size);

    //printf("alloc %p\n", ptr);

    return ptr;
}

/** Implement to provide custom memory free. */
void memfree_impl(void *const p) {
    //printf("free %p\n", p);
    free(p);
} // LCOV_EXCL_LINE

#endif

#endif
