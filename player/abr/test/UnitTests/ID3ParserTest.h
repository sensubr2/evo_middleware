/*
 * Copyright (c) Synamedia. All rights reserved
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
