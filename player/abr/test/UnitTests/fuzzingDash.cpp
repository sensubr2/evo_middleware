/*
 * Copyright (c) 2018: NDS Limited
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

#include <fstream>
#include <iterator>

#include "gtest/gtest.h"
#include "DashFileParser.h"
#include "DeliveryClock.h"
#include "FileParserBase.h"
#include "Segmenter.h"
#include "DecryptionKey.h"
#include "DownloadableSegment.h"
#include "ChunkTsDemux.h"
#include "IsoBmffSegmentParser.h"
#include "MockCallbacks.h"

using namespace abr;

class FuzzingDashFileParser : public ::testing::Test {
public:
    const std::string m_testInputsLocation;
    std::vector<std::string> m_mpdFiles;

    ::testing::NiceMock<MockAbrCallbacks> m_abrCallbacks;
    FuzzingDashFileParser() 
        : m_testInputsLocation("fuzzingToolDashData/") {

       m_mpdFiles.push_back(m_testInputsLocation + "file1");
       m_mpdFiles.push_back(m_testInputsLocation + "file2");
       m_mpdFiles.push_back(m_testInputsLocation + "file3");
       m_mpdFiles.push_back(m_testInputsLocation + "file4");
       m_mpdFiles.push_back(m_testInputsLocation + "file5");
    }

    ~FuzzingDashFileParser() {}

    void testDashFileParser(const std::string& input) {

        porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("/", "test.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
        porting::vector<char> inputV(input.begin(), input.end());
        parser->parseDocument(inputV, "test.mpd", "1000");
        parser->isValid();

        porting::string label("800");
        DurationMs livePoint = 0;
        SystemCounter systemCounter(0);
        deliverer::DeliveryClock deliveryClock(systemCounter);
        BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), m_abrCallbacks);
        parser->getLivePosition(label, livePoint, bandwidthPolicy);

        unsigned long start = 0;
        unsigned long end = 0;
        parser->getSegmentRange(start, end, label);
        porting::shared_ptr<abr::crypt::DecryptionKey> decryptionKey;
        porting::string manifestUri;
        parser->generateURI("http://test", label, start, decryptionKey, manifestUri);

        parser->getContentProtectionKeyIds(label);
    }
};

class FuzzingIsoBmffSegmentParser : public ::testing::Test {
public:
    const std::string m_testInputsLocation;
    std::vector<std::string> m_isoBmffSegments;

    FuzzingIsoBmffSegmentParser()
        : m_testInputsLocation("fuzzingToolDashData/") {

        m_isoBmffSegments.push_back(m_testInputsLocation + "file6");
        m_isoBmffSegments.push_back(m_testInputsLocation + "file7");
    }

    ~FuzzingIsoBmffSegmentParser() {}

    void testIsoBmffSegmentParser(const std::string& input) {
        porting::shared_ptr<porting::vector<char> > seg(new (porting::vector<char>)(input.begin(), input.end()));

        deliverer::demux::ChunkTsDemux demux(iso13818_1::PCR(0));
        demux.setDemuxType(deliverer::demux::ChunkTsDemux::CHUNK_PES_DEMUX);
        SegmentParserPersistContainer persistData;
        IsoBmffSegmentParser isoBmffParser(seg, persistData, 0, trick_mode::TrickModeConfiguration(), demux);

        ABR_CHUNK_INFO segmentInfo = {};
        bool isValid = false;
        isoBmffParser.getFrag().addBuffer(reinterpret_cast<uint8_t *>(&seg->at(0)), seg->size());
        isoBmffParser.parse(segmentInfo, isValid);
    }
};

TEST_F(FuzzingDashFileParser, testAllFiles)
{
    for(size_t i = 0; i < m_mpdFiles.size(); ++i) {
        std::string filename = m_mpdFiles[i];
        std::cout << "Test Mpd file parser with fuzzing tool's input " << filename << std::endl;

        std::ifstream f(filename.c_str(), std::ios::binary);
        ASSERT_TRUE(f.good());
        f >> std::noskipws;
        std::istream_iterator<char> it(f);
        std::istream_iterator<char> end;
        porting::string document;
        document.assign(it, end);
        ASSERT_FALSE(document.empty());

        testDashFileParser(document);
    }
}

TEST_F(FuzzingIsoBmffSegmentParser, testAllFiles)
{
    for(size_t i = 0; i < m_isoBmffSegments.size(); ++i) {
        std::string filename = m_isoBmffSegments[i];
        std::cout << "Test IsoBmff segment parser with fuzzing tool's input " << filename << std::endl;

        std::ifstream f(filename.c_str(), std::ios::binary);
        ASSERT_TRUE(f.good());
        f >> std::noskipws;
        std::istream_iterator<char> it(f);
        std::istream_iterator<char> end;
        porting::string document;
        document.assign(it, end);
        ASSERT_FALSE(document.empty());

        testIsoBmffSegmentParser(document);
    }
}

