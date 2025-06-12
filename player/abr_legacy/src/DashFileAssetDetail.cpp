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
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashFileAssetDetail.h"
#include "SegmentRange.h"
#include "DashAdaptationSet.h"
#include "DashConstants.h"
#include "DashMPD.h"
#include "DashPeriod.h"
#include "DashRepresentation.h"
#include "DashSegmentInfo.h"
#include "SeekRequest.h"
#include "SeekResponse.h"

namespace legacy_abr {

namespace dash {

DashFileAssetDetail::DashFileAssetDetail(
        porting::shared_ptr<DashMPD> dashMPD,
        const bool isLive,
        const unsigned long startChunk,
        const unsigned long endChunk,
        const int chunkDurationMs,
        const bool enableVirtualLivePoint,
        const unsigned long livePointGuardMs,
        const short ptsBurstAdaptationMs,
        DeliveryMode &deliveryMode,
        porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subChanCollection,
        const DashAdaptationSetID &adaptationSetID)
    : PointerFileAssetDetail(isLive,
                             startChunk,
                             endChunk,
                             chunkDurationMs,
                             enableVirtualLivePoint,
                             livePointGuardMs,
                             ptsBurstAdaptationMs,
                             deliveryMode,
                             subChanCollection)
    , m_dashMPD(dashMPD)
    , m_adaptationSetID(adaptationSetID) {
}

DurationMs DashFileAssetDetail::getAssetDurationMs() const {
    
    // Get the duration of the asset (in constants::m_durationTimescale units)
    porting::uint64_t duration = m_dashMPD->getDuration();

    // Return it converted to ms
    return DashCommon::convertInternalTimeUnitsToMs<DurationMs>(duration);
}

SeekResponse DashFileAssetDetail::resolveRelativeTo(const SeekRequest &seekRequest,const int &position, const detail::BasePosition &offsetFrom) const {

    // Work out the offset within the base segment...
    unsigned int offsetWithinBaseSegmentMs = 0;
    if (seekRequest.getPositionMode() == DEPRECATED_ABR_POSITION_END_POINT) {
        
        // When seeking from the end point of the asset we need to set the offset to the duration of the final segment
        offsetWithinBaseSegmentMs = static_cast<unsigned int>(m_dashMPD->getAccurateSegmentDurationMs(m_adaptationSetID, offsetFrom.m_segmentId));
    } else {
        
        // Otherwise just take it from the offset parameter
        offsetWithinBaseSegmentMs = offsetFrom.m_segmentOffsetPcr.isValid() ? offsetFrom.m_segmentOffsetPcr.toMilliseconds() : 0;
    }
    
    // Get the MPD to resolve the request
    return m_dashMPD->resolveSeekRequest(m_adaptationSetID, 
                                         offsetFrom.m_segmentId, 
                                         offsetWithinBaseSegmentMs, 
                                         seekRequest, position,
                                         getLivePointGuardMs());
}

AssetTimeline::TimelineReferencePoint DashFileAssetDetail::getReferencePoint() const {
    return AssetTimeline::TimelineReferencePoint();
}

void DashFileAssetDetail::restoreReferencePoint(const AssetTimeline::TimelineReferencePoint &referencePoint) {
    // Do nothing.
}

} // namespace dash

} // namespace legacy_abr

#endif  // #ifdef ABR_ENABLE_DASH_MPD_SUPPORT

