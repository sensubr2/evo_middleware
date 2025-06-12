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
#include "PointerFileAssetDetail.h"

#include "AbrCommon.h"
#include "SegmentCount.h"
#include "SegmentRange.h"
#include "DeliveryClock.h"
#include "DeliveryMode.h"
#include "DownloadableSegment.h"
#include "PortableObjects.h"
#include "SeekRequest.h"
#include "StreamReferencePoint.h"

namespace legacy_abr {

legacy_iso13818_1::PCR estimatePcrFromSegmentGap(const StreamReferencePoint &referencePoint, const unsigned long estimatedSegmentDurationMs, const unsigned long targetSegment);

namespace detail {

legacy_iso13818_1::PCR estimatePcrFromSegmentGap(const StreamReferencePoint &referencePoint, const unsigned long estimatedSegmentDurationMs, const unsigned long targetSegment);

BasePosition &BasePosition::operator=(const SegmentIdAndOffsetMs &segmentIdAndOffsetMs) {
    m_segmentId = segmentIdAndOffsetMs.m_segmentId;
    m_segmentOffsetPcr = legacy_iso13818_1::PCR().fromMilliseconds(segmentIdAndOffsetMs.m_offsetMs);
    return *this;
}

SegmentIdAndOffsetMs BasePosition::toSegmentIdAndOffsetMs(const unsigned long segmentDurationMs) const {
    return SegmentIdAndOffsetMs(m_segmentId, m_segmentOffsetPcr.toMilliseconds(), segmentDurationMs);
}

} // namespace detail

PointerFileAssetDetail::PointerFileAssetDetail(
    const bool isLive,
    const unsigned long startSegment,
    const unsigned long endSegment,
    const int segmentDurationMs,
    const bool enableVirtualLivePoint,
    const unsigned long livePointGuardMs,
    const short ptsBurstAdaptationMs,
    DeliveryMode &deliveryMode,
    porting::vector<DEPRECATED_ABR_SUBCHANNEL_DETAIL> subChanCollection) :
    AssetDetail(subChanCollection, enableVirtualLivePoint),
    m_isLive(isLive),
    m_startSegment(startSegment),
    m_endSegment(endSegment),
    m_segmentDurationMs(segmentDurationMs),
    m_deliveryMode(deliveryMode),
    m_livePointGuardMs(livePointGuardMs),
    m_ptsBurstAdaptationMs(ptsBurstAdaptationMs) {

    if (m_enableVirtualLivePoint) {
        m_deliveryMode.addListener(*this);
    }
}

PointerFileAssetDetail::~PointerFileAssetDetail() {
    if (m_enableVirtualLivePoint) {
        m_deliveryMode.removeListener(*this);
    }
}

DurationMs PointerFileAssetDetail::getLivePointGuardMs() const {
    return m_livePointGuardMs == 0 ? 2 * m_segmentDurationMs + m_ptsBurstAdaptationMs : m_livePointGuardMs;
}

DurationMs PointerFileAssetDetail::getAssetDurationMs() const {
    return m_segmentDurationMs * (m_endSegment - m_startSegment + 1);
}

bool PointerFileAssetDetail::handleDeliveryModeChanged(const DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode) {
    if (newDeliveryMode == DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
        m_isAtVirtualLivePoint = false;
    }

    // We're only interested in listening for state changes, not implementing them.
    return true;
}

AssetTimeline::TimelineReferencePoint PointerFileAssetDetail::getReferencePoint() const {
    return AssetTimeline::TimelineReferencePoint();
}

void PointerFileAssetDetail::restoreReferencePoint(const AssetTimeline::TimelineReferencePoint &referencePoint) {
    // Do nothing.
}

SeekResponse PointerFileAssetDetail::getSeekPosition(const SeekRequest &seekRequest) const {

    class SeekPositionVisitor: public SeekRequest::SeekPositionVisitor{
    public:
        SeekPositionVisitor(const PointerFileAssetDetail& assetTimeResolver,const SeekRequest &seekRequest_):
            self(assetTimeResolver),m_seekRequest(seekRequest_){}
        void visit(SeekRequest::TimeLineMsSeekPosition& position) {
            m_seekResponse = self.resolveRelativeTo(m_seekRequest,position.m_seekPosition, self.getBasePosition(m_seekRequest));

            // Don't set m_isAtVirtualLivePoint if we're paused
            if (self.m_enableVirtualLivePoint && self.m_isLive && self.m_deliveryMode != DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
                self.m_isAtVirtualLivePoint =
                    (m_seekResponse.getBoundaryClipping()== DEPRECATED_ABR_SEEK_CLIPPED_END) ||
                    (m_seekRequest.getPositionMode() == DEPRECATED_ABR_POSITION_END_POINT && position.m_seekPosition >= 0) ||
                    m_seekResponse.getIsVirtualLivePoint();
                LOG_LOW("Virtual live point set to " + porting::lexical_cast<porting::string>(self.m_isAtVirtualLivePoint) + " following seek request.");
            }
        }

        void visit(SeekRequest::UtcInstantSeekPosition& position) {
            LOG_ERROR("UTC based seek is not implemented for PointerFileAssetDetail, returning empty SeekResponse");
        }

        const PointerFileAssetDetail& self;
        const SeekRequest &m_seekRequest;
        SeekResponse m_seekResponse;
    };

    SeekPositionVisitor seekVisitor(*this,seekRequest);
    seekRequest.getSeekPosition().accept(seekVisitor);
    return seekVisitor.m_seekResponse;


}

legacy_iso13818_1::PCR estimatePcrFromSegmentGap(const StreamReferencePoint &referencePoint, const unsigned long estimatedSegmentDurationMs, const unsigned long targetSegment) {
    legacy_iso13818_1::PCR result = referencePoint.isReferencePointSet() ? referencePoint.getReferencePcr() : legacy_iso13818_1::PCR();

    if (result.isValid()) {
        if (targetSegment < referencePoint.getReferenceSegment()) {
            // The target segment is before the reference segment.
            result -= legacy_iso13818_1::PCR().fromMilliseconds((referencePoint.getReferenceSegment() - targetSegment) * estimatedSegmentDurationMs);
        } else {
            // The target segment is after the reference segment.
            result += legacy_iso13818_1::PCR().fromMilliseconds((targetSegment - referencePoint.getReferenceSegment()) * estimatedSegmentDurationMs);
        }
    }

    return result;
}

detail::BasePosition PointerFileAssetDetail::getBasePosition(const PositionResolutionData &positionResolutionData) const {
    detail::BasePosition basePosition;

    switch (positionResolutionData.getPositionMode()) {
        case DEPRECATED_ABR_POSITION_START_POINT:
            if (positionResolutionData.getFirstTunedSegmentNumber() == SeekRequest::m_firstTunedSegmentNumberNotSet && m_isLive) {
                // If we are seeking because we're tuning in live (no first segment number set) then use the live point.
                basePosition = insertLivePointGuard(positionResolutionData.getSegmentRange(), positionResolutionData.getSegmentRange().getCurrentEndSegment(positionResolutionData.getCurrentTime()));
                basePosition.m_isVirtualLivePoint = true;
            } else if(m_isLive) {
                // We are live but not initial tune
                basePosition.m_segmentId = positionResolutionData.getFirstTunedSegmentNumber();
                basePosition.m_segmentOffsetPcr = legacy_iso13818_1::PCR(0);
                basePosition.m_targetPcr = estimatePcrFromSegmentGap(positionResolutionData.getStreamReferencePoint(), m_segmentDurationMs, basePosition.m_segmentId);
            } else {
                //We are in VOD: regardless of initial tune or not, the start is the start.
                const SegmentIdAndOffsetMs startPos = positionResolutionData.getSegmentRange().getCurrentStartSegment(positionResolutionData.getCurrentTime());
                basePosition.m_segmentId = startPos.m_segmentId;
                basePosition.m_segmentOffsetPcr = legacy_iso13818_1::PCR().fromMilliseconds(startPos.m_offsetMs);
            }
            break;
        case DEPRECATED_ABR_POSITION_REVIEW_BUFFER_START:
        case DEPRECATED_ABR_POSITION_RESTART:
            basePosition = positionResolutionData.getSegmentRange().getCurrentStartSegment(positionResolutionData.getCurrentTime());
            basePosition.m_targetPcr = estimatePcrFromSegmentGap(positionResolutionData.getStreamReferencePoint(), m_segmentDurationMs, basePosition.m_segmentId) + basePosition.m_segmentOffsetPcr;
            break;
        case DEPRECATED_ABR_POSITION_END_POINT:
            basePosition = insertLivePointGuard(positionResolutionData.getSegmentRange(), positionResolutionData.getSegmentRange().getCurrentEndSegment(positionResolutionData.getCurrentTime()));
            basePosition.m_targetPcr = estimatePcrFromSegmentGap(positionResolutionData.getStreamReferencePoint(), m_segmentDurationMs, basePosition.m_segmentId) + basePosition.m_segmentOffsetPcr;
            basePosition.m_isVirtualLivePoint = true;
            break;
        case DEPRECATED_ABR_POSITION_RELATIVE:
            if (positionResolutionData.getSegmentIdBeingDelivered() == PositionResolutionData::m_firstTunedSegmentNumberNotSet) {
                // We don't have a start segment, so resolve using ABR_POSITION_START.
                PositionResolutionData modifiedResolutionData = positionResolutionData;
                modifiedResolutionData.setPositionMode(DEPRECATED_ABR_POSITION_START_POINT);
                basePosition = getBasePosition(modifiedResolutionData);
            } else {
                basePosition.m_segmentId = positionResolutionData.getSegmentIdBeingDelivered();
                basePosition.m_segmentOffsetPcr = legacy_iso13818_1::PCR().fromMilliseconds(positionResolutionData.getOffsetThroughCurrentSegmentMs());

                //
                // Adjust base position segment id and offset pcr by first burst.
                //
                legacy_iso13818_1::PCR burstSize = positionResolutionData.getDeliveryClock().getBurstSizeInPcr();
                if (burstSize <= basePosition.m_segmentOffsetPcr) {
                    basePosition.m_segmentOffsetPcr -= burstSize;
                } else {
                    burstSize -= basePosition.m_segmentOffsetPcr;
                    basePosition.m_segmentOffsetPcr = legacy_iso13818_1::PCR(0);
                    basePosition.m_segmentId -= burstSize.toMilliseconds() / m_segmentDurationMs;
                    burstSize = legacy_iso13818_1::PCR().fromMilliseconds(burstSize.toMilliseconds() % m_segmentDurationMs);
                    if (burstSize.toMilliseconds() != 0) {
                        --basePosition.m_segmentId;
                        basePosition.m_segmentOffsetPcr = legacy_iso13818_1::PCR().fromMilliseconds(m_segmentDurationMs) - burstSize;
                    }
                }

                basePosition.m_targetPcr =
                    positionResolutionData.getDeliveryClock().getDeliveryTimeAt(positionResolutionData.getCurrentTime()) -
                    positionResolutionData.getDeliveryClock().getBurstSizeInPcr();
            }
            break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }

    return basePosition;
}

int PointerFileAssetDetail::getCurrentPosition(const PositionResolutionData &positionResolutionData) const {
    int relativePosition = 0;

    if (!m_enableVirtualLivePoint || !m_isAtVirtualLivePoint || !m_isLive || positionResolutionData.getPositionMode() != DEPRECATED_ABR_POSITION_END_POINT) {
        const detail::BasePosition basePosition = getBasePosition(positionResolutionData);
        const legacy_iso13818_1::PCR currentPosition =
            positionResolutionData.getDeliveryClock().getDeliveryTimeAt(positionResolutionData.getCurrentTime()) -
            positionResolutionData.getDeliveryClock().getBurstSizeInPcr();

        if (basePosition.m_targetPcr.isValid() && currentPosition.isValid()) {
            LOG_LOW("Calculating current position using PCR: "
                "current=" + porting::lexical_cast<porting::string>(currentPosition.getValue()) + ", "
                "base=" + porting::lexical_cast<porting::string>(basePosition.m_targetPcr.getValue()));
            // We have a pcr value for the base position and current position, so
            // use that to provide an accurate delta.
            relativePosition =
                currentPosition < basePosition.m_targetPcr ?
                    -(basePosition.m_targetPcr - currentPosition).toMilliseconds() :
                    (currentPosition - basePosition.m_targetPcr).toMilliseconds();
        } else {
            LOG_LOW(
                "Calculating current position using segment offset: "
                "current=" + porting::lexical_cast<porting::string>(positionResolutionData.getSegmentIdBeingDelivered()) + ", "
                "base=" + porting::lexical_cast<porting::string>(basePosition.m_segmentId));
            // Missing pcr value for either base position or current position, so
            // approximate position from segment numbers.
            relativePosition =
                (positionResolutionData.getSegmentIdBeingDelivered() < basePosition.m_segmentId ?
                -static_cast<int>(basePosition.m_segmentId - positionResolutionData.getSegmentIdBeingDelivered()) :
                static_cast<int>(positionResolutionData.getSegmentIdBeingDelivered() - basePosition.m_segmentId))  * m_segmentDurationMs;

            // Add the segment offset in milliseconds, if we know it.
            relativePosition += positionResolutionData.getOffsetThroughCurrentSegmentMs();
            if (basePosition.m_segmentOffsetPcr.isValid()) {
                relativePosition -= basePosition.m_segmentOffsetPcr.toMilliseconds();
            }
        }

        if (m_enableVirtualLivePoint && m_isLive && positionResolutionData.getPositionMode() == DEPRECATED_ABR_POSITION_END_POINT && relativePosition >= 0) {
            // Caught up to live.
            if (m_deliveryMode != DEPRECATED_ABR_DELIVERY_MODE_PAUSED) {
                LOG_LOW("Virtual live point enabled and caught up to live.  Will return 0 for position query relative to live.");
                m_isAtVirtualLivePoint = true;
            } else {
                LOG_LOW("Virtual live point enabled but paused.  Will return 0 for position query relative to live.");
            }
            relativePosition = 0;
        }
    } else {
        LOG_LOW("Virtual live point tracking enabled and at live point.  Will return 0 for position query relative to live.");
    }

    return relativePosition;
}

SeekResponse PointerFileAssetDetail::resolveRelativeTo(const SeekRequest &seekRequest,const int &position, const detail::BasePosition &offsetFrom) const {

    SegmentIdAndOffsetMs offsetFromSegmentAndOfs(offsetFrom.m_segmentId, offsetFrom.m_segmentOffsetPcr.isValid() ? offsetFrom.m_segmentOffsetPcr.toMilliseconds() : 0, m_segmentDurationMs);
    // Get the approximate segment id that we should seek to, relative to the offset segment.
    SegmentIdAndOffsetMs attainedSeekPosition(offsetFromSegmentAndOfs);

    //
    // Clip the segment number to the segment range boundary.
    //
    DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping = DEPRECATED_ABR_SEEK_NOT_CLIPPED;

    bool resolveIsBackwards = position < 0;
    const SegmentIdAndOffsetMs seekOffset(resolveIsBackwards ? -position : position, m_segmentDurationMs);

    // If we're trying to offset to before segment 0, then clip now (as well as later to asset boundaries)
    // We'll ignore wrapping above 0xFFFFFFFF because it happens next century.  I plan to be dead by then.
    bool segmentRangeClipped = false;
    if (resolveIsBackwards && seekOffset > offsetFromSegmentAndOfs) {
        SegmentIdAndOffsetMs startOfSegmentZero(m_segmentDurationMs);
        attainedSeekPosition = startOfSegmentZero;
        segmentRangeClipped = true;
    } else if (resolveIsBackwards) {
        SegmentIdAndOffsetMs tmp(offsetFromSegmentAndOfs - seekOffset.toMilliseconds());
        attainedSeekPosition = tmp;
    } else {
        SegmentIdAndOffsetMs tmp(offsetFromSegmentAndOfs + seekOffset.toMilliseconds());
        attainedSeekPosition = tmp;
    }

    //
    // Clip the attained seek position to the current asset boundaries.
    //
    SegmentIdAndOffsetMs startOfAsset = seekRequest.getSegmentRange().getCurrentStartSegment(seekRequest.getCurrentTime());
    SegmentIdAndOffsetMs endOfAsset = insertLivePointGuard(seekRequest.getSegmentRange(), seekRequest.getSegmentRange().getCurrentEndSegment(seekRequest.getCurrentTime())).toSegmentIdAndOffsetMs(m_segmentDurationMs);

    if (attainedSeekPosition == startOfAsset && segmentRangeClipped) {
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_START;
    } else if (attainedSeekPosition - startOfAsset < 0) {
        SegmentIdAndOffsetMs tmp(startOfAsset);
        attainedSeekPosition = tmp;
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_START;
    } else if (attainedSeekPosition - endOfAsset > 0) {
        SegmentIdAndOffsetMs tmp(endOfAsset);
        attainedSeekPosition = tmp;
        boundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_END;
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }


    const bool seekIsToVirtualLivePoint = offsetFrom.m_isVirtualLivePoint && position >= 0;

    SegmentIdAndOffsetMs attainedSeekSegmentBoundary(attainedSeekPosition.m_segmentId, 0, m_segmentDurationMs);

    // Return how many segments we managed to offset by and whether we clipped to an asset boundary.
    return SeekResponse(
        // The distance between the requested and attained seek position in milliseconds.
        attainedSeekSegmentBoundary - offsetFromSegmentAndOfs,
        // The clipping we carried out.
        boundaryClipping,
        // The attained seek position (just the segment id for now).
        attainedSeekPosition.m_segmentId,
        // If we think we are at the virtual live point.
        seekIsToVirtualLivePoint
        );
}

detail::BasePosition PointerFileAssetDetail::insertLivePointGuard(const SegmentRange &segmentRange, const SegmentIdAndOffsetMs &publishedEndPoint) const {
    detail::BasePosition calculatedEndPoint;
    calculatedEndPoint.m_segmentId = publishedEndPoint.m_segmentId;
    calculatedEndPoint.m_segmentOffsetPcr = legacy_iso13818_1::PCR().fromMilliseconds(publishedEndPoint.m_offsetMs);

    if (m_isLive) {

        // The number of guard segments to keep between most recently published
        // live point and the last received segment is calculated based on the live
        // point guard.
        const int numGuardSegments =
          // The number of whole segments that can fit into the live point guard.
          (getLivePointGuardMs() / m_segmentDurationMs) +
          // Always provide AT LEAST the guard they ask for.
          (getLivePointGuardMs() % m_segmentDurationMs > 0 ? 1 : 0);

        calculatedEndPoint.m_segmentId -= segmentRange.getMaximumClientSegmentUsage() + numGuardSegments - 1;
    }

    return calculatedEndPoint;
}

DurationMs PointerFileAssetDetail::getAccurateSegmentDurationMs(const MediaSequenceType mediaSequenceNo) const {
    return DownloadableSegment::noAccurateSegmentDuration;   // Cannot supply an accurate segment duration from only the pointer file.
}

DEPRECATED_ABR_ASSET_TYPE PointerFileAssetDetail::getAssetType() const {
    return m_isLive ? DEPRECATED_ABR_ASSET_TYPE_LIVE : DEPRECATED_ABR_ASSET_TYPE_VOD;
}

void PointerFileAssetDetail::getNonTransientData(NonTransientData &nonTransientData) const {
    nonTransientData.m_containsNonTransientData = true;
    nonTransientData.m_isAtVirtualLivePoint = m_isAtVirtualLivePoint;
}

void PointerFileAssetDetail::restoreNonTransientData(const NonTransientData &nonTransientData) {
    if (nonTransientData.m_containsNonTransientData) {
        m_isAtVirtualLivePoint = nonTransientData.m_isAtVirtualLivePoint;
    }
}

} // namespace legacy_abr

