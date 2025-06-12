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
#include "MemoryManagement.h"

#include "MallocImpl.h"

namespace abr {

void* Allocatable::operator new(size_t s) {
    return memalloc_impl(s);
}

void Allocatable::operator delete(void *p) {
    memfree_impl(p);
}

//LCOV_EXCL_START
//This code is excluded from coverage reports as it is only here to satisfy the tool chain.
//These functions are declared private so the compiler will raise an error (by design) if someone tries to use them.
void* NotAllocatable::operator new(size_t s) {
    return memalloc_impl(s);
}

void NotAllocatable::operator delete(void *p) {
    memfree_impl(p);
}
//LCOV_EXCL_STOP

}// namespace abr // LCOV_EXCL_LINE

