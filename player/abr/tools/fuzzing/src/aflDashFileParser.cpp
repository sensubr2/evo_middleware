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

#include "DashFileParser.h"
#include "DeliveryClock.h"

using namespace abr;
using namespace m3u8;

void testParseMpdFile(const porting::string& input) {

    porting::auto_ptr<dash::DashFileParser> parser(new dash::DashFileParser("/", "test.mpd", MANIFEST_DASH, 0, 0, ABR_SESSION_TYPE_PLAYBACK));
    porting::vector<char> inputV(input.begin(), input.end());
    parser->parseDocument(inputV, "test.mpd", "1000");
    parser->isValid();
    
    struct Catcher : public ConsumerStatusCallback {
        virtual void handleStatusNotification(const ABR_STATUS status) {
            m_last = status;
        }
        virtual void handleStatistics(ABR_FEEDBACK_DETAIL &feedback) {
        }
        virtual int checkUrlProximity(const char *url, int *localThreshold) {
            return 0;
        }
        virtual ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(const int oldProximity, const int newProximity) {
            return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
        }
        ABR_STATUS m_last;
        Catcher() : m_last(ABR_STATUS_NOT_A_PROBLEM) {
        }
        virtual void selectionStateChangeNotification(SelectionState oldState, SelectionState newState) {}
    } myCatcher;


    porting::string label("800");
    DurationMs livePoint = 0;
    SystemCounter systemCounter(0);
    deliverer::DeliveryClock deliveryClock(systemCounter);
    BandwidthPolicy bandwidthPolicy(systemCounter, deliveryClock, ABR_SESSION_CONFIG(), myCatcher);
    parser->getLivePosition(label, livePoint, bandwidthPolicy);

    unsigned long start = 0;
    unsigned long end = 0;
    parser->getSegmentRange(start, end, label);
    porting::shared_ptr<abr::crypt::DecryptionKey> decryptionKey;
    porting::string manifestUri;
    parser->generateURI("http://test", label, start, decryptionKey, manifestUri);

    parser->getContentProtectionKeyIds(label);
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
        testParseMpdFile(document);
    }
    return 0;
}

