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
#include "BinaryPointerFileTest.h"

#include <fstream>
#include <iostream>

namespace abr {

BinaryPointerFileTest::BinaryPointerFileTest() {}


TEST_F(BinaryPointerFileTest, testEmpty) {
	char tmp[1];
	bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::BitstreamBuffer<char*>(tmp, 0));
	EXPECT_FALSE(parser.parseAll(m_bpf));
}
    
TEST_F(BinaryPointerFileTest, testEmpty_vector) {
    m_data.clear();
	bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::make_buffer(m_data, 0));
	EXPECT_FALSE(parser.parseAll(m_bpf));
}

TEST_F(BinaryPointerFileTest, testJunk) {
	
	for (char count = 0; count < 10; ++count) {
		m_data.push_back(count);
	}

	bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::make_buffer(m_data));
	EXPECT_FALSE(parser.parseAll(m_bpf));
}

TEST_F(BinaryPointerFileTest, testValid) {
	std::ifstream f("Madagascar_TMST.bpr", std::ios::binary);

	ASSERT_TRUE(f.good());
	f.tellg();

	porting::vector<char> data;
	f.seekg (0, std::ios::end);
	int length = f.tellg();
	f.seekg (0, std::ios::beg);

	data.resize(length);
	f.read(&data[0], data.size());

    bitstream::BitstreamParser<bitstream::BitstreamBuffer<char*> > parser(bitstream::make_buffer(data));
    BinaryPointerFileDecodingProfile decodingProfile;
	EXPECT_TRUE(parser.parseAll(m_bpf, decodingProfile));
	EXPECT_TRUE(parser.eof());

	EXPECT_EQ(1, m_bpf.get<binary_pointer_file::VERSION>()().m_value);
	EXPECT_EQ(56U, m_bpf.get<binary_pointer_file::METADATA_LENGTH>()().m_value);
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::FIRST_CHUNK_NUMBER>()().m_value);
	EXPECT_EQ(0x13U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::LAST_CHUNK_NUMBER>()().m_value);
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_STRUCTURE>()().m_value);
	EXPECT_EQ(110995U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::DURATION>()().m_value);
	EXPECT_EQ(2756U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::FRAME_COUNT>()().m_value);
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::PRE_ROLL>()().m_value);
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::IN_POINT>()().m_value);
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::POST_ROLL>()().m_value);
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::OUT_POINT>()().m_value);
	EXPECT_EQ(16U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_LOOP_LENGTH>()().m_value);
	EXPECT_EQ(static_cast<size_t>(1), m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().size());
	EXPECT_EQ(14U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_ENTRY_LENGTH>()().m_value);
	EXPECT_EQ(4U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_LENGTH>()().m_value);
	EXPECT_EQ(static_cast<size_t>(4), m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_UTF8_CHAR>()().size());
	EXPECT_EQ('1', m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_UTF8_CHAR>()()[0].m_value);
	EXPECT_EQ('8', m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_UTF8_CHAR>()()[1].m_value);
	EXPECT_EQ('0', m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_UTF8_CHAR>()()[2].m_value);
	EXPECT_EQ('0', m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_LOCATION_UTF8_CHAR>()()[3].m_value);
	EXPECT_EQ(1800U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::SUB_CHANNEL_BITRATE>()().m_value);
	EXPECT_EQ(720U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::HORIZONTAL_RESOLUTION>()().m_value);
	EXPECT_EQ(576U, m_bpf.get<binary_pointer_file::GLOBAL_METADATA>()().get<global_metadata::SUB_CHANNEL_DATA>()().front().get<global_metadata::sub_channel_data::VERTICAL_RESOLUTION>()().m_value);
	EXPECT_EQ(295U, m_bpf.get<binary_pointer_file::INDEX_LENGTH>()().m_value);
	EXPECT_EQ(static_cast<size_t>(0x13 + 1), m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().size());
	EXPECT_EQ(5280U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::TIMESTAMP>()().m_value);
	EXPECT_EQ(static_cast<size_t>(1), m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::ENTRY_FLAGS>()().size());
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::MORE_BYTES>()().m_value);
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::PSI>()().m_value);
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::DISCONTINUITY>()().m_value);
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::PTS>()().m_value);
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::XECM>()().m_value);
	EXPECT_EQ(59U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::ENTRY_DATA_LENGTH>()().m_value);
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::PSI_DATA>()().get());
	EXPECT_EQ(48U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::PSI_DATA>()()->get<chunk_metadata::psi_data::DATA_LENGTH>()().m_value);
	EXPECT_EQ(static_cast<size_t>(48), m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::PSI_DATA>()()->get<chunk_metadata::psi_data::SECTION_DATA>()().size());
	EXPECT_EQ(0x00U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::PSI_DATA>()()->get<chunk_metadata::psi_data::SECTION_DATA>()()[0].m_value);
	EXPECT_EQ(0x03U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::PSI_DATA>()()->get<chunk_metadata::psi_data::SECTION_DATA>()()[47].m_value);
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::DISCONTINUITY_DATA>()().get());
	EXPECT_EQ(7864320U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::DISCONTINUITY_DATA>()()->get<chunk_metadata::discontinuity_data::ABSOLUTE_VIDEO_PTS_VALUE>()().m_value);
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::PTS_DATA>()().get());
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::PTS_DATA>()()->get<chunk_metadata::pts_data::VIDEO_PTS_DELTA>()().m_value);
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().front().get<chunk_metadata::XECM_DATA>()().get());
	EXPECT_EQ(110995U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::TIMESTAMP>()().m_value);
	EXPECT_EQ(static_cast<size_t>(1), m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::ENTRY_FLAGS>()().size());
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::MORE_BYTES>()().m_value);
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::PSI>()().m_value);
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::DISCONTINUITY>()().m_value);
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::PTS>()().m_value);
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::ENTRY_FLAGS>()().front().get<chunk_metadata::entry_flags::XECM>()().m_value);
	EXPECT_EQ(4U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::ENTRY_DATA_LENGTH>()().m_value);
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::PSI_DATA>()().get());
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::DISCONTINUITY_DATA>()().get());
	EXPECT_TRUE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::PTS_DATA>()().get());
	EXPECT_EQ(0U, m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::PTS_DATA>()()->get<chunk_metadata::pts_data::VIDEO_PTS_DELTA>()().m_value);
	EXPECT_FALSE(m_bpf.get<binary_pointer_file::CHUNK_METADATA>()().back().get<chunk_metadata::XECM_DATA>()().get());
}

} // namespace abr

