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

#ifndef __HTTP_SYNC_HANDLE_H__
#define __HTTP_SYNC_HANDLE_H__

#include "InternalHandle.h"
#include "CircularBuffer.h"
#include "Multi.h"

namespace abr {
namespace curl {
 
/**
 * A structure to contain download information (for sync downloads)
 */
struct SyncHandle : public InternalHandle {
    /// constant that identifies this is a PrivateHandle when accessed through the base class
    static const INTERNAL_HANDLE_TYPE RequiredType = SYNC_PRIVATE_HANDLE;

    abr::curl::Multi m_multi;
    Primitive<int, 0> m_timeout;
    Primitive<int, 1> m_continueDownload;
    Primitive<bool, false> m_outOfMemory;
    Primitive<bool, false> m_wasCancelled;
    
    // A circular buffer for use with calls to AbrDownloadCyclicObject
    abr::CircularBuffer m_circularBuffer;
    
    // Another one (masquerading as a contiguous buffer) for use with calls to AbrDownloadObject
    abr::CircularBuffer m_contiguousBuffer;
    
    // Constructor
    SyncHandle(unsigned int memoryPoolSize)
        : InternalHandle(RequiredType)
        , m_circularBuffer(memoryPoolSize)
        , m_contiguousBuffer(memoryPoolSize)
    {
    }
};

}   // namespace curl

}   // namespace abr

#endif  // __HTTP_SYNC_HANDLE_H__
