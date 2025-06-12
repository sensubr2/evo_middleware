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

#ifndef __ABR_HTTP_CIRCULARBUFFER_MEMORYPOOL_H__
#define __ABR_HTTP_CIRCULARBUFFER_MEMORYPOOL_H__

#include "IMemoryPool.h"
#include "CircularBuffer.h"

namespace abr {
    
    /**
     * Memory pool that uses a CircularBuffer
     */
    struct CircularMemoryPool : public IMemoryPool
    {
        CircularBuffer m_pool;
        /**
         * @param memoryPoolSize Maximum size of the memory pool
         */
        CircularMemoryPool(size_t memoryPoolSize);
        
        /// @see {IMemoryPool::copyIntoPool}
        virtual IMemoryPool::Pieces copyIntoPool(unsigned char * sourceData, size_t requestSize);
        
        /// @see {IMemoryPool::copyIntoPool}
        virtual IMemoryPool::Pieces copyIntoPool(const IMemoryPool::Pieces& pieces);

        /// @see {IMemoryPool::hasRoomFor}
        virtual bool hasRoomFor(size_t requestSize);
        
        /// @see {IMemoryPool::releaseFromPool}
        virtual bool releaseFromPool(ABR_HTTP_TRANSFER_PIECE piece);
        
        /// @see {IMemoryPool::releaseFromPool}
        virtual bool releaseFromPool(IMemoryPool::Pieces& pieces);
        
        /// @see {IMemoryPool::prepareForNewDownload}
        virtual void prepareForNewDownload(size_t initialPadding);
        /// @see {IMemoryPool::finishDownload}
        virtual void finishDownload();
    };

}   // namespace abr

#endif  // __ABR_HTTP_CIRCULARBUFFER_MEMORYPOOL_H__
