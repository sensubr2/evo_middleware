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
#include "FileParserBase.h"
#include "M3u8FileParser.h"
#include "TsSegment.h"
#include "Segmenter.h"
#include "TSSegmentParser.h"
#include "DecryptionKey.h"
#include "DownloadableSegment.h"
#include "GuardedMemoryAllocator.h"

using namespace abr;
using namespace m3u8;

class FuzzingM3u8FileParser : public ::testing::Test {
public:
    const std::string m_testInputsLocation;
    std::vector<std::string> m_m3u8Files;

    FuzzingM3u8FileParser() 
        : m_testInputsLocation("fuzzingToolHlsData/") {

        m_m3u8Files.push_back(m_testInputsLocation + "file2");
        m_m3u8Files.push_back(m_testInputsLocation + "file9");
        m_m3u8Files.push_back(m_testInputsLocation + "file6");
        m_m3u8Files.push_back(m_testInputsLocation + "file5");
        m_m3u8Files.push_back(m_testInputsLocation + "file4");
    }

    ~FuzzingM3u8FileParser() {}

    void testM3u8FileParser(const std::string& input) {

        porting::shared_ptr<crypt::DecryptionKey> decryptionKey;

        porting::vector<char> manifest(input.begin(), input.end());
        porting::auto_ptr<FileParserBase> fileParser = FileParserBase::factory("/", "test.m3u8", 0, 30000, ABR_SESSION_TYPE_PLAYBACK);
        fileParser->parseDocument(manifest, "test.m3u8", "");

        M3u8FileParser* m3u8FileParser = reinterpret_cast<M3u8FileParser*>(fileParser.get());

        unsigned long startSegment = 0xA, endSegment = 0x1A;
        m3u8FileParser->getSegmentRange(startSegment, endSegment, "Bitrate/1000000");
        UtcTimeInstant first, last;
        m3u8FileParser->getUtcSegmentRange(first, last, "Bitrate/1000000");

        porting::string manifestUri;
        porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0, 6, 6));
        ByteRangeUri uriDetails = m3u8FileParser->generateURI("/", Label::fromBitrate(1000000UL), segmentCount->getNextSegmentNumber(), decryptionKey, manifestUri);

        m3u8FileParser->reposition(uriDetails.getAbsoluteUri(), Label::fromBitrate(2000000UL), segmentCount);

        porting::vector<ExtMediaStreamData> streams;
        m3u8FileParser->populateStreamDetails(streams);

        porting::vector<ABR_SUBCHANNEL_DETAIL> subchannels = m3u8FileParser->getSubchannelDetails();

        m3u8FileParser->getTotalDuration("Bitrate/1000000");

        m3u8FileParser->adjustForDiscontinuities(Label::fromBitrate(1000000UL), Label::fromBitrate(2000000UL), segmentCount);

        DurationMs timeUntilSegment = -1;
        m3u8FileParser->getTimeUntilSegment("Bitrate/1000000", 10, timeUntilSegment);

        DurationMs timeBetween = -1;
        m3u8FileParser->getTimeBetweenSegments("Bitrate/1000000", 10, 11, timeBetween);

        porting::vector<DurationMs> chunksDurations;
        m3u8FileParser->getThreeTargetDurations("Bitrate/1000000", chunksDurations);

        m3u8FileParser->hasPlaylistBeenLoaded(Label::fromBitrate(1000000UL));

        m3u8FileParser->getAssetType();

        m3u8FileParser->getReviewBufferDepthInSegments("Bitrate/1000000");

        m3u8FileParser->mediaPlaylistIsIFrameOnly("Bitrate/1000000");
    }
};

class FuzzingTsSegmentParser : public ::testing::Test {
public:
    const std::string m_testInputsLocation;
    std::vector<std::string> m_TSsegments;

    FuzzingTsSegmentParser()
        : m_testInputsLocation("fuzzingToolHlsData/") {

        m_TSsegments.push_back(m_testInputsLocation + "file1");
        m_TSsegments.push_back(m_testInputsLocation + "file3");
        m_TSsegments.push_back(m_testInputsLocation + "file10");
        m_TSsegments.push_back(m_testInputsLocation + "file11");
        m_TSsegments.push_back(m_testInputsLocation + "file12");
        m_TSsegments.push_back(m_testInputsLocation + "file13");
        m_TSsegments.push_back(m_testInputsLocation + "file14");
        m_TSsegments.push_back(m_testInputsLocation + "file15");
    }

    ~FuzzingTsSegmentParser() {}

    void testTsSegmentParser(char* input, size_t length) {
        ABR_CIRCULAR_BUFFER_ENTRY cb;
        ::memset(&cb, 0, sizeof(cb));
        cb.p_buff = input;
        cb.buff_length = length;

        // create segmentCounter
        porting::shared_ptr<SegmentCount> segmentCounter;
        segmentCounter.reset(new SegmentCount(0, 5, 5));

        // create segmenter
        porting::shared_ptr<deliverer::unpaced::Segmenter> segmenter(new deliverer::unpaced::Segmenter(iso13818_1::PCR()));

        // create parser
        porting::shared_ptr<SegmentParserBase> parser(new TSSegmentParser(*segmenter));

        // create segment and chunk
        ByteRangeUri uriDetails(make_pair(Uri("test"),Uri("")));
        porting::shared_ptr<DownloadableSegment> downloadableSegment(
            new DownloadableSegment(segmentCounter, uriDetails, "", 0, "1000", 1000000, parser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO));

        porting::shared_ptr<Chunk> chunk(new Chunk(downloadableSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING, cb, NULL, 0, 1000000));

        // parse segment
        downloadableSegment->setSegmentDurationMs(3000, DownloadableSegment::GuesstimatedDuration);
        chunk->parseSegment();
        chunk->split();

        // get duration
        DurationMs resultantDuration = 0;
        downloadableSegment->getSegmentDurationMs(resultantDuration);

        // ingest segments
        deliverer::unpaced::TsSegment::LIST segments;
        segmenter->ingestSegments(chunk, chunk, segments);
    }
};

TEST_F(FuzzingM3u8FileParser, testAllFiles)
{
    for(size_t i = 0; i < m_m3u8Files.size(); ++i) {
        std::string filename = m_m3u8Files[i];
        std::cout << "Test M3u8 file parser with fuzzing tool's input " << filename << std::endl;

        std::ifstream f(filename.c_str(), std::ios::binary);
        ASSERT_TRUE(f.good());
        f >> std::noskipws;
        std::istream_iterator<char> it(f);
        std::istream_iterator<char> end;
        porting::string document;
        document.assign(it, end);
        ASSERT_FALSE(document.empty());

        testM3u8FileParser(document);
    }
}

TEST_F(FuzzingTsSegmentParser, testAllFiles)
{
    for(size_t i = 0; i < m_TSsegments.size(); ++i) {
        std::string filename = m_TSsegments[i];
        std::cout << "Test TS segment parser with fuzzing tool's input " << filename << std::endl;

        std::ifstream f(filename.c_str(), std::ios::binary);
        ASSERT_TRUE(f.good());
        f >> std::noskipws;
        std::istream_iterator<char> it(f);
        std::istream_iterator<char> end;
        porting::string document;
        document.assign(it, end);
        ASSERT_FALSE(document.empty());

        GuardedBuffer b(document.size());
        memcpy(b.get(), document.c_str(), document.size());

        testTsSegmentParser(reinterpret_cast<char*>(b.get()), b.length());
    }
}

