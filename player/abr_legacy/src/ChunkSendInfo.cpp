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

#include "ChunkSendInfo.h"
#include "DownloadableSegment.h"

namespace legacy_abr {


ChunkSendInfo::ChunkSendInfo(
    porting::shared_ptr<DownloadableSegment> downloadableSegment,
    const ChunkType chunkType, 
    const DeliveryStatus deliveryStatus,
    const ChunkDeliveryMode chunkDeliveryMode,
    const bool triggerRefreshStreams) :
    Chunk(downloadableSegment, chunkType, deliveryStatus),
    m_chunkDeliveryMode(chunkDeliveryMode),
    m_triggerRefreshStreams(triggerRefreshStreams) {
}

Chunk::ChunkDeliveryMode ChunkSendInfo::getChunkDeliveryMode() const {
    return m_chunkDeliveryMode;
}

bool ChunkSendInfo::isRefreshStreamsTrigger() const {
    return m_triggerRefreshStreams;
}


bool ChunkSendInfo::isSendInfoType() const {
    return true;
}

bool ChunkSendInfo::isSendStatsType() const {
    return m_isSendStatsType;
}

void ChunkSendInfo::setSendStatsType(bool value) {
    m_isSendStatsType = value;
}

}   // namespace legacy_abr

