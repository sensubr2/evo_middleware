/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "MallocMemoryPool.h"
#include "MallocImpl.h"
// using memcpy
#include <string.h>

using namespace abr;

MallocMemoryPool::MallocMemoryPool() {}

IMemoryPool::Pieces MallocMemoryPool::copyIntoPool(unsigned char * sourceData, size_t requestSize) {
    IMemoryPool::Pieces result;

    if(requestSize > 0) {
        unsigned char *poolData = reinterpret_cast<unsigned char*>(memalloc_impl(requestSize));
        if(poolData != NULL) {
            memcpy(poolData, sourceData, requestSize);

            ABR_HTTP_TRANSFER_PIECE piece = {poolData, requestSize};
            result.push_back(piece);
        }
    }
    return result;
}


IMemoryPool::Pieces MallocMemoryPool::copyIntoPool(const IMemoryPool::Pieces& pieces) {
    IMemoryPool::Pieces result;

    size_t totalRequestSize = 0;
    for(Pieces::const_iterator piece = pieces.begin(); piece != pieces.end(); ++piece) {
        totalRequestSize += piece->dataByteCount;
    }

    unsigned char *poolData = reinterpret_cast<unsigned char*>(memalloc_impl(totalRequestSize));
    if(poolData != NULL) {
        unsigned char* copyData = poolData;
        for(Pieces::const_iterator piece = pieces.begin(); piece != pieces.end(); ++piece) {
            if(piece->dataByteCount > 0) {
                memcpy(copyData, piece->data, piece->dataByteCount);
                copyData += piece->dataByteCount;
            }
        }

        ABR_HTTP_TRANSFER_PIECE piece = {poolData, totalRequestSize};
        result.push_back(piece);
    }
    return result;
}

bool MallocMemoryPool::hasRoomFor(size_t requestSize) {
    // optimistic pool, room for anything
    return true;
}

bool MallocMemoryPool::releaseFromPool(ABR_HTTP_TRANSFER_PIECE piece) {
    memfree_impl(piece.data);
    return true;
}
