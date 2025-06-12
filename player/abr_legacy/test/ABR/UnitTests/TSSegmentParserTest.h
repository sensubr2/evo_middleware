/*
 * Copyright (c) 2013: NDS Limited 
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
 * $Id: TSSegmentParserTest.h 7947 2013-12-02 16:34:47Z brosler $
 */
#ifndef TSSEGMENTPARSERTEST_H
#define TSSEGMENTPARSERTEST_H

#include "gtest/gtest.h"
#include "TSSegmentParser.h"

namespace abr {

class TSSegmentParserTest : public ::testing::Test {
public:
    TSSegmentParserTest();
    ~TSSegmentParserTest();
protected:
    void generatePat(porting::uint8_t *patPacket, const bool mpts = false);
    void generatePmt(porting::uint8_t *pmtPacket);
    void generateEcm(porting::uint8_t *ecmPacket, const bool odd);
    SegmentParserPersistContainer m_persistContainer;
    TSSegmentParser m_parser;
    ABR_CIRCULAR_BUFFER_ENTRY m_entry;
    ABR_CHUNK_INFO m_info;
};

class TSSegmentParserTestEcmSanity : public TSSegmentParserTest, public ::testing::WithParamInterface<bool> {
};

}   // namespace abr

#endif
