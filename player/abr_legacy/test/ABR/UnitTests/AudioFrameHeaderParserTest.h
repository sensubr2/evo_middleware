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
#ifndef __AUDIO_FRAME_HEADER_PARSER_TEST_H__
#define __AUDIO_FRAME_HEADER_PARSER_TEST_H__

#include "AudioFrameHeaderParser.h"

#include "gtest/gtest.h"

namespace iso13818_1 {
namespace test {

//insert length into an array assuming its 11 bits or less
#define JUST_THE_AAC_FRAME_LENGTH(length) (length >> 3) & 0xFF, (length << 5) & 0xF8

class AudioFrameHeaderParserTest : public ::testing::Test {
public:
    AudioFrameHeaderParserTest();
    ~AudioFrameHeaderParserTest();

    iso13818_1::TS_PAYLOAD_PORTIONS m_portions;
    ABR_TS_PACKET_PAYLOAD_PORTION m_portion;
    AudioFrameHeaderParser m_parser;

};

} //namespace test
} //namespace iso13818_1

#endif //__AUDIO_FRAME_HEADER_PARSER_TEST_H__
