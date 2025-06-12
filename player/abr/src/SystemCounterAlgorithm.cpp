// Copyright (c) 2019 Synamedia. All rights reserved.

#include "SystemCounterAlgorithm.h"

#include "PCR.h"

namespace abr {

AbsoluteTimeValue SystemCounterAlgorithm::adjustClockStart(AbsoluteTimeValue t, SystemCounterState& state) {
    //
    // Seed the clock to zero to give 49 days until wrap around.
    //
    if (!state.m_firstSystemClockTime) {
        state.m_firstSystemClockTime = t;
    }
    return t - state.m_firstSystemClockTime;
}

SystemCounterAlgorithm::SystemCounterAlgorithm(AbsoluteTimeValue t, SystemCounterState& state)
    : m_state(state), m_t(adjustClockStart(t, state))
{
}

bool SystemCounterAlgorithm::seedDecoderClocks(const bool callbacksEnabled, SystemCounterCallback* callback, DurationMs ptsRequestInterval) {
    if (callbacksEnabled) {
        // A jump of one second in pts will be considered a discontinuity.
        static const unsigned long ptsChangeShowsDiscontinuity = 90000;
        const DurationMs timeSinceDecoderClockQueried = m_t - m_state.m_lastDecoderClockQueryTime;

        // If the decoder clock hasn't been queried yet, or the interval has been met or exceeded.

        if (!m_state.m_lastDecoderClockQueryTime || (timeSinceDecoderClockQueried) >= ptsRequestInterval) {
            // Update the last time the decoder clock was queried.
            m_state.m_lastDecoderClockQueryTime = m_t;

            ABR_PTS_90_KHZ thisDecoderClockPts;
            bool lastDisplayPtsExist = callback->getLastDisplayPts(thisDecoderClockPts);

            // Ignore invalid decoder clock reads and use system clock since last read.
            if (lastDisplayPtsExist && iso13818_1::PCR::isValidBase(thisDecoderClockPts)) {

                if (m_state.m_ptsClockNeedsReseed == SystemCounterState::RESEED_AWAITING_FIRST_PTS_CHANGE || m_state.m_ptsClockNeedsReseed == SystemCounterState::RESEED_AWAITING_SECOND_PTS_CHANGE) {
                    if (m_state.m_ptsClockNeedsReseed == SystemCounterState::RESEED_AWAITING_FIRST_PTS_CHANGE) {
                        LOG_MESSAGE("Handling first pts change check.");
                    } else {
                        LOG_MESSAGE("Handling second pts change check.");
                    }
                    if (thisDecoderClockPts == m_state.m_mostRecentPts) {
                        // We've reseeded but received an identical PTS value.
                        // Reseed again to treat this as a discontinuity.  This
                        // allows us to handle stalled clocks after chunk loss,
                        // stop/start, pause/resume, etc.
                        LOG_MESSAGE("Reseeding again because PTS value hasn't changed.");
                        m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_REQUIRED;
                    } else {
                        // We've reseeded and got a PTS change.
                        LOG_MESSAGE(
                            "Clock PTS has changed.  This PTS=" + porting::lexical_cast<porting::string>(thisDecoderClockPts) +
                            ", most recent PTS=" + porting::lexical_cast<porting::string>(m_state.m_mostRecentPts));
                        if (m_state.m_ptsClockNeedsReseed == SystemCounterState::RESEED_AWAITING_FIRST_PTS_CHANGE) {
                            LOG_MESSAGE("Awaiting second PTS change.");
                            m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_AWAITING_SECOND_PTS_CHANGE;
                        } else {
                            // Two clock changes.  The reseed is now complete!
                            LOG_MESSAGE("Reseed complete.");
                            m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_NOT_REQUIRED;
                        }
                    }
                }

                // Handle first ever decoder read.
                if (m_state.m_firstPts == ABR_PTS_90_KHZ_UNDEFINED) {
                    LOG_MILESTONE("Seeding the system counter from the decoder clock.");
                    // First read of decoder clock.
                    m_state.m_firstPts = thisDecoderClockPts;
                    m_state.m_firstPtsTime = m_t;
                    // The clock has now been seeded.  We should wait for PTS
                    // change encase the PTS value from the decoder is not the
                    // PTS value of the first frame of the current video playback.
                    m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_AWAITING_FIRST_PTS_CHANGE;
                    // Adjust for decoder clock start point if we detect PTS discontinuity.
                } else if (
                    // Check if the decoder clock has moved backwards
                    (thisDecoderClockPts < m_state.m_mostRecentPts) ||
                    // Check for clock jumping forwards.
                    (thisDecoderClockPts > m_state.m_mostRecentPts + ptsChangeShowsDiscontinuity) ||
                    // Check for the clock being stuck - with a 100ms query interval this should not happen,
                    // however it has been seen in the wild following an underflow (re-seeded and then the PTS
                    // ran dry) so we need to cater for it.
                    (thisDecoderClockPts == m_state.m_mostRecentPts) ||
                    // Check if the decoder clock has returned an invalid value since the last successful read.
                    m_state.m_ptsClockNeedsReseed == SystemCounterState::RESEED_REQUIRED) {
                    LOG_MILESTONE(
                        "Clock discontinuity detected and will be corrected (or reseed required)!  "
                        "Old value=" + porting::lexical_cast<porting::string>(m_state.m_mostRecentPts) + ", "
                        "new value=" + porting::lexical_cast<porting::string>(thisDecoderClockPts));

                    // Adjust the first pts time by adding the pts delta
                    // and subtracting the elapsed system time.
                    const int decoderClockDeltaMs =
                        thisDecoderClockPts >= m_state.m_mostRecentPts ?
                        static_cast<int>((thisDecoderClockPts - m_state.m_mostRecentPts) / 90ULL) :
                        -static_cast<int>((m_state.m_mostRecentPts - thisDecoderClockPts) / 90ULL);

                    m_state.m_firstPtsTime =
                        m_state.m_firstPtsTime -
                        decoderClockDeltaMs +
                        (m_t - m_state.m_mostRecentPtsTime);

                    // Clock now reseeded.  Await a changed PTS value so we
                    // know that the clock is alive.
                    m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_AWAITING_FIRST_PTS_CHANGE;
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }

                // Record the most recent PTS time.
                m_state.m_mostRecentPtsTime = m_t;

                // Update the most recent pts value read and the read time.
                m_state.m_mostRecentPts = thisDecoderClockPts;
            } else {
                if (m_state.m_ptsClockNeedsReseed != SystemCounterState::RESEED_REQUIRED) {
                    LOG_MILESTONE("Decoder clock returned " + porting::lexical_cast<porting::string>(thisDecoderClockPts) + ".  Will reseed next.");
                    m_state.m_ptsClockNeedsReseed = SystemCounterState::RESEED_REQUIRED;
                }
            }
        }
    }
    return m_state.m_ptsClockNeedsReseed == SystemCounterState::RESEED_NOT_REQUIRED;
}

AbsoluteTimeValue SystemCounterAlgorithm::getTimeMonotonic() {
    // If we have read a pts value, then don't use the system clock value alone.
    if (m_state.m_firstPts != ABR_PTS_90_KHZ_UNDEFINED) {
        static const porting::uint64_t pts90KhzToMsDivisor = 90ULL;

        return
            enforceMonotonicBehaviour(
                static_cast<AbsoluteTimeValue>(
                    // The seed time
                    m_state.m_firstPtsTime +
                    // The elapsed PTS time converted to milliseconds, taking care avoid unsigned wraparound
                    (m_state.m_mostRecentPts < m_state.m_firstPts ?
                        -static_cast<long>((m_state.m_firstPts - m_state.m_mostRecentPts) / pts90KhzToMsDivisor) :
                        static_cast<long>((m_state.m_mostRecentPts - m_state.m_firstPts) / pts90KhzToMsDivisor)) +
                    // The elapsed system time since the last pts time.
                        (m_t - m_state.m_mostRecentPtsTime)
                    )
            );
    } else {
        return m_t;
    }
}

AbsoluteTimeValue SystemCounterAlgorithm::enforceMonotonicBehaviour(const AbsoluteTimeValue t) {
    const DurationMs timeSinceLastSystemCounterTime = t - m_state.m_lastSystemCounterTime;

    if (timeSinceLastSystemCounterTime > 0) {
        // Clock has moved forwards.  Record this as the latest time.
        m_state.m_lastSystemCounterTime = t;
    } else if (timeSinceLastSystemCounterTime < 0) {
        LOG_MESSAGE("Enforcing monotonic behaviour for clock shift of " + porting::lexical_cast<porting::string>(-timeSinceLastSystemCounterTime));
        if (timeSinceLastSystemCounterTime < -100) {
            LOG_MESSAGE("System clock debug data: m_firstPtsTime = " + porting::lexical_cast<porting::string>(m_state.m_firstPtsTime) +
                ", m_mostRecentPts = " + porting::lexical_cast<porting::string>(m_state.m_mostRecentPts) +
                ", m_firstPts = " + porting::lexical_cast<porting::string>(m_state.m_firstPts) +
                ", m_mostRecentPtsTime = " + porting::lexical_cast<porting::string>(m_state.m_mostRecentPtsTime) +
                ", t = " + porting::lexical_cast<porting::string>(t) +
                ", m_lastSystemCounterTime = " + porting::lexical_cast<porting::string>(m_state.m_lastSystemCounterTime));
        }
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }

    // Return the given time, or the last system time if it was greater.
    return m_state.m_lastSystemCounterTime;
}

}; // namespace abr // LCOV_EXCL_LINE
