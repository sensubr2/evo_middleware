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
#ifndef ABANDONCHUNK_H
#define ABANDONCHUNK_H

#include "Chunk.h"
#include "SyncContext.h"

namespace legacy_abr {

/**
 * A derived Chunk class to pass download initialisation info to the preprocessor.
 */
class AbandonChunk: public Chunk {
public:

    /**
     * Constructor  - calls the Chunk constructor where the chunk has no underlying TS.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] flushContext A flush context to notify for flush when complete.
     */
    AbandonChunk(
        porting::shared_ptr<DownloadableSegment> downloadableSegment,
        const ChunkType chunkType,
        const DeliveryStatus deliveryStatus,
        const SyncContext &flushContext);
    /**
     * Access the flush context associated with this chunk.
     * @return The flush context associated with this chunk.
     */
    SyncContext getFlushContext() const;

private:
    /// The flush context associated with this chunk.
    SyncContext m_flushContext;
};

} // namespace legacy_abr

#endif // ABANDONCHUNK_H
