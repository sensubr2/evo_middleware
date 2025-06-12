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

#include "TsSegment.h"
#include "Segmenter.h"
#include "TSSegmentParser.h"
#include "DecryptionKey.h"
#include "DownloadableSegment.h"

using namespace abr;

bool testParseSegment(const porting::string& input, bool quiet) {
    bool res = true;

    ABR_CIRCULAR_BUFFER_ENTRY cb;
    ::memset(&cb, 0, sizeof(cb));
    cb.p_buff = const_cast<char*>(input.c_str());
    cb.buff_length = input.size();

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
    
    const ABR_CHUNK_INFO& chunkInfo = *chunk;
    const bool hasPat = (chunkInfo._pat != NULL);
    const bool hasPmt = (chunkInfo._pmt != NULL);
    const bool hasEcm = (chunkInfo._ecms != NULL);
    if(!quiet) {
        std::cout << "Segment has PAT " << hasPat << " PMT " << hasPmt << " ECM " << hasEcm << "\n";
    }
    res &= (hasPat && hasPmt);

    // get duration
    DurationMs resultantDuration = 0;
    downloadableSegment->getSegmentDurationMs(resultantDuration);
    res &= (resultantDuration != 0);

    // ingest segments
    deliverer::unpaced::TsSegment::LIST segments;
    bool ret = segmenter->ingestSegments(chunk, chunk, segments);
    res &= ret;

    // return something using the duration and ingest results
    // so that the compiler could not eliminate these calls.
    return res;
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

        porting::string segment;
        if (filename == porting::string("-")) {
            // read from stdin
            // don't skip the whitespace while reading
            std::cin >> std::noskipws;

            // use stream iterators to copy the stream to a string
            std::istream_iterator<char> it(std::cin);
            std::istream_iterator<char> end;
            segment.assign(it, end);
        } else {
            // read from file
            std::ifstream f(filename.c_str(), std::ios::binary);
            // don't skip the whitespace while reading
            f >> std::noskipws;

            // use stream iterators to copy the stream to a string
            std::istream_iterator<char> it(f);
            std::istream_iterator<char> end;
            segment.assign(it, end);
        }
        std::cout << "Segment loaded\n";
        if(!quiet) {
            AbrSetLogger(stdOutLogger);
        }
        if(testParseSegment(segment, quiet)) {
            std::cout << "Parse Ok\n";
        } else {
            std::cout << "Parse Failed\n";
        }
    }
    return 0;
}

