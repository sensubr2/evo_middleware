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

#ifndef __ABR_HTTP_MALLOC_MEMORYPOOL_H__
#define __ABR_HTTP_MALLOC_MEMORYPOOL_H__

#include "IMemoryPool.h"

namespace abr {

    /**
     * Memory pool that uses malloc for each allocation (not really a pool)
     */
    struct MallocMemoryPool : public IMemoryPool
    {
        // Pool constructor (no limit to pool size)
        MallocMemoryPool();

        /// @see {IMemoryPool::copyIntoPool}
        virtual IMemoryPool::Pieces copyIntoPool(unsigned char * sourceData, size_t requestSize);
        
        /// @see {IMemoryPool::copyIntoPool}
        virtual IMemoryPool::Pieces copyIntoPool(const IMemoryPool::Pieces& pieces);
        
        /// @see {IMemoryPool::hasRoomFor}
        virtual bool hasRoomFor(size_t requestSize);

        /// @see {IMemoryPool::releaseFromPool}
        virtual bool releaseFromPool(ABR_HTTP_TRANSFER_PIECE piece);
    };

}   // namespace abr

#endif  // __ABR_HTTP_MALLOC_MEMORYPOOL_H__
