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
#include "AssetTimelineResolver.h"

#include "DeliveryClock.h"
#include "DeliveryMode.h"
#include "PCR.h"
#include "SeekRequest.h"
#include "SegmentIdAndOffsetMs.h"

namespace legacy_abr {


namespace detail {

/**
 * A structure to represent the an absolute position in the stream based on 
 * chunk number and pcr offset.
 */
struct BasePosition : private NotAllocatable {
    /// The segment id of the base position.
    Primitive<unsigned long> m_segmentId;
    /// The offset in milliseconds from the base position segment, if known.
    legacy_iso13818_1::PCR m_segmentOffsetPcr;
    /// The PCR of the base position, if we have enough data to calculate it.
    legacy_iso13818_1::PCR m_targetPcr;
    /// A flag to indicate if the base position was resolved to the virtual live point.
    Primitive<bool> m_isVirtualLivePoint;
    /**
     * Provide conversion to SegmentIdAndOffsetMs class.
     * We can't use a conversion operator, since the segment duration must also
     * be provided.
     * @param segmentDurationMs The duration of the segment in milliseconds.
     * @return This base position represented as a SegmentIdAndOffsetMs instance.
     */
    SegmentIdAndOffsetMs toSegmentIdAndOffsetMs(const unsigned long segmentDurationMs) const;

    /**
     * Populate the segment id and segment offset pcr from the given segmentIdAndOffsetMs
     * instance.  Target PCR remains unchanged (since we have no PCR reference).
     * @param segmentIdAndOffsetMs The segment id and segment pcr offset to set.
     * @return Reference to self.
     */
    BasePosition &operator=(const SegmentIdAndOffsetMs &segmentIdAndOffsetMs);
};

} // namespace detail

/**
 * @brief The SeekPositionVisitor struct
 *  Struct for disambigute the type of the seekPosition to be able to take
 *  diferents acction that could be requiered for each seek type
 */
struct SeekPositionVisitor: public SeekRequest::SeekPositionVisitor {
    SeekPositionVisitor(const AssetTimelineResolver& assetTimeResolver,const SeekRequest &seekRequest);
    /**
     * @brief visit funtion for seeking on TimeLnePosition
     * @param position the position to be seeked on
     */
    void visit(SeekRequest::TimeLineMsSeekPosition& position);
    /**
    * @brief visit visit funtion for seeking on UTC time
    * @param position the position to be seeked on
    */
    void visit(SeekRequest::UtcInstantSeekPosition& position);
    DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING getBoundaryClipping(legacy_abr::PairOf<AssetTimeline::TimelinePositionMs> timelineRange,AssetTimeline::TimelinePositionMs& requestedTimelinePositionMs);
    SeekResponse resolveRelativeTo() ;
    void setIsAtVirtualLivePoint(const AssetTimelineResolver::TimelinePositionMs& position);

    /**
     * @brief
     *  The context for the visitor.
     */
    const AssetTimelineResolver& self;
    const SeekRequest &m_seekRequest;
    /**
     * @brief m_seekResponse
     *  result of the execution.
     */
    SeekResponse m_seekResponse;

private:
    /**
     * @brief
     * the state of the visitor.
     */
    mutable AssetTimelineResolver::BasePosition m_offsetFrom;
    mutable AssetTimelineResolver::TimelinePositionMs m_requestedTimelinePositionMs;
    mutable legacy_abr::PairOf<AssetTimelineResolver::TimelinePositionMs> m_timelineRange;
};


AssetTimelineResolver::AssetTimelineResolver(
    const porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL>& subchanCollection,
    const bool enableVirtualLivePoint,
    const DurationMs livePointGuardMs,
    const DEPRECATED_ABR_ASSET_TYPE assetType,
    DeliveryMode &deliveryMode,
    const DurationMs segmentTargetDurationMs) :
    AssetDetail(subchanCollection, enableVirtualLivePoint),
    AssetTimeline(segmentTargetDurationMs),
    m_livePointGuardMs(livePointGuardMs),
    m_assetType(assetType),
    m_deliveryMode(deliveryMode) {
}

DurationMs AssetTimelineResolver::getAssetDurationMs() const {
    const PairOf<AssetTimeline::TimelinePositionMs> timelineRange = AssetTimeline::getTimelineRange();
    return static_cast<DurationMs>(timelineRange.second - timelineRange.first);
}

DurationMs AssetTimelineResolver::getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceId) const {
    return AssetTimeline::getMediaSequenceDurationMs(mediaSequenceId);
}

/**
 * Resolve the seek position and response details for the given seek mode.
 * @param seekRequest The seek request and current seek details.
 */
SeekResponse AssetTimelineResolver::getSeekPosition(const SeekRequest &seekRequest) const {

    SeekPositionVisitor seekVisitor(*this,seekRequest);
    seekRequest.getSeekPosition().accept(seekVisitor);
    return seekVisitor.m_seekResponse;


}

int AssetTimelineResolver::getCurrentPosition(const PositionResolutionData &positionResolutionData) const {
    int relativePosition = 0;

    if (m_enableVirtualLivePoint && m_isAtVirtualLivePoint && getAssetType() == DEPRECATED_ABR_ASSET_TYPE_LIVE && positionResolutionData.getPositionMode() == DEPRECATED_ABR_POSITION_END_POINT) {
        LOG_LOW("Virtual live point tracking enabled and at live point.  Will return 0 for position query relative to live.");
    } else {
        const TimelinePositionMs basePosition = getBasePosition(positionResolutionData).m_timelinePositionMs;

        TimelinePositionMs currentPosition =
            AssetTimelineResolver::resolveByMediaSequenceNo(positionResolutionData.getSegmentIdBeingDelivered());

        if (positionResolutionData.getDeliveryClock().isValid() && positionResolutionData.getFirstPcrInSegment().isValid()) {
            currentPosition +=
                (positionResolutionData.getDeliveryClock().getDeliveryTimeAt(positionResolutionData.getCurrentTime()) - positionResolutionData.getFirstPcrInSegment()).toMilliseconds();

        }
        relativePosition = static_cast<int>(currentPosition - basePosition);
        LOG_LOW(
            "Position request for mode " + porting::lexical_cast<porting::string>(positionResolutionData.getPositionMode()) + ", "
            "base position=" + porting::lexical_cast<porting::string>(basePosition) + ", "
            "current position=" + porting::lexical_cast<porting::string>(currentPosition) + ", "
            "resolved position=" + porting::lexical_cast<porting::string>(relativePosition));

        if (m_enableVirtualLivePoint && getAssetType() != DEPRECATED_ABR_ASSET_TYPE_VOD && positionResolutionData.getPositionMode() == DEPRECATED_ABR_POSITION_END_POINT && relativePosition >= 0) {
            // Caught up to live.
            if (m_deliveryMode != DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
                LOG_LOW("Virtual live point enabled and caught up to live.  Will return 0 for position query relative to live.");
                m_isAtVirtualLivePoint = true;
            } else {
                LOG_LOW("Virtual live point enabled but paused.  Will return 0 for position query relative to live.");
            }
            relativePosition = 0;
        }
    }

    return relativePosition;
}

DEPRECATED_ABR_ASSET_TYPE AssetTimelineResolver::getAssetType() const {
    return m_assetType;
}

AssetTimeline::TimelineReferencePoint AssetTimelineResolver::getReferencePoint() const {
    AssetTimeline::TimelineReferencePoint referencePoint;

    if (!AssetTimeline::isEmpty()) {
        referencePoint = porting::make_pair(AssetTimeline::getMediaSequenceRange().second, AssetTimeline::getTimelineRange().second);
    }

    return referencePoint;
}

void AssetTimelineResolver::restoreReferencePoint(const AssetTimeline::TimelineReferencePoint &referencePoint) {
    AssetTimeline::restoreReferencePoint(referencePoint);
}


AssetTimeline::TimelinePositionMs AssetTimelineResolver::utcToTimeLine(const UtcTimeInstant& instant) const{
    return AssetTimeline::utcToTimeLine(instant);
}

UtcTimeInstant AssetTimelineResolver::timeLineToUtc(const AssetTimeline::TimelinePositionMs& instant) const{
    return AssetTimeline::timeLineToUtc(instant);
}

AssetTimelineResolver::BasePosition AssetTimelineResolver::getBasePosition(const PositionResolutionData &positionResolutionData) const {

    AssetTimelineResolver::BasePosition basePosition = {0,false};
    switch (positionResolutionData.getPositionMode()) {
        case DEPRECATED_ABR_POSITION_START_POINT:
            if (positionResolutionData.getFirstTunedSegmentNumber() == SeekRequest::m_firstTunedSegmentNumberNotSet && AssetTimelineResolver::getAssetType() == DEPRECATED_ABR_ASSET_TYPE_LIVE) {
                // Live, no first tune point.
                basePosition.m_timelinePositionMs = insertLivePointGuard(AssetTimeline::getTimelineRange().second);
                basePosition.m_isVirtualLivePoint = true;
            } else if (positionResolutionData.getFirstTunedSegmentNumber() == SeekRequest::m_firstTunedSegmentNumberNotSet || m_assetType != DEPRECATED_ABR_ASSET_TYPE_LIVE) {
                // VOD, no first tune point.
                basePosition.m_timelinePositionMs = AssetTimeline::getTimelineRange().first;
            } else {
                basePosition.m_timelinePositionMs = AssetTimeline::resolveByMediaSequenceNo(positionResolutionData.getFirstTunedSegmentNumber());
            }
            break;
        case DEPRECATED_ABR_POSITION_REVIEW_BUFFER_START:
        case DEPRECATED_ABR_POSITION_RESTART:
            basePosition.m_timelinePositionMs = AssetTimeline::getTimelineRange().first;
            break;
        case DEPRECATED_ABR_POSITION_END_POINT:
            basePosition.m_timelinePositionMs = insertLivePointGuard(AssetTimeline::getTimelineRange().second);
            basePosition.m_isVirtualLivePoint = true;
            break;
        case DEPRECATED_ABR_POSITION_RELATIVE:
            if (positionResolutionData.getSegmentIdBeingDelivered() == PositionResolutionData::m_firstTunedSegmentNumberNotSet) {
                // We don't have a start segment, so resolve using ABR_POSITION_START.
                PositionResolutionData modifiedResolutionData = positionResolutionData;
                modifiedResolutionData.setPositionMode(DEPRECATED_ABR_POSITION_START_POINT);
                basePosition = getBasePosition(modifiedResolutionData);
            } else {
                basePosition.m_timelinePositionMs =
                    AssetTimeline::resolveByMediaSequenceNo(positionResolutionData.getSegmentIdBeingDelivered()) +
                    positionResolutionData.getOffsetThroughCurrentSegmentMs();

                //
                // Adjust base position by first burst.
                //
                legacy_iso13818_1::PCR burstSize = positionResolutionData.getDeliveryClock().getBurstSizeInPcr();

                if (burstSize.isValid()) {
                    basePosition.m_timelinePositionMs -= burstSize.toMilliseconds();
                }
            }
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    } // switch

    return basePosition;
}


AssetTimeline::TimelinePositionMs AssetTimelineResolver::insertLivePointGuard(const TimelinePositionMs &timelineEndPoint) const {
    AssetTimeline::TimelinePositionMs result;
    if (m_assetType != DEPRECATED_ABR_ASSET_TYPE_VOD) {
        result = timelineEndPoint - getLivePointGuardMs();
    } else {
        result = timelineEndPoint;
    }
    return result;
}

DurationMs AssetTimelineResolver::getLivePointGuardMs() const {
    const DurationMs defaultLivePointGuardMs = 6000;
    return m_livePointGuardMs == 0 ? defaultLivePointGuardMs : m_livePointGuardMs;
}

void AssetTimelineResolver::getNonTransientData(NonTransientData &nonTransientData) const {
    nonTransientData.m_containsNonTransientData = true;
    nonTransientData.m_isAtVirtualLivePoint = m_isAtVirtualLivePoint;
}

void AssetTimelineResolver::restoreNonTransientData(const NonTransientData &nonTransientData) {
    if (nonTransientData.m_containsNonTransientData) {
        m_isAtVirtualLivePoint = nonTransientData.m_isAtVirtualLivePoint;
    }
}


//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


SeekPositionVisitor::SeekPositionVisitor(const AssetTimelineResolver& assetTimeResolver, const SeekRequest &seekRequest):
    self(assetTimeResolver),m_seekRequest(seekRequest),m_requestedTimelinePositionMs(0),m_timelineRange(0,0){
}

void SeekPositionVisitor::visit( SeekRequest::TimeLineMsSeekPosition& position) {
    m_offsetFrom = self.getBasePosition(m_seekRequest);
    m_requestedTimelinePositionMs = m_offsetFrom.m_timelinePositionMs + position.m_seekPosition;
    m_timelineRange = self.getTimelineRange();
    m_seekResponse = resolveRelativeTo();
    setIsAtVirtualLivePoint(position.m_seekPosition);
}


void SeekPositionVisitor::visit( SeekRequest::UtcInstantSeekPosition& position){
    AssetTimelineResolver::TimelinePositionMs timeLinePosition = self.utcToTimeLine(position.m_seekPosition);
    //
    // no matther what seek request says, the base position will always be the first segment.
    // we ere reusing the previous algorithm, the UTC time is not relative to anything
    // and we are transforming the UTC into a relative position from the begining.
    // So there will be no offset, it will be always the first segment.
    //
    m_offsetFrom.m_timelinePositionMs = self.getTimelineRange().first;
    m_offsetFrom.m_isVirtualLivePoint = false;
    m_requestedTimelinePositionMs = m_offsetFrom.m_timelinePositionMs + timeLinePosition;
    m_timelineRange = self.getTimelineRange(position.m_startBound,position.m_endBound);
    m_seekResponse = resolveRelativeTo();
    setIsAtVirtualLivePoint(timeLinePosition);

}

void SeekPositionVisitor::setIsAtVirtualLivePoint(const AssetTimelineResolver::TimelinePositionMs& position){
    // Don't set m_isAtVirtualLivePoint if we're paused
    if (self.m_enableVirtualLivePoint && self.getAssetType() == DEPRECATED_ABR_ASSET_TYPE_LIVE && self.m_deliveryMode != DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
        self.m_isAtVirtualLivePoint =
            (m_seekResponse.getBoundaryClipping()== DEPRECATED_ABR_SEEK_CLIPPED_END) ||
            (m_seekRequest.getPositionMode() == DEPRECATED_ABR_POSITION_END_POINT && position >= 0) ||
            m_seekResponse.getIsVirtualLivePoint();
        LOG_LOW("Virtual live point set to " + porting::lexical_cast<porting::string>(self.m_isAtVirtualLivePoint) + " following seek request.");
    }

}

DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING SeekPositionVisitor::getBoundaryClipping(legacy_abr::PairOf<AssetTimelineResolver::TimelinePositionMs> timelineRange,AssetTimelineResolver::TimelinePositionMs& requestedTimelinePositionMs) {
    DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping = DEPRECATED_ABR_SEEK_NOT_CLIPPED;
    if (requestedTimelinePositionMs < timelineRange.first) {
        LOG_LOW("Clipping seek to start boundary.");
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_START;
        requestedTimelinePositionMs = timelineRange.first;
    } else if (self.getAssetType() == DEPRECATED_ABR_ASSET_TYPE_GROWING_VOD && requestedTimelinePositionMs > (timelineRange.second-self.getLivePointGuardMs())) {
        LOG_LOW("Clipping seek to end (LivePointGuard) boundary on DEPRECATED_ABR_ASSET_TYPE_GROWING_VOD.");
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_END;
        requestedTimelinePositionMs = timelineRange.second-self.getLivePointGuardMs();
    } else if (requestedTimelinePositionMs > timelineRange.second) {
        LOG_LOW("Clipping seek to end boundary.");
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_END;
        requestedTimelinePositionMs = timelineRange.second;
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }
    return boundaryClipping;
}

SeekResponse SeekPositionVisitor::resolveRelativeTo() {
    bool seekIsToVirtualLivePoint = false;
    DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping = getBoundaryClipping(m_timelineRange,m_requestedTimelinePositionMs);
    AssetTimeline::MediaSequencePositionResolution positionResolution = self.resolveByTimelinePositionMs(m_requestedTimelinePositionMs);
    seekIsToVirtualLivePoint = m_offsetFrom.m_isVirtualLivePoint || m_requestedTimelinePositionMs >= m_timelineRange.second;
    // The position of the start of the segment containing the requested seek position relative to the offsetFrom position.
    AssetTimeline::TimelinePositionMs lastSeekPosition = m_requestedTimelinePositionMs - positionResolution.second - m_offsetFrom.m_timelinePositionMs;
    return SeekResponse(
        static_cast<long>(lastSeekPosition),
        boundaryClipping,
        positionResolution.first,
        seekIsToVirtualLivePoint);
}



} // namespace legacy_abr

