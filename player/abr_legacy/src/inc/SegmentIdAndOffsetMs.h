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
#ifndef SEGMENTIDANDOFFSETMS_H
#define SEGMENTIDANDOFFSETMS_H

#include "SegmentIdAndOffsetMsDetail.h"

namespace legacy_abr {

/**
 * Holds values representing a segment id and millisecond offset within that segment.
 */
struct SegmentIdAndOffsetMs {
    friend struct SegmentIdAndOffsetMsBaseType<SegmentId, unsigned long>;
    friend struct SegmentIdAndOffsetMsBaseType<OffsetMs, long>;
    friend SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &v, const porting::int64_t &distanceMs);
    friend SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r);
    friend SegmentIdAndOffsetMs operator-(const SegmentIdAndOffsetMs &v, const porting::uint64_t &distanceMs);

public:
    /**
     * Construct a new position with a segment id and offset of 0 and the specified segment duration.
     * @param segmentDurationMs The segment duration in milliseconds.
     */
    explicit SegmentIdAndOffsetMs(const unsigned long segmentDurationMs);

    /**
     * Construct a new position with a segment id and offset derived from the given offset ms and
     * segment duration.
     * @param offsetMs The offset position in milliseconds from 0.
     * @param segmentDurationMs The segment duration in milliseconds.
     */
    SegmentIdAndOffsetMs(const porting::uint64_t offsetMs, const unsigned long segmentDurationMs);

    /**
     * Construct a new position with the given segment id, offset and segment duration.
     * @param segmentId The segment ID.
     * @param offsetMs The offset in milliseconds.
     * @param segmentDurationMs The segment duration in milliseconds.
     */
    SegmentIdAndOffsetMs(const unsigned long segmentId, const long offsetMs, const unsigned long segmentDurationMs);

    /**
     * Convert the segment id and offset ms to a distance from 0 in milliseconds.
     * @return Distance of this position from 0 in milliseconds.
     */
    porting::uint64_t toMilliseconds() const;

    /// The segment id this position refers to.
    SegmentId m_segmentId;

    /// The offset in milliseconds from the beginning of the segment id this position refers to.
    OffsetMs m_offsetMs;

private:
    /**
     * Increment the current segment id by a value.
     * @param segmentOffset The amount to increment by.
     */
    void add(const unsigned long segmentOffset);

    /**
     * Increment the current segment offset ms by a value.
     * If the resulting offset value is less than 0 or greater than the segment
     * duration then the segment id is also modified and the offset is adjusted
     * accordingly.
     * @param offset The amount to increment by in milliseconds.
     */
    void add(const long offset);

    /**
     * Decrement the current segment id by a value.
     * @param segmentOffset The amount to decrement by.
     */
    void subtract(const unsigned long segmentOffset);

    /**
     * Decrement the current segment offset ms by a value.
     * If the resulting offset value is less than 0 or greater than the segment
     * duration then the segment id is also modified and the offset is adjusted
     * accordingly.
     * @param offset The amount to increment by in milliseconds.
     */
    void subtract(const long offset);

    /// The configured segment duration.
    unsigned long m_segmentDurationMs;
};

/**
 * Compare two segment id/ms offset positions and return if the first is less than the second.
 * @param l Left operand.
 * @param r Right operand.
 * @return True if l is before r.
 */
bool operator<(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r);

/**
 * Compare two segment id/ms offset positions and return if the first greater than the second.
 * @param l Left operand.
 * @param r Right operand.
 * @return True if l is after r.
 */
bool operator>(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r);

/**
 * Return the sum of the given position and distance.
 * @param v The value to add the distance to.
 * @param distanceMs The distance in milliseconds.
 * @return The sum of the given position and distance.
 */
SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &v, const porting::int64_t &distanceMs);

/**
 * Return the sum of the two positions.
 * @param l The left operand.
 * @param r The right operand.
 * @return The sum of two positions.
 */
SegmentIdAndOffsetMs operator+(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r);

/**
 * Return the given position with the distance provided subtracted.
 * @param v The value to subtract the distance from.
 * @param distanceMs The distance in milliseconds.
 * @return The given position with the distance provided subtracted.
 */
SegmentIdAndOffsetMs operator-(const SegmentIdAndOffsetMs &v, const porting::uint64_t &distanceMs);

/**
 * Return the distance between two segment id/ms offset positions in milliseconds.
 * The segment duration of both are assumed to be the same, else the result is undefined.
 * @param l Start point.
 * @param r End point.
 * @return The distance between l and r in milliseconds.
 */
long operator-(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r);

/**
 * A simple comparison operator.
 * The segment duration of both are assumed to be the same.
 * @param l The left operand.
 * @param r The right operand.
 * @return True if the two positions match.
 */
bool operator==(const SegmentIdAndOffsetMs &l, const SegmentIdAndOffsetMs &r);

} // namespace abr

#include "SegmentIdAndOffsetMsDetailInline.h"

#endif
