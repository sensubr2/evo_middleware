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
#ifndef CHUNKFLUSHTRIGGER_H
#define CHUNKFLUSHTRIGGER_H

#include "Chunk.h"
#include "SyncContext.h"

namespace abr {

/**
 * A derived Chunk class to pass download initialisation info to the download deliverer
 */
class ChunkFlushTrigger : public Chunk {
public:

    /**
     * Constructor  - calls the Chunk constructor where the chunk has no underlying TS.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] flushContext A flush context to notify for flush when complete.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     */
    ChunkFlushTrigger(
        porting::shared_ptr<DownloadableSegment> downloadableSegment,
        const ChunkType chunkType, 
        const SyncContext &flushContext,
        const DeliveryStatus deliveryStatus,
        const trick_mode::TrickModeConfiguration trickModeConfiguration);

    /**
     * Access the flush context associated with this chunk.
     * @return The flush context associated with this chunk.
     */
    SyncContext getFlushContext() const;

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
     * Indicates whether the object specified is simply a trigger for a flush (no underlying content).
     * @return true - indicating that this chunk is a flush trigger
     */
    virtual bool isFlushTrigger() const;

    /**
     * Indicates whether this chunk is a trigger for a flush following an asset change.
     * @return A flag indicating if this chunk is a trigger for a flush following an asset change.
     */
    bool isAssetChange() const;

    /**
     * Return the configured trick mode type.
     * @return The configured trick mode type.
     */
    const trick_mode::TrickModeConfiguration &getTrickModeConfiguration() const;

    /**
     * Clear any trick mode data associated with this chunk.
     */
    void clearTrickModeData();

    virtual bool isSubOnlyFlush() const;

private:
    /// The flush context associated with this chunk.
    SyncContext m_flushContext;

    /// The trick mode configuration.
    trick_mode::TrickModeConfiguration m_trickModeConfiguration;
};

}   // namespace abr

#endif
