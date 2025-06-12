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
#ifndef CHUNKSENDINFO_H
#define CHUNKSENDINFO_H

#include "Chunk.h"

namespace legacy_abr {

/**
 * A derived Chunk class to pass information to ChunkPreprocessor
 */
class ChunkSendInfo : public Chunk {
public:
    /**
     * Constructor  - calls the Chunk constructor where the chunk has no underlying TS.
     * @param[in] downloadableSegment The corresponding downloadable segment that this chunk references (must not be null)
     * @param[in] chunkType The type of this chunk.
     * @param[in] deliveryStatus The delivery requirements for this chunk.
     * @param[in] deliveryMode The delivery mode ChunkPreprocessor will set to.
     * @param[in] triggerRefreshStreams Flag to trigger a RefreshStreams callback when this chunk is processed.
     */
    ChunkSendInfo(
        porting::shared_ptr<DownloadableSegment> downloadableSegment,
        const ChunkType chunkType,
        const DeliveryStatus deliveryStatus,
        const ChunkDeliveryMode chunkDeliveryMode,
        const bool triggerRefreshStreams);

    /**
     * Access the delivery mode.
     * @return The delivery mode.
     */
    Chunk::ChunkDeliveryMode getChunkDeliveryMode() const;

    /**
     * @returns True if this chunk should trigger a RefreshStreams callback
     */
    bool isRefreshStreamsTrigger() const;

    /**
     * Indicates whether the object specified is simply a chunk to send information.
     * @return true - indicating that this chunk is a sendInfo
     */
    virtual bool isSendInfoType() const;

    /**
     * @brief isSendStats indicated whether this chunk is just a INFO chunk used to
     * notify a publishing stats request
     * @return true indicates that it is sendStats
     */
    virtual bool isSendStatsType() const;

    /**
     * @brief setIsSendStats, set the current value fot this chunk
     * @param value
     */
    void setSendStatsType(bool value);

private:

    /// The delivery mode.
    ChunkDeliveryMode m_chunkDeliveryMode;

    /// Flag for RefreshStreams callback
    bool m_triggerRefreshStreams;

    /// flag that indicates whether it is a sendStats chunk, by default false.
    Primitive<bool, false> m_isSendStatsType;

};

}   // namespace abr

#endif
