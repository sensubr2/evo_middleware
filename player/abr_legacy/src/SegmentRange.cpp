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
#include "SegmentRange.h"
#include "AbrCommon.h"

namespace legacy_abr {


SegmentRange::SegmentRange() {
}

SegmentRange::SegmentRange(
        const unsigned long maximumClientSegmentUsage,
        const AbsoluteTimeValue currentTime,
        const bool isLive,
        const bool isRestart,
        const unsigned long startSegment,
        const unsigned long endSegment,
        const DurationMs segmentDurationMs,
        const int reviewBufferDepthInSegments) :
    m_maximumClientSegmentUsage(maximumClientSegmentUsage),
    m_initializationTime(currentTime),
    m_isLive(isLive),
    m_isRestart(isRestart),
    m_startSegment(startSegment),
    m_endSegment(endSegment),
    m_segmentDurationMs(segmentDurationMs),
    m_reviewBufferDepthInSegments(reviewBufferDepthInSegments) {
}

DurationMs SegmentRange::getSegmentDurationMs() const {
    return m_segmentDurationMs;
}

SegmentIdAndOffsetMs SegmentRange::getCurrentStartSegment(const AbsoluteTimeValue currentTime) const {

    using namespace legacy_abr::porting;

    unsigned long currentSegment;
    DurationMs currentOffest = getElapsedMsIntoSegment(currentTime);

    if (((static_cast<long>(m_endSegment) - static_cast<long>(m_startSegment)) + 1) >= m_reviewBufferDepthInSegments) { // If there is a whole review-buffers worth of available segments.
        // The current start segment is the end segment number minus the review buffer depth plus
        // the number of elapsed segments.
        currentSegment =
        m_endSegment - m_reviewBufferDepthInSegments + 1 + getElapsedSegments(currentTime, true);
    }
    else { // There is not yet a whole review-buffers worth of available segments.
        currentSegment = m_startSegment + getElapsedSegments(currentTime, true);
    }

    if (static_cast<long>(currentSegment) - static_cast<long>(m_startSegment) < 0) {
        currentSegment = m_startSegment;
        currentOffest = 0;
    }
    return SegmentIdAndOffsetMs(currentSegment, currentOffest, m_segmentDurationMs);
}

SegmentIdAndOffsetMs SegmentRange::getCurrentEndSegment(const AbsoluteTimeValue currentTime) const {
    return
        SegmentIdAndOffsetMs(
            m_endSegment + getElapsedSegments(currentTime, false),
            getElapsedMsIntoSegment(currentTime), m_segmentDurationMs);
}

unsigned long SegmentRange::getElapsedSegments(const AbsoluteTimeValue currentTime, const bool forStartBoundary) const {
    return m_isLive && (!forStartBoundary || !m_isRestart) ?
        (currentTime - m_initializationTime + m_elapsedSegmentTimeAdjustmentMs) / m_segmentDurationMs :
        0;
}

DurationMs SegmentRange::getElapsedMsIntoSegment(const AbsoluteTimeValue currentTime) const {
    return m_isLive && !m_isRestart ?
        (currentTime - m_initializationTime + m_elapsedSegmentTimeAdjustmentMs) % m_segmentDurationMs :
        0;
}

void SegmentRange::handleSegmentArrived(const AbsoluteTimeValue currentTime, const unsigned long segmentId, const bool wasLate) {
    // The segment range only advances for live streams.        
    if (m_isLive) {
        const SegmentIdAndOffsetMs currentEndSegment = getCurrentEndSegment(currentTime);   

        if (wasLate && (static_cast<long>(currentEndSegment.m_segmentId) - static_cast<long>(segmentId) > 0)) { 
              const long msModulus = (currentTime - m_initializationTime + m_elapsedSegmentTimeAdjustmentMs) % m_segmentDurationMs;
              m_elapsedSegmentTimeAdjustmentMs += msModulus;                        
        }
        else if (static_cast<long>(currentEndSegment.m_segmentId) - static_cast<long>(segmentId) < 0) {
            // Make future elapsed time to be within actual range on server.
            long wholeSegments = static_cast<long>(segmentId)- static_cast<long>(currentEndSegment.m_segmentId);
            if (!wasLate) {
                         --wholeSegments;
            }
            const long wholeSegmentDeltaMs = wholeSegments * m_segmentDurationMs;
                         
            const long msModulus = (currentTime - m_initializationTime + m_elapsedSegmentTimeAdjustmentMs) % m_segmentDurationMs;
            m_elapsedSegmentTimeAdjustmentMs += wholeSegmentDeltaMs + msModulus;                
        }
     }
}

void SegmentRange::logSegmentDetails(const AbsoluteTimeValue currentTime) const {
    const SegmentIdAndOffsetMs currentStartSegment = getCurrentStartSegment(currentTime);
    const SegmentIdAndOffsetMs currentEndSegment = getCurrentEndSegment(currentTime);

    LOG_MESSAGE(
        "Pointer file=" +
            formatSegmentNumber<porting::string>(m_startSegment) + "-" + formatSegmentNumber<porting::string>(m_endSegment) + ", "
        "Review buffer window=" +
        formatSegmentNumber<porting::string>(currentStartSegment.m_segmentId) + "+" + porting::lexical_cast<porting::string>(currentStartSegment.m_offsetMs) + "ms" +
        "-" +
        formatSegmentNumber<porting::string>(currentEndSegment.m_segmentId) + "+" + porting::lexical_cast<porting::string>(currentEndSegment.m_offsetMs) + "ms"
        );
}

unsigned long SegmentRange::getMaximumClientSegmentUsage() const {
    return m_maximumClientSegmentUsage;
}

void SegmentRange::setMaximumClientSegmentUsage(const unsigned long maxSegments) {
    m_maximumClientSegmentUsage = maxSegments;
}

bool SegmentRange::isInLivePointWindow(const AbsoluteTimeValue currentTime, const unsigned long segmentId) const {
    return m_isLive && (0 > static_cast<long>(getCurrentEndSegment(currentTime).m_segmentId) - static_cast<long>(m_maximumClientSegmentUsage) - static_cast<long>(segmentId));
}

} // namespace legacy_abr
