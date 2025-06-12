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
#include "AbrCommon.h"
#include "SegmentCount.h"
#include "ThreadObject.h"

namespace legacy_abr {

/*
 * A magic number to represent last segment not set.  On reaching the wrap point
 * the ABR library may do something odd.  With this in mind, this value has 
 * been selected for the following reasons:
 *  - With a 32 bit ulong and 2 second segments, it will take 253 years to wrap.
 *  - I won't be here to deal with the fallout in 253 years.
 */
const unsigned long SegmentCount::LAST_SEGMENT_NOT_SET = porting::numeric_limits<unsigned long>::max();

SegmentCount::SegmentCount(const unsigned long firstSegment, const unsigned long maximumRange, const unsigned long lastSegment) :
	m_nextSegment(firstSegment),
	m_availableSegmentCount(maximumRange),
    m_allocatedDataSize(0),
	m_maximumRange(maximumRange),
	m_lastSegment(lastSegment) {
}

bool SegmentCount::isNextSegmentAvailable(const unsigned long maxAllocatedDataSize, bool requiresAvailableSegment) const {
    porting::mutex::scoped_lock l(m_countChangeMutex);
    bool isAvailable = true;
    if (requiresAvailableSegment) {
        isAvailable = m_availableSegmentCount > 0;
    }
    isAvailable &= isEnoughMemoryFree(maxAllocatedDataSize);
    return isAvailable;
}

bool SegmentCount::isEnoughMemoryFree(const unsigned long maxAllocatedDataSize) const {
    LOG_LOW("currently allocated is " + porting::lexical_cast<porting::string>(m_allocatedDataSize) + 
        " Max minus next size is " + porting::lexical_cast<porting::string>(maxAllocatedDataSize));
    return m_allocatedDataSize <= maxAllocatedDataSize;
}

long SegmentCount::getSegmentAvailability() const {
    using namespace legacy_abr::porting;
    porting::mutex::scoped_lock lock(m_countChangeMutex);
    return max(0L, static_cast<long>(m_availableSegmentCount));
}

bool SegmentCount::waitUntilSegmentAvailable(const DurationMs timeout, const long minSegmentAvailability, const unsigned long maxAllocatedDataSize, const unsigned long estimatedSegmentSize, bool requiresAvailableSegment, porting::mutex::scoped_lock *const relayLock) const {
    using namespace legacy_abr::porting;
    porting::mutex::scoped_lock lock(m_countChangeMutex);

    if (relayLock) {
        relayLock->unlock();
    }

    bool somethingChanged = true;
    bool doWait = true;

    while (somethingChanged && doWait) {
        if (m_availableSegmentCount < max(1L, minSegmentAvailability) && requiresAvailableSegment) {
            LOG_LOW("Waiting for segment availability because at least " + porting::lexical_cast<porting::string>(max(1L, minSegmentAvailability)) + " segments need to be available.");
        } else if (m_allocatedDataSize  + estimatedSegmentSize > maxAllocatedDataSize) {
            LOG_LOW("Waiting for buffer availability because there is not room for a segment sized " + porting::lexical_cast<porting::string>(estimatedSegmentSize) + " in the remaining memory.");
        } else {
            LOG_LOW("Both segment and buffer availability satisfied.  Not waiting for segment availability.");
            doWait = false;
        }

        if (doWait) {
            const long lastSegmentAvailability = m_availableSegmentCount;
            const unsigned long allocatedDataSize = m_allocatedDataSize;
            if (timeout) {
                doTimedWait(static_cast<porting::condition&>(m_segmentAvailableCondition), lock, timeout);
            } else {
                static_cast<porting::condition&>(m_segmentAvailableCondition).wait(lock);
            }
            somethingChanged = (lastSegmentAvailability != m_availableSegmentCount) || (allocatedDataSize != m_allocatedDataSize);
            if (!somethingChanged) {
                LOG_LOW("Timeout or interrupt waiting for buffer space.");
            }
        }
    }

    // Both conditions were met if we didn't have to wait.
    return !doWait;
}

/**
 * Interrupt threads waiting for a segment to become available.
 */
void SegmentCount::interruptWait() const {
    porting::mutex::scoped_lock l(m_countChangeMutex);
    static_cast<porting::condition&>(m_segmentAvailableCondition).notify_one();
}

/**
 * Log details last segment in pointer file, next segment and available segments.
 */
void SegmentCount::logSegmentDetails() const {
    LOG_MESSAGE(
        "Segment details: "
        "Available segments=" + porting::lexical_cast<porting::string>(m_availableSegmentCount) + ", "
        "next segment=" + formatSegmentNumber<porting::string>(m_nextSegment));
}

unsigned long SegmentCount::getNextSegmentNumber() const {
    return m_nextSegment;
}

bool SegmentCount::isLastSegment() const {
	return m_lastSegment != LAST_SEGMENT_NOT_SET ? m_lastSegment <= m_nextSegment : false;
}

void SegmentCount::incrementAvailability(const unsigned long dataSize) {
    porting::mutex::scoped_lock l(m_countChangeMutex);

    // flush segments are not included in the segment counter so we check data size
    if (m_availableSegmentCount < m_maximumRange) {
        ++m_availableSegmentCount;
    }
    if (m_availableSegmentCount > 0) {
        static_cast<porting::condition&>(m_segmentAvailableCondition).notify_one();
    }
    if (m_allocatedDataSize < dataSize) {
        LOG_ERROR("Allocated data size (" + porting::lexical_cast<porting::string>(m_allocatedDataSize) + ") is less than freed data size (" + porting::lexical_cast<porting::string>(dataSize) + ").  Assuming allocated size of 0.");
        m_allocatedDataSize = 0;
    } else {
        m_allocatedDataSize -= dataSize;
        LOG_LOW(porting::lexical_cast<porting::string>(dataSize) + " freed. " + porting::lexical_cast<porting::string>(m_allocatedDataSize) + " now allocated.");
    }
}

void SegmentCount::decrementAvailability(const unsigned long dataSize) {
    porting::mutex::scoped_lock l(m_countChangeMutex);

    // Dont put flush segments in the counter
    --m_availableSegmentCount;
    m_allocatedDataSize += dataSize;
    LOG_LOW(porting::lexical_cast<porting::string>(dataSize) + " bytes used. " + porting::lexical_cast<porting::string>(m_allocatedDataSize) + " now allocated.");
}

void SegmentCount::incrementNext() {
    ++m_nextSegment;
}

void SegmentCount::setPosition(const unsigned long segmentId) {
	m_nextSegment = segmentId;
}

bool SegmentCount::isInitialized() const {
	return m_nextSegment || (m_lastSegment != LAST_SEGMENT_NOT_SET);
}

void SegmentCount::setMaxAvailable(const unsigned long max){
    m_availableSegmentCount = max;
    m_maximumRange = max;
}

long SegmentCount::getMaxAvailable() const {
    return m_maximumRange;
}

unsigned long SegmentCount::getAllocatedDataSize() const {
    return m_allocatedDataSize;
}

} // namespace legacy_abr
