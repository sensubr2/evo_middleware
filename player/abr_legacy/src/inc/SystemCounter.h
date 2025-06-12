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
#ifndef SYSTEMCOUNTER_H
#define SYSTEMCOUNTER_H

#include "ABR_legacy.h"
#include "AbrCommon.h"
#include "Primitive.h"
#include "SystemCounterCallback.h"

#if defined(__GNUC__) && defined(OSX_COMPILE_MAY_NOT_BE_NEEDED)
#include <mach/mach_init.h>
#include <mach/thread_act.h>
#endif

namespace legacy_abr {

class BaseDeliveryQueue;

/**
 * Put the calling thread to sleep for the time specified.
 * This function is provided here to allow the acceptance test application to mock the timing
 * of data. In the default implementation, the thread is simply put to sleep.
 *
 * In the acceptance tests, the thread is only put to sleep if the time specified is not segment
 * driven. The time specified is then used to drive the system counter mock. This allows the
 * test to execute faster than real time. In the case that the sleep is not segment driven, the
 * test must sleep.
 *
 * @param[in] deliveryQueue The delivery queue to wait for content to arrive on for early wake up.
 * @param[in] sleepyTime The time in milliseconds to sleep.
 * @param[in] isSegmentDriven Indicates whether the sleep time is based on segment delivery or just to avoid a busy loop.
 */
void deliverySleep(BaseDeliveryQueue &deliveryQueue, const DurationMs sleepyTime, const bool isSegmentDriven);

class BaseSystemCounter {
public:
    /**
     * Get the current clock time in milliseconds.
     * Returns the current clock time in milliseconds.
     * @param requestSystemClock When true, return the system clock time only.
     */
    virtual AbsoluteTimeValue get(const bool requestSystemClock = false) = 0;
};

/**
 * A common system counter interface.
 * For simple implementations provides system time from the system clock.
 * If a callback is supplied, the system clock is used
 * to supplement the decoder STC in order to produce a monotonic clock which
 * is driven by the decoder clock.
 */
class SystemCounter : public BaseSystemCounter, private porting::noncopyable, private NotAllocatable {
public:
    /**
     * A private constructor, only invokable by friend classes.
     * @param callback The callback to use to retrieve decoder time.
     */
    SystemCounter(SystemCounterCallback *callback);
    /**
     * Private destructor, only invokable by friend classes.
     */
    ~SystemCounter();

    /**
     * Get the current clock time in milliseconds.
     * Returns the current clock time in milliseconds.
     * @param requestSystemClock When true, return the system clock time only.
     */
    virtual AbsoluteTimeValue get(const bool requestSystemClock = false);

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

    /**
     * Disable callbacks to the decoder for last displayed pts values.
     */
    void disableCallbacks();

    /**
     * Enable callbacks to the decoder for last displayed pts values.
     */
    void enableCallbacks();

    /**
     * Reset the decoder clock expectation, requiring reseed.
     */
    void resetCallback();

private:
    /**
     * Forces the clock to be monotonic.
     * @param t The time we think it is.
     * @param systemT The actual time reported by the system clock.
     * @return Either value of t, or the last returned clock value if it is greater.
     */
    AbsoluteTimeValue enforceMonotonicBehaviour(const AbsoluteTimeValue t, const AbsoluteTimeValue systemT);
    /**
     * Get the system time in the platform specific form.
     * @return The system time as an absoluteTimeVal object.
     */
    AbsoluteTimeValue getSystemTime();

    /** A lock to prevent concurrent modification */
    porting::mutex m_accessorMutex;

    /** A flag to indicate if the decoder callbacks has been enabled. */
    Primitive<bool> m_callbacksEnabled;

    /** A flag to indicate if the next successful decoder read should be used to reseed the clock. */
    Primitive<DecoderClockReseedState, RESEED_REQUIRED> m_ptsClockNeedsReseed;

    /** The callback to use to retrieve the decoder clock. */
    SystemCounterCallback *const m_callback;

    /** The first PTS value (subequently adjusted) read from the decoder clock, or ABR_PTS_90_KHZ_UNDEFINED. */
    Primitive<DEPRECATED_ABR_PTS_90_KHZ, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED> m_firstPts;

    /** The most recent PTS value (subequently adjusted) read from the decoder clock, or ABR_PTS_90_KHZ_UNDEFINED. */
    Primitive<DEPRECATED_ABR_PTS_90_KHZ, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED> m_mostRecentPts;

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

    /** The most recent time read from the system clock. */
    Primitive<AbsoluteTimeValue> m_mostRecentSystemClockTime;
};

class ElapsedSystemTimer {
public:
    explicit ElapsedSystemTimer(BaseSystemCounter &systemCounter);

    void restart();

    DurationMs elapsed() const;

private:
    AbsoluteTimeValue m_mark;
    BaseSystemCounter &m_systemCounter;
};

class ElapsedSystemTime {
public:
    ElapsedSystemTime(BaseSystemCounter &systemCounter);

    DurationMs mark();

    operator DurationMs() const;
private:
    BaseSystemCounter &m_systemCounter;
    const AbsoluteTimeValue  m_constructionTime;
    DurationMs        m_elapsed;
};

} // namespace abr

#endif

