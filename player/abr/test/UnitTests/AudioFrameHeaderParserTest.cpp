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

#include "AudioFrameHeaderParserTest.h"
#include "UsefulAssert.h"

namespace iso13818_1 {
namespace test {

AudioFrameHeaderParserTest::AudioFrameHeaderParserTest() {
}

AudioFrameHeaderParserTest::~AudioFrameHeaderParserTest() {
}

TEST_F(AudioFrameHeaderParserTest, canFindSyncWord) {
    static const unsigned char data[] = { 0, 0, 0xFF, 0xF0, 0, 0, 0, 0, 0 };
    m_portion._data = data;
    m_portion._dataLength = sizeof(data);
    m_portions.push_back(m_portion);
    EXPECT_TRUE(m_parser.parse(m_portions));
}

TEST_F(AudioFrameHeaderParserTest, canFindSyncWordAcrossPayloadBoundary) {
    static const unsigned char data1[] = { 0, 0, 0xFF };
    m_portion._data = data1;
    m_portion._dataLength = sizeof(data1);
    m_portions.push_back(m_portion);
    static const unsigned char data2[] = { 0xF0, 0, 0, 0, 0, 0 };
    m_portion._data = data2;
    m_portion._dataLength = sizeof(data2);
    m_portions.push_back(m_portion);
    EXPECT_TRUE(m_parser.parse(m_portions));
}

TEST_F(AudioFrameHeaderParserTest, canTolerateSplitSyncWordHeader) {
    static const unsigned char data1[] = { 0, 0, 0xFF, 0xF0 };
    m_portion._data = data1;
    m_portion._dataLength = sizeof(data1);
    m_portions.push_back(m_portion);
    static const unsigned char data2[] = { 0, 0, 0, 0, 0 };
    m_portion._data = data2;
    m_portion._dataLength = sizeof(data2);
    m_portions.push_back(m_portion);
    EXPECT_TRUE(m_parser.parse(m_portions));
}

TEST_F(AudioFrameHeaderParserTest, willFailNonAacAudio) {
    //AAC audio sets the profile to "invalid" (0) which is effectively "layer 4".
    //using any other value will result in failure to extract data (but the parse function will succeed).
    //The layer field is found in the middle 2 bits of the nybble following the end of the sync word.
    static const unsigned char data[] = { 0, 0, 0xFF, 0xF4, 0, 0, 0, 0, 0 };
    m_portion._data = data;
    m_portion._dataLength = sizeof(data);
    m_portions.push_back(m_portion);
    EXPECT_TRUE(m_parser.parse(m_portions));
    EXPECT_EQ(0, m_parser.getSamplingFrequencyIndex());
}

TEST_F(AudioFrameHeaderParserTest, canParseAudioSpecificConfig) {
    //use a sampling frequency index of 3, object type of 2 (this maps to 3 because zero is unused), channel config of 1
    static const unsigned char data[] = { 0, 0, 0xFF, 0xF0, 0x8C, 0x40, 0, 0, 0 };
    m_portion._data = data;
    m_portion._dataLength = sizeof(data);
    m_portions.push_back(m_portion);
    EXPECT_TRUE(m_parser.parse(m_portions));
    EXPECT_EQ(3, m_parser.getSamplingFrequencyIndex());
    EXPECT_EQ(3, m_parser.getObjectType());
    EXPECT_EQ(1, m_parser.getChannelConfiguration());
}

TEST_F(AudioFrameHeaderParserTest, canSplitMultipleFrames) {
    //insert 3 sync words into the data and check that each is found
    int counter = 0;
    static const unsigned char data1[] = { 0xFF, 0xF0, 0, 0, JUST_THE_AAC_FRAME_LENGTH(9), 0 };
    m_portion._data = data1;
    m_portion._dataLength = sizeof(data1);
    m_portions.push_back(m_portion);
    static const unsigned char data2[] = { 0, 0, 0xFF, 0xF0, 0, 0, JUST_THE_AAC_FRAME_LENGTH(8), 0 };
    m_portion._data = data2;
    m_portion._dataLength = sizeof(data2);
    m_portions.push_back(m_portion);
    static const unsigned char data3[] = { 0, 0xFF, 0xF0, 0, 0, JUST_THE_AAC_FRAME_LENGTH(11), 0, 0, 0, 0, 0, 0xFF };
    m_portion._data = data3;
    m_portion._dataLength = sizeof(data3);
    m_portions.push_back(m_portion);
    static const unsigned char data4[] = { 0xF0, 0, 0, JUST_THE_AAC_FRAME_LENGTH(10), 0, 0, 0, 0, 0xFF, 0xF0, 0, 0};
    m_portion._data = data4;
    m_portion._dataLength = sizeof(data4);
    m_portions.push_back(m_portion);
    static const unsigned char data5[] = { JUST_THE_AAC_FRAME_LENGTH(8), 0, 0};
    m_portion._data = data5;
    m_portion._dataLength = sizeof(data5);
    m_portions.push_back(m_portion);
    unsigned char expected[] = { 9, 8, 11, 10, 8 };
    unsigned char lengths[sizeof(expected)];
    unsigned char generated[sizeof(lengths)];

    unsigned short frameLength = 0;
    if(m_parser.extractFirstAacFrameLength(m_portions, frameLength)) {
        iso13818_1::TS_PAYLOAD_PORTIONS out;
        while(m_parser.extractNextAacFrame(m_portions, out, frameLength)) {
            generated[counter] = iso13818_1::accumulatePayloadLength<unsigned char>(out);
            out.clear();
            lengths[counter++] = (unsigned char)frameLength;
            frameLength = 0;
        }
    }
    EXPECT_EQ(static_cast<int>(sizeof(expected)), counter);
    EXPECT_EQ(0, ::memcmp(lengths, expected, sizeof(lengths)));
    EXPECT_EQ(0, ::memcmp(lengths, generated, sizeof(lengths)));
}

} //namespace test
} //namespace iso13818_1

