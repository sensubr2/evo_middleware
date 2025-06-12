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
#ifndef POSITIONRESOLUTIONDATA_H
#define POSITIONRESOLUTIONDATA_H

#include "AbrCommon.h"

#include "PCR.h"

namespace legacy_abr {

class SegmentRange;
class StreamReferencePoint;

namespace deliverer {
class DeliveryClock;
}

/**
 * Encapsulates the basic parameters and objects required to reference a stream 
 * position in time and position in order to resolve a seek request.
 */
class PositionResolutionData : private NotAllocatable {
public:
  	/**
	 * Construct a seek request with all the information required to resolve 
	 * the seek request.
	 * @param seekPosition The requested seek position.
	 * @param positionMode The mode to interpret the seek position.
	 * @param changeRange The estimated segment range currently available on the CDN.
	 * @param firstTunedSegmentNumber The number of the first tuned segment.
	 * @param segmentIdBeingDelivered The ID of the current segment being delivered.
	 * @param currentTime The current system time in milliseconds.
	 */
	PositionResolutionData(
		const DEPRECATED_ABR_POSITION_TYPE positionMode,
		const SegmentRange &segmentRange,
		const unsigned long firstTunedSegmentNumber,
        const StreamReferencePoint &streamReferencePoint,
		const deliverer::DeliveryClock &deliveryClock,
		const unsigned long segmentIdBeingDelivered,
        const legacy_iso13818_1::PCR firstPcrInSegment,
        const AbsoluteTimeValue currentTime);

    /**
     * Return the position mode for this request.
     * @return The position mode for this request.
     */
    DEPRECATED_ABR_POSITION_TYPE getPositionMode() const;

    /**
     * Change the position mode for this request.
     * @param positionMode The new position mode.
     */
    void setPositionMode(const DEPRECATED_ABR_POSITION_TYPE positionMode);

    /**
     * Return the segment range for this request.
     * @return The segment range for this request.
     */
    const SegmentRange &getSegmentRange() const;
    
    /**
     * Return the first tuned segment number.
     * @return The first tuned segment number.
     */
    unsigned long getFirstTunedSegmentNumber() const;

    /**
     * Get the reference point from the stream.
     * @return The stream reference point.
     */
    const StreamReferencePoint &getStreamReferencePoint() const;

    /**
     * Returns a reference to the delivery clock.
     * @return The delivery clock.
     */
    const deliverer::DeliveryClock &getDeliveryClock() const;

    /**
     * Return the current segment id being delivered.
     * @return The current segment id being delivered.
     */
    unsigned long getSegmentIdBeingDelivered() const;

	/** 
     * Returns the current system time.
     * @return The current system time.
     */
	AbsoluteTimeValue getCurrentTime() const;

    /**
     * Returns the first pcr in the current segment being delivered.
     * @return The first pcr in the current segment being delivered.
     */
    const legacy_iso13818_1::PCR &getFirstPcrInSegment() const;

    /**
     * Returns the delta between the first pcr and the current pcr in ms.
     * @return The delta between the first pcr and the current pcr in ms.
     */
    DurationMs getOffsetThroughCurrentSegmentMs() const;

    /** A constant to indiciate the first tuned segment number is not set. */
    static const unsigned long m_firstTunedSegmentNumberNotSet;

private:
    /** The seek position mode to use for interpreting the seek position. */
	DEPRECATED_ABR_POSITION_TYPE m_positionMode;
	/** The segment range available on the CDN. */
	const SegmentRange &m_segmentRange;
	/** The ID of the first tuned segment. */
	const unsigned long m_firstTunedSegmentNumber;
    /** A reference point in the stream. */
    const StreamReferencePoint &m_streamReferencePoint;
    /** The delivery clock. */
    const deliverer::DeliveryClock &m_deliveryClock;
	/** The ID of the current segment being delivered. */
	const unsigned long m_segmentIdBeingDelivered;
    /** The first PCR in the current segment being delivered. */
    const legacy_iso13818_1::PCR m_firstPcrInSegment;
	/** The current system time. */
	const AbsoluteTimeValue m_currentTime;

};

} // namespace abr

#endif

