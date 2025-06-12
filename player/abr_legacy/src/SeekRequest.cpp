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
#include "SeekRequest.h"

#include "SegmentCount.h"
#include "SegmentRange.h"

namespace legacy_abr {

SeekRequest::SeekRequest(
    SeekPosition& seekPosition,
	const DEPRECATED_ABR_POSITION_TYPE positionMode,
	const SegmentRange &segmentRange,
	const unsigned long firstTunedChunkNumber,
    const StreamReferencePoint &streamReferencePoint,
    const deliverer::DeliveryClock &deliveryClock,
	const unsigned long chunkIdBeingDelivered,
    const legacy_iso13818_1::PCR firstPcrInSegment,
	const AbsoluteTimeValue currentTime,
    const DEPRECATED_ABR_SESSION_TYPE sessionType) : 
    PositionResolutionData(
        positionMode,
        segmentRange,
        firstTunedChunkNumber,
        streamReferencePoint,
        deliveryClock,
        chunkIdBeingDelivered,
        firstPcrInSegment,
        currentTime),
    m_seekPosition(seekPosition.clone()),
    m_sessionType(sessionType) {
}



SeekRequest::~SeekRequest(){
    delete m_seekPosition;
}

SeekRequest::SeekPosition &SeekRequest::getSeekPosition() const {
    return *m_seekPosition;
}

DEPRECATED_ABR_SESSION_TYPE SeekRequest::getSessionType() const {
    return m_sessionType;
}

} // namespace legacy_abr
