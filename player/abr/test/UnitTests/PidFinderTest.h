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
#ifndef PIDFINDERTEST_H
#define PIDFINDERTEST_H

#include "PortableObjects.h"
#include "PidFinder.h"

#include "gtest/gtest.h"

namespace abr {

struct PidCallbackCounter {

    typedef porting::map<porting::uint16_t, int> CounterMap;
    void handleCallback(const porting::uint16_t pid, const unsigned char *const buffer, const unsigned char *tsPacket, bool &continueSearchingForPid) {
        m_callbackCounter[pid]++;
        continueSearchingForPid = (porting::find(m_returnFalseSet.begin(), m_returnFalseSet.end(), pid) == m_returnFalseSet.end());
    }

    static void checkAllInRight(const CounterMap &l, CounterMap r) {
        for (CounterMap::const_iterator i = l.begin(); i != l.end(); ++i) {
            EXPECT_EQ(r[i->first], i->second);
        }
    }

    void callbacksMatchExpectations(const CounterMap &expected) {
        checkAllInRight(expected, m_callbackCounter);
        checkAllInRight(m_callbackCounter, expected);
    }

    CounterMap m_callbackCounter;
    porting::vector<porting::uint16_t> m_returnFalseSet;
};



class PidFinderTest : public ::testing::Test {
public:
    PidFinderTest();
protected:
    void loadStream(const char *filename, porting::vector<unsigned char> &streamData);
    PidCallbackCounter m_callCounter;
    porting::vector<unsigned char> m_buffer;
    PidFinder m_pidFinder;
    porting::vector<unsigned char> m_data;
    porting::map<porting::uint16_t, int> m_expectedResults;
};

} // namespace abr

#endif
