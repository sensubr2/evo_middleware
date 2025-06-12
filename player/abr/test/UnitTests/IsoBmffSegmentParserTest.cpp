// Copyright (c) 2019 Synamedia. All rights reserved.

#include "PortableObjects.h"
#include "IsoBmffSegmentParserTest.h"
#include "ChunkTsDemux.h"
#include "GtestHelper.h"

namespace abr {

    static abr::deliverer::demux::ChunkTsDemux g_demux(iso13818_1::PCR().fromMilliseconds(0));
    static const trick_mode::TrickModeConfiguration NormalSpeed;
    static const trick_mode::TrickModeConfiguration DoubleSpeed(2000, ABR_TRICK_MODE_TYPE_IFRAME);
    
    IsoBmffSegmentParserTestBase::IsoBmffSegmentParserTestBase(const trick_mode::TrickModeConfiguration& trickMode)
        : m_parser(
            porting::shared_ptr< porting::vector<char> >(new porting::vector<char>(abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/Transformers_750-Init.mp4"))),
            m_persistContainer,
            1,
            trickMode,
            g_demux)
    {
        ::memset(&m_info, 0, sizeof(m_info));
        ::memset(&m_entry, 0, sizeof(m_entry));

        m_info._streamType = ABR_STREAM_VIDEO;
    }

    porting::shared_ptr<IsoBmffSegmentParser> IsoBmffSegmentParserExtraTest::makeParser(const trick_mode::TrickModeConfiguration& trickMode,
                                                         const porting::string& initSegmentPath,
                                                         const ABR_STREAM_TYPE streamType) {
        ::memset(&m_info, 0, sizeof(m_info));
        ::memset(&m_entry, 0, sizeof(m_entry));
        m_info._streamType = streamType;
        return porting::shared_ptr<IsoBmffSegmentParser>
            (new IsoBmffSegmentParser(porting::shared_ptr< porting::vector<char> >(new porting::vector<char>(abr::test::loadDocumentFromFile(initSegmentPath))),
                                      m_persistContainer, 1, trickMode, g_demux));
    }

    IsoBmffSegmentParserTest::IsoBmffSegmentParserTest()
        : IsoBmffSegmentParserTestBase(NormalSpeed)
    {}
    IsoBmffSegmentParserIFrameOnlyTest::IsoBmffSegmentParserIFrameOnlyTest()
        : IsoBmffSegmentParserTestBase(DoubleSpeed)
    {}

    IsoBmffSegmentParserTestBase::~IsoBmffSegmentParserTestBase() {}
    IsoBmffSegmentParserTest::~IsoBmffSegmentParserTest() {}
    IsoBmffSegmentParserIFrameOnlyTest::~IsoBmffSegmentParserIFrameOnlyTest() {}

    TEST_F(IsoBmffSegmentParserTest, parseBmffFile) {
        porting::vector<char> data = abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/Transformers_750_1.mp4");
        m_entry.p_buff = reinterpret_cast<char*>(&data[0]);
        m_entry.buff_length = data.size();
        bool isValid = false;
        // parses whole video segment in one call
        m_parser.parse(m_entry, m_info, isValid, true);
        EXPECT_TRUE(isValid);
        EXPECT_TRUE(m_parser.hasAllMetadata());

        // check we can see the results of parsing
        porting::vector<iso14496_12::SampleEntry> entries;
        EXPECT_EQ(0u, m_parser.getAvailableSamples(entries));
        EXPECT_EQ(300u, entries.size());
        // not I-frame only mode, so no IDR details
        porting::vector<iso14496_12::IDRFrameEntry> iframes;
        EXPECT_EQ(0u, m_parser.getFrag().getIDRDetails(iframes));
        EXPECT_EQ(0u, iframes.size());
    }

    TEST_F(IsoBmffSegmentParserTest, TestSetManifestStreamType) {
        porting::vector<char> data = abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/Transformers_750_1.mp4");
        m_entry.p_buff = reinterpret_cast<char*>(&data[0]);
        m_entry.buff_length = data.size();
        bool isValid = false;
        // parses whole video segment in one call
        m_parser.parse(m_entry, m_info, isValid, true);
        EXPECT_TRUE(isValid);
        EXPECT_TRUE(m_parser.hasAllMetadata());

        EXPECT_EQ(ABR_STREAM_VIDEO, m_parser.getFrag().getFragmentType());
        m_parser.setManifestStreamType(ABR_STREAM_AUDIO);

        EXPECT_EQ(ABR_STREAM_AUDIO, m_parser.getFrag().getFragmentType());
        EXPECT_EQ("IsoBmffAudioSegmentSplitter",m_parser.getSplitter().getSegmenterName());
    }

    TEST_F(IsoBmffSegmentParserIFrameOnlyTest, parseBmffFileIframeOnly) {
        porting::vector<char> data = abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/Transformers_750_1.mp4");
        m_entry.p_buff = reinterpret_cast<char*>(&data[0]);
        m_entry.buff_length = data.size();
        bool isValid = false;
        // parses whole video segment in one call
        m_parser.parse(m_entry, m_info, isValid, true);
        EXPECT_TRUE(isValid);
        EXPECT_TRUE(m_parser.hasAllMetadata());

        // check we can see the results of parsing
        porting::vector<iso14496_12::SampleEntry> entries;
        EXPECT_EQ(0u, m_parser.getAvailableSamples(entries));
        EXPECT_EQ(12u, entries.size());

        // I-frame only mode, so only I-frames listed
        porting::vector<iso14496_12::IDRFrameEntry> iframes;
        EXPECT_EQ(12u, m_parser.getFrag().getIDRDetails(iframes));
        EXPECT_EQ(12u, iframes.size());

        // check we can get some iframe data out
        // For this content, I frames are at every 30 frames or so and it is 33.33 frames per seocnd content.
        uint64_t offset = 0;
        uint32_t sampleOffset = 0;
        DurationMs timeOffset = 0;
        DurationMs duration = 0;
        EXPECT_EQ(0, m_parser.getNextIframeNo(offset, 0, true, duration, sampleOffset));
        EXPECT_EQ(16539u, offset);
        EXPECT_EQ(duration, 0);
        EXPECT_EQ(sampleOffset, 0U);

        //Now if we pass same offset returned to getNextIFrameNo and pass progress made as 0
        //and then set compenstate flag as true, getNextIFrameNo shall return next I frame number
        //But for st check the default behavior
        EXPECT_EQ(0, m_parser.getNextIframeNo(offset, 0, true, duration, sampleOffset));
        EXPECT_EQ(16539u, offset);
        EXPECT_EQ(duration, 0);
        EXPECT_EQ(sampleOffset, 0U);

        //Now set compensate as true
        EXPECT_EQ(1, m_parser.getNextIframeNo(offset, 0, true, duration, sampleOffset, true));
        EXPECT_EQ(18430u, offset);
        EXPECT_GT(duration, 0);
        EXPECT_EQ(sampleOffset, 1000U);

        //In this asset, we have an IDR picture every 30 pictures
        timeOffset += iframes[0].m_duration;
        offset = 16539u;
        EXPECT_EQ(1, m_parser.getNextIframeNo(offset, timeOffset, true, duration, sampleOffset));
        EXPECT_EQ(18430u, offset);
        EXPECT_GT(duration, 0);
        EXPECT_EQ(sampleOffset, 1000U);
        timeOffset += iframes[1].m_duration;
        EXPECT_EQ(3, m_parser.getNextIframeNo(offset, timeOffset, true, duration, sampleOffset));
        EXPECT_EQ(203494u, offset);
        EXPECT_GT(duration, 0);
        EXPECT_EQ(sampleOffset, 3002U);
        timeOffset += iframes[2].m_duration;
        EXPECT_EQ(6, m_parser.getNextIframeNo(offset, timeOffset, true, duration, sampleOffset));
        EXPECT_EQ(387957u, offset);
        EXPECT_EQ(sampleOffset, 4971U);
        EXPECT_GT(duration, 0);
        timeOffset += iframes[3].m_duration;
        EXPECT_EQ(10, m_parser.getNextIframeNo(offset, timeOffset, true, duration, sampleOffset));

    }
    TEST_F(IsoBmffSegmentParserIFrameOnlyTest, parseBmffFileIncrementally) {
        porting::vector<char> data = abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/Transformers_750_1.mp4");
        ASSERT_GT(data.size(), 500u);
        ABR_HTTP_TRANSFER_PIECE piece;
        piece.data = reinterpret_cast<unsigned char*>(&data[0]);
        piece.dataByteCount = 500;
        bool isValid = false;
        // parse first 500 bytes to find size of moof
        m_parser.parseIncremental(piece, m_info, isValid);
        EXPECT_FALSE(isValid);
        EXPECT_FALSE(m_parser.hasAllMetadata());

        // parse rest of moof after first 500 bytes
        piece.data = reinterpret_cast<unsigned char*>(&data[500]);
        piece.dataByteCount = m_parser.getFrag().getMoofSize() + sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - m_parser.getInitSegmentSize() - 500;

        m_parser.parseIncremental(piece, m_info, isValid);
        EXPECT_TRUE(isValid);
        EXPECT_TRUE(m_parser.hasAllMetadata());
        m_parser.finaliseIncremental();

        // see what we know about video frames
        porting::vector<iso14496_12::SampleEntry> entries;
        EXPECT_EQ(0u, m_parser.getAvailableSamples(entries));
        EXPECT_EQ(0u, entries.size());
        // no samples but we know about 12 IDR frames
        porting::vector<iso14496_12::IDRFrameEntry> iframes;
        EXPECT_EQ(12u, m_parser.getFrag().getIDRDetails(iframes));
        EXPECT_EQ(12u, iframes.size());

        // parse each frame separately and check it is reflected in available samples
        for (unsigned int i = 0; i < iframes.size(); ++i) {
            piece.data = reinterpret_cast<unsigned char*>(&data[iframes[i].m_mdatOffset]);
            piece.dataByteCount = iframes[i].m_sizeOfIDRSample;

            m_parser.parseIncremental(piece, m_info, isValid);
            m_parser.finaliseIncremental();
            EXPECT_EQ(i, m_parser.getAvailableSamples(entries));
            EXPECT_EQ(i+1, entries.size());
        }
    }
    TEST_F(IsoBmffSegmentParserIFrameOnlyTest, resetIncrementalParsingOnErrorDuringMoof) {
        porting::vector<char> data = abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/Transformers_750_1.mp4");
        ASSERT_GT(data.size(), 500u);
        ABR_HTTP_TRANSFER_PIECE piece;
        piece.data = reinterpret_cast<unsigned char*>(&data[0]);
        piece.dataByteCount = 500;
        bool isValid = false;
        // parse first 500 bytes to find size of moof
        m_parser.parseIncremental(piece, m_info, isValid);
        EXPECT_FALSE(isValid);
        EXPECT_FALSE(m_parser.hasAllMetadata());
        m_parser.finaliseIncremental();

        // parse rest of moof after first 500 bytes
        uint64_t remainingMoof = m_parser.getFrag().getMoofSize() + sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - m_parser.getInitSegmentSize() - 500;
        // check what happens if we cancel download after parsing half of video frame
        uint64_t cursorLen = m_parser.getFrag().getFragmentCursor().getLength();
        {
            // use temporary buffer on heap so pointers are invalid
            porting::vector<char> tempData(data.begin() + 500, data.begin() + 500 + remainingMoof);
            piece.data = reinterpret_cast<unsigned char*>(&tempData[0]);
            piece.dataByteCount = tempData.size() / 2;
            m_parser.parseIncremental(piece, m_info, isValid);
            EXPECT_GT(m_parser.getFrag().getFragmentCursor().getLength(), cursorLen);
            // undo parsing
            m_parser.resetIncremental();
            EXPECT_EQ(cursorLen, m_parser.getFrag().getFragmentCursor().getLength());
        }

        piece.data = reinterpret_cast<unsigned char*>(&data[500]);
        piece.dataByteCount = m_parser.getFrag().getMoofSize() + sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - m_parser.getInitSegmentSize() - 500;

        m_parser.parseIncremental(piece, m_info, isValid);
        EXPECT_TRUE(isValid);
        EXPECT_TRUE(m_parser.hasAllMetadata());
        m_parser.finaliseIncremental();

        // see what we know about video frames
        porting::vector<iso14496_12::SampleEntry> entries;
        EXPECT_EQ(0u, m_parser.getAvailableSamples(entries));
        EXPECT_EQ(0u, entries.size());
        // no samples but we know about 12 IDR frames
        porting::vector<iso14496_12::IDRFrameEntry> iframes;
        EXPECT_EQ(12u, m_parser.getFrag().getIDRDetails(iframes));
        EXPECT_EQ(12u, iframes.size());
    }

    TEST_F(IsoBmffSegmentParserIFrameOnlyTest, resetIncrementalParsingOnErrorDuringFrame) {
        porting::vector<char> data = abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/Transformers_750_1.mp4");
        ASSERT_GT(data.size(), 500u);
        ABR_HTTP_TRANSFER_PIECE piece;
        piece.data = reinterpret_cast<unsigned char*>(&data[0]);
        piece.dataByteCount = 500;
        bool isValid = false;
        // parse first 500 bytes to find size of moof
        m_parser.parseIncremental(piece, m_info, isValid);
        EXPECT_FALSE(isValid);
        EXPECT_FALSE(m_parser.hasAllMetadata());

        // parse rest of moof after first 500 bytes
        piece.data = reinterpret_cast<unsigned char*>(&data[500]);
        piece.dataByteCount = m_parser.getFrag().getMoofSize() + sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr) - m_parser.getInitSegmentSize() - 500;

        m_parser.parseIncremental(piece, m_info, isValid);
        EXPECT_TRUE(isValid);
        EXPECT_TRUE(m_parser.hasAllMetadata());
        m_parser.finaliseIncremental();

        // see what we know about video frames
        porting::vector<iso14496_12::SampleEntry> entries;
        EXPECT_EQ(0u, m_parser.getAvailableSamples(entries));
        EXPECT_EQ(0u, entries.size());
        // no samples but we know about 12 IDR frames
        porting::vector<iso14496_12::IDRFrameEntry> iframes;
        EXPECT_EQ(12u, m_parser.getFrag().getIDRDetails(iframes));
        EXPECT_EQ(12u, iframes.size());

        // check what happens if we cancel download after parsing half of video frame
        uint64_t cursorLen = m_parser.getFrag().getFragmentCursor().getLength();
        {
            // use temporary buffer on heap so pointers are invalid
            porting::vector<char> tempData(data.begin() + iframes[0].m_mdatOffset, data.begin() + iframes[0].m_mdatOffset + iframes[0].m_sizeOfIDRSample);
            piece.data = reinterpret_cast<unsigned char*>(&tempData[0]);
            piece.dataByteCount = tempData.size() / 2;
            m_parser.parseIncremental(piece, m_info, isValid);
            EXPECT_GT(m_parser.getFrag().getFragmentCursor().getLength(), cursorLen);
            // undo parsing
            m_parser.resetIncremental();
            EXPECT_EQ(cursorLen, m_parser.getFrag().getFragmentCursor().getLength());
        }
        // able to retry parsing
        piece.data = reinterpret_cast<unsigned char*>(&data[iframes[0].m_mdatOffset]);
        piece.dataByteCount = iframes[0].m_sizeOfIDRSample;

        m_parser.parseIncremental(piece, m_info, isValid);
        m_parser.finaliseIncremental();
    }

    TEST_F(IsoBmffSegmentParserExtraTest, sampleGroupValidationForRelevantTypes) {
        porting::shared_ptr<IsoBmffSegmentParser> parser = makeParser(NormalSpeed, "../UnitTests/TestData/dash-isobmff/llama_aac_audio_init.mp4", ABR_STREAM_AUDIO);
        porting::vector<char> data = abr::test::loadDocumentFromFile("../UnitTests/TestData/dash-isobmff/llama_aac_audio_1.m4s");
        m_entry.p_buff = data.data();
        m_entry.buff_length = data.size();
        bool isValid = false;
        parser->parse(m_entry, m_info, isValid, true);
        EXPECT_TRUE(isValid);
    }

} // namespace abr
