// Test class to run the ABR Library with limited bandwidth and check performance.

#ifdef WIN32
#include <Windows.h>
#endif
#include <memory>
#include "../src/inc/AbrCommon.h"
#include "../src/inc/SystemCounter.h"
#include "../src/inc/TSPacket.h"
#include "BitratePolicy.h"
#include "HttpTestControls.h"
#include <fstream>
#include <iostream>
#include <cstdlib>

/*
expected param list

URI of content
Bitrate restriction you wish to place (in Kbps)

*/

static ABR_CALLBACKS callbacks;
abr::porting::mutex _mutex;
std::ofstream _outputFile;
BitratePolicy *_bitratePolicy;
bool _assetTransferComplete = false;
bool _testComplete = false; ///< set to true to stop the Abr session
int lowestLogLevel = ABR_LOG_MESSAGE;

static const char *const levels[][5] = {
{ "Error"   , "Warning"   , "Milestone"   , "Message"   , "Trace" },
{ "Error-PROD", "Warning-PROD", "Milestone-PROD", "Message-PROD", "Trace-PROD" }
};

int lastChunk = -1;
void exposeStats(ABR_SESSION, const ABR_FEEDBACK_DETAIL *const feedback){
    if ( _outputFile.is_open()) {
        std::cout<<feedback->_downloadedChunkNo<<"\t"<<feedback->_bufferDuration << "\t" << feedback->_observedBitrate/1000 << "\t" << feedback->_downloadedChunkBitrate<< "\n";
        _outputFile << feedback->_downloadedChunkNo<< ","<< feedback->_bufferDuration << "," << feedback->_observedBitrate << "," << feedback->_downloadedChunkBitrate << "\n";
        _outputFile << std::flush;
    }
    _bitratePolicy->checkAssertions(feedback->_downloadedChunkBitrate, feedback->_bufferDuration);
}

int gAudioStreamId = -1;
int gVideoStreamId = -1;
int gSubtitleStreamId = -1;
abr::porting::string gPreferredLanguage = "eng";

#ifdef ABR_USE_STREAM_FLAGS
void handlePes(ABR_SESSION s, const ABR_PES* const pes, const unsigned int streamFlags) {
#else
void handlePes(ABR_SESSION s, const ABR_PES* const pes) {
#endif
    using namespace abr::porting;
    if (pes->_id == gVideoStreamId) {
        LOG_MESSAGE("Got Video stream data: " + lexical_cast<string>(pes->_pts));
    } else if(pes->_id == gAudioStreamId) {
        LOG_MESSAGE("Got Audio stream data: " + lexical_cast<string>(pes->_pts));
    } else if(pes->_id == gSubtitleStreamId) {
        LOG_MESSAGE("Got Subtitle stream data: " + lexical_cast<string>(pes->_pts));
    } else {
        LOG_MESSAGE("Got Unknown stream data");
    }
}

void handleRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    // index will be set to value of last stream in list for each of the content types
    int video_index = -1;
    int audio_index = -1;
    int text_index = -1;

    // index will be set to last stream that matches configured favourite language
    int audio_preferred_lang = -1;
    int text_preferred_lang = -1;

    LOG_MESSAGE("Selecting active streams: noOfStreams=" + abr::porting::lexical_cast<abr::porting::string>(noOfStreams));
        
    /* Select last A/V indexes from list of streams */
    /* When a stream has more than one audio or video TS then picking the last
       fakes making a real decision about what we want to use
     */
    for (int i = 0; i < noOfStreams; i++){

        if(streams[i]._fullCodecName != NULL && streams[i]._fullCodecName[0] != '\0') {
            LOG_MESSAGE("Stream number " + abr::porting::lexical_cast<abr::porting::string>(streams[i]._id) + " uses codec " + streams[i]._fullCodecName);
        }
        abr::porting::string language;
        if(streams[i]._lang[0] != '\0') {
            language = streams[i]._lang;
        }
        if(streams[i]._extendedLang != NULL && streams[i]._extendedLang[0] != '\0') {
            language = streams[i]._extendedLang;
        }
        bool isPreferredLanguage = false;
        if(!language.empty()) {
            isPreferredLanguage = (language == gPreferredLanguage);
            LOG_MESSAGE("Stream number " + abr::porting::lexical_cast<abr::porting::string>(streams[i]._id) + " uses language " + language
                + (isPreferredLanguage ? " PREFERRED" : ""));
        }
        if (streams[i]._type == ABR_STREAM_VIDEO) {
            video_index = i;
        } else if (streams[i]._type == ABR_STREAM_AUDIO) {
            audio_index = i;
            if(isPreferredLanguage) {
                if(audio_preferred_lang == -1) {
                    audio_preferred_lang = i;
                } else {
                    // replace preferred internal stream with preferred external stream if there is an internal and external stream in the same language
                    if(streams[audio_preferred_lang]._id < 8192) {
                        audio_preferred_lang = i;
                    }
                }
            }
        } else if (streams[i]._type == ABR_STREAM_SUBTITLE) {
            text_index = i;
            if(isPreferredLanguage && text_preferred_lang == -1) {
                text_preferred_lang = i;
            }
        }
        if(streams[i]._isSelected) {
            LOG_MESSAGE("Stream number " + abr::porting::lexical_cast<abr::porting::string>(streams[i]._id) + " defaults to selected, ignoring");
            streams[i]._isSelected = IGNORE_STREAM;
        }
    }

    // override choice of last stream with preferred stream based on language
    if(audio_preferred_lang > -1) {
        audio_index = audio_preferred_lang;
    }
    if(text_preferred_lang > -1) {
        text_index = text_preferred_lang;
    }

    if (audio_index > -1) {
        streams[audio_index]._isSelected = USE_STREAM;
        gAudioStreamId = streams[audio_index]._id;
    }
    if (video_index > -1) {
        streams[video_index]._isSelected = USE_STREAM;
        gVideoStreamId = streams[video_index]._id;
    }
    if (text_index > -1) {
        streams[text_index]._isSelected = USE_STREAM;
        gSubtitleStreamId = streams[text_index]._id;
    }
}

void catchEndTransfer(ABR_SESSION s) {
    abr::porting::mutex::scoped_lock l(_mutex);
    _assetTransferComplete = true;
}

void catchEndData(ABR_SESSION s) {
    abr::porting::mutex::scoped_lock l(_mutex);
    if(_assetTransferComplete) {
        _testComplete = true;
    }
}

// implement EndTest::start() here to access global variables easily
void EndTest::start() {
    LOG_MILESTONE("Ending test");
    abr::porting::mutex::scoped_lock l(_mutex);
    _testComplete = true;
}

void dataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
    if (chunkInfo->_pmt) {
        const iso13818_1::TSPacket pmt(chunkInfo->_pmt);
        unsigned short size;
        unsigned char *section = pmt.getSectionData(size);
        if (!section) {
            printf("No section found in PMT.");
        } else if (*section != iso13818_1::PMT_TABLE_ID) {
            printf("PMT table id not expected value.");
        } else {
            printf("Program ID = %lu\n",
                (unsigned long)(unsigned short)section[3] << 8 | section[4]);
            printf("PMT length is %lu\n", (unsigned long)chunkInfo->_pmtLength);
        }
    } else {
        printf("No PMT in this chunk.");
    }
    if(chunkInfo->_ecmCount > 0) {
        printf("There are %lu ECM packets:\n", chunkInfo->_ecmCount);
        for(unsigned long x=0;x<chunkInfo->_ecmCount;++x) {
            printf("ECM %lu length is %lu\n", x, chunkInfo->_ecmLengths[x]);
        }
    }
    ::AbrStart(s);
}

ABR_PTS_90_KHZ ptsCounter = ABR_PTS_90_KHZ_UNDEFINED;
std::auto_ptr<AbsoluteTimeValue> lastTime;

ABR_PTS_90_KHZ getLastDisplayedPts(ABR_SESSION s) {

    abr::SystemCounter sc(0);
    AbsoluteTimeValue now = sc.get();
    if(lastTime.get()) {
        if(ptsCounter != ABR_PTS_90_KHZ_UNDEFINED) {
            ptsCounter += (now - *lastTime) * 90;
        }
        *lastTime = now;
    } else {
        lastTime.reset(new AbsoluteTimeValue(now));
    }
    return ptsCounter;
}

#ifdef WIN32
#define FOREGROUND_YELLOW  (FOREGROUND_RED | FOREGROUND_GREEN) 
#define FOREGROUND_MAGENTA (FOREGROUND_RED | FOREGROUND_BLUE)
#define FOREGROUND_CYAN    (FOREGROUND_GREEN | FOREGROUND_BLUE)
#define FOREGROUND_WHITE   (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)
#else
enum {
    FOREGROUND_RED = 31,
    FOREGROUND_GREEN = 32,
    FOREGROUND_YELLOW = 33,
    FOREGROUND_BLUE = 34,
    FOREGROUND_MAGENTA = 35,
    FOREGROUND_CYAN = 36,
    FOREGROUND_WHITE = 37,
    FOREGROUND_INTENSITY = 128
};
#endif

struct ColorOutput
{
    ColorOutput(int color)
    {
#ifdef WIN32
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
#else
        if (color & FOREGROUND_INTENSITY) {
            std::cout << "\033[1;" << (color & ~FOREGROUND_INTENSITY) << "m";
        } else {
            std::cout << "\033[0;" << color << "m";
        }
#endif
    }
    ~ColorOutput() {
#ifdef WIN32
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), FOREGROUND_WHITE | FOREGROUND_INTENSITY);
#else
        std::cout << "\033[0m";
#endif
    }
};

int getLogColor(int logLevel) {
    int color = 0;
    switch (logLevel) {
        case ABR_LOG_ERROR:
            color = FOREGROUND_RED | FOREGROUND_INTENSITY; break;
        case ABR_LOG_WARNING:
            color = FOREGROUND_YELLOW | FOREGROUND_INTENSITY; break; // Yellow
        case ABR_LOG_MILESTONE:
            color = FOREGROUND_GREEN | FOREGROUND_INTENSITY; break; // Green
        case ABR_LOG_MESSAGE:
            color = FOREGROUND_WHITE | FOREGROUND_INTENSITY; break; // White
        case ABR_LOG_TRACE:
            color = FOREGROUND_WHITE; break; // Grey
    }
    return color;
}

void consoleOutput(const char *file, const int line, const int logLevel, const char *entry) {

    // If you mix your paints they all go brown.
    static abr::porting::mutex m;
    abr::porting::mutex::scoped_lock l(m);

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    static abr::SystemCounter sc(0);
    static AbsoluteTimeValue startTime = sc.get();
    if (level <= lowestLogLevel || ABR_LOG_PRIORITY_PRODUCTION == priority) {
        ColorOutput color(getLogColor(level));
        printf("[%llu] %s: %s", static_cast<unsigned long long>(sc.get() - startTime), levels[priority][level], entry);
    }
}

void createPolicyEntry(
    const char *const entryStr,
    abr::porting::shared_ptr<PlaybackAssertion> &assertEntry,
    abr::porting::shared_ptr<BitrateEntry> &bitrateEntry) {
    abr::porting::string s(entryStr);
    abr::porting::vector<abr::porting::string> entries;

    size_t idx = 0;

    while (idx != abr::porting::string::npos) {
        size_t pos = s.find(":", idx);

        if (pos != abr::porting::string::npos) {
            entries.push_back(s.substr(idx, pos - idx));
            // Skip the colon.
            idx = pos + 1;
        } else {
            entries.push_back(s.substr(idx));
            idx = pos;
        }
    }

    int timeout = 0;

    if (entries.size() == 3) {
        timeout = atoi(entries[2].c_str());
    }

    if (entries[0] == "none") {
            bitrateEntry.reset(new ConstantBitrate(timeout, -1));
    } else if (entries[0] == "cbr") {
        if (entries.size() >= 2) {
            // Constant bitrate entry.
            bitrateEntry.reset(new ConstantBitrate(timeout, atoi(entries[1].c_str())));
        }
    } else if (entries[0] == "adj") {
        if (timeout <= 0) {
            std::cerr << "Timeout required for policy 'adj'." << std::endl;
        }

        if (entries.size() >= 2) {
            const abr::porting::string startVal = entries[1].substr(0, entries[1].find(","));
            const abr::porting::string endVal = entries[1].substr(entries[1].find(",") + 1);
            bitrateEntry.reset(new AdjustBitrate(timeout, atoi(startVal.c_str()), atoi(endVal.c_str())));
        }
    } else if (entries[0] == "no0") {
        assertEntry.reset(new AssertBufferNotEmpty());
    } else if (entries[0] == "lim") {
        if (entries.size() >= 2) {
            assertEntry.reset(new AssertBitrateBelowLimit(atoi(entries[1].c_str())));
        }
    } else if (entries[0] == "low") {
        if (entries.size() >= 2) {
            assertEntry.reset(new AssertBitrateLowerThreshold(atoi(entries[1].c_str())));
        }
    } else if (entries[0] == "end") {
        bitrateEntry.reset(new EndTest());
    }
}

int main(int argc, char *argv[]){

    abr::SystemCounter sc(0);
    _brLimit = 0;
    TestEnableHttpThrottling(ABR_TEST_HTTP_THROTTLING_ENABLED);
    if (argc >= 4) {
        const char* uri(argv[1]);
        std::string s(argv[2]);
        s += ".csv";

        BitratePolicy bitratePolicy;
        _bitratePolicy = &bitratePolicy;
        for (int count = 3; count < argc; ++count) {
            abr::porting::shared_ptr<PlaybackAssertion> assertEntry;
            abr::porting::shared_ptr<BitrateEntry> bitrateEntry;

            createPolicyEntry(argv[count], assertEntry, bitrateEntry);

            if (!assertEntry.get() && !bitrateEntry.get()) {
                std::cerr << "Could not interpret bitrate/assertion parameter " << argv[count] << std::endl;
                exit(1);
            }

            if (assertEntry.get()) {
                bitratePolicy.add(assertEntry);
            } else {
                if (bitrateEntry->getTimeoutMs() == 0 && count < argc - 1) {
                    std::cerr << "Policy at parameter " << count << " is not the last policy, but has no timeout." << std::endl;
                    exit(2);
                }
                bitratePolicy.add(bitrateEntry);
            }
        }
        _outputFile.open(s.c_str());
        if(_outputFile.is_open()){
            _outputFile << "chunkNo,bufferLevel,BR Observed(bps),Subchannel\n";
        }

        if (uri != 0) {
            ::AbrSetLogger(&consoleOutput);
            ::memset(&callbacks, 0, sizeof(callbacks));
            callbacks._handleStatistics = &exposeStats;
            callbacks._getLastDisplayPts = &getLastDisplayedPts;
            callbacks._network._endOfAssetDownload = &catchEndTransfer;
            callbacks._endOfContent = &catchEndData;
            callbacks._handleStreamingReady = &dataIsReady;

            // support external audio streams
            callbacks._demux._handleAllPes = handlePes;
            callbacks._refreshStreams= handleRefreshStreams;

            ABR_SESSION_CONFIG conf;
            memset(&conf, 0, sizeof(conf));
            conf._afterChangeTuneTimeMs = 0;
            conf._ptsBurstAdaptationMs = 0;
            conf._delayStartMs = 400;
            conf._reviewBufferExpirationNoticeMs = 15000;
            conf._maximumMemoryPoolSize = 17999872;  //divisible by 16 & 188

            conf._strategyType = ABR_STRATEGY_SELFISH;
            
            // PANDA - disabled by default, uncomment to enable
            //conf._strategyType = ABR_STRATEGY_COOPERATIVE;

            const int seekPosition = 0;
            ABR_SESSION session = ::AbrCreateSession(callbacks, conf);
            abr::porting::sleep(1000);
            bitratePolicy.apply(sc.get());

            if(session != 0) {
                ::AbrSetSourceURI(session, uri, seekPosition, ABR_POSITION_START_POINT);
                
                bool stopTest = false;
                while (!stopTest) {
                    abr::porting::sleep(1000);
                    bitratePolicy.apply(sc.get());
                    {
                        abr::porting::mutex::scoped_lock l(_mutex);
                        stopTest = _testComplete;
                    }
                }
                
                ::AbrStop(session, ABR_STOP_FULLY);
                ::AbrDestroySession(session);

            }
        }
        _outputFile.close();

    } else {
        std::cerr
            << "Amazing bandwidth policy tester.\n"
               "\n"
               "Parameter format: [url] [csv_output_file] [bw_policy1] {[bw_policy_2]....}\n"
               "\n"
               "Each bandwidth policy takes the following form:\n"
               "\n"
               "  policy_name:policy_params:timeout_ms\n"
               "\n"
               "The timeout in milliseconds is optional for time independant policies that are\n"
               "the last policy.\n"
               "\n"
               "Here's a list of policy names and their associated parameter formats:"
               "\n"
               "  Policy |   Policy\n"
               "   name  | Parameters                | Example      | Description\n"
               "  -------+---------------------------+--------------+--------------------------\n"
               "    none | None                      | none::       | No limit\n"
               "    cbr  | Bitrate                   | cbr:1000     | Constant bitrate period\n"
               "    adj  | Start bitrate,end bitrate | adj:500,1000 | Bitrate climbs or falls\n"
               "         |                           |              | between two values\n"
               "    no0  | N/A                       | no0          | Abort if buffer level\n"
               "         |                           |              | drops to 0.\n"
               "    lim  | Bitrate                   | lim:2000     | Abort if the bitrate\n"
               "         |                           |              | selected exceeds a limit.\n"
               "    low  | Bitrate                   | low:1000     | Once the bitrate has \n"
               "         |                           |              | exceeded the given value,\n"
               "         |                           |              | assert if it drops back.\n"
               "    end  | N/A                       | end          | Stops the test\n"
               "\n"
               "Full Example:\n"
               "  BRLimiterTestTool http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/backtothefuture/backtothefuture.m3u8 resultList cbr:1200:30000 adj:1200,1700:20000 cbr:1700:30000 end\n";


    }


    return 0;
}
