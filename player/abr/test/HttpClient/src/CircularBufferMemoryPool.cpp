/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "CircularBufferMemoryPool.h"

using namespace abr;

CircularMemoryPool::CircularMemoryPool(size_t memoryPoolSize)
    : m_pool(memoryPoolSize)
{
}

IMemoryPool::Pieces CircularMemoryPool::copyIntoPool(unsigned char * sourceData, size_t requestSize) {
    IMemoryPool::Pieces result;
    if(requestSize > 0) {
        if(hasRoomFor(requestSize)) {
            ABR_CIRCULAR_BUFFER_ENTRY circularBuffer;
            if(m_pool.addContentEx(reinterpret_cast<char*>(sourceData), requestSize, circularBuffer)) {
                ABR_HTTP_TRANSFER_PIECE piece = {0};
                if(circularBuffer.buff_aux_length == 0) { // not wrapped
                    piece.data = reinterpret_cast<unsigned char*>(circularBuffer.p_buff);
                    piece.dataByteCount = circularBuffer.buff_length;
                    result.push_back(piece);
                } else {
                    // buffer wrapped
                    piece.data = reinterpret_cast<unsigned char*>(circularBuffer.p_buff);
                    piece.dataByteCount = circularBuffer.buff_length;
                    result.push_back(piece);
                    piece.data = reinterpret_cast<unsigned char*>(circularBuffer.p_buff_aux);
                    piece.dataByteCount = circularBuffer.buff_aux_length;
                    result.push_back(piece);
                }
            }
        }
    }
    return result;
}

IMemoryPool::Pieces CircularMemoryPool::copyIntoPool(const IMemoryPool::Pieces& pieces) {
    IMemoryPool::Pieces result;
    size_t totalRequestSize = 0;
    for(Pieces::const_iterator piece = pieces.begin(); piece != pieces.end(); ++piece) {
        totalRequestSize += piece->dataByteCount;
    }

    if(hasRoomFor(totalRequestSize)) {
        // now we know subsequent allocations won't fail
        for(Pieces::const_iterator piece = pieces.begin(); piece != pieces.end(); ++piece) {
            if(piece->dataByteCount > 0) {
                IMemoryPool::Pieces intermediate = copyIntoPool(piece->data, piece->dataByteCount);

                if(result.empty()) {
                    result = intermediate;
                } else {
                    ABR_HTTP_TRANSFER_PIECE &backPiece = result.back();
                    if(backPiece.data + backPiece.dataByteCount == intermediate.front().data) {
                        backPiece.dataByteCount += intermediate.front().dataByteCount;
                    } else {
                        result.push_back(intermediate.front());
                    }

                    if(intermediate.size() == 2) {
                        result.push_back(intermediate.back());
                    }
                }
            }
        }
    }
    return result;
}

bool CircularMemoryPool::hasRoomFor(size_t requestSize) {
    size_t maxAllocationSize = m_pool.getMaxAllocationSize();
    return (requestSize <= maxAllocationSize);
}

bool CircularMemoryPool::releaseFromPool(ABR_HTTP_TRANSFER_PIECE piece) {
    ABR_CIRCULAR_BUFFER_ENTRY entry = {0};
    entry.p_buff = reinterpret_cast<char *>(piece.data);
    entry.buff_length = piece.dataByteCount;
    return m_pool.freeContent(entry);
}

bool CircularMemoryPool::releaseFromPool(IMemoryPool::Pieces& pieces) {
    bool allFreed = true;
    bool usingAux = false;
    const ABR_CIRCULAR_BUFFER_ENTRY empty = {0};
    ABR_CIRCULAR_BUFFER_ENTRY entry = empty;
    for(Pieces::iterator it = pieces.begin(); it != pieces.end(); ++it) {
        char * dataPtr = reinterpret_cast<char *>(it->data);
        unsigned long length = it->dataByteCount;
        // merge adjacent pieces to reduce number of calls to freeContent
        if(usingAux) {
            if(entry.p_buff_aux + entry.buff_aux_length == dataPtr) { // add on to aux buffer if adjacent
                entry.buff_aux_length += length;
            } else {
                // free what we have and start again
                allFreed &= m_pool.freeContent(entry);
                entry = empty;
                usingAux = false;
                entry.p_buff = dataPtr;
                entry.buff_length = length;
            }
        } else {
            if(entry.buff_length == 0) { // initial condition
                entry.p_buff = dataPtr;
                entry.buff_length = it->dataByteCount;
            } else {
                if(entry.p_buff + entry.buff_length == dataPtr) { // add on to buffer if adjacent
                    entry.buff_length += length;
                } else {
                    if(m_pool.getBuffer() == dataPtr) { // wrap point found
                        usingAux = true;
                        entry.p_buff_aux = dataPtr;
                        entry.buff_aux_length = length;
                    } else {
                        // free what we have and start again
                        allFreed &= m_pool.freeContent(entry);
                        entry = empty;
                        usingAux = false;
                        entry.p_buff = dataPtr;
                        entry.buff_length = length;
                    }
                }
            }
        }
    }
    if(entry.buff_length != 0) {
        allFreed &= m_pool.freeContent(entry);
        entry = empty;
        usingAux = false;
    }
    pieces.clear();
    return allFreed;
}

void CircularMemoryPool::prepareForNewDownload(size_t initialPadding) {
    m_pool.initialiseDownloadPoint(initialPadding);
}
void CircularMemoryPool::finishDownload() {
    m_pool.finaliseDownload();
}
