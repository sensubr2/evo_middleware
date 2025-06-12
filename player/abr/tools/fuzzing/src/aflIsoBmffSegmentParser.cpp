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

#include "ChunkTsDemux.h"
#include "IsoBmffSegmentParser.h"

using namespace abr;

void testParseSegment(const porting::string& input) {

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
        std::cout << "Segment file name to parse needed" << std::endl;
        std::cout << "Set environment variable VERBOSE to turn on extra logging output" << std::endl;
        return 1;
    } else {
        // allowed arguments are:
        // 1. Segment file name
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
        testParseSegment(segment);
    }
    return 0;
}

