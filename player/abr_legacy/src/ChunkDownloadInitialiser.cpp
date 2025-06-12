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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "ChunkDownloadInitialiser.h"
#include "DownloadableSegment.h"
#include "DownloadProgress.h"

namespace legacy_abr {

ChunkDownloadInitialiser::ChunkDownloadInitialiser(porting::shared_ptr<DownloadableSegment> downloadableSegment,
                                                   const DeliveryStatus deliveryStatus,
                                                   porting::auto_ptr<legacy_abr::m3u8::DownloadProgress> downloadProgress) :
    Chunk(downloadableSegment, Chunk::DOWNLOAD_INITIALISER, deliveryStatus),
    m_downloadProgress(downloadProgress) {
}

porting::auto_ptr<legacy_abr::m3u8::DownloadProgress> ChunkDownloadInitialiser::getDownloadProgress() {
    return m_downloadProgress;
}

bool ChunkDownloadInitialiser::isFirstSegment() const {
    return false;
}

bool ChunkDownloadInitialiser::isLastSegment() const {
    return false;
}

bool ChunkDownloadInitialiser::isDownloadInitialiser() const {
    return true;
}

}   // namespace legacy_abr

#endif
