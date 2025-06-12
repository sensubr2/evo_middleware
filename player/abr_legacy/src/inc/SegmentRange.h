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
#ifndef SEGMENTRANGE_H
#define SEGMENTRANGE_H

#include "SegmentIdAndOffsetMs.h"
#include "Primitive.h"

namespace legacy_abr {

/**
 * Provides the current segment range for a given asset.  For non-live assets
 * this will always be the change range provided, since the start and end
 * of the asset range do not change.  For live assets, the estimated advance
 * of the segment range is calculated.
 */
class SegmentRange {
public:
	/**
	 * Default constructor.  Provides an uninitialized sliding window.
	 */
	SegmentRange();

	/**
	 * Initializes a sliding window with the provided parameters.
	 * @param maximumClientSegmentUsage The maximum number if segments to hold on the client
	 * @param currentTime The current clock time in milliseconds.
     * @param isLive Whether the asset is live.
     * @param isRestart Whether the asset is a restart event.
	 * @param startSegment The first segment in the available range.
	 * @param endSegment The last segment in the available range.
	 * @param segmentDurationMs The estimated duration of each segment in milliseconds.
	 */
	SegmentRange(
        const unsigned long maximumClientSegmentUsage,
		const AbsoluteTimeValue currentTime,
		const bool isLive,
        const bool isRestart,
		const unsigned long startSegment,
		const unsigned long endSegment,
		const DurationMs segmentDurationMs,
        const int reviewBufferDepthInSegments
		);

    /**
     * Return the approximate segment duration for this stream in milliseconds.
     * @return Segment duration in milliseconds.
     */
    DurationMs getSegmentDurationMs() const;

	/**
	 * Return an estimated start segment at the given time.
	 * @param currentTime The time to give the id of the start segment in the range.
	 * @return An estimated start segment at the given time.
	 */
	SegmentIdAndOffsetMs getCurrentStartSegment(const AbsoluteTimeValue currentTime) const;

	/**
	 * Return an estimated end segment at the given time.
	 * @param currentTime The time to give the id of the end segment in the range.
	 * @return An estimated end segment at the given time.
	 */
	SegmentIdAndOffsetMs getCurrentEndSegment(const AbsoluteTimeValue currentTime) const;

	/**
	 * Update the segment range for a segment arriving.  If the segment arrived before
	 * the estimated segment range end has been reached then future ranges will be
	 * adjusted to reflect this.  If the segment is indicated as arriving late and
	 * the estimated segment range has moved beyond this range then future segment
	 * range requests will be adjusted to reflect this.
	 * @param currentTime The time to notify the arrival of a late segment.
	 * @param segmentId The id of the segment that arrived late.
	 * @param wasLate If the request was initially made too early, set this flag.
	 */
	void handleSegmentArrived(const AbsoluteTimeValue currentTime, const unsigned long segmentId, const bool wasLate);

    /**
     * Log details such as the asset type (vod/live), and review buffer window.
     */
    void logSegmentDetails(const AbsoluteTimeValue currentTime) const;

    /**
     * Returns the maximum number of segments to be stored in the buffer.
     * @return: The number of segments to store in the buffer.
     */
    unsigned long getMaximumClientSegmentUsage() const;

    /**
     * Sets the number of segments as a maximum to be stored in the buffer.
     * @param maxSegments: the new value for the maximum number of segments stored in the buffer.
     */
    void setMaximumClientSegmentUsage(const unsigned long maxSegments);

    /**
     * Returns true if the given segment ID is within the live point window and
     * should be paced, even for download.
	 * @param currentTime The time to use to calculate the review buffer window position.
     * @param segmentId The segment id to test if it is within the live window.
     * @return True if the given segment id is within the live window.
     */
    bool isInLivePointWindow(const AbsoluteTimeValue currentTime, const unsigned long segmentId) const;
private:
    /**
	 * Returns the estimated number of segments that will have elapsed  between
	 * the initialization time and the provided time.
	 * @param currentTime The time to use to calculate the number of elapsed
	 *                    segments.
     * @param forStartBoundary Whether the elapsed segments is for the start
     *                         boundary of the range.
	 * @return The estimated number of elapsed segments.
	 */
	unsigned long getElapsedSegments(const AbsoluteTimeValue currentTime, const bool forStartBoundary) const;

	/**
	 * Returns the estimated number of milliseconds that would have elapsed
     * through the segment between the initialization time and the provided time.
	 * @param currentTime The time to use to calculate the number of elapsed
	 *                    segments.
	 * @return The estimated number of milliseconds elapsed through the current segment.
	 */
    DurationMs getElapsedMsIntoSegment(const AbsoluteTimeValue currentTime) const;

    /** This is the number of segments that the client shall work with locally . */
    Primitive<unsigned long> m_maximumClientSegmentUsage;
	/** The time at which this sliding window was initialized. */
	Primitive<AbsoluteTimeValue> m_initializationTime;
	/** The amount of milliseconds to adjust the time when calculating elapsed segments. */
	Primitive<DurationMs> m_elapsedSegmentTimeAdjustmentMs;
	/** Whether the segment range is for a live asset or not. */
	Primitive<bool> m_isLive;
    /** Whether the asset is a restart event. */
    Primitive<bool> m_isRestart;
	/** The first segment available at the initialization time. */
	Primitive<unsigned long> m_startSegment;
	/** The end segment available at the initialization time. */
	Primitive<unsigned long> m_endSegment;
	/** The segment size in milliseconds. */
	Primitive<DurationMs> m_segmentDurationMs;
    /** The published or derived depth of the review buffer in segments. */
    Primitive<int> m_reviewBufferDepthInSegments;
};

} // namespace abr

#endif
