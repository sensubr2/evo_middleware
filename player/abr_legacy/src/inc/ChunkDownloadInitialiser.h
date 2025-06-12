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
#ifndef CHUNKDOWNLOADINITIALISER_H
#define CHUNKDOWNLOADINITIALISER_H

#include "Chunk.h"
#include "DownloadProgress.h"


namespace legacy_abr {

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

/**
 * A derived Chunk class to pass download initialisation info to the download deliverer
 */
class ChunkDownloadInitialiser : public Chunk {
public:

    /**
     * Constructor  - calls the Chunk constructor where the chunk has no underlying TS.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] downloadProgress The DownloadProgress structure to be passed to the deliverer
     */
    ChunkDownloadInitialiser(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                             const DeliveryStatus deliveryStatus,
                             porting::auto_ptr<legacy_abr::m3u8::DownloadProgress> downloadProgress);

    /**
     * Access the download progress structure
     * @return The download progress structure
     */
    porting::auto_ptr<legacy_abr::m3u8::DownloadProgress> getDownloadProgress();
 
    /**
     * Indicates whether this chunk belongs to the first segment.
     * @return false because this is not a content chunk
     */
    virtual bool isFirstSegment() const;
    
    /**
     * Indicates whether this chunk belongs to the last segment.
     * @return false because this is not a content chunk
     */
    virtual bool isLastSegment() const;
    
    /**
     * Indicates whether the object specified is a download initialiser
     * @return true - this chunk is a download initialiser
     */
    virtual bool isDownloadInitialiser() const;

private:
    
    /// A structure containing download progress information
    porting::auto_ptr<legacy_abr::m3u8::DownloadProgress> m_downloadProgress;
};

#endif

}   // namespace abr

#endif
