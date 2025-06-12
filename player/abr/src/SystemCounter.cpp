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

#include "SystemCounter.h"

#include "DeliveryQueue.h"
#include "PCR.h"

#ifdef WIN32
#include <windows.h>

#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
#include <synchapi.h> // Needed for Windows 8 App syncing
#else
#pragma warning(push)
#pragma warning(disable: 4201)
#include <mmsystem.h>
#pragma warning(pop)
#endif
#endif

#include <errno.h>


namespace abr{

void deliverySleep(BaseDeliveryQueue &deliveryQueue, const DurationMs sleepyTime, const bool isSegmentDriven) {
    if (sleepyTime > 0) {
        // When something is published to the delivery queue, wake up because we have something to do.
        deliveryQueue.waitForPublishedChunk(sleepyTime);
    }
}

SystemCounter::SystemCounter(SystemCounterCallback *callback)
  : m_callback(callback) {
#ifdef __GNUC__
    // on some platform builds there is a bad clock implementation
    // clock_gettime returns a CLOCK_REALTIME value when a CLOCK_MONOTONIC value was requested
    // the pre-processor directive below is used to identify and work around this problem on those platforms
#if defined(__APPLE__) || defined(MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED)
    m_useGetTimeOfDay = true;
#else // #if defined(__APPLE__) || defined(MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED)
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == -1) {
        LOG_MESSAGE("Unable to use CLOCK_MONOTONIC system clock, falling back to gettimeofday. errno=" + porting::lexical_cast<porting::string>(errno));
        m_useGetTimeOfDay = true;
    }
#endif // #if defined(__APPLE__) || defined(MSCQ189287_CLOCK_MONOTONIC_NOT_SUPPORTED)
#endif
}

SystemCounter::~SystemCounter() {
}

AbsoluteTimeValue SystemCounter::getSystemTime() {

#ifndef __GNUC__
#if (defined WINAPI_FAMILY) && ((WINAPI_FAMILY & WINAPI_FAMILY_APP) == WINAPI_FAMILY_APP)
    porting::uint64_t unbiasedTime;
    QueryUnbiasedInterruptTime(&unbiasedTime);
    // UnbiasedInterruptTime is in 100 ns units, so divide by 10000 to convert to ms
    m_mostRecentSystemClockTime = static_cast<AbsoluteTimeValue>(unbiasedTime / 10000);
#else
    m_mostRecentSystemClockTime = ::timeGetTime();
#endif
#else // __GNUC__
    if (m_useGetTimeOfDay) {
        timeval currentTime;
        if (gettimeofday(&currentTime, 0) == 0) {
            m_mostRecentSystemClockTime = static_cast<AbsoluteTimeValue>(currentTime.tv_sec * 1000 + currentTime.tv_usec / 1000);
        } else {
            LOG_ERROR("System clock query call failed. errno=" + porting::lexical_cast<porting::string>(errno));
        }
    } else {
        struct timespec currentTime = { 0 };
        if (clock_gettime(CLOCK_MONOTONIC, &currentTime) == 0) {
            m_mostRecentSystemClockTime = static_cast<AbsoluteTimeValue>(currentTime.tv_sec * 1000 + currentTime.tv_nsec / 1000000);
        } else {
            LOG_ERROR("System clock query call failed. errno=" + porting::lexical_cast<porting::string>(errno));
        }
    }
#endif
    return m_mostRecentSystemClockTime;
}

AbsoluteTimeValue SystemCounter::get(const bool requestSystemClock) {
    AbsoluteTimeValue t = getSystemTime();

    if (!requestSystemClock && m_callback) {
        porting::mutex::scoped_lock lock(m_accessorMutex);
        SystemCounterAlgorithm algorithm(t, m_state);
        algorithm.seedDecoderClocks(m_callbacksEnabled, m_callback, m_ptsRequestInterval);
        t = algorithm.getTimeMonotonic();
    }
    return t;
}

void SystemCounter::disableCallbacks() {
    porting::mutex::scoped_lock lock(m_accessorMutex);
    LOG_MILESTONE("Disabling callbacks.");
    m_callbacksEnabled = false;
    m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_REQUIRED;
}

void SystemCounter::enableCallbacks() {
    porting::mutex::scoped_lock lock(m_accessorMutex);
    LOG_MILESTONE("Enabling callbacks.");
    m_callbacksEnabled = true;
}

void SystemCounter::resetCallback() {
    porting::mutex::scoped_lock lock(m_accessorMutex);
    LOG_MILESTONE("Requiring decoder clock reseed.");
    m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_REQUIRED;
}

ElapsedSystemTimer::ElapsedSystemTimer(BaseSystemCounter &systemCounter) :
m_mark(systemCounter.get()),
m_systemCounter(systemCounter) {
}

void ElapsedSystemTimer::restart()
{
    m_mark = m_systemCounter.get();
}

DurationMs ElapsedSystemTimer::elapsed() const {
    DurationMs res = m_systemCounter.get() - m_mark;
    return res;
}

ElapsedSystemTime::ElapsedSystemTime(BaseSystemCounter &systemCounter) :
    m_systemCounter(systemCounter),
    m_constructionTime(m_systemCounter.get()),
    m_elapsed(0) {
}

DurationMs ElapsedSystemTime::mark() {
    m_elapsed = m_systemCounter.get() - m_constructionTime;
    return m_elapsed;
}

ElapsedSystemTime::operator DurationMs() const {
    return m_elapsed;
}

}; // namespace abr // LCOV_EXCL_LINE

