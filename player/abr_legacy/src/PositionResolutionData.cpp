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
#include "PositionResolutionData.h"

#include "DeliveryClock.h"

namespace legacy_abr {

const unsigned long PositionResolutionData::m_firstTunedSegmentNumberNotSet = porting::numeric_limits<unsigned long>::max();

PositionResolutionData::PositionResolutionData(
	const DEPRECATED_ABR_POSITION_TYPE positionMode,
	const SegmentRange &segmentRange,
	const unsigned long firstTunedSegmentNumber,
    const StreamReferencePoint &streamReferencePoint,
	const deliverer::DeliveryClock &deliveryClock,
	const unsigned long segmentIdBeingDelivered,
    const legacy_iso13818_1::PCR firstPcrInSegment,
    const AbsoluteTimeValue currentTime) :
    m_positionMode(positionMode),
    m_segmentRange(segmentRange),
    m_firstTunedSegmentNumber(firstTunedSegmentNumber),
    m_streamReferencePoint(streamReferencePoint),
    m_deliveryClock(deliveryClock),
    m_segmentIdBeingDelivered(segmentIdBeingDelivered),
    m_firstPcrInSegment(firstPcrInSegment),
    m_currentTime(currentTime) {
}


DEPRECATED_ABR_POSITION_TYPE PositionResolutionData::getPositionMode() const {
    return m_positionMode;
}

void PositionResolutionData::setPositionMode(const DEPRECATED_ABR_POSITION_TYPE positionMode) {
    m_positionMode = positionMode;
}

const SegmentRange &PositionResolutionData::getSegmentRange() const {
    return m_segmentRange;
}

unsigned long PositionResolutionData::getFirstTunedSegmentNumber() const {
    return m_firstTunedSegmentNumber;
}

const StreamReferencePoint &PositionResolutionData::getStreamReferencePoint() const {
    return m_streamReferencePoint;
}

const deliverer::DeliveryClock &PositionResolutionData::getDeliveryClock() const {
    return m_deliveryClock;
}

unsigned long PositionResolutionData::getSegmentIdBeingDelivered() const {
    return m_segmentIdBeingDelivered;
}

AbsoluteTimeValue PositionResolutionData::getCurrentTime() const {
    return m_currentTime;
}

const legacy_iso13818_1::PCR &PositionResolutionData::getFirstPcrInSegment() const {
    return m_firstPcrInSegment;
}

DurationMs PositionResolutionData::getOffsetThroughCurrentSegmentMs() const {
	DurationMs offsetMs = 0;

	if (m_deliveryClock.isValid() && m_firstPcrInSegment.isValid()) {
		offsetMs = (m_deliveryClock.getDeliveryTimeAt(m_currentTime)- m_firstPcrInSegment).toMilliseconds();
	}

	return offsetMs;
}


} // namespace legacy_abr
