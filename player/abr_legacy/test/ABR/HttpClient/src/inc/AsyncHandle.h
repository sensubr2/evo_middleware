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

#ifndef __HTTP_ASYNC_HANDLE_H__
#define __HTTP_ASYNC_HANDLE_H__

#include "InternalHandle.h"
#include "IMemoryPool.h"

namespace abr {
namespace curl {

/**
 * A structure to contain download information (for async downloads)
 */
struct AsyncHandle : public InternalHandle {
    /// constant that identifies this is an AsyncHandle when accessed through the base class
    static const INTERNAL_HANDLE_TYPE RequiredType = ASYNC_PRIVATE_HANDLE;

    Primitive<bool, false> m_outOfMemory;
    Primitive<bool, false> m_wasCancelled;
    Primitive<size_t> m_targetChunkSize;
    
    /// Memory storage to use for downloads
    abr::porting::shared_ptr<IMemoryPool> m_memoryPool;
    OBJECT_TYPE m_activePool;
    
    // Constructor
    AsyncHandle(abr::porting::shared_ptr<IMemoryPool>& pool);
    ~AsyncHandle();

    /**
     * Called to free data from the given pool
     * @param[in] type Pool to free from
     * @param[in] objectData Piece of data to free
     * @param[in] notify Flag to request callback to Host for this free request (AbrAsyncObjectDataFreed)
     * @returns true if data was freed
     */
    bool freeData(const OBJECT_TYPE type, ABR_HTTP_TRANSFER_PIECE *objectData, bool notify);
    /**
     * Called to clean up pool after transfer ends
     */
    void finishDownload();

    /// @see {InternalHandle::headersComplete}
    virtual bool headersComplete();
    
    /// @see {InternalHandle::dataReceived}
    virtual size_t dataReceived(ABR_HTTP_TRANSFER_PIECE piece);
        
    /// @see {InternalHandle::transferComplete}
    virtual void transferComplete(CURLcode status);
    
    /// @see {InternalHandle::transferContinuing}
    virtual bool transferContinuing(); // after pause

    /// Triggers call to AbrAsyncHttpDataReceived
    void transferReportProgress();
};

}   // namespace curl
}   // namespace abr

#endif  // __HTTP_ASYNC_HANDLE_H__
