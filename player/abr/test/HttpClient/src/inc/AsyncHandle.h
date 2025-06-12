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
// for memcpy
#include <string.h>

namespace abr {
namespace curl {
    
    /**
     * Filter that ensures blocks met alignment requirements
     * All pieces given for localisation/delivery are aligned to BlockAlignment byte boundary
     * First piece delivered is at least as big as FirstBlockSize
     * Make sure FirstBlockSize >= BlockAlignment
     */
    template<int FirstBlockSize, int BlockAlignment = 16>
    class PoolSizeFilter {
        /// Flag to tell if first block has been delivered
        Primitive<bool> m_initialBufferUsed;
        /// Buffer used for first block
        unsigned char m_initialBufferBackingStore[FirstBlockSize];
        /// Buffer used for extra unaligned bytes
        unsigned char m_alignmentBufferBackingStore[BlockAlignment];

        ABR_HTTP_TRANSFER_PIECE m_initialBufferPiece;
        ABR_HTTP_TRANSFER_PIECE m_alignmentBufferPiece;

        /// data waiting for getPendingPoolData call
        IMemoryPool::Pieces m_pendingPieces;
        
    public:

        PoolSizeFilter() {
            initialise();
        }
        /**
         * Resets ready for new download
         * Initial delivery will be at least FirstBlockSize big
         */
        void initialise() {
            m_initialBufferUsed = false;

            m_initialBufferPiece.data = m_initialBufferBackingStore;
            m_initialBufferPiece.dataByteCount = 0;
            m_alignmentBufferPiece.data = m_alignmentBufferBackingStore;
            m_alignmentBufferPiece.dataByteCount = 0;

#ifdef ABR_DEBUG_BUILD
            memset(m_initialBufferBackingStore, 0xDF, FirstBlockSize);
            memset(m_alignmentBufferBackingStore, 0xDF, BlockAlignment);
#endif
        }
        
        /**
         * @returns Number of bytes stored and awaiting delivery
         */
        size_t storedBytes() const { return m_initialBufferPiece.dataByteCount + m_alignmentBufferPiece.dataByteCount; }

        /**
         * @returns true if there is data stored in this filter waiting for delivery
         */
        bool hasPendingData() const {
            return storedBytes() > 0;
        }
        
        /**
         * @returns last data stored in pool
         */
        IMemoryPool::Pieces getPendingPoolData() {
            IMemoryPool::Pieces pendingPieces = m_pendingPieces;
            m_pendingPieces.clear();
            return pendingPieces;
        }
                
        /**
         * Takes data from 1 or 2 blocks and moves it to alignment buffer, leaving blocks aligned to byte boundary
         * @param piece1 First half of data
         * @param piece2 Second half of data
         * @param alignmentBuffer Buffer to store unaligned remainder
         * @returns remaining aligned data size
         */
        size_t applyAlignment(ABR_HTTP_TRANSFER_PIECE &piece1, ABR_HTTP_TRANSFER_PIECE &piece2, ABR_HTTP_TRANSFER_PIECE& alignmentBuffer) {
            // try using the data
            const size_t totalDataByteCount = piece1.dataByteCount + piece2.dataByteCount;
            size_t alignment = totalDataByteCount % BlockAlignment;

            if(alignment != 0) {
                // move last N bytes from end of pieces to alignment buffer
                alignmentBuffer.dataByteCount = alignment;
                while(alignment > 0 && piece2.dataByteCount > 0) {
                    alignmentBuffer.data[alignment - 1] = piece2.data[piece2.dataByteCount - 1];
                    piece2.dataByteCount -= 1;
                    alignment -= 1;
                }
                while(alignment > 0 && piece1.dataByteCount > 0) {
                    alignmentBuffer.data[alignment - 1] = piece1.data[piece1.dataByteCount - 1];
                    piece1.dataByteCount -= 1;
                    alignment -= 1;
                }
            } else {
                // aligned
            }
            return piece1.dataByteCount + piece2.dataByteCount;
        }
        
        /**
         * Accumulates data for first delivery,
         * rounds delivery down to alignment size, storing extra unaligned bytes
         * Copies data into Memory Pool, allocation errors roll back this functions changes, call can be retried with same piece later
         *
         * @param piece New data to store and align
         * @param pool Memory pool to store data in for delivery
         * @returns true if there was a pool allocation error
         */
        bool addData(ABR_HTTP_TRANSFER_PIECE piece, abr::porting::shared_ptr<IMemoryPool> &pool) {
            bool poolAllocationFailed = false;
            if(pool->hasRoomFor(m_initialBufferPiece.dataByteCount + piece.dataByteCount + m_alignmentBufferPiece.dataByteCount)) {
                // pool claims this data will fit, should not expect allocation failures here

                if(!m_initialBufferUsed) {
                    // store data in m_initialBufferPiece, waiting for FirstBlockSize to be received
                    size_t remainingSpace = FirstBlockSize - m_initialBufferPiece.dataByteCount;
                    size_t copyFromPiece = porting::min(remainingSpace, piece.dataByteCount);
                    ABR_HTTP_TRANSFER_PIECE localInitialBuffer = m_initialBufferPiece;
                    ABR_HTTP_TRANSFER_PIECE localPiece = piece;
                    ABR_HTTP_TRANSFER_PIECE localAlignmentBuffer = m_alignmentBufferPiece;
                    memcpy(&localInitialBuffer.data[localInitialBuffer.dataByteCount], localPiece.data, copyFromPiece);
                    localInitialBuffer.dataByteCount += copyFromPiece;
                    localPiece.data += copyFromPiece;
                    localPiece.dataByteCount -= copyFromPiece;

                    if(localInitialBuffer.dataByteCount == FirstBlockSize) {

                        if(applyAlignment(localInitialBuffer, localPiece, localAlignmentBuffer) != 0) {
                            // some aligned data remains to be delivered
                            IMemoryPool::Pieces tempData;
                            tempData.push_back(localInitialBuffer);
                            tempData.push_back(localPiece);
                            IMemoryPool::Pieces poolData = pool->copyIntoPool(tempData);
                            if(!poolData.empty()) {
                                // allocation succeeded, commit
                                m_initialBufferUsed = true;
                                m_initialBufferPiece.dataByteCount = 0;
                                m_alignmentBufferPiece = localAlignmentBuffer;
                                m_pendingPieces = poolData;
                            } else {
                                // allocation failed, rollback
                                // same input piece can be used again
                                poolAllocationFailed = true;
                            }
                        } else {
                            // should never get here, since FirstBlockSize > BlockAlignment
                            assert(FirstBlockSize > BlockAlignment);
                            assert(false);
                        }
                    } else {
                        // store updated buffer
                        m_initialBufferPiece = localInitialBuffer;
                        // add more data and we might have enough for delivery
                    }
                } else {
                    // already done first block, just align
                    ABR_HTTP_TRANSFER_PIECE localAlignmentBuffer = m_alignmentBufferPiece;
                    ABR_HTTP_TRANSFER_PIECE localPiece = piece;
                    // have old alignment remainder and new alignment data, need extra temporary buffer
                    unsigned char alignmentBufferTempStore[BlockAlignment];
                    ABR_HTTP_TRANSFER_PIECE tempAlignmentBuffer = { alignmentBufferTempStore, 0 };

                    if(applyAlignment(localAlignmentBuffer, localPiece, tempAlignmentBuffer) != 0) {
                        // some aligned data remains to be delivered
                        IMemoryPool::Pieces tempData;
                        tempData.push_back(localAlignmentBuffer);
                        tempData.push_back(localPiece);
                        IMemoryPool::Pieces poolData = pool->copyIntoPool(tempData);
                        if(!poolData.empty()) {
                            // allocation succeeded, commit
                            // save new alignment data
                            memcpy(m_alignmentBufferPiece.data, tempAlignmentBuffer.data, BlockAlignment);
                            m_alignmentBufferPiece.dataByteCount = tempAlignmentBuffer.dataByteCount;
                            m_pendingPieces = poolData;
                        } else {
                            // allocation failed, rollback
                            // same input piece can be used again
                            poolAllocationFailed = true;
                        }
                    } else {
                        // nothing to allocate, commit
                        // save new alignment data
                        memcpy(m_alignmentBufferPiece.data, tempAlignmentBuffer.data, BlockAlignment);
                        m_alignmentBufferPiece.dataByteCount = tempAlignmentBuffer.dataByteCount;
                    }
                }
            } else {
                // pool says there is not enough room for this much data
                // even if we store the data internally, when the transfer completes we will be unable to store the data
                poolAllocationFailed = true;
            }
            return poolAllocationFailed;
        }

        /**
         * When download finishes, provides last pieces of unaligned data
         *
         * @param pool Memory pool to store data in for delivery
         * @returns last pieces of data
         */
        IMemoryPool::Pieces finalise(abr::porting::shared_ptr<IMemoryPool> &pool) {
            IMemoryPool::Pieces tempData;
            // might not have reached minimum size yet
            tempData.push_back(m_initialBufferPiece);
            // last unaligned data
            tempData.push_back(m_alignmentBufferPiece);
            IMemoryPool::Pieces poolData = pool->copyIntoPool(tempData);
            if(!poolData.empty()) {
                // allocation succeeded, commit
                // reset to original state
                initialise();
            }
            return poolData;
        }
    };

    /**
     * Simple filter that does not apply any alignment to blocks
     * Block size from Curl is block size for localisation/delivery
     */
    class NullFilter
    {
        IMemoryPool::Pieces m_pendingPieces;

    public:

        void initialise() {}
        
        size_t storedBytes() const { return 0; }

        bool hasPendingData() const {
            return false;
        }

        bool addData(ABR_HTTP_TRANSFER_PIECE piece, abr::porting::shared_ptr<IMemoryPool> &pool) {
            m_pendingPieces = pool->copyIntoPool(piece.data, piece.dataByteCount);
            return m_pendingPieces.empty();
        }

        IMemoryPool::Pieces getPendingPoolData() {
            IMemoryPool::Pieces pendingPieces = m_pendingPieces;
            m_pendingPieces.clear();
            return pendingPieces;
        }

        IMemoryPool::Pieces finalise(abr::porting::shared_ptr<IMemoryPool> &pool) {
            return IMemoryPool::Pieces();
        }
    };

#define USE_ALIGNED_POOL
#ifdef USE_ALIGNED_POOL
    typedef PoolSizeFilter<188*16, 188*4> PoolFilter;
#else
    typedef NullFilter PoolFilter;
#endif

/**
 * A structure to contain download information (for async downloads)
 */
struct AsyncHandle : public InternalHandle {
    /// constant that identifies this is an AsyncHandle when accessed through the base class
    static const INTERNAL_HANDLE_TYPE RequiredType = ASYNC_PRIVATE_HANDLE;
    /// Flag that is true when we stop a transfer due to memory restrictions, unset once some data is freed
    Primitive<bool, false> m_outOfMemory;
    Primitive<bool, false> m_wasCancelled;
    Primitive<size_t> m_targetChunkSize;
    
    /// Memory storage to use for downloads
    abr::porting::shared_ptr<IMemoryPool> m_memoryPool;
    OBJECT_TYPE m_activePool;

    ABR_HTTP_REQUEST_CONTEXT m_context;
    
    Primitive<size_t> m_initialPadding;
    
    // Constructor
    AsyncHandle(abr::porting::shared_ptr<IMemoryPool>& pool);
    ~AsyncHandle();

    /**
     * Called to free data from the given pool
     * @param[in] type Pool to free from
     * @param[in] objectData Piece(s) of data to free
     * @param[in] notify Flag to request callback to Host for this free request (AbrAsyncObjectDataFreed)
     * @returns true if data was freed
     */
    bool freeData(const OBJECT_TYPE type, porting::vector<ABR_HTTP_TRANSFER_PIECE> &objectData, bool notify);
    /**
     * Called to clean up pool after transfer ends
     */
    ABR_HTTP_REQUEST_CONTEXT finishDownload();

    /// @see {InternalHandle::headersComplete}
    virtual bool headersComplete(long statusCode);
    virtual bool headersCompleteLocked(abr::porting::mutex::scoped_lock &lock, long statusCode);
    
    /// @see {InternalHandle::startingDataTransfer}
    virtual void startingDataTransfer();

    /// @see {InternalHandle::dataReceived}
    virtual size_t dataReceived(ABR_HTTP_TRANSFER_PIECE piece);
        
    /// @see {InternalHandle::transferComplete}
    virtual void transferComplete(CURLcode status);
    
    /// @see {InternalHandle::transferContinuing}
    virtual bool transferContinuing(); // after pause

    /// Triggers call to AbrAsyncHttpDataReceived
    void transferReportProgress();

    bool wasCancelled(ABR_HTTP_REQUEST_CONTEXT& context);
protected:
    virtual void selfDestruct() { delete this; }

    /// Allocates blocks in pool, ensuring minimum alignment guarentees are met
    PoolFilter m_poolAligner;
};

}   // namespace curl
}   // namespace abr

#endif  // __HTTP_ASYNC_HANDLE_H__
