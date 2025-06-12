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

#include "M3u8FileAssetDetail.h"
#include "M3u8MediaSource.h"
#include "M3u8Representation.h"

namespace legacy_abr {

namespace m3u8 {

M3u8FileAssetDetail::M3u8FileAssetDetail(
    const M3u8RepresentationSet &representationSet,
    const bool enableVirtualLivePoint,
    const DurationMs livePointGuardMs,
    const DEPRECATED_ABR_ASSET_TYPE assetType,
    DeliveryMode &deliveryMode,
    const porting::string &lastBitrate,
    const bool trickSpeedEnabled) :
    AssetTimelineResolver(
        representationSet.getSubchannelCollection(trickSpeedEnabled),
        enableVirtualLivePoint,
        livePointGuardMs,
        assetType,
        deliveryMode,
        getTargetSegmentDurationMs(representationSet.getMediaSourceSet(lastBitrate, trickSpeedEnabled))),
        m_representations(representationSet),
        m_deliveryMode(deliveryMode) {

    if (m_enableVirtualLivePoint) {
        m_deliveryMode.addListener(*this);
    }

    // Build an asset timeline from the current representation.
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources = m_representations.getMediaSourceOfRepresentation(lastBitrate, trickSpeedEnabled);

    if (mediaSources.get()) {
        for (
            M3u8MediaSourceSet::const_iterator mediaSourceIter = mediaSources->begin();
            mediaSourceIter != mediaSources->end(); ++mediaSourceIter) {
            AssetTimeline::add(mediaSourceIter->m_mediaSequenceNo, mediaSourceIter->m_durationMs, mediaSourceIter->m_utcAsEpochMs);
        }
    }
    representationSet.getExtMediaCollection(m_extMediaList);

}

M3u8FileAssetDetail::~M3u8FileAssetDetail() {
    if (m_enableVirtualLivePoint) {
        m_deliveryMode.removeListener(*this);
    }
}

DurationMs M3u8FileAssetDetail::getTargetSegmentDurationMs(const porting::shared_ptr<M3u8MediaSourceSet>& mediaSources) {
    DurationMs targetDurationMs = 0;

    if (mediaSources.get()) {
        targetDurationMs = mediaSources->getTargetDurationMs();
    }
    return targetDurationMs;
}

bool M3u8FileAssetDetail::handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode) {
    if (newDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
        m_isAtVirtualLivePoint = false;
    }

    // We're only interested in listening for state changes, not implementing them.
    return true;
}

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
