/*
 * Copyright (c) 2012: NDS Limited 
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

#include "ChunkFlushTrigger.h"
#include "DownloadableSegment.h"

namespace abr {



ChunkFlushTrigger::ChunkFlushTrigger(
    porting::shared_ptr<DownloadableSegment> downloadableSegment,
    const ChunkType chunkType, 
    const SyncContext &flushContext,
    const DeliveryStatus deliveryStatus,
    const trick_mode::TrickModeConfiguration trickModeConfiguration) :
    Chunk(downloadableSegment, chunkType, deliveryStatus, trickModeConfiguration),
    m_flushContext(flushContext),
    m_trickModeConfiguration(trickModeConfiguration) {
}

SyncContext ChunkFlushTrigger::getFlushContext() const {
    return m_flushContext;
}

bool ChunkFlushTrigger::isFirstSegment() const {
    return false;
}

bool ChunkFlushTrigger::isLastSegment() const {
    return false;
}

bool ChunkFlushTrigger::isFlushTrigger() const {
    return true;
}

bool ChunkFlushTrigger::isAssetChange() const {
    return getChunkType() == ASSET_CHANGE;
}

const trick_mode::TrickModeConfiguration &ChunkFlushTrigger::getTrickModeConfiguration() const {
    return m_trickModeConfiguration;
}

void ChunkFlushTrigger::clearTrickModeData() {
    m_trickModeConfiguration = trick_mode::TrickModeConfiguration();
}

bool ChunkFlushTrigger::isSubOnlyFlush() const {
    return getChunkType() == FLUSH_SUBS_ONLY;
}


} // namespace abr // LCOV_EXCL_LINE

