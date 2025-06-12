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

#ifndef TESTER_DOWNLOADHANDLES_H
#define TESTER_DOWNLOADHANDLES_H

#include "SyncHandle.h"

namespace abr {
namespace curl {
 
/**
 * Create a handle to use for download
 * @return The handle to use for download
 */
SyncHandle *handlesCreateHandle(const size_t memoryPoolSize);

 /**
 * Destroy the specified handle
 * @param h A handle we want to destroy
 */
void handlesDestroyHandle(SyncHandle *h);

/**
 * Find the handle that owns a specified circular buffer entry. Overloaded for circular buffer and char*
 * @param objectData Some object data that is owned by a circular buffer that is owned by a handle that we want to find!
 * @return The handle we want to find
 */
SyncHandle *handlesFindHandle(ABR_CIRCULAR_BUFFER_ENTRY &objectData);
SyncHandle *handlesFindHandle(char* objectData);

}   // namespace curl

}   // namespace abr

#endif  // TESTER_DOWNLOADHANDLES_H
