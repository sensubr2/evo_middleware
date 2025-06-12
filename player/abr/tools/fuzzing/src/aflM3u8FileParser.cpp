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

#include "FileParserBase.h"
#include "M3u8FileParser.h"

using namespace abr;
using namespace m3u8;

void testParseM3u8File(const porting::string& input) {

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

static abr::porting::mutex mutex;

void stdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(mutex);

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    static unsigned long startTime = abr::porting::getMillisecondCounter();
    static abr::porting::vector<const char*> logLevelLabels =
        abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    std::cout << "[" << (abr::porting::getMillisecondCounter() - startTime) << "] " << file << ":" << line << " " << logLevelLabels[level] << (ABR_LOG_PRIORITY_PRODUCTION == priority ? "-PROD" : "") << ":" << logEntry;
}

int main(int argc, const char *argv[]) {

    const bool quiet = (getenv("VERBOSE") == NULL);

    if(1 == argc) {
        std::cout << "Filename to parse needed" << std::endl;
        std::cout << "Set environment variable VERBOSE to turn on extra logging output" << std::endl;
        return 1;
    } else {
        // allowed arguments are:
        // 1. <filename>
        // filename can be - to read from stdin
        porting::string filename(argv[1]);

        porting::string document;
        if (filename == porting::string("-")) {
            // read from stdin
            // don't skip the whitespace while reading
            std::cin >> std::noskipws;

            // use stream iterators to copy the stream to a string
            std::istream_iterator<char> it(std::cin);
            std::istream_iterator<char> end;
            document.assign(it, end);
        } else {
            // read from file
            std::ifstream f(filename.c_str(), std::ios::binary);
            // don't skip the whitespace while reading
            f >> std::noskipws;

            // use stream iterators to copy the stream to a string
            std::istream_iterator<char> it(f);
            std::istream_iterator<char> end;
            document.assign(it, end);
        }
        std::cout << "Document loaded\n";
        if(!quiet) {
            AbrSetLogger(stdOutLogger);
        }
        testParseM3u8File(document);
    }
    return 0;
}

