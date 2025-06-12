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
#ifndef SEGMENTCOUNT_H
#define SEGMENTCOUNT_H

#include "AbrCommon.h"
#include "NonAssignable.h"
#include "Primitive.h"

namespace abr {

/** 
 * Maintain segment number counts.
 * This class maintains two counters ... availability and next.
 * The availability counter is incremented whenever there is space to pull a new segment into the client.
 * The next counter is incremented whenever a complete segment is successfully acquired from the network.
 * The next segment is considered "available" if the next counter is less than the availability.
 */
class SegmentCount : public Allocatable {
public:
    /**
     * Constructor.
     * @param firstSegment  The first segment available.
     * @param maximumRange  The maximum number of segments that can be held by the client.
     * @param lastSegment   The last segment available (for live, this shall be the sum of the first two args).
     */
    SegmentCount(const unsigned long firstSegment, const unsigned long maximumRange, const unsigned long lastSegment);

    /**
     * Check if the next segment is available for consumption
     * @param[in] maxAllocatedDataSize The maximum amount that we can already have allocated to be allowed to download the next segment
     */
    bool isNextSegmentAvailable(const unsigned long maxAllocatedDataSize) const;

    /**
     * Returns the current number of available segments.
     * @return The current number of available segments.
     */
    long getSegmentAvailability() const;

    /**
     * Get the next counter.
     */
    unsigned long getNextSegmentNumber() const;

    /**
     * Update local's to reflect a change - currently just adjusts m_lastSegment
     * entry
     */
    void update(unsigned long newLast) { m_lastSegment = newLast; }

    /**
     * Increment the availability counter, increase the number of segments available by one.
     * @param dataSize The amount of data allocated in the freed segment.
     */
    void incrementAvailability(const unsigned long dataSize);
    /**
     * Decrement the amount of segments available.
     * @param dataSize The amount of data allocated in the new segment.
     */
    void decrementAvailability(const unsigned long dataSize);

    /**
     * Increment the next counter
     */
    void incrementNext();

    /**
     * Set the position by specifying the next segment id.
     */
    void setPosition(const unsigned long segmentId);
    
    /** 
     * Set the maximum segments for the buffer.
     * @param max: the new maximum size in segments of the buffer. 
     */
    void setMaxAvailable(const unsigned long max);

    /**
     * Check if enough memory is free to hold the next segment
     * @param maxAllocatedDataSize Our maximum memory pool size minus the size of the next segment.
     */
    bool isEnoughMemoryFree(const unsigned long maxAllocatedDataSize) const;

    /** A magic number to represent last segment not set. */
    static const unsigned long LAST_SEGMENT_NOT_SET;
    
private:

    /** Protect concurrent access to availability. */
    mutable NonAssignable<abr::porting::mutex> m_countChangeMutex;
    
    /** Condition for segment availability changing. */
    mutable NonAssignable<porting::condition> m_segmentAvailableCondition;
    
    /** The number of the next segment to download. */
    Primitive<unsigned long> m_nextSegment;

    /** A counter of the number of available segments. */
    NonAssignable<long> m_availableSegmentCount;

    /** A count of the amount of data allocated. */
    NonAssignable<unsigned long> m_allocatedDataSize;

    /**
     * the maximum range of segments in the buffer.
     */
    Primitive<long> m_maximumRange;
    
    /**
     * For VOD, this is the value of the last segment in the asset. For live, 
     * when set, content is being taken from the initial burst and this is the 
     * value of the end of that burst.
     */
    unsigned long m_lastSegment;

};

} // namespace abr

#endif
