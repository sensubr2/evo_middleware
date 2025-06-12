/*
 * Copyright (c) 2013: NDS Limited 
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
#ifndef GUARDEDMEMORYALLOCATOR_H
#define GUARDEDMEMORYALLOCATOR_H

namespace abr {
    // Allocates a buffer that is followed by an inaccessible page after the last byte
    struct GuardedBuffer
    {
        GuardedBuffer(size_t length);
        ~GuardedBuffer();

        unsigned char* get() const { return m_buffer; }
        size_t length() const { return m_bufferLength; }
    private:
        GuardedBuffer(const GuardedBuffer&);
        GuardedBuffer& operator=(const GuardedBuffer&);

        unsigned char *m_buffer;
        size_t m_bufferLength;
        void *m_pageBuffer;
        size_t m_pageBufferLength;
    };
}; // namespace abr

#endif
