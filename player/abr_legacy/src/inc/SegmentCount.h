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

namespace legacy_abr {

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
     * @param[in] requiresAvailableSegment Whether we are limited by a segment count.
     */
    bool isNextSegmentAvailable(const unsigned long maxAllocatedDataSize, bool requiresAvailableSegment) const;

    /**
     * Returns the current number of available segments.
     * @return The current number of available segments.
     */
    long getSegmentAvailability() const;

    /**
     * Block until a segment becomes available or the call is interrupted or
     * timeout.
     * The call will return when any of the following conditions are met:
     *  - Both the minimum segment and buffer availability constraints are met.
     *  - The timeout has expired.
     *  - A call to interruptWait is received.
     * @param timeout The number of milliseconds to timeout, or 0 for no timeout.
     * @param minSegmentAvailability The minimum number of segments to be available before unblocking.
     * @param maxAllocatedDataSize The maximum amount of data that may be allocated.
     * @param estimatedSegmentSize Estimates size of the next segment
     * @param requiresAvailableSegment States whether we should take into account the number of segments in memory.
     * @param relayLock The lock to release (if any) when the segment count lock is acquired.
     * @return True if a segment is now available, false if interrupted or timeout.
     */
    bool waitUntilSegmentAvailable(const DurationMs timeout, 
                                 const long minSegmentAvailability, 
                                 const unsigned long maxAllocatedDataSize, 
                                 const unsigned long estimatedSegmentSize, 
                                 bool requiresAvailableSegment,
                                 porting::mutex::scoped_lock *const relayLock = 0) const;

    /**
     * Interrupt threads waiting for a segment to become available.
     */
    void interruptWait() const;

    /**
     * Get the next counter.
     */
    unsigned long getNextSegmentNumber() const;

    /**
     * Log details last segment in pointer file, number of available segments and next segment.
     */
    void logSegmentDetails() const;

    /**
     * Indicates whether the next segment is the last.
     * For live content, this indicates that the end of the available content in the initial burst has been reached.
     * For VOD content, this indicates that the end of the entire asset has been reached.
     */
    bool isLastSegment() const;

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
     * Returns true if this instance hasn't been initialized.
     */
    bool isInitialized() const;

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
     * Return the maximum number of segments that can be held in the buffer.
     * @return The maximum number of segments that can be held in the buffer.
     */
    long getMaxAvailable() const;

    /**
     * Return the allocated data size.
     * @return The allocated data size.
     */
    unsigned long getAllocatedDataSize() const;

    /**
     * Check if enough memory is free to hold the next segment
     * @param maxAllocatedDataSize Our maximum memory pool size minus the size of the next segment.
     */
    bool isEnoughMemoryFree(const unsigned long maxAllocatedDataSize) const;

    /** A magic number to represent last segment not set. */
    static const unsigned long LAST_SEGMENT_NOT_SET;
    
private:

    /** Protect concurrent access to availability. */
	mutable NonAssignable<legacy_abr::porting::mutex> m_countChangeMutex;
	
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
