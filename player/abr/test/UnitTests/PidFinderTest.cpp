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
#include "PidFinderTest.h"

#include <fstream>

namespace abr {

PidFinderTest::PidFinderTest() {
    loadStream("TestData/00000000.ts", m_data);
}

void PidFinderTest::loadStream(const char *filename, porting::vector<unsigned char>& streamData) {
    std::ifstream f(filename, std::ios::binary);

    EXPECT_TRUE(f.good());
    if (f.good()) {
        f.tellg();

        f.seekg (0, std::ios::end);
        int length = f.tellg();
        f.seekg (0, std::ios::beg);

        streamData.resize(length);
        f.read(reinterpret_cast<char *>(&streamData[0]), streamData.size());
    }
}


TEST_F(PidFinderTest, testEmpty) {
    // Test that the pid finder is happy with being provided a 0 byte buffer
    m_pidFinder.insert(123);
    m_pidFinder.findPids(NULL, 0, porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    {
        SCOPED_TRACE("testEmpty");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }

}

TEST_F(PidFinderTest, testNoPids) {
    // Test that the pid finder is happy with being provided a buffer but no pids to find.
    m_buffer.resize(188 * 3);
    m_pidFinder.findPids(&m_buffer[0], m_buffer.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    {
        SCOPED_TRACE("testNoPids");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testJunk) {
    // Test that the pid finder is happy with being provided junk.
    for (int count = 0; count < 188 * 100; ++count) {
        m_buffer.push_back(count & 0xff);
    }
    m_pidFinder.insert(12345);
    m_pidFinder.findPids(&m_buffer[0], m_buffer.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    {
        SCOPED_TRACE("testJunk");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testNon188AlignedBuffer) {
    // Test that the pid finder is happy with being provided non-aligned buffers.
    m_buffer.resize(1000);
    m_pidFinder.insert(12345);
    m_pidFinder.findPids(&m_buffer[0], m_buffer.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    {
        SCOPED_TRACE("testNon188AlignedBuffer");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testNotFound) {
    m_pidFinder.insert(10);
    m_pidFinder.findPids(&m_data[0], m_data.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    {
        SCOPED_TRACE("testNotFound");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testOnePacketCanBeChecked) {
    m_pidFinder.insert(0);
    m_pidFinder.findPids(&m_data[0], iso13818_1::TS_PACKET_SIZE, porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    m_expectedResults[0] = 1;

    {
        SCOPED_TRACE("testSinglePid");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testSinglePid) {
    m_pidFinder.insert(0); // PAT
    m_pidFinder.insert(480); // PMT
    m_pidFinder.findPids(&m_data[0], m_data.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    m_expectedResults[0] = 1;
    m_expectedResults[480] = 1;

    {
        SCOPED_TRACE("testSinglePid");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testMultiplePids) {
    m_pidFinder.insert(0x810); // H264 video
    m_pidFinder.findPids(&m_data[0], m_data.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    m_expectedResults[0x810] = 3679;

    {
        SCOPED_TRACE("testMultiplePids");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testFindOnceMultiple) {
    m_callCounter.m_returnFalseSet.push_back(0x810);
    m_pidFinder.insert(0x810); // H264 video
    m_pidFinder.findPids(&m_data[0], m_data.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    m_expectedResults[0x810] = 1;

    {
        SCOPED_TRACE("testFindOnceMultiple");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testFindMultiple) {
    m_pidFinder.insert(0); // PAT
    m_pidFinder.insert(480); // PMT
    m_pidFinder.insert(0x810); // H264 video
    m_pidFinder.insert(0x814); // AAC audio
    m_pidFinder.findPids(&m_data[0], m_data.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    m_expectedResults[0] = 1;
    m_expectedResults[480] = 1;
    m_expectedResults[0x810] = 3679;
    m_expectedResults[0x814] = 599;

    {
        SCOPED_TRACE("testFindMultiple");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

TEST_F(PidFinderTest, testFindAudioOnceVideoMany) {
    m_callCounter.m_returnFalseSet.push_back(0x814);
    m_pidFinder.insert(0x810); // H264 video
    m_pidFinder.insert(0x814); // AAC audio
    m_pidFinder.findPids(&m_data[0], m_data.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    m_expectedResults[0x810] = 3679;
    m_expectedResults[0x814] = 1;

    {
        SCOPED_TRACE("testFindAudioOnceVideoMany");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

// Test that we find the PIDs when the PAT/PMT are not at the start of the segment
TEST_F(PidFinderTest, testNoPATPMT) {
    porting::vector<unsigned char> data;
    loadStream("TestData/offset_patpmt.ts", data);

    m_pidFinder.insert(0); // PAT
    m_pidFinder.insert(16); // PMT
    m_pidFinder.insert(481); // H264 video
    m_pidFinder.insert(482); // AAC audio
    m_pidFinder.findPids(&data[0], data.size(), porting::bind(&PidCallbackCounter::handleCallback, &m_callCounter, _1, _2, _3, _4));

    m_expectedResults[0] = 1;
    m_expectedResults[16] = 1;
    m_expectedResults[481] = 703;
    m_expectedResults[482] = 94;

    {
        SCOPED_TRACE("testNoPATPMT");
        m_callCounter.callbacksMatchExpectations(m_expectedResults);
    }
}

} // namespace abr

