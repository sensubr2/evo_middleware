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

#ifndef __ABR_HTTP_IMEMORYPOOL_H__
#define __ABR_HTTP_IMEMORYPOOL_H__

#include "HttpTypesAsync.h"
#include "PortableObjects.h"

namespace abr {

/// Common interface for memory allocations used by async HttpClient
struct IMemoryPool : porting::noncopyable {
protected:
    IMemoryPool() {}
public:
    virtual ~IMemoryPool() {}

    typedef porting::vector<ABR_HTTP_TRANSFER_PIECE> Pieces;

    /**
     * Copies data from curl buffer into memory pool
     * @param sourceData Data from Http response
     * @param requestSize Length of data
     * @returns vector of ABR_HTTP_TRANSFER_PIECE structures, one per contiguous allocation
     */
    virtual Pieces copyIntoPool(unsigned char * sourceData, size_t requestSize) = 0;
    /**
     * Copies multiple pieces of data from curl buffer into memory pool
     * If pool can implement this more efficently than repeatedly calling copyIntoPool(sourceData, requestSize) it can override this function
     * Ideally, copies multiple pieces into a single pool-allocated piece
     * @param pieces One or more ABR_HTTP_TRANSFER_PIECE structures
     * @returns vector of ABR_HTTP_TRANSFER_PIECE structures, one per contiguous allocation
     */
    virtual Pieces copyIntoPool(const Pieces& pieces) {
        Pieces output;
        for(Pieces::const_iterator p = pieces.begin(); p != pieces.end(); ++p) {
            if(p->dataByteCount > 0) {
                Pieces intermediate = copyIntoPool(p->data, p->dataByteCount);
                if(intermediate.empty()) {
                    // allocation failure, clean up everything added in this call so far
                    for(Pieces::reverse_iterator q = output.rbegin(); q != output.rend(); ++q) {
                        releaseFromPool(*q);
                    }
                    output.clear();
                    break;
                } else {
                    for(Pieces::iterator q = intermediate.begin(); q != intermediate.end(); ++q) {
                        output.push_back(*q);
                    }
                }
            }
        }
        return output;
    }
    /**
     * Check if copyIntoPool will succeed or more memory is needed
     * @param requestSize Number of bytes that could be allocated
     * @returns false if copyIntoPool is likely to fail due to memory limits
     */
    virtual bool hasRoomFor(size_t requestSize) = 0;
    /**
     * Frees one ABR_HTTP_TRANSFER_PIECE structure from pool
     * @param piece One ABR_HTTP_TRANSFER_PIECE structure
     * @returns false if an error was detected
     */
    virtual bool releaseFromPool(ABR_HTTP_TRANSFER_PIECE piece) = 0;
    /**
     * Frees one or more ABR_HTTP_TRANSFER_PIECE structures from pool
     * If pool can implement this more efficently than repeatedly calling releaseFromPool(ABR_HTTP_TRANSFER_PIECE) it can override this function
     * @param pieces One or more ABR_HTTP_TRANSFER_PIECE structures
     * @returns false if an error was detected
     */
    virtual bool releaseFromPool(Pieces& pieces) {
        bool allOk = true;
        for(Pieces::iterator p = pieces.begin(); p != pieces.end(); ++p) {
            allOk &= releaseFromPool(*p);
        }
        pieces.clear();
        return allOk;
    }

    /**
     * Called to indicate a new download is starting
     * @param initialPadding Amount of padding added to the front of the download, that should not be used for alignment
     */
    virtual void prepareForNewDownload(size_t initialPadding) {}
    /// Called to indicate a download has completed
    virtual void finishDownload() {}
};

}   // namespace abr

#endif  // __ABR_HTTP_IMEMORYPOOL_H__
