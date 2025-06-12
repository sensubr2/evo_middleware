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

#include "ABRBridgeNDS.h"
#include "DeliveryQueue.h"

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


namespace legacy_abr{

void deliverySleep(BaseDeliveryQueue &deliveryQueue, const DurationMs sleepyTime, const bool isSegmentDriven) {
    if (sleepyTime > 0) {
        // When something is published to the delivery queue, wake up because we have something to do.
        deliveryQueue.waitForPublishedChunk(sleepyTime);
    }
}

SystemCounter::SystemCounter(SystemCounterCallback *callback)
  : m_callback(callback) {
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
#else
    timeval currentTime;
    if (gettimeofday(&currentTime, 0) == 0) {
        m_mostRecentSystemClockTime = static_cast<AbsoluteTimeValue>(currentTime.tv_sec * 1000 + currentTime.tv_usec / 1000);
    } else {
        LOG_ERROR("System clock query call failed. errno=" + porting::lexical_cast<porting::string>(errno));
    }
#endif
    return m_mostRecentSystemClockTime;
}

AbsoluteTimeValue SystemCounter::get(const bool requestSystemClock) {
    AbsoluteTimeValue t = getSystemTime();

    if (!requestSystemClock && m_callback) {
        porting::mutex::scoped_lock lock(m_accessorMutex);

        //
        // Seed the clock to zero to give 49 days until wrap around.
        //
        if (!m_firstSystemClockTime) {
            m_firstSystemClockTime = t;
        }
        t -= m_firstSystemClockTime;

        if (m_callbacksEnabled) {
            // A jump of one second in pts will be considered a discontinuity.
            const unsigned long ptsChangeShowsDiscontinuity = 90000;
            const unsigned long ptsRequestIntervalMs = 100;
            const DurationMs timeSinceDecoderClockQueried = t - m_lastDecoderClockQueryTime;

            // If the decoder clock hasn't been queried yet, or the interval has been met or exceeded.

            if (!m_lastDecoderClockQueryTime || (static_cast<unsigned long>(timeSinceDecoderClockQueried) >= ptsRequestIntervalMs)) {
                // Update the last time the decoder clock was queried.
                m_lastDecoderClockQueryTime = t;

                DEPRECATED_ABR_PTS_90_KHZ thisDecoderClockPts = m_callback->getLastDisplayPts();

                // Ignore invalid decoder clock reads and use system clock since last read.
                if (legacy_iso13818_1::PCR::isValidBase(thisDecoderClockPts)) {

                    if (m_ptsClockNeedsReseed == RESEED_AWAITING_FIRST_PTS_CHANGE || m_ptsClockNeedsReseed == RESEED_AWAITING_SECOND_PTS_CHANGE) {
                        if (m_ptsClockNeedsReseed == RESEED_AWAITING_FIRST_PTS_CHANGE) {
                            LOG_MESSAGE("Handling first pts change check.");
                        } else {
                            LOG_MESSAGE("Handling second pts change check.");
                        }
                        if (thisDecoderClockPts == m_mostRecentPts) {
                            // We've reseeded but received an identical PTS value.
                            // Reseed again to treat this as a discontinuity.  This
                            // allows us to handle stalled clocks after chunk loss,
                            // stop/start, pause/resume, etc.
                            LOG_MESSAGE("Reseeding again because PTS value hasn't changed.");
                            m_ptsClockNeedsReseed = RESEED_REQUIRED;
                        } else {
                            // We've reseeded and got a PTS change.
                            LOG_MESSAGE(
                                "Clock PTS has changed.  This PTS=" + porting::lexical_cast<porting::string>(thisDecoderClockPts) +
                                ", most recent PTS=" + porting::lexical_cast<porting::string>(m_mostRecentPts));
                            if (m_ptsClockNeedsReseed == RESEED_AWAITING_FIRST_PTS_CHANGE) {
                                LOG_MESSAGE("Awaiting second PTS change.");
                                m_ptsClockNeedsReseed = RESEED_AWAITING_SECOND_PTS_CHANGE;
                            } else {
                                // Two clock changes.  The reseed is now complete!
                                LOG_MESSAGE("Reseed complete.");
                                m_ptsClockNeedsReseed = RESEED_NOT_REQUIRED;
                            }
                        }
                    }

                    // Handle first ever decoder read.
                    if (m_firstPts == DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED) {
                        LOG_MILESTONE("Seeding the system counter from the decoder clock.");
                        // First read of decoder clock.
                        m_firstPts = thisDecoderClockPts;
                        m_firstPtsTime = t;
                        // The clock has now been seeded.  We should wait for PTS
                        // change encase the PTS value from the decoder is not the
                        // PTS value of the first frame of the current video playback.
                        m_ptsClockNeedsReseed = RESEED_AWAITING_FIRST_PTS_CHANGE;
                    // Adjust for decoder clock start point if we detect PTS discontinuity.
                    } else if(
                        // Check if the decoder clock has moved backwards
                        (thisDecoderClockPts < m_mostRecentPts) ||
                        // Check for clock jumping forwards.
                        (thisDecoderClockPts > m_mostRecentPts + ptsChangeShowsDiscontinuity) ||
                        // Check for the clock being stuck - with a 100ms query interval this should not happen,
                        // however it has been seen in the wild following an underflow (re-seeded and then the PTS
                        // ran dry) so we need to cater for it.
                        (thisDecoderClockPts == m_mostRecentPts) ||
                        // Check if the decoder clock has returned an invalid value since the last successful read.
                        m_ptsClockNeedsReseed == RESEED_REQUIRED) {
                        LOG_MILESTONE(
                            "Clock discontinuity detected and will be corrected (or reseed required)!  "
                            "Old value=" + porting::lexical_cast<porting::string>(m_mostRecentPts) + ", "
                            "new value=" + porting::lexical_cast<porting::string>(thisDecoderClockPts));

                        // Adjust the first pts time by adding the pts delta
                        // and subtracting the elapsed system time.
                        const int decoderClockDeltaMs =
                            thisDecoderClockPts >= m_mostRecentPts ?
                                static_cast<int>((thisDecoderClockPts - m_mostRecentPts) / 90ULL) :
                                -static_cast<int>((m_mostRecentPts - thisDecoderClockPts) / 90ULL);

                        m_firstPtsTime =
                            m_firstPtsTime -
                            decoderClockDeltaMs +
                            (t - m_mostRecentPtsTime);

                        // Clock now reseeded.  Await a changed PTS value so we
                        // know that the clock is alive.
                        m_ptsClockNeedsReseed = RESEED_AWAITING_FIRST_PTS_CHANGE;
                    } else {
                        // MISRA requirement to terminate if-else-if with an unconditional else
                    }

                    // Record the most recent PTS time.
                    m_mostRecentPtsTime = t;

                    // Update the most recent pts value read and the read time.
                    m_mostRecentPts = thisDecoderClockPts;
                } else {
                    if (m_ptsClockNeedsReseed != RESEED_REQUIRED) {
                        LOG_MILESTONE("Decoder clock returned " + porting::lexical_cast<porting::string>(thisDecoderClockPts) + ".  Will reseed next.");
                        m_ptsClockNeedsReseed = RESEED_REQUIRED;
                    }
                }
            }
        }

        // If we have read a pts value, then don't use the system clock value alone.
        if (m_firstPts != DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED) {
            const porting::uint64_t pts90KhzToMsDivisor = 90ULL;

            t =
                enforceMonotonicBehaviour(
                    static_cast<AbsoluteTimeValue>(
                        // The seed time
                        m_firstPtsTime +
                        // The elapsed PTS time converted to milliseconds, taking care avoid unsigned wraparound
                        (m_mostRecentPts < m_firstPts ?
                            -static_cast<long>((m_firstPts - m_mostRecentPts) / pts90KhzToMsDivisor) :
                            static_cast<long>((m_mostRecentPts - m_firstPts) / pts90KhzToMsDivisor)) +
                        // The elapsed system time since the last pts time.
                        (t - m_mostRecentPtsTime)
                    ),
                    t
                );
        }
    }
    return t;
}

AbsoluteTimeValue SystemCounter::enforceMonotonicBehaviour(const AbsoluteTimeValue t, const AbsoluteTimeValue systemT) {
    if (t > m_lastSystemCounterTime) {
        // Clock has moved forwards.  Record this as the latest time.
        m_lastSystemCounterTime = t;
    } else if (t < m_lastSystemCounterTime) {
        LOG_MESSAGE("Enforcing monotonic behaviour for clock shift of " + porting::lexical_cast<porting::string>(m_lastSystemCounterTime - t));
        if (m_lastSystemCounterTime - t > 100) {
            LOG_MESSAGE("System clock debug data: m_firstPtsTime = " + porting::lexical_cast<porting::string>(m_firstPtsTime) + 
                        ", m_mostRecentPts = " + porting::lexical_cast<porting::string>(m_mostRecentPts) +
                        ", m_firstPts = " + porting::lexical_cast<porting::string>(m_firstPts) +
                        ", m_mostRecentPtsTime = " + porting::lexical_cast<porting::string>(m_mostRecentPtsTime) +
                        ", t = " + porting::lexical_cast<porting::string>(t));
        }
    } else {
      // MISRA requirement to terminate if-else-if with an unconditional else
    }

    // Return the given time, or the last system time if it was greater.
    return m_lastSystemCounterTime;
}

void SystemCounter::disableCallbacks() {
    porting::mutex::scoped_lock lock(m_accessorMutex);
    LOG_MILESTONE("Disabling callbacks.");
    m_callbacksEnabled = false;
    m_ptsClockNeedsReseed = RESEED_REQUIRED;
}

void SystemCounter::enableCallbacks() {
    porting::mutex::scoped_lock lock(m_accessorMutex);
    LOG_MILESTONE("Enabling callbacks.");
    m_callbacksEnabled = true;
}

void SystemCounter::resetCallback() {
    porting::mutex::scoped_lock lock(m_accessorMutex);
    LOG_MILESTONE("Requiring decoder clock reseed.");
    m_ptsClockNeedsReseed = RESEED_REQUIRED;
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
    return m_systemCounter.get() - m_mark;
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

};


