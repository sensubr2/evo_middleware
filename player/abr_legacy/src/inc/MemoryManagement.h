/*
 * Copyright (c) 2012: NDS Limited 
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

#ifndef MEMORYMANAGEMENT_H
#define MEMORYMANAGEMENT_H

#include "AbrCommon.h"

namespace legacy_abr {

/**
 * The derived class is dynamically allocatable and new and delete operations 
 * for the class will be provided by this public base class.
 */
class Allocatable {
public:
    /**
     * Allocator for this class.
     * @param s The size of the allocation.
     */
    void *operator new(size_t s);

    /**
     * Deallocator for this class.
     * @param p A pointer to the parameter to free.
     */
    void operator delete(void *p);

protected:
    /**
     * A protected non-virtual destructor.
     * Caller cannot destroy object from this base class directly.
     */
    ~Allocatable() {}
};

/**
 * The derived class is not dynamically allocatable and new and delete 
 * operations for the class will be forbidden by this public base class.
 */
class NotAllocatable {
protected:
    /**
     * A protected non-virtual destructor.
     * Caller cannot destroy object from this base class directly.
     */
    ~NotAllocatable() {}

private:
    /**
     * Allocator for this class.
     * @param s The size of the allocation.
     */
    void *operator new(size_t s);

    /**
     * Deallocator for this class.
     * @param p A pointer to the parameter to free.
     */
    void operator delete(void *p);
};

}//abr

#endif
