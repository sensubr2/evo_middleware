/*
 * Copyright (c) Cisco Systems 2015
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Limited. Use of this material without an express
 * licence from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id$
 */

#include "WorkThread.h"
#include <sys/time.h>
#include "gtest/gtest.h"
#include "MonotonicClockTest.h"

namespace abr {

#define SYSTEM_CLOCK_CHANGE_SECONDS   (3)
#define TIMED_WAIT_TEST_TIMEOUT_MS (5000)
#define RESPONSE_TIMEOUT_MS        (5000)

porting::condition MonotonicClockTest::m_testCondition;
porting::condition MonotonicClockTest::m_lockCondition;
porting::mutex MonotonicClockTest::m_testMutex;
porting::mutex MonotonicClockTest::m_relockMutex;
bool MonotonicClockTest::m_testWorkerSignal;
bool MonotonicClockTest::m_testRelockedSignal;

/**
 * Simple class to serialise access to a string
 * Used to build up a message from several threads at once
 */
class LogBuilder
{
    porting::mutex  m_mutex;
    porting::string m_message;
public:
    LogBuilder() {}
    ~LogBuilder() {}

    void reset() {
        porting::mutex::scoped_lock lock(m_mutex);
        m_message.clear();
    }

    void add(const porting::string& str) {
        porting::mutex::scoped_lock lock(m_mutex);
        m_message += str;
    }

    porting::string get() {
        porting::mutex::scoped_lock lock(m_mutex);
        return m_message;
    }
};

LogBuilder debug_event_log;

MonotonicClockTest::MonotonicClockTest() : m_thread(new WorkThread<WorkQueue<porting::shared_ptr<WorkFunctor> > >) {
    systemClockChangeTracking = 0;
    systemClockChangeFailed = false;

    debug_event_log.reset();
    // start a separate worker thread for asynchronous events
    m_thread->start();
}

MonotonicClockTest::~MonotonicClockTest() {
    // revert the system clock back to its original value
    struct timeval tv;
    gettimeofday(&tv,0U);
    LOG_MESSAGE("Reverting the system clock changes");
    tv.tv_sec = tv.tv_sec - systemClockChangeTracking;
    if (settimeofday(&tv,0U) != 0) {
        LOG_WARNING("failed to revert the system clock (permission is denied on build servers)");
        systemClockChangeFailed = true;
    }
}

void MonotonicClockTest::changeSystemClock(void) {

    {
        porting::mutex::scoped_lock lock(MonotonicClockTest::m_testMutex);
        debug_event_log.add("\nWorker Thread: Setting m_testWorkerReadySignal");
        m_testWorkerSignal = true;
        MonotonicClockTest::m_testCondition.notify_one();
    }

    // we can't rely on the main thread to immediately wake up and re-lock the m_testMutex
    {
        porting::mutex::scoped_lock lock(MonotonicClockTest::m_relockMutex);
        if (m_testRelockedSignal == false) {
            // we get here if the main thread hasn't responded to the notify above, so wait for that now.
            debug_event_log.add("\nWorker Thread: Waiting for main thread to re-lock m_testMutex");
            porting::milliseconds responseTimeout(RESPONSE_TIMEOUT_MS);
            if (!MonotonicClockTest::m_lockCondition.timed_wait(lock, responseTimeout, porting::make_until_true(MonotonicClockTest::m_testRelockedSignal))) {
                FAIL() << "Failed to unlock m_testMutex in time";
            }
        }
    }

    // m_testMutex has now been locked again by the main thread, so we can safely block on it
    // to ensure the main thread enters its second timed_wait before proceeding in this thread
    {
        porting::mutex::scoped_lock lock(MonotonicClockTest::m_testMutex);
    }

    // turn back the system clock, to verify that the main thread is not using it for the timed_wait
    struct timeval tv;
    gettimeofday(&tv,0U);
    debug_event_log.add("\nWorker Thread: Attempt to turn back the system clock");
    tv.tv_sec = tv.tv_sec - SYSTEM_CLOCK_CHANGE_SECONDS;
    systemClockChangeTracking -= SYSTEM_CLOCK_CHANGE_SECONDS;
    if (settimeofday(&tv,0U) != 0) {
        LOG_WARNING("Failed to turn back the system clock (permission is denied on build servers)");
        debug_event_log.add("\nWorker Thread: Failed to turn back the system clock (permission is denied on build servers)");
        systemClockChangeFailed = true;
    } else {
        debug_event_log.add("\nWorker Thread: System clock turned back successfully");
    }

    // cause a spurious wakeup
    // this forces the condition_timed_wait to pick up on any clock changes
    MonotonicClockTest::m_testCondition.notify_one();
}

void MonotonicClockTest::doSystemClockChange::operator()() {
    getMonotonicClockTest()->changeSystemClock();
}

void MonotonicClockTest::activateSystemClockChange() {

    // do this activity in a separate worker thread
    porting::shared_ptr<WorkFunctor> functor(new doSystemClockChange(this));
    m_thread->post(functor);
}

TEST_F(MonotonicClockTestSuite, MonotonicClockTest1) {
    using namespace abr::porting;

    debug_event_log.add("Debug event log:");

    // get a lock on m_testMutex
    porting::mutex::scoped_lock lock(MonotonicClockTest::m_testMutex);

    // initialise the test signals
    m_testWorkerSignal = false;

    debug_event_log.add("\nMain Thread:   Starting worker thread job");
    activateSystemClockChange();

    // the worker thread will block on m_testMutex until we call the condition timed_wait to unlock it
    debug_event_log.add("\nMain Thread:   Waiting for a worker thread response");
    porting::milliseconds responseTimeout(RESPONSE_TIMEOUT_MS);
    if (!MonotonicClockTest::m_testCondition.timed_wait(lock, responseTimeout, porting::make_until_true(MonotonicClockTest::m_testWorkerSignal))) {
        FAIL() << "Worker thread failed to start in time";
    }

    // note the start time of the test according to CLOCK_REALTIME 
    struct timeval tv0;
    gettimeofday(&tv0,0U);

    // signal the worker thread that it may continue now we have a lock on m_testMutex again
    {
        debug_event_log.add("\nMain Thread:   Setting m_testRelockedSignal");
        porting::mutex::scoped_lock lock(MonotonicClockTest::m_relockMutex);
        m_testRelockedSignal = true;
        MonotonicClockTest::m_lockCondition.notify_one();
    }

    // now perform a condition timed_wait which should be using CLOCK_MONOTONIC
    debug_event_log.add("\nMain Thread:   Waiting for timed_wait to time out");
    m_testWorkerSignal = false;
    porting::milliseconds testTimeout(TIMED_WAIT_TEST_TIMEOUT_MS);
    if (!MonotonicClockTest::m_testCondition.timed_wait(lock, testTimeout, porting::make_until_true(MonotonicClockTest::m_testWorkerSignal))) {
        debug_event_log.add("\nMain Thread:   m_testCondition.timed_wait timed out");
    }

    struct timeval tv;
    struct timeval tvDelta;
    uint64_t delta_usec;

    gettimeofday(&tv,0U);
    timersub(&tv, &tv0, &tvDelta);
    delta_usec = ((uint64_t)tvDelta.tv_sec * 1000000) + tvDelta.tv_usec;

    debug_event_log.add(porting::string("\nMain Thread:   Measured System Clock delta: ") + porting::lexical_cast<porting::string>(delta_usec) + " us");

    // print the event log
    LOG_MESSAGE(debug_event_log.get());

    if ((MonotonicClockTest::systemClockChangeFailed == true) && (delta_usec >= (TIMED_WAIT_TEST_TIMEOUT_MS*1000))) {
        // on a build server the test does not have permission to change the system clock
        // this will produce a delta_usec of TIMED_WAIT_TEST_TIMEOUT_MS
        // an observer would note that the test lasts for TIMED_WAIT_TEST_TIMEOUT_MS
        LOG_MESSAGE("expected clock behaviour seen: test could not change the system clock");
    } else if (delta_usec < (TIMED_WAIT_TEST_TIMEOUT_MS*1000)) {
        // on a STB the test does have permission to change the system clock
        // if the system clock was turned back during an independant timed_wait (that uses the CLOCK_MONOTONIC)
        // then the delta_usec result is expected to be
        // TIMED_WAIT_TEST_TIMEOUT_MS - SYSTEM_CLOCK_CHANGE_SECONDS
        // an observer would note that the test lasts for TIMED_WAIT_TEST_TIMEOUT_MS
        LOG_MESSAGE("expected clock behaviour seen");
    }
    else {
        // in the expected failure mode: CLOCK_REALTIME is used used by the timed_wait
        // delta_usec would be TIMED_WAIT_TEST_TIMEOUT_MS
        // an observer would note that the test lasts for TIMED_WAIT_TEST_TIMEOUT_MS plus SYSTEM_CLOCK_CHANGE_SECONDS
        FAIL() << "Timed wait is not independant of CLOCK_REALTIME";
    }
}

} //namespace abr
