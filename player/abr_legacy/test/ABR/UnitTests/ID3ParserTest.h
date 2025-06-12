/*
 * Copyright (c) 2014: Cisco Systems Ltd 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Systems Ltd and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Ltd. Use of this material without an express
 * licence from Cisco Systems Ltd shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef ID3PARSER_TEST_H
#define ID3PARSER_TEST_H

#include "gtest/gtest.h"

#include "AbrCommon.h"

namespace abr {

class ID3ParserTest : public ::testing::Test {
public:
    ID3ParserTest();
protected:
    porting::vector<char> m_buffer;

    void createID3Header(porting::uint8_t version, porting::uint32_t size, bool unsynchronised = false, bool extendedHeader = false, bool footer = false);

    void createID3Frame(const char id[4], porting::uint32_t size, bool unsynchronised = false);
};

} // namespace abr

#endif // ID3PARSER_TEST_H
