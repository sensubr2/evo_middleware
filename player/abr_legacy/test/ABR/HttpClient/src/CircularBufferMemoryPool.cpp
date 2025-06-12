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

#include "CircularBufferMemoryPool.h"

using namespace abr;

CircularMemoryPool::CircularMemoryPool(size_t memoryPoolSize)
    : m_pool(memoryPoolSize)
{
}

IMemoryPool::Pieces CircularMemoryPool::copyIntoPool(unsigned char * sourceData, size_t requestSize) {
    IMemoryPool::Pieces result;
    size_t maxAllocationSize = m_pool.getMaxAllocationSize();
    if(requestSize <= maxAllocationSize) {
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
    return result;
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

void CircularMemoryPool::prepareForNewDownload() {
    m_pool.initialiseDownloadPoint();
}
void CircularMemoryPool::finishDownload() {
    m_pool.finaliseDownload();
}
