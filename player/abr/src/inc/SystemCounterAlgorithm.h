// Copyright (c) 2019 Synamedia. All rights reserved.

#ifndef SYSTEMCOUNTERALGORITHM_H
#define SYSTEMCOUNTERALGORITHM_H

#include "ABR.h"
#include "AbrCommon.h"
#include "Primitive.h"
#include "SystemCounterCallback.h"

namespace abr {

/// State used by SystemCounter algorithm to combine PTS and system clock
struct SystemCounterState
{
    enum DecoderClockReseedState {
        // We need to reseed the system counter from decoder clock.
        RESEED_REQUIRED,
        // We have received a valid PTS value from decoder, awaiting a new value.
        RESEED_AWAITING_FIRST_PTS_CHANGE,
        // We have received a second valid PTS, await second change.
        RESEED_AWAITING_SECOND_PTS_CHANGE,
        // System counter is locked to the decoder clock already.
        RESEED_NOT_REQUIRED
    };

    /** A flag to indicate if the next successful decoder read should be used to reseed the clock. */
    Primitive<DecoderClockReseedState, RESEED_REQUIRED> m_ptsClockNeedsReseed;

    /** The first PTS value (subequently adjusted) read from the decoder clock, or ABR_PTS_90_KHZ_UNDEFINED. */
    Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_firstPts;

    /** The most recent PTS value (subequently adjusted) read from the decoder clock, or ABR_PTS_90_KHZ_UNDEFINED. */
    Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_mostRecentPts;

    /** The system clock time of the first PTS read. */
    Primitive<AbsoluteTimeValue> m_firstPtsTime;

    /** The system clock time of the most recent successful PTS read. */
    Primitive<AbsoluteTimeValue> m_mostRecentPtsTime;

    /** The system clock time of the most recent PTS query attempt. */
    Primitive<AbsoluteTimeValue> m_lastDecoderClockQueryTime;

    /** The last value returned from the system counter. */
    Primitive<AbsoluteTimeValue> m_lastSystemCounterTime;

    /** The first time read from the system clock. */
    Primitive<AbsoluteTimeValue> m_firstSystemClockTime;
};

/**
 * Algorithm used by SystemCounter to combine PTS and system clock
 * Separated from main SystemCounter class to allow testing of logic while adjusting system time
 *
 * Construct one instance for each system timestamp
 * call seedDecoderClocks() and then getTimeMonotonic()
 */
class SystemCounterAlgorithm
{
public:
    SystemCounterAlgorithm(AbsoluteTimeValue t, SystemCounterState& state);

    bool seedDecoderClocks(const bool callbacksEnabled, SystemCounterCallback* callback, DurationMs ptsRequestInterval = 100);

    AbsoluteTimeValue getTimeMonotonic();
private:
    AbsoluteTimeValue enforceMonotonicBehaviour(const AbsoluteTimeValue t);
    SystemCounterState& m_state;

    static AbsoluteTimeValue adjustClockStart(AbsoluteTimeValue t, SystemCounterState& state);

    const AbsoluteTimeValue m_t;
};

} // namespace abr

#endif // SYSTEMCOUNTERALGORITHM_H
