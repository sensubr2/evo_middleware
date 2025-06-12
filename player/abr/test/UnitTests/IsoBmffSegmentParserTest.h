// Copyright (c) 2019 Synamedia. All rights reserved.

#ifndef ISOBMFFSEGMENTPARSERTEST_H
#define ISOBMFFSEGMENTPARSERTEST_H

#include "gtest/gtest.h"
#include "IsoBmffSegmentParser.h"

namespace abr {

    class IsoBmffSegmentParserTestStore: public ::testing::Test {
    protected:
        SegmentParserPersistContainer m_persistContainer;
        ABR_CIRCULAR_BUFFER_ENTRY m_entry;
        ABR_CHUNK_INFO m_info;
    };

    class IsoBmffSegmentParserTestBase : public IsoBmffSegmentParserTestStore {
    public:
        IsoBmffSegmentParserTestBase(const trick_mode::TrickModeConfiguration &trickMode);
        virtual ~IsoBmffSegmentParserTestBase();
    protected:
        IsoBmffSegmentParser m_parser;
    private:
    };

    class IsoBmffSegmentParserTest : public IsoBmffSegmentParserTestBase {
    public:
        IsoBmffSegmentParserTest();
        ~IsoBmffSegmentParserTest();
    };


    class IsoBmffSegmentParserIFrameOnlyTest : public IsoBmffSegmentParserTestBase {
    public:
        IsoBmffSegmentParserIFrameOnlyTest();
        ~IsoBmffSegmentParserIFrameOnlyTest();
    };

    class IsoBmffSegmentParserExtraTest : public IsoBmffSegmentParserTestStore {
    public:
        porting::shared_ptr<IsoBmffSegmentParser> makeParser(const trick_mode::TrickModeConfiguration& trickMode, const porting::string& init_segment_path, const ABR_STREAM_TYPE streamType);
    };
} // namespace abr

#endif // ISOBMFFSEGMENTPARSERTEST_H
