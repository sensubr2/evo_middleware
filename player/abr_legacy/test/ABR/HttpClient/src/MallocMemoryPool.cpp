/*
 * Copyright (c) 2014: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#include "MallocMemoryPool.h"
#include "MallocImpl.h"
// using memcpy
#include <string.h>

using namespace abr;

MallocMemoryPool::MallocMemoryPool() {}

IMemoryPool::Pieces MallocMemoryPool::copyIntoPool(unsigned char * sourceData, size_t requestSize) {
    unsigned char *poolData = reinterpret_cast<unsigned char*>(memalloc_impl(requestSize));
    if(poolData != NULL) {
        memcpy(poolData, sourceData, requestSize);
    }

    ABR_HTTP_TRANSFER_PIECE piece = {poolData, requestSize};
    return IMemoryPool::Pieces(1, piece);
}

bool MallocMemoryPool::releaseFromPool(ABR_HTTP_TRANSFER_PIECE piece) {
    memfree_impl(piece.data);
    return true;
}
