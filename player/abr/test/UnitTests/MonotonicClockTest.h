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

#ifndef MONOTONICCLOCKTEST_H
#define MONOTONICCLOCKTEST_H

#include "gtest/gtest.h"

namespace abr {

class MonotonicClockTest {
protected:
    MonotonicClockTest();
    ~MonotonicClockTest();
    void changeSystemClock(void);
    void activateSystemClockChange(void);

public:
    /* thread synchronisation */
    static porting::condition m_testCondition;
    static porting::condition m_lockCondition;
    static porting::mutex m_testMutex;
    static porting::mutex m_relockMutex;
    static bool m_testWorkerSignal;
    static bool m_testRelockedSignal;

    // on build servers the test does not have permission to change the system clock
    bool systemClockChangeFailed;

private:
    // An auto pointer to the test thread.
    porting::auto_ptr<WorkThread<WorkQueue<porting::shared_ptr<WorkFunctor> > > > m_thread;

    // system clock changes to be reverted at the end of the test
    long systemClockChangeTracking;

    /* Nested functor class */
    class doSystemClockChange : public WorkFunctor {

    public:

        /* Constructor */
        doSystemClockChange(MonotonicClockTest *pMonotonicClockTest) : m_pMonotonicClockTest(pMonotonicClockTest) {}

        /* Function call operator. */
        void operator()();

    protected:

        /*
         * Access to the MonotonicClockTest member
         * @return A pointer to the MonotonicClockTest member
         */
        MonotonicClockTest *getMonotonicClockTest() { return m_pMonotonicClockTest; }

    private:

        /// The MonotonicClockTest instance
        MonotonicClockTest * const m_pMonotonicClockTest;
    };
};

class MonotonicClockTestSuite : public MonotonicClockTest, public ::testing::Test {};

} // namespace abr

#endif
