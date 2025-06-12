// Tester.cpp : Defines the entry point for the console application.

#include "filters.h"
#include "modes.h"
#include "aes.h"

#include "AbrCommon.h"
#include "SystemCounter.h"
#include "ThreadObject.h"
#include "TSPacket.h"
#include "AbrDeliverProxySingleton.h"
#include "AbrReceiveProxySingleton.h"
#include "AlignmentChecker.h"
#include "DecryptionKeyRetriever.h"
#include "DeliveryVerifier.h"
#include "udpsender.h"
#include "StreamPcrDrivenPts.h"
#include "SystemClockDrivenPts.h"

#include "ID3TagParser.h"
#include "InitializationVector.h"

#include "LogFilenames.h" // checks filenames against auto-generated lists

#ifdef TESTER_ENABLE_WEB_INTERFACE
#include "WebInterface.h"
#endif

#ifdef WIN32
#include "Windows.h"
#else
#include <sys/stat.h>
#include <strings.h>
#include <iostream> // For making pretty colours.
#include <cstdlib>

#define _strnicmp strncasecmp
#endif

#include <cerrno>
#include <memory>
#include <string>
#include <fstream>
#include <csignal>

extern void ss_flushContent();
extern void ss_turnToTS(const ABR_PES *const pes, FILE* dumpFile, int videoId, int audioId, UDP_SENDER_INFO udpSocket);
extern void ss_updateRendering(ABR_RENDER_TYPE renderType);

FILE* _dumpFile = 0;
UDP_SENDER_INFO _udpSocket = 0;
int _chunkCount = 0;
abr::porting::condition _condition;
abr::porting::mutex _mutex;
bool _assetTransferComplete = false;

//These values can be set in tester.ini
std::string uri;
std::string dump("dump.ts");
int lowestLogLevel = ABR_LOG_TRACE;
int lowestLogLevel_Host = lowestLogLevel;
int lowestLogLevel_Http = lowestLogLevel;
int seekPosition = ABR_SEEK_LIVE;
int _stopChunkCount = 0;
int _firstChunkAfterChangeTime = 0;
short ptsBurstAdaptationMs = 0;
std::string testAction = "";
ABR_SESSION_TYPE sessionType = ABR_SESSION_TYPE_PLAYBACK;
std::string mpdDownloadFile("c:\\temp\\local.mpd");
std::string contentDownloadLocation("c:\\temp");
int _handleProximityChange = 0;
unsigned int preProcessType = 0;
std::vector<byte> decryptKey;
unsigned int memoryPoolSize = 8999936;  //divisible by 16 & 188
ABR_PROTOCOL_TYPE AbrLibSelection = ABR_PROTOCOL_TYPE_NDS;
int livePointGuard = 0;
bool panda_enabled = false;
unsigned int panda_probeBandwidth = 700000;
double panda_probeConvergenceRate = 0.7;
double panda_bufferConvergenceRate = 0.3;
double panda_upshiftSafetyMargin = 0.1;
double panda_smoothingConvergenceRate = 0.4;
unsigned int panda_targetBufferLevel = 30000;
bool simulateBulkLocalisation = false;
bool decryptionCalculatesReferencePTS = true;
unsigned int decryptionMinimumDelay = 0;

int audioStreamId = -1;
int videoStreamId = -1;
int f_subtitleStreamId = -1;

abr::porting::string preferredLanguage;

// static number for writing callback debug files in sequence
static int callbackCount = 0;

extern abr::porting::int64_t g_firstDisplayPts;

static const char *const levels[] = {
    "Error", "Warning", "Milestone", "Message", "Trace", "Unknown"
};

// lock access to printf/std::cout to avoid races
abr::porting::mutex stdout_mutex;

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

void exposeStats(ABR_SESSION, const ABR_FEEDBACK_DETAIL *const feedback) {

#ifdef TESTER_SHOW_BUFFER_STATS
    abr::porting::mutex::scoped_lock l(stdout_mutex);
    ColorOutput color(FOREGROUND_CYAN | FOREGROUND_INTENSITY);
    ::printf("acquiredByteCount - Bytes:%lu \n", feedback->_acquiredByteCount);
    ::printf("initialBufferingAmountMs - Milis:%lu \n", feedback->_initialBufferingAmountMs);
    ::printf("BufferStats - bufBytes:%lu bufMs:%lums\n", feedback->_bufferLevelBytes, feedback->_bufferDuration);
    if ((feedback->_downloadedChunkSize != 0) && (feedback->_observedBitrate != 0)) {
       ::printf("Recent Chunk stats - chunkNo:%lu size:%lubytes DL-BR:%lu\n", feedback->_downloadedChunkNo, feedback->_downloadedChunkSize, feedback->_observedBitrate);
    }
    if ((feedback->_decoderChunkSize != 0) && (feedback->_decoderChunkBitrate != 0)) {
        ::printf("Decoders Chunk stats - chunkNo:%lu size:%lubytes subchan-BR:%lu\n", feedback->_decoderChunkNo, feedback->_decoderChunkSize, feedback->_decoderChunkBitrate);
    }
#endif
}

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
    abr::porting::mutex::scoped_lock l(stdout_mutex);
    unsigned long t = abr::porting::getMillisecondCounter();
    static unsigned long startTime = t;

    const bool isHostFilename = isHostFile(file);
    const bool isHTTPFilename = isHTTPFile(file);
    
    const char* const type = isHostFilename ? "(Host)" : (isHTTPFilename ? "(Http)" : "");
    const int& allowedLogLevel =  isHostFilename ? lowestLogLevel_Host : (isHTTPFilename ? lowestLogLevel_Http : lowestLogLevel);
    if (logLevel <= allowedLogLevel) {
        const int messageColor = getLogColor(logLevel);
        const int headerColor = isHostFilename ? (FOREGROUND_CYAN | FOREGROUND_INTENSITY) : 
            (isHTTPFilename ? (FOREGROUND_MAGENTA | FOREGROUND_INTENSITY) : messageColor);
        // line header can be in a separate color
        {
            ColorOutput color(headerColor);
            printf("[%lu] %s%s: (%s:%d) ", t - startTime, levels[logLevel], type, file, line);
        }
        ColorOutput color(messageColor);
        printf("%s", entry);
    }
    FILE *const fh = fopen("tester.log", "a");
    if(fh != NULL) {
        fprintf(fh, "[%lu] %s%s: (%s:%d) %s", t - startTime, levels[logLevel], type, file, line, entry);
        fclose(fh);
    }
}

void catchEndChunk(ABR_SESSION s) {
    abr::porting::mutex::scoped_lock l(_mutex);
    if (++_chunkCount == _stopChunkCount) {
        _condition.notify_one();
    }
}

void catchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
    LOG_MESSAGE("Handling start of asset download.");

    switch (static_cast<ABR_ASSET_TYPE>(assetInfo->_assetType)) {
        case ABR_ASSET_TYPE_LIVE:
            LOG_MESSAGE("Asset is reported as a live asset with review buffer depth of " + abr::porting::lexical_cast<abr::porting::string>(assetInfo->_assetDurationMs) + "ms.");
            break;
        case ABR_ASSET_TYPE_VOD:
            LOG_MESSAGE("Asset is reported as a VOD asset with duration of " + abr::porting::lexical_cast<abr::porting::string>(assetInfo->_assetDurationMs) + "ms.");
            break;
        case ABR_ASSET_TYPE_GROWING_VOD:
            LOG_MESSAGE("Asset is reported as a growing VOD asset with duration of " + abr::porting::lexical_cast<abr::porting::string>(assetInfo->_assetDurationMs) + "ms.");
            break;
    }
}

void catchEndTransfer(ABR_SESSION s) {
    abr::porting::mutex::scoped_lock l(_mutex);
    _assetTransferComplete = true;
}

void catchStartData(ABR_SESSION s) {
    LOG_MESSAGE("Handling start of data");
}

void catchEndData(ABR_SESSION s) {
    LOG_MESSAGE("Handling end of data");
    abr::porting::mutex::scoped_lock l(_mutex);
    if (_assetTransferComplete) {
        _condition.notify_one();
    }
}

RETRIEVAL_ERROR_ACTION handleIndexRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {

    RETRIEVAL_ERROR_ACTION action;

    switch (abrStatus) {
        case ABR_STATUS_DOWNLOAD_COMPLETE :
            action = ABR_DONT_RETRY;
            break;
        case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT :
            action = ABR_DONT_RETRY;
            break;
        default :
            action = ABR_RETRY;
            break;
    }

    return action;
}

RETRIEVAL_ERROR_ACTION handleContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action = ABR_DONT_RETRY;

    // If its a download session keep retrying
    if (sessionType == ABR_SESSION_TYPE_DOWNLOAD) {
        action = ABR_RETRY;
    }

    return action;
}

void catchStatusNotification(ABR_SESSION s, ABR_STATUS status) {
    abr::porting::mutex::scoped_lock l(_mutex);
    bool exit = false;
    switch(status) {
        case ABR_STATUS_BANDWIDTH_OK:
            LOG_MESSAGE("Message: the bandwidth is OK");
            break;
        case ABR_STATUS_BANDWIDTH_TOO_LOW:
            LOG_WARNING("Warning: the bandwidth is too low");
            break;
        case ABR_STATUS_BUFFER_HAS_DATA:
            LOG_MESSAGE("Good news: there is data in the buffer");
            break;
        case ABR_STATUS_BUFFER_IS_EMPTY:
            LOG_WARNING("Bad news: the buffer is empty");
            break;
        case ABR_STATUS_MALFORMED_URI:
            exit = true;
            LOG_ERROR("the URI provided is unusable");
            break;
        case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:
            exit = true;
            LOG_ERROR("a connection to the server specified cannot be made");
            break;
        case ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT:
            exit = true;
            LOG_WARNING("Warning: a timeout occured whilst tuning to the channel");
            break;
        case ABR_STATUS_POINTER_NOT_FOUND:
            //exit = true;
            LOG_WARNING("Warning: the channel specified does not exist on that server");
            break;
        case ABR_STATUS_CONTENT_NOT_DECRYPTED:
            exit = true;
            LOG_ERROR("Warning: content not decrypted");
            break;
        case ABR_STATUS_BANDWIDTH_STARVATION:
            LOG_ERROR("Warning: Insufficient bandwidth to play content");
            break;
        case ABR_STATUS_NOT_A_PROBLEM:
            LOG_LOW("Message: Everything is going to be okay!");
            break;
        case ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE:
            LOG_ERROR("Warning: No suitable bitrates available.");
            break;
        case ABR_STATUS_POINTER_FILE_CORRUPT:
            LOG_ERROR("Warning: Pointer file corrupt.");
            break;

        case ABR_STATUS_DOWNLOAD_COMPLETE:
            exit = true;
            LOG_MILESTONE("ABR_STATUS_DOWNLOAD_COMPLETE");
            break;

        case ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST:
            exit = true;
             LOG_ERROR("ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST");
            break;

        case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:
            exit = true;
            LOG_ERROR("ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT");
            break;

        case ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY:
            LOG_MESSAGE("Download needs more free memory to complete");
            break;

        case ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA:
            LOG_MESSAGE("Waiting for buffer space");
            break;

#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
        case ABR_STATUS_SMOOTHSTREAM_STATE_HEARTBEAT:
            LOG_LOW("ABR_STATUS_SMOOTHSTREAM_STATE_HEARTBEAT");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_TUNING:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_TUNING");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_MEDIA_ENDED:
            exit = true;
            LOG_MILESTONE("ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_MEDIA_ENDED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_DETUNED:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_DETUNED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_STREAMING:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_STREAMING");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_RENDERING:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_RENDERING");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_UNDERRUN:
            LOG_WARNING("ABR_STATUS_SMOOTHSTREAM_STATE_UNDERRUN");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_REBUFFER:
            LOG_WARNING("ABR_STATUS_SMOOTHSTREAM_STATE_REBUFFER");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_START_END_TIME:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_START_END_TIME");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_DRM_STATE_CHANGED:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_DRM_STATE_CHANGED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_BITRATE_CHANGED:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_BITRATE_CHANGED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_DECODER_ERROR:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_DECODER_ERROR");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_CONNECT_HTTP_INVALID:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_CONNECT_HTTP_INVALID");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_NEXT_CHUNK_HTTP_INVALID:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_NEXT_CHUNK_HTTP_INVALID");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_HTTP_INVALID:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_HTTP_INVALID");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_ERROR:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_ERROR");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_AT_WINDOW_EDGE:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_AT_WINDOW_EDGE");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_END_OF_LIVE:
            LOG_MESSAGE("ABR_STATUS_SMOOTHSTREAM_STATE_END_OF_LIVE");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_OUTSIDE_WINDOW_EDGE:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_OUTSIDE_WINDOW_EDGE");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_SEGMENT_MANIFEST_ERROR:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_SEGMENT_MANIFEST_ERROR");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_DRM_INIT_ERROR:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_DRM_INIT_ERROR");
            break;

        case  ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_UNKNOWN:
            LOG_ERROR(" ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_UNKNOWN");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_ALLOCATION_FAILURE:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_ALLOCATION_FAILURE");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_SHARED_RECEIVERS:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_SHARED_RECEIVERS");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_PARSE_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_PARSE_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_VERSION_UNSUPPORTED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_VERSION_UNSUPPORTED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_INVALID:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_INVALID");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_HTTP_INVALID_RESULT:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_HTTP_INVALID_RESULT");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_ALREADY_CLOSED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_ALREADY_CLOSED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_READ_ERROR:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_READ_ERROR");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_OPEN_FAILED:
            exit = true;
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_OPEN_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_CONNECT_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_CONNECT_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_SEND_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_SEND_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_PARSE_RESPONSE_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_PARSE_RESPONSE_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_INVALID_RESULT:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_INVALID_RESULT");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_TOO_MANY_REDIRECT:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_TOO_MANY_REDIRECT");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_NOT_ALLOWED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_NOT_ALLOWED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_CREATE_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_CREATE_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_CONNECT_HTTP_INVALID_RESULT:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_CONNECT_HTTP_INVALID_RESULT");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_NEXT_HTTP_INVALID_RESULT:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_NEXT_HTTP_INVALID_RESULT");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_HDR_PARSE_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_HDR_PARSE_FAILED");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_INVALID_DATA:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_INVALID_DATA");
            break;

        case ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_DRM_INIT_FAILED:
            LOG_ERROR("ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_DRM_INIT_FAILED");
            break;
#endif //HOME_NETWORK_MS_SMOOTH_STREAMING
        default:
            LOG_WARNING("Warning: Status " +
                abr::porting::lexical_cast<abr::porting::string>(static_cast<int>(status)) +
                " caught but not handled.");
            break;
    }
    if (exit) {
        _condition.notify_one();
    }

}

/**
 * Takes a buffer and XORs every byte to simulate bulk localisation
 * This function is reversable, calling it twice on the same buffer will return to the original state
 * @param dataBuffer Buffer to process
 * @param dataLength Length of buffer
 */
void localiseBuffer(unsigned char *const dataBuffer, const unsigned long dataLength) {
    for(unsigned char *pos = dataBuffer; pos != dataBuffer + dataLength; ++pos) {
        *pos ^= 0x63;
    }
}

void dumpTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
    if(tsLength % 188 != 0) {
        LOG_ERROR("NonTS length: " + abr::porting::lexical_cast<abr::porting::string>(tsLength));
    }
    if(simulateBulkLocalisation) {
        localiseBuffer(reinterpret_cast<unsigned char*>(const_cast<char *>(ts)), tsLength);
    }
    ::fwrite(ts, 1, tsLength, _dumpFile);
}

void streamTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
    if(tsLength % 188 != 0) {
        LOG_ERROR("NonTS length: " + abr::porting::lexical_cast<abr::porting::string>(tsLength));
    }
    if(simulateBulkLocalisation) {
        localiseBuffer(reinterpret_cast<unsigned char*>(const_cast<char *>(ts)), tsLength);
    }
    dumpTSOverSocket(_udpSocket, ts, tsLength);
}

void dataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
    if (chunkInfo->_pmt) {
        const iso13818_1::TSPacket pmt(chunkInfo->_pmt);
        unsigned short size;
        unsigned char *section = pmt.getSectionData(size);
        if (!section) {
            LOG_WARNING("No section found in PMT.");
        } else if (*section != iso13818_1::PMT_TABLE_ID) {
            LOG_WARNING("PMT table id not expected value.");
        } else {
            LOG_MESSAGE("Program ID = " +
                abr::porting::lexical_cast<abr::porting::string>((unsigned short)section[3] << 8 | section[4]));
            LOG_MESSAGE("PMT length is " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_pmtLength));
        }
    } else {
        LOG_WARNING("No PMT in this chunk.");
    }
    if (chunkInfo->_ecmCount > 0) {
        LOG_MESSAGE("There are " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_ecmCount) + " ECM packets:");
        for (unsigned long x=0;x<chunkInfo->_ecmCount;++x) {
            LOG_MESSAGE("ECM " + abr::porting::lexical_cast<abr::porting::string>(x) +
                " length is " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_ecmLengths[x]));
        }
    }

    if (AbrLibSelection != ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING)
    {
        ::AbrStart(s);
    }
}

/**
 * Download callback to test the locality of a given asset
 * @param[in] session handle to the current abr session
 * @param[in] url The url of the asset in question
 * @param[out] localThreshold a value indicating the locality of the asset
 * @return A value indicating the local threshold
 */
int checkUrlProximity(ABR_SESSION session, const char *url, int *localThreshold) {

    // Set the local threshold as zero
    *localThreshold = 0;

    //Initialise the return value to local
    int result = 0;

    //If it starts with http it's remote
    std::string strURL(url);
    if (strURL.substr(0, 4) == "http") {
        result = 1;
    }

    return result;
}

void AbrRefreshSubchannels(ABR_SESSION s, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {

    for(int counter = 0; counter < noOfSubchans; ++counter) {
        LOG_MESSAGE("bitrate " + abr::porting::lexical_cast<abr::porting::string>(subchannels[counter]._bitrate) + " is a subchannel option.");
    }

    int threshold = 1;
    if(sessionType == ABR_SESSION_TYPE_PLAYBACK && checkUrlProximity(s, uri.c_str(), &threshold) == 0) {
        for (int counter = 0; counter < noOfSubchans; counter++) {
            subchannels[counter]._canBeSelected = 3;
        }
    }else {
        // is a remote playback session
        if (testAction == "highestBitrateOnly") {
            unsigned int highestBR = 0;
            for (int counter = 0; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate > highestBR) {
                    highestBR = subchannels[counter]._bitrate;
                }
            }
            for (int counter = 0; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate != highestBR) {
                    subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                }
            }
        } else if (testAction == "lowestBitrateOnly") {
            unsigned int lowestBR = subchannels[0]._bitrate;
            for (int counter = 1; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate < lowestBR) {
                    lowestBR = subchannels[counter]._bitrate;
                }
            }
            for (int counter = 0; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate != lowestBR) {
                    subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                }
            }
        } else if (testAction.find("onlyBitrates") != std::string::npos) {
            std::string temp = testAction.substr(testAction.find(" "));
            unsigned int edgeCase = atoi(temp.c_str());
            if (testAction.find("Above") != std::string::npos) {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._bitrate <= edgeCase) {
                        subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                    }
                }
            } else {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._bitrate >= edgeCase) {
                        subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                    }
                }
            }
        } else if (testAction.find("Resolution") != std::string::npos) {
            int startOfHor = testAction.find("H")+1;
            int startOfVer = testAction.find("V")+1;
            std::string horResBoundaryS = testAction.substr(startOfHor, startOfVer - startOfHor -1);
            std::string verResBoundaryS = testAction.substr(startOfVer);
            int horResBoundary = atoi(horResBoundaryS.c_str());
            int verResBoundary = atoi(verResBoundaryS.c_str());

            if (testAction.find("min") != std::string::npos) {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._horizontalRes != 0 && subchannels[counter]._verticalRes != 0) {
                        if (subchannels[counter]._horizontalRes < horResBoundary ||
                            subchannels[counter]._verticalRes < verResBoundary) {
                            subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        }
                    }
                }
            } else if (testAction.find("max") != std::string::npos) {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._horizontalRes != 0 && subchannels[counter]._verticalRes != 0) {
                        if (subchannels[counter]._horizontalRes > horResBoundary ||
                            subchannels[counter]._verticalRes > verResBoundary) {
                            subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        }
                    }
                }
            } else {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._horizontalRes != 0 && subchannels[counter]._verticalRes != 0) {
                        if (subchannels[counter]._horizontalRes != horResBoundary ||
                            subchannels[counter]._verticalRes != verResBoundary) {
                            subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        }
                    }
                }
            }
        }
    }
}


void AbrRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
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
            isPreferredLanguage = (language == preferredLanguage);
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
                    // if you really need to test internal stream in this case then add extra selection logic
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
        audioStreamId = streams[audio_index]._id;
    }
    if (video_index > -1) {
        streams[video_index]._isSelected = USE_STREAM;
        videoStreamId = streams[video_index]._id;
    }
    if (text_index > -1) {
        streams[text_index]._isSelected = USE_STREAM;
        f_subtitleStreamId = streams[text_index]._id;
    }

    if (AbrLibSelection == ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING)
    {
        ::AbrStart(s);
    }
}


ABR_PTS_90_KHZ ptsCounter = ABR_PTS_90_KHZ_UNDEFINED;
std::auto_ptr<unsigned long> lastTime;


static ClockProvider *clockProvider = 0;

ABR_PTS_90_KHZ getLastDisplayedPts(ABR_SESSION s) {

    ABR_PTS_90_KHZ lastDisplayedPts = clockProvider->lastDisplayedPts();
    LOG_MILESTONE("LastPTS = " + abr::porting::lexical_cast<abr::porting::string>(lastDisplayedPts));
    return lastDisplayedPts;
}

template<typename T>
class AsynchronousCall : private abr::ThreadObject<AsynchronousCall<T> > {
public:
  virtual ~AsynchronousCall() {
  }

  template<typename T1>
  static void makeCall(T1 p1) {
    doMakeCall(new T(p1));
  }

  template<typename T1, typename T2>
  static void makeCall(T1 p1, T2 p2) {
    doMakeCall(new T(p1, p2));
  }

  template<typename T1, typename T2, typename T3, typename T4>
  static void makeCall(T1 p1, T2 p2, T3 p3, T4 p4) {
    doMakeCall(new T(p1, p2, p3, p4));
  }

  void operator()() {
    this->exec();
    delete this;
  }

private:
  static void doMakeCall(T *p) {
    p->takeOwnership();
  }

  void takeOwnership() {
    abr::ThreadObject<AsynchronousCall<T> >::start(*this);
  }

  virtual void exec() = 0;

  abr::porting::thread m_thread;
};

class AsyncAbrStop : public AsynchronousCall<AsyncAbrStop> {
public:
    AsyncAbrStop(ABR_SESSION s, const int mode) : m_session(s), m_mode(mode) {
    }

private:
    virtual void exec() {
        AbrStop(m_session, m_mode);
    }

    ABR_SESSION m_session;
    const int m_mode;
};

class AsyncAbrHandleDecoderUnderflow : public AsynchronousCall<AsyncAbrHandleDecoderUnderflow> {
public:
    AsyncAbrHandleDecoderUnderflow(ABR_SESSION s) : m_session(s) {
    }

private:
    virtual void exec() {
        AbrHandleDecoderUnderflow(m_session);
    }

    ABR_SESSION m_session;
};

struct EventQueuer : public BufferLevelChangeListener {

    virtual void handleBufferLevelChange(const int newBufferLevelMs) {
        m_bufferLevelMs = newBufferLevelMs;
        checkEvents();
    }

    void setAbrSession(ABR_SESSION s) {
        m_session = s;
    }

    void stopOnEmptyBuffer() {
        m_stopOnEmptyBuffer = true;
        checkEvents();
    }

private:
    void checkEvents() {
        if (m_bufferLevelMs == 0 && m_stopOnEmptyBuffer) {
            AsynchronousCall<AsyncAbrStop>::makeCall(m_session, ABR_STOP_DELIVERY);
            m_stopOnEmptyBuffer = false;
        } else if (m_bufferLevelMs == 0) {
            AsynchronousCall<AsyncAbrHandleDecoderUnderflow>::makeCall(m_session);
        }
    }

    ABR_SESSION m_session;

    Primitive<int> m_bufferLevelMs;
    Primitive<bool> m_stopOnEmptyBuffer;
};

EventQueuer eventQueuer;

void handleStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    if (ptsCounter == ABR_PTS_90_KHZ_UNDEFINED && chunkInfo) {
        ptsCounter = chunkInfo->_firstPTS;
    }
    if (chunkInfo == 0) {
        eventQueuer.setAbrSession(s);
//        eventQueuer.stopOnEmptyBuffer();
    }
}

static unsigned long lastCount = 0;
static const char *captureDirectory = 0;

#ifndef WIN32
#define MAX_PATH 1024
#endif

void handleStartOfChunkedCapture(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    if (_dumpFile != 0) {
        ::fclose(_dumpFile);
    }
    char next[MAX_PATH];
    ::sprintf(next, "%s%08X.ts", captureDirectory, (int)lastCount++);
    _dumpFile = ::fopen(next, "wb");
}

//set a delay start value in milliseconds here ... not exposed through configuration yet (don't know if
//it's required).
#define TEST_DELAY_START 400

#define TEST_REVIEW_BUFFER_EXPIRATION 15000

static ABR_CALLBACKS callbacks;

/**
 * Provide a callback for delay start if required.
 * Simply output the ECMs specified to the output so that they appear "in the stream".
 */
void handleDelayStart(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    callbacks._handleData(s, (char*)chunkInfo->_ecms[0], chunkInfo->_ecmCount * 188);
}

void turnPesIntoTS(ABR_SESSION session, const ABR_PES *const pes) {
    int audioPesRemap = audioStreamId;
    if(audioPesRemap >= iso13818_1::INVALID_PID) {
        // map unreal pid onto real pid range, slight danger of clashes is ignored here
        audioPesRemap = 0x1500 + (audioStreamId % iso13818_1::INVALID_PID);
    }
    
    ABR_PES localPes = *pes;
    if(audioStreamId != audioPesRemap && localPes._id == audioStreamId) {
        // make sure ts output recognises audio ABR_PES structure as audio
        localPes._id = audioPesRemap;
    }

    ss_turnToTS(&localPes, _dumpFile, videoStreamId, audioPesRemap, _udpSocket);
}
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
void pesForSnoop(ABR_SESSION session, const ABR_PES *const pes) {

    callbackCount++;

    char snoopFilePath[256];
    //sprintf(snoopFilePath, "/home/steve/dvbsnoop-1.4.50/src/cb-%06i-handlePes.dump", callbackCount);
    //FILE *snoopFile = ::fopen(snoopFilePath, "w+");
    sprintf(snoopFilePath, "pes.dump");
    FILE *snoopFile = ::fopen(snoopFilePath, "a+");
    if (snoopFile) {
        if (::fwrite( pes->_data->_data, 1, pes->_data->_dataLength, snoopFile )) {
            ::fclose(snoopFile);
        } else {
            LOG_ERROR("snoopfile was not written to\n");
        }
    } else {
        LOG_ERROR("didnt open the snoopfile\n");
    }
}
#endif

void handlePes(ABR_SESSION session, const ABR_PES* const pes) {
    unsigned long t = abr::porting::getMillisecondCounter();
    static unsigned long startTime = t;

    if (pes->_id == videoStreamId || pes->_id == audioStreamId) {
        if(simulateBulkLocalisation) {
            for(unsigned long i = 0; i < pes->_dataCount; ++i) {
                localiseBuffer(const_cast<unsigned char*>(pes->_data[i]._data), pes->_data[i]._dataLength);
            }
        }
        if(callbacks._demux._handleTick) {
            if (_dumpFile || _udpSocket) {
                turnPesIntoTS(session, pes);
            }
        } else {
            LOG_LOW("handlePes method received a alternative stream PES " + abr::porting::lexical_cast<abr::porting::string>(pes->_id));

            FILE *const audioFile = fopen("audio_stream.aac", "ab");
            if(audioFile != NULL) {
                for(unsigned long i = 0; i < pes->_dataCount; ++i) {
                    fwrite(pes->_data[i]._data, 1, pes->_data[i]._dataLength, audioFile);
                }
                fclose(audioFile);
            }
        }
    } else if (pes->_id == f_subtitleStreamId) {

        LOG_MILESTONE("handlePes method received a subtitle PES");

        FILE *const subtitleFile = fopen("subtitle_log.txt", "a");
        if(subtitleFile != NULL) {
            fprintf(subtitleFile, "Stream id: %i\n", pes->_id);

            fprintf(subtitleFile, "[%lu] ", t - startTime);
            fprintf(subtitleFile, "%s", "PES data: ");
            fprintf(subtitleFile, "%*s \n", static_cast<int>(pes->_data->_dataLength), pes->_data->_data);
            fprintf(subtitleFile, "PES data length: %lu\n\n", pes->_data->_dataLength);

            fclose(subtitleFile);
        }
    } else {
        LOG_ERROR("handlePes method received unexpected stream (" + abr::porting::lexical_cast<abr::porting::string>(pes->_id) + ")");
    }

}

    
void renderData(ABR_SESSION s, const ABR_RENDER_TYPE renderType) {

    callbackCount++;
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
    ss_updateRendering(renderType);;
    /*
    char snoopFilePath[256];
    sprintf(snoopFilePath, "/home/steve/dvbsnoop-1.4.50/src/cb-%06i-renderData.dump", callbackCount);
    FILE *snoopFile = ::fopen(snoopFilePath, "w+");
    if (snoopFile) {
        if (::fwrite( "RenderData", 1, 11, snoopFile )) {
            ::fclose(snoopFile);
        } else {
            LOG_ERROR("snoopfile was not written to\n");
        }
    } else {
        LOG_ERROR("didnt open the snoopfile\n");
    }
    */
    {
        abr::porting::mutex::scoped_lock l(stdout_mutex);
        ColorOutput color(FOREGROUND_CYAN | FOREGROUND_INTENSITY);
        printf("\n\n************************ Tester - renderData: renderType = %i *************************\n\n", renderType);
    }

    // MS Smooth streaming clock hack to imitate getLatestDisplayPts
    SystemClockDrivenPtsSSPK *p = static_cast<SystemClockDrivenPtsSSPK*>(clockProvider);
    if (renderType == ABR_RENDER_TYPE_STOP) {
        p->RenderDataStop(p->lastDisplayedPts());
        g_firstDisplayPts = 0;
    } else {
        // Catch a (pause/resume) Resume op (we want to continue from where we stopped)
        if (g_firstDisplayPts == 0) {
            g_firstDisplayPts = p->lastDisplayedPts();
        }

        p->RenderDataPlay(g_firstDisplayPts);
    }
#endif
}

void handleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick) {
}

void handleAudio(ABR_SESSION, const ABR_PES *const pes) {
    for (unsigned long x=0;x<pes->_dataCount;++x) {
        ::fwrite(pes->_data[x]._data, pes->_data[x]._dataLength, 1, _dumpFile);
    }
}

void handleH264(ABR_SESSION s, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    static const char sc[] = { 0, 0, 1 };
    //write the raw ES with start-codes and a leading zero for direct playback in VLC
    //(leading zero suppresses warning in reference decoder)
    ::fwrite(sc, 1, 1, _dumpFile);
    for (unsigned long x=0;x<nalCount;++x) {
        switch(ABR_GET_NAL_TYPE(nals[x]._nalTypeByte))
        {
        case 9:
        case 6:
            break;
        default:
            //put start code back in place
            ::fwrite(sc, 3, 1, _dumpFile);
            ::fwrite(&nals[x]._nalTypeByte, 1, 1, _dumpFile);
            for (unsigned long y=0;y<nals[x]._dataCount;++y) {
                ::fwrite(nals[x]._data[y]._data, nals[x]._data[y]._dataLength, 1, _dumpFile);
            }
        }
    }
}


//provide some logging in debug builds only

//audio types available for MP4
static const char *mp4AudioObjectTypes[] = {
    "Null", "AAC main", "AAC LC", "AAC SSR", "AAC LTP"
};
//sampling frequencies (N.B. 7350 is only in MP4)
static const unsigned long frequencies[] = {
    96000, 88200, 64000, 48000, 44100, 32000, 24000, 22050, 16000, 12000, 11025, 8000, 7350
};

void handleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    {
        abr::porting::mutex::scoped_lock l(stdout_mutex);
        ColorOutput color(FOREGROUND_CYAN | FOREGROUND_INTENSITY);
        printf("Audio details: %s@%luHz\n",
            mp4AudioObjectTypes[audioSpecificConfig->bytes[0] >> 3],
            frequencies[(audioSpecificConfig->bytes[0] & 0x7) << 1 | audioSpecificConfig->bytes[1] >> 7]);
        for (unsigned long x=0;x<nalCount;++x) {
            printf("H264 NAL: %u\n", ABR_GET_NAL_TYPE(nals[x]._nalTypeByte));
        }
    }
    ::AbrStart(s);

    // If we are in simple pes delivery, then we need to tell the sstsbuilder to expect data.
    if( callbacks._demux._handleAllPes != 0) {
        ss_updateRendering(ABR_RENDER_TYPE_PLAY);
    }
}

void populateKeyFromRetrievedKey() {
    // Check if we can populate the decryption key from any downloaded decryption key.
    const std::vector<unsigned char> &key = DecryptionKeyRetriever::instance().getRetrievedKey();

    if (!key.empty()) {
        decryptKey.resize(key.size());
        std::copy(key.begin(), key.end(), decryptKey.begin());
    }
}

void tryForPtsVideo(unsigned char* ptr, ABR_PTS_90_KHZ& pts) {
    iso13818_1::PCR ptsAsPcr;
    unsigned short size = 0;
    unsigned char type = 0;
    iso13818_1::TSPacket packet(ptr);
    packet.parsePesHeader(&size, &type, &ptsAsPcr);
    if(ptsAsPcr.isValid()) {
        pts = ptsAsPcr.getBase();
    }
}

void tryForPtsAudio(char* ptr, size_t length, ABR_PTS_90_KHZ& pts) {
    abr::id3::ID3v2Parser parser;
    ABR_CIRCULAR_BUFFER_ENTRY entry = {ptr, length, NULL, 0};
    pts = ABR_PTS_90_KHZ_UNDEFINED;
    if(parser.parse(entry)) {
        pts = parser.getPTS().getBase();
    }
}

/**
 * Used to provide preprocessing of a chunk.
 * @param[in] ABR_SESSION: the session currently in use.
 * @param[in] entry:
 */
int preProcessChunk(ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY *const entry, const ABR_PREPROCESS_INFO *const preProcessInfo) {

    int preprocessingResult = PREPROCESSING_SUCCESSFUL;
    
    LOG_LOW("Starting Decrypt processing");

    // Check there is some preprocessing info to work with
    if (preProcessInfo) {
        const unsigned long startTime = abr::porting::getMillisecondCounter();

        populateKeyFromRetrievedKey();

        // We can only decrypt if we have an iv and a decrypt key...
        if (preProcessInfo->initialisationVectorLength > 0 && !decryptKey.empty()) {

            // Check for crypto++ throwing errors
            try {
                // Only the last decryptable chunk will be padded
                CryptoPP::BlockPaddingSchemeDef::BlockPaddingScheme padding = CryptoPP::BlockPaddingSchemeDef::NO_PADDING;
                if (preProcessInfo->sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION) {
                    padding = CryptoPP::BlockPaddingSchemeDef::PKCS_PADDING;
                }

                // Do the decrypt
                CryptoPP::CBC_Mode<CryptoPP::AES>::Decryption decryptor;
                decryptor.SetKeyWithIV(reinterpret_cast<byte*>(&(decryptKey[0])), decryptKey.size(), preProcessInfo->initialisationVector, preProcessInfo->initialisationVectorLength);
                CryptoPP::ArraySink sink(reinterpret_cast<byte*>(entry->p_buff), entry->buff_length);
                CryptoPP::ArraySource(reinterpret_cast<byte*>(entry->p_buff), entry->buff_length, true, new CryptoPP::StreamTransformationFilter(decryptor, new CryptoPP::Redirector(sink), padding));
                CryptoPP::lword decryptLength = sink.TotalPutLength();

                // Check for packet alignment
                if(padding != CryptoPP::BlockPaddingSchemeDef::NO_PADDING) {
                    // expect size to change
                    if(decryptLength >= entry->buff_length) {
                        LOG_ERROR("DECRYPT DIDN'T REMOVE PADDING");
                    }
                } else {
                    if(decryptLength != entry->buff_length) {
                        LOG_ERROR("DECRYPT RESULTED IN SMALLER BUFFER");
                    }
                }

                // Reset the data length
                entry->buff_length = static_cast<unsigned long>(decryptLength);

                preprocessingResult = decryptLength > 0 ? PREPROCESSING_SUCCESSFUL : PREPROCESSING_NOT_DONE;
            } catch(...) {
                preprocessingResult = PREPROCESSING_FAILED;
                LOG_ERROR("preProcessChunk failed! crypto++ threw an error - check the decrypt key");
            }
        }
        
        if (decryptionCalculatesReferencePTS &&
            preprocessingResult == PREPROCESSING_SUCCESSFUL &&
            preProcessInfo->referencePts == ABR_PTS_90_KHZ_UNDEFINED &&
            entry->buff_length > 0) {
            // This is the first portion of a downloadable segment, try and get a pts.
            ABR_PTS_90_KHZ pts = ABR_PTS_90_KHZ_UNDEFINED;
            unsigned long offset =0;
            const bool isTS = entry->p_buff[0] == iso13818_1::SYNC_BYTE;
            const bool isID3 = entry->p_buff[0] == 'I';
            while(pts == ABR_PTS_90_KHZ_UNDEFINED && offset < entry->buff_length + entry->buff_aux_length) {
                if (isTS) {
                    if(offset < entry->buff_length) {
                        tryForPtsVideo(reinterpret_cast<unsigned char*>(&entry->p_buff[offset]), pts);
                    } else {
                        tryForPtsVideo(reinterpret_cast<unsigned char*>(&entry->p_buff_aux[offset - entry->buff_length]), pts);
                    }
                    offset += iso13818_1::TS_PACKET_SIZE; // assume TS packets
                } else if(isID3) {
                    if(offset < entry->buff_length) {
                        tryForPtsAudio(&entry->p_buff[offset], entry->buff_length - offset, pts);
                    }
                    ++offset;
                } else {
                    break;
                }
            }
            const_cast<ABR_PREPROCESS_INFO*>(preProcessInfo)->referencePts = pts;
        }
        
        if(preprocessingResult == PREPROCESSING_SUCCESSFUL && simulateBulkLocalisation) {
            localiseBuffer(reinterpret_cast<unsigned char*>(entry->p_buff), entry->buff_length);
            if(entry->p_buff_aux != NULL) {
                localiseBuffer(reinterpret_cast<unsigned char*>(entry->p_buff_aux), entry->buff_aux_length);
            }
        }
        
        if(preprocessingResult == PREPROCESSING_SUCCESSFUL && decryptionMinimumDelay > 0) {
            unsigned long now = abr::porting::getMillisecondCounter();
            if(now - startTime < decryptionMinimumDelay) {
                LOG_MESSAGE("Slowing Decrypt to reach minimum delay");
                abr::porting::sleep(decryptionMinimumDelay - (now - startTime));
            }
        }
    } else {
        preprocessingResult = PREPROCESSING_NOT_DONE;

        if(simulateBulkLocalisation) {
            localiseBuffer(reinterpret_cast<unsigned char*>(entry->p_buff), entry->buff_length);
            if(entry->p_buff_aux != NULL) {
                localiseBuffer(reinterpret_cast<unsigned char*>(entry->p_buff_aux), entry->buff_aux_length);
            }
            preprocessingResult = PREPROCESSING_SUCCESSFUL;
        }
    }
    LOG_LOW("Decrypt processing completed");

    return preprocessingResult;
}


/**
 * class to run async preprocess
 */
class AsyncPreprocess : public AsynchronousCall<AsyncPreprocess> {
public:

    AsyncPreprocess(ABR_SESSION s,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    unsigned char *const dataBuffer,
                    const unsigned long dataLength) : m_startTime(abr::porting::getMillisecondCounter()) {
        m_session = s;
        m_preprocessInfo = *preProcessInfo;
        m_dataBuffer = dataBuffer;
        m_dataLength = dataLength;
        LOG_LOW("Starting Decrypt processing");
    }

private:
    virtual void exec() {
        
        int preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;
        unsigned long decryptedBufferLength = 0;

        populateKeyFromRetrievedKey();

        // We can only decrypt if we have an iv...
        if (m_preprocessInfo.initialisationVectorLength > 0 && !decryptKey.empty()) {

            // Check for crypto++ throwing errors
            try {
                // Only the last decryptable chunk will be padded
                CryptoPP::BlockPaddingSchemeDef::BlockPaddingScheme padding = CryptoPP::BlockPaddingSchemeDef::NO_PADDING;
                if (m_preprocessInfo.sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION) {
                    padding = CryptoPP::BlockPaddingSchemeDef::PKCS_PADDING;
                }

                // Do the decrypt
                CryptoPP::CBC_Mode<CryptoPP::AES>::Decryption decryptor;
                decryptor.SetKeyWithIV(reinterpret_cast<byte*>(&(decryptKey[0])), decryptKey.size(), m_preprocessInfo.initialisationVector, m_preprocessInfo.initialisationVectorLength);
                CryptoPP::ArraySink sink(m_dataBuffer, m_dataLength);
                CryptoPP::ArraySource(m_dataBuffer, m_dataLength, true, new CryptoPP::StreamTransformationFilter(decryptor, new CryptoPP::Redirector(sink), padding));
                CryptoPP::lword decryptLength = sink.TotalPutLength();

                // Check for packet alignment
                if(padding != CryptoPP::BlockPaddingSchemeDef::NO_PADDING) {
                    // expect size to change
                    if(decryptLength >= m_dataLength) {
                        LOG_ERROR("DECRYPT DIDN'T REMOVE PADDING");
                    }
                } else {
                    if(decryptLength != m_dataLength) {
                        LOG_ERROR("DECRYPT RESULTED IN SMALLER BUFFER");
                    }
                }

                decryptedBufferLength = static_cast<unsigned long>(decryptLength);
            } catch (const CryptoPP::Exception &e) {
                preprocessingResult = ABR_PREPROCESS_RESULT_FAILED;
                LOG_ERROR("preProcessAsync failed! crypto++ threw an error: " + e.what());
            } catch(...) {
                preprocessingResult = ABR_PREPROCESS_RESULT_FAILED;
                LOG_ERROR("preProcessAsync failed! crypto++ threw an error - check the decrypt key");
            }
        } else {
            // clear content, claim processing done
            preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;
            decryptedBufferLength = m_dataLength;
        }

        if (decryptionCalculatesReferencePTS &&
            preprocessingResult != ABR_PREPROCESS_RESULT_FAILED &&
            m_preprocessInfo.referencePts == ABR_PTS_90_KHZ_UNDEFINED &&
            decryptedBufferLength > 0) {
            // This is the first portion of a downloadable segment, try and get a pts.
            ABR_PTS_90_KHZ pts = ABR_PTS_90_KHZ_UNDEFINED;
            unsigned long offset =0;
            const bool isTS = m_dataBuffer[0] == iso13818_1::SYNC_BYTE;
            const bool isID3 = m_dataBuffer[0] == 'I';
            while(pts == ABR_PTS_90_KHZ_UNDEFINED && offset < decryptedBufferLength) {
                if(offset < decryptedBufferLength) {
                    if(isTS) {
                        tryForPtsVideo(&m_dataBuffer[offset], pts);
                        offset += iso13818_1::TS_PACKET_SIZE; // assume TS packets
                    } else if(isID3) {
                        tryForPtsAudio(reinterpret_cast<char*>(&m_dataBuffer[offset]), decryptedBufferLength - offset, pts);
                        ++offset;
                    } else {
                        break;
                    }
                }
            }
            m_preprocessInfo.referencePts = pts;
        }
        
        if(preprocessingResult == ABR_PREPROCESS_RESULT_SUCCESS && simulateBulkLocalisation) {
            localiseBuffer(m_dataBuffer, decryptedBufferLength);
        }
        
        if(preprocessingResult == ABR_PREPROCESS_RESULT_SUCCESS && decryptionMinimumDelay > 0) {
            unsigned long now = abr::porting::getMillisecondCounter();
            if(now - m_startTime < decryptionMinimumDelay) {
                LOG_MESSAGE("Slowing Decrypt to reach minimum delay");
                abr::porting::sleep(decryptionMinimumDelay - (now - m_startTime));
            }
        }
        LOG_LOW("Decrypt processing completed");

        // Notify ABR that decryption is done
        AbrNotifyPreProcessingComplete(m_session, preprocessingResult, &m_preprocessInfo, decryptedBufferLength);
    }

    ABR_SESSION m_session;
    ABR_PREPROCESS_INFO m_preprocessInfo;
    unsigned char *m_dataBuffer;
    unsigned long m_dataLength;
    const unsigned long m_startTime;
};

/**
 * Asynchronously process a smaller section of a chunk.
 *
 * @param[in] preProcessInfo        Information required to allow preprocessing.
 * @param[in] sourceData            The incoming data for preprocessing.
 * @param[in] intermediateBuffer    The intermediate buffer used by the host for holding data during preprocessing
 *                                  (if the host platform requires it).
 * @param[in] destinationBuffer     The output buffer for preprocessed data.
 * @param[in] dataLength            The caller specifies the number of bytes in sourceData.
 * @param[out] result               Host application may set this value where pre-processing is not successful.
 *                                  This is ignored where the return value is PREPROCESSING_SUCCESSFUL.
 *
 * @return One of PREPROCESSSING_FAILED, PREPROCESSING_NOT_DONE, PREPROCESSING_SUCCESSFUL.
 *         In the latter case, the preprocessing request has been issued but hasn't yet completed.
 *         The host will call AbrNotifyPreProcessingComplete() once it has completed.
 */
int preProcessAsync(ABR_SESSION s,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    const unsigned char *const sourceData,
                    unsigned char *const intermediateBuffer,
                    unsigned char *const destinationBuffer,
                    const unsigned long dataLength,
                    ABR_PREPROCESS_RESULT *const result){

    // Kick off the async preprocess thread
    AsynchronousCall<AsyncPreprocess>::makeCall(s, preProcessInfo, destinationBuffer, dataLength);

    *result = ABR_PREPROCESS_RESULT_SUCCESS;

    return PREPROCESSING_SUCCESSFUL;
}

void handleKeyUriChange(ABR_SESSION s, const char *const uri) {
    LOG_MILESTONE("Received key URI change. New Key URI is '" + uri + "'.");

    if (abr::porting::string(uri) == "http://liger/hlstest/key.txt") {
        DecryptionKeyRetriever::instance().retrieve("http://liger/~gpitt/abr/hlstest/key.txt");
    } else {
        DecryptionKeyRetriever::instance().retrieve(uri);
    }
}

void handleReviewBufferExpiring(ABR_SESSION s, const unsigned long expiringInMs) {
    LOG_MILESTONE("Notification received that the review buffer expiring in " + abr::porting::lexical_cast<abr::porting::string>(expiringInMs) + " ms");
    _condition.notify_all();
}

// Helper for delivery mode strings
abr::porting::string deliveryModeString(const ABR_DELIVERY_MODE status) {
    abr::porting::string statusString;
    switch (status) {
        case ABR_DELIVERY_MODE_NOT_DELIVERING : statusString = "ABR_DELIVERY_MODE_NOT_DELIVERING"; break;
        case ABR_DELIVERY_MODE_PAUSED : statusString = "ABR_DELIVERY_MODE_PAUSED"; break;
        case ABR_DELIVERY_MODE_DELIVERING : statusString = "ABR_DELIVERY_MODE_DELIVERING"; break;
        default : statusString = "Unknown Delivery Mode"; break;
    }
    return statusString;
}

/**
 * Callback to handle the delivery status change notification
 */
void handleDeliveryModeChangeCompleteNotification(ABR_SESSION s, const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
    LOG_MESSAGE("Delivery mode changed from " +
              deliveryModeString(oldDeliveryMode) +
              " to " +
              deliveryModeString(newDeliveryMode));
}

/**
 * Callback to handle a flush-complete notification
 */
void handleFlushCompleteNotification(ABR_SESSION s) {
    LOG_MESSAGE("Received Callback handleFlushCompleteNotification");
}

/**
 * Download callback to store a DASH MPD document locally
 * @param[in] session handle to the current abr session
 * @param[in] data string representation of the new DASH MPD document
 * @param[in] dataLength The length of data
 * @param[in] manifestUrl The original url of the manifest
 * @return A flag indicating success
 */
ABR_PERSIST_FULL_MANIFEST_RETURNS persistFullManifest(ABR_SESSION session, const char *data, const int dataLength, const char *manifestUrl) {

    // Initialise the return value (failed)
    ABR_PERSIST_FULL_MANIFEST_RETURNS result = ABR_PERSIST_FULL_MANIFEST_FAILED;

    std::ofstream file(mpdDownloadFile.c_str());
    if (file) {
        file.write(data, dataLength);
        file.close();
        result = ABR_PERSIST_FULL_MANIFEST_SUCCESS;
    }

    return result;
}

/**
 * Download callback to store a segment locally
 * @param[in] session handle to the current abr session
 * @param[in] data The actual segment data
 * @param[in] dataLength The length of data
 * @param[in] chunkInfo A structure containing information about a chunk retrieved from a remote server
 * @param[in,out] segmentInfo A structure containing info about the segment. On return it contains info about the stored segment
 * @param[in] downloadProgress A structure containing information about the progress of the download
 * @return A value indicating success
 */
ABR_PERSIST_FULL_SEGMENT_RETURNS persistFullSegment(ABR_SESSION session,
                                                    const unsigned char *data,
                                                    const unsigned long dataLength,
                                                    const ABR_CHUNK_INFO *chunkInfo,
                                                    ABR_SEGMENT_INFO *segmentInfo,
                                                    ABR_DOWNLOAD_PROGRESS *downloadProgress) {

    abr::porting::string msg = abr::porting::string("PersistFullSegment DOWNLOAD STATS ") +
                          abr::porting::lexical_cast<abr::porting::string>(downloadProgress->_totalObjectsCount) + abr::porting::string(" ") +
                          abr::porting::lexical_cast<abr::porting::string>(downloadProgress->_acquiredObjectsCount) + abr::porting::string(" ") +
                          abr::porting::lexical_cast<abr::porting::string>(downloadProgress->_totalDurationMs) + abr::porting::string(" ") +
                          abr::porting::lexical_cast<abr::porting::string>(downloadProgress->_acquiredDurationMs) + abr::porting::string(" ") +
                          abr::porting::lexical_cast<abr::porting::string>(downloadProgress->_acquisitionRate);
    LOG_MESSAGE(msg);

    // Initialise the return value
    ABR_PERSIST_FULL_SEGMENT_RETURNS result = ABR_PERSIST_FULL_SEGMENT_FAILED;

    std::string segmentURL(segmentInfo->_segmentURL);
    std::string path;

    if (AbrLibSelection == ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) {

        // strip off the protocol
        if (segmentURL.substr(0, 7) == "file://") {
            segmentURL = segmentURL.substr(7);
        }

        // Create the full path
        path = contentDownloadLocation + "/" + segmentURL;

#ifndef WIN32

        // Create the content directory
        int posLastSlash = path.rfind("/");
        std::string dir = path.substr(0, posLastSlash);
        std::string mkDirCmd = "mkdir -p \"" + dir + "\"";
        system(mkDirCmd.c_str());

#endif
    } else {
        // Find the name of this segment
        size_t pos1 = segmentURL.rfind('/');
        if (pos1 == std::string::npos) {
            pos1 = 0;
        }
        size_t pos2 = segmentURL.rfind('\\');
        if (pos2 == std::string::npos) {
            pos2 = 0;
        }
        size_t pos = pos1 > pos2 ? pos1 : pos2;

        // Build the local path name
        path = contentDownloadLocation + "\\" + segmentURL.substr(pos + 1);
    }

    // Work out whether we should overwrite or append to the file
    std::ios_base::openmode openMode = std::ios_base::trunc;
    if (segmentInfo->_segmentType == ABR_PERSIST_SEGMENT_MULTIPART ||
        segmentInfo->_segmentType == ABR_PERSIST_SEGMENT_MULTIPART_LAST) {
        openMode = std::ios_base::app;
    }

    // Store the segment locally
    LOG_LOW("Dumping to " + path.c_str());
    std::ofstream file(path.c_str(), std::ios_base::binary | openMode);
    if (file) {
        file.write((const char*)data, dataLength);
        file.close();
        result = ABR_PERSIST_FULL_SEGMENT_SUCCESS;

        // Fill out the segment info structure with the new segment url and segment duration
        std::string fileURL = "file://" + path;
        strcpy(segmentInfo->_segmentURL, fileURL.c_str());
    }

    return result;
}

/**
 * Download callback to notify host app when the segment proximity has changed
 * @param[in] session handle to the current abr session
 * @param[in] oldProximity The previous proximity value
 * @param[in] newProximity The current proximity value
 * @return A value indicating whether playback should continue
 */
ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(ABR_SESSION session, const int oldProximity, const int newProximity) {

    // Refuse if we were local but now are not
    if ((oldProximity == 0) && (newProximity == 1)) {
        return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
    }

    return ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK;
}

/**
 * Little helper function to get rid of whitespace from a string
 */
void RemoveWS(char *str) {

    // Find the start
    char *start = str;
    while (*start) {
        if (isspace(*start)) {
            start++;
        }
        else {
            break;
        }
    }

    // Find the end
    char *end = str + strlen(str) - 1;
    while (end > start) {
        if (isspace(*end)) {
            *end = 0;
            end--;
        }
        else {
            break;
        }
    }

    const char * p_read = start;
    char * p_write = str;
    while (*p_read)
    {
        *p_write++ = *p_read++;
    }
    *p_write++ = '\0';
}

/**
 * Little helper function to lowercase a string
 */
void LowerCase(char *str) {
    const int upperLowerDiff = 'Z' - 'z';
    for (char *pos = str; *pos; pos++) {
        if(*pos <= 'Z' && *pos >= 'A') {
            *pos -= upperLowerDiff;
        }

    }
}

int webPort = -1;

void parseDecryptKey(const std::string& keyStr, std::vector<byte>& key) {
    if(keyStr.find(',') != std::string::npos) {
        std::string nextByteStr;
        size_t nextPos = 0;
        size_t lastPos = 0;

        // Walk through the string of values delimited by commas
        for (unsigned int i = 0; nextPos != std::string::npos; i++) {
            nextPos = (size_t)keyStr.find(",", lastPos);

            // Get the next string value
            if (nextPos != std::string::npos) {
                nextByteStr = keyStr.substr(lastPos, nextPos - lastPos);
                lastPos = nextPos + 1;
            } else {
                nextByteStr = keyStr.substr(lastPos);
            }

            // Convert it to a byte and add it to our byte vector
            byte nextByte = static_cast<byte>(atoi(nextByteStr.c_str()));
            key.push_back(nextByte);
        }
    } else {
        abr::crypt::InitializationVector iv(
                    IntType<abr::crypt::InitializationVector::IV_ENCODING_HEX>(),
                    abr::porting::make_pair(reinterpret_cast<const unsigned char *>(keyStr.c_str()), keyStr.size()));
        if(iv.getParseStatus() != abr::crypt::InitializationVector::IV_PARSE_ERROR) {
            key.assign(iv.begin(), iv.end());
        }
    }
}

/**
 * Setup the tester according to the settings in tester.ini
 * Used when no cmdline params are supplied
 */
void ReadIniFile(const char *iniPath) {

    // A map of parameters

    std::map<std::string, unsigned int> params;
    params["uri"] = 1;
    params["dump"] = 2;
    params["seekposition"] = 3;
    params["stopchunkcount"] = 4;
    params["firstchunkafterchangetime"] = 5;
    params["ptsburstadaptationms"] = 6;
    params["testaction"] = 7;
    params["sessiontype"] = 8;
    params["mpddownloadfile"] = 9;
    params["contentdownloadlocation"] = 10;
    params["handleproximitychange"] = 11;
    params["preprocesstype"] = 12;
    params["decryptkey"] = 13;
    params["memorypoolsize"] = 14;
    params["loglevel"] = 15;
    params["abrlibselection"] = 16;
    params["webport"] = 17;
    params["livepointguard"] = 18;
    params["panda.enabled"] = 19;
    params["panda.probebandwidth"] = 20;
    params["panda.probeconvergencerate"] = 21;
    params["panda.bufferconvergencerate"] = 22;
    params["panda.upshiftsafetymargin"] = 23;
    params["panda.smoothingconvergencerate"] = 24;
    params["panda.targetbufferlevel"] = 25;
    params["loglevel.host"] = 26;
    params["loglevel.http"] = 27;
    params["preferredlanguage"] = 28;
    params["bulklocalisation"] = 29;
    params["decryptioncalculatesreferencepts"] = 30;
    params["decryptionminimumdelay"] = 31;

    int hostLogLevel = -1;
    int httpLogLevel = -1;

    // We need a string to hold any decrypt key
    std::string strDecryptKey;

    // Read the file line by line
    std::ifstream iniFile(iniPath);
    if (iniFile) {
        while (!iniFile.eof()) {
            char line[256];
            iniFile.getline(line, 256);


            // Locate an = character
            char *pos = strchr(line, '=');
            if (pos) {

                // Identify the variable
                *pos = 0;
                RemoveWS(line);
                LowerCase(line);

                // Remove whitespace from the associated value
                char *value = pos + 1;

                RemoveWS(value);


                // Set the corresponding parameter
                std::map<std::string, unsigned int>::iterator iter = params.find(line);
                if (iter != params.end()) {
                    switch ((*iter).second) {
                        case 1: uri = value; break;
                        case 2: dump = value; break;
                        case 3: seekPosition = atoi(value); break;
                        case 4: _stopChunkCount = atoi(value); break;
                        case 5: _firstChunkAfterChangeTime = atoi(value); break;
                        case 6: ptsBurstAdaptationMs = atoi(value); break;
                        case 7: testAction = value; break;
                        case 8: sessionType = (ABR_SESSION_TYPE)atoi(value); break;
                        case 9:  mpdDownloadFile = value; break;
                        case 10: contentDownloadLocation = value; break;
                        case 11: _handleProximityChange = atoi(value); break;
                        case 12: preProcessType = atoi(value); break;
                        case 13: strDecryptKey = value; break;
                        case 14: memoryPoolSize = atoi(value); break;
                        case 15: lowestLogLevel = atoi(value); break;
                        case 16: AbrLibSelection = (ABR_PROTOCOL_TYPE)atoi(value); break;
                        case 17: webPort = atoi(value); break;
                        case 18: livePointGuard = atoi(value); break;
                        case 19: panda_enabled = (atoi(value) != 0); break;
                        case 20: panda_probeBandwidth = atoi(value); break;
                        case 21: panda_probeConvergenceRate = atof(value); break;
                        case 22: panda_bufferConvergenceRate = atof(value); break;
                        case 23: panda_upshiftSafetyMargin = atof(value); break;
                        case 24: panda_smoothingConvergenceRate = atof(value); break;
                        case 25: panda_targetBufferLevel = atoi(value); break;
                        case 26: hostLogLevel = atoi(value); break;
                        case 27: httpLogLevel = atoi(value); break;
                        case 28: preferredLanguage = value; break;
                        case 29: simulateBulkLocalisation = (atoi(value) != 0); break;
                        case 30: decryptionCalculatesReferencePTS = (atoi(value) != 0); break;
                        case 31: decryptionMinimumDelay = atoi(value); break;
                    }
                }
            }
        }
    }

    // use global log level for host or http logs if different level is not specified 
    lowestLogLevel_Host = (hostLogLevel != -1) ? hostLogLevel : lowestLogLevel;
    lowestLogLevel_Http = (httpLogLevel != -1) ? httpLogLevel : lowestLogLevel;

    // If we have a decrypt key then we need to set up the byte vector
    decryptKey.clear();
    if (!strDecryptKey.empty()) {
        parseDecryptKey(strDecryptKey, decryptKey);
    }
}

/**
 * class to run a session
 */
class Session {
public:
    Session(ABR_SESSION session, abr::porting::string &sessionType, abr::porting::string &uri) {
        m_session = session;
        m_sessionType = sessionType;
        m_uri = uri;
    }
    void run() {
        ::AbrSetSourceURI(m_session, m_uri.c_str(), 0, ABR_POSITION_START_POINT);
        {
            abr::porting::mutex::scoped_lock l(_mutex);
            _condition.wait(l);
        }
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        LOG_MILESTONE(m_sessionType + " session has finished!");
    }
    ABR_SESSION m_session;
    abr::porting::string m_sessionType;
    abr::porting::string m_uri;
};

// Signal handler to shutdown processing
static bool g_signalledToStop = false;
void interruptHandler(int s) {
    g_signalledToStop = true;
    _condition.notify_all();
}

int main(int argc, char* argv[]) {
    // set up logging to go to the console
    ::AbrSetLogger(&consoleOutput);

#ifdef TESTER_ENABLE_WEB_INTERFACE
    WebInterface webInterface;
#endif

    // Read all options from the ini file
    if (argc > 1) {
        ReadIniFile(argv[1]);
    } else {
        ReadIniFile("tester.ini");
    }

#ifdef TESTER_ENABLE_WEB_INTERFACE
    if (webPort < -1 || webPort > 65535) {
        LOG_ERROR("Invalid port number specified for web interface.");
    } else if (webPort != -1) {
        webInterface.run(webPort);
    } else {
#endif

     #ifdef ABR_USE_DECODER_CLOCK
        StreamPcrDrivenPts streamPcrDrivenPts;
        clockProvider = &streamPcrDrivenPts;
        AbrDeliverProxySingleton::instance().addProxy(&streamPcrDrivenPts);
        streamPcrDrivenPts.addListener(&eventQueuer);
        LOG_MILESTONE("USING DECODER CLOCK");
    #else
        if (AbrLibSelection == ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) {
            clockProvider = new SystemClockDrivenPtsSSPK();
            LOG_MILESTONE("USING SSPK-ABR SYSTEM CLOCK");
        } else {
            clockProvider = new SystemClockDrivenPts();
            LOG_MILESTONE("USING NDS-ABR SYSTEM CLOCK");
        }
    #endif


        // Add the delivery verifier (slows things down)
        // abr::porting::shared_ptr<ReceiveProxy> deliveryVerifier(new DeliveryVerifier);
        // AbrDeliverProxySingleton::instance().addProxy(static_cast<DeliveryVerifier*>(deliveryVerifier.get()));
        // AbrReceiveProxySingleton::instance().addProxy(deliveryVerifier);

        bool showHelp = true;

        if (!uri.empty()) {
            ::memset(&callbacks, 0, sizeof(callbacks));
            callbacks._startOfContent = &catchStartData;
            callbacks._endOfChunk = &catchEndChunk;
            callbacks._statusCatcher = &catchStatusNotification;
            callbacks._handleStatistics = &exposeStats;
            callbacks._network._startOfAssetDownload = &catchStartTransfer;
            callbacks._network._endOfAssetDownload = &catchEndTransfer;
            callbacks._endOfContent = &catchEndData;
            callbacks._handleStreamingReady = &dataIsReady;
            callbacks._refreshSubchannels = &AbrRefreshSubchannels;
            callbacks._refreshStreams= &AbrRefreshStreams;
            callbacks._demux._handleAllPes = &handlePes; // for subtitle data or alternative audio streams
            callbacks._startOfChunk = &handleStartOfChunk;
            callbacks._getLastDisplayPts = &getLastDisplayedPts;
            callbacks._handleReviewBufferExpiring = &handleReviewBufferExpiring;
            callbacks._handleIndexingRetrievalError = &handleIndexRetrievalError;
            callbacks._handleContentRetrievalError = &handleContentRetrievalError;
            callbacks._handleDeliveryModeChangeCompleteNotification = &handleDeliveryModeChangeCompleteNotification;
            callbacks._handleFlushCompleteNotification = &handleFlushCompleteNotification;

            // Select to use either the sync or async pre-process
            // Decide on preprocessing
            if (preProcessType == 1) {
                callbacks._network._preProcessChunk = &preProcessChunk;
            } else if (preProcessType == 2) {
                callbacks._network._preProcessAsync = &preProcessAsync;
            }
            callbacks._network._handleKeyUriChange = &handleKeyUriChange;

#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
            callbacks._smoothStreaming._handlePes = &turnPesIntoTS; //&pesForSnoop
            callbacks._renderData = &renderData;
#endif //ABR_NO_SMOOTHSTREAMING

            bool useChunkCapture = false;
            if (_strnicmp(dump.c_str(), "udp://", 6) == 0) {
                callbacks._handleData = &streamTS;
                std::string socket = dump.substr(6);
                std::string port;
                size_t pos = socket.find(':');
                if (pos != std::string::npos) {
                    port = socket.substr(pos + 1);
                    socket = socket.substr(0, pos);
                }
                _udpSocket = setupSocket(socket.c_str(), !port.empty() ? ::atoi(port.c_str()) : 5001);
            } else if (_strnicmp(dump.c_str(), "ves://", 6) == 0) {
                callbacks._demux._handleTick = &handleDemuxTick;
                callbacks._demux._handleH264Video = &handleH264;
                callbacks._demux._handleReady = &handleDemuxReady;
                _dumpFile = ::fopen(dump.c_str() + 6, "wb");
            } else if (_strnicmp(dump.c_str(), "aes://", 6) == 0) {
                callbacks._demux._handleTick = &handleDemuxTick;
                callbacks._demux._handleAudioPes = &handleAudio;
                callbacks._demux._handleReady = &handleDemuxReady;
                _dumpFile = ::fopen(dump.c_str() + 6, "wb");
            } else if (_strnicmp(dump.c_str(), "pes", 3) == 0) {
                callbacks._demux._handleTick = &handleDemuxTick;
                callbacks._demux._handleAllPes = handlePes;
                callbacks._demux._handleReady = &handleDemuxReady;
                if(_strnicmp(dump.c_str(), "pes+udp://", 7) == 0) {
                    std::string socket = dump.substr(10);
                    std::string port;
                    size_t pos = socket.find(':');
                    if (pos != std::string::npos) {
                        port = socket.substr(pos + 1);
                        socket = socket.substr(0, pos);
                    }
                    _udpSocket = setupSocket(socket.c_str(), !port.empty() ? ::atoi(port.c_str()) : 5001);
                } else {
                    _dumpFile = ::fopen(dump.c_str() + 6, "wb");
                }
            } else {
                _dumpFile = ::fopen(dump.c_str(), "wb");
                if (_dumpFile != 0) {
                    callbacks._handleData = &dumpTS;
#if (TEST_DELAY_START == 0)
                    //no need to do segmented output to file ... just get whole chunks and maintain a fake timer
                    callbacks._getLastDisplayPts = &getLastDisplayedPts;
                    callbacks._startOfChunk = &handleStartOfChunk;
#else
                    callbacks._handleDelayStart = &handleDelayStart;
#endif

                } else {
#ifdef WIN32
                    if (FALSE == ::CreateDirectoryA(dump.c_str(), 0)) {
                        if (ERROR_ALREADY_EXISTS == ::GetLastError()) {
                            useChunkCapture = true;
                        }
                    } else {
                        useChunkCapture = true;
                    }
#else
                    useChunkCapture = mkdir(dump.c_str(), 0755) || errno == EEXIST;
#endif
                    if (useChunkCapture) {
                        captureDirectory = dump.c_str();
                        callbacks._startOfChunk = &handleStartOfChunkedCapture;
                        callbacks._handleData = &dumpTS;
                    }
                }
            }

            // Download callbacks
            callbacks._download._persistFullManifest = &persistFullManifest;
            callbacks._download._persistFullSegment = &persistFullSegment;
            callbacks._checkUrlProximity = &checkUrlProximity;
            if (_handleProximityChange) {
                callbacks._handleProximityChange = &handleProximityChange;
            }

            if (_dumpFile != 0 || _udpSocket != 0 || useChunkCapture) {
                showHelp = false;
                ABR_SESSION_CONFIG conf;
                memset(&conf, 0, sizeof(conf));

                // Setup the session and protocol type
                conf._sessionType = sessionType;
                conf._protocolType = AbrLibSelection;

                // Set other session parameters
                conf._afterChangeTuneTimeMs = _firstChunkAfterChangeTime;
                conf._ptsBurstAdaptationMs = ptsBurstAdaptationMs;
                conf._delayStartMs = TEST_DELAY_START;
                conf._reviewBufferExpirationNoticeMs = TEST_REVIEW_BUFFER_EXPIRATION;
                conf._maximumMemoryPoolSize = memoryPoolSize;
                conf._maxDeliveryPerHandleData = 500000;
                conf._livePointGuardMs = livePointGuard;

                // Set decrytion parameters - these are the setting used by MS
                // The value _blockSizeMin == 1 is meaningless since it can never be smaller than _blockSizeStep.
                //
                conf._decrypt._blockSizeMax = 16777215;
                conf._decrypt._blockSizeMin = 1;            // Use 0xFFFFFFFF to preprocess only once a full segment is received
                conf._decrypt._blockSizeStep = 16;          // divisisble by 16 for decryption;
                conf._decrypt._blockAddressAlignment = 0;
                conf._decrypt._destBuff = 0;
                conf._decrypt._destBuffLength = 0;
                conf._decrypt._inPlace = 1;

                //enable PANDA
                conf._panda._flags = panda_enabled ? ABR_SESSION_CONFIG::PANDA::ENABLED : ABR_SESSION_CONFIG::PANDA::DISABLED;
                conf._panda._probeBandwidth = panda_probeBandwidth;
                conf._panda._probeConvergenceRate = static_cast<unsigned long>(panda_probeConvergenceRate * 100);
                conf._panda._bufferConvergenceRate = static_cast<unsigned long>(panda_bufferConvergenceRate * 100);
                conf._panda._upshiftSafetyMargin = static_cast<unsigned long>(panda_upshiftSafetyMargin * 100);
                conf._panda._smoothingConvergenceRate = static_cast<unsigned long>(panda_smoothingConvergenceRate * 100);
                conf._panda._targetBufferLevel = panda_targetBufferLevel;

                // Setup the session type
                conf._sessionType = sessionType;
                AbrDeliverProxySingleton::install(callbacks);
                ABR_SESSION session = ::AbrCreateSession(callbacks, conf);
                eventQueuer.setAbrSession(session);
                if (session != 0) {
                    signal(SIGINT, interruptHandler); // stop cleanly on interrupt (Ctrl-C)
                    if (uri == "") {
                        LOG_ERROR("Empty URI");
                    }
                    // Play an asset all the way through 
                    ::AbrSetSourceURI(session, uri.c_str(), seekPosition, ABR_POSITION_START_POINT);
                    {
                        abr::porting::mutex::scoped_lock l(_mutex);
                        _condition.wait(l);
                    }
                    
                    if(g_signalledToStop) {
                        LOG_MILESTONE("Signalled to shutdown");
                    }

                    // Shutdown ABR
                    ::AbrStop(session, ABR_STOP_MOSTLY);
                    ::AbrDestroySession(session);
                    LOG_MILESTONE("Media Playback Session Finished!");
                }
            }
            if (_dumpFile != 0) {
                ::fclose(_dumpFile);
            }
        }
        if (showHelp) {
            ::printf(
                "Deliver TS to udp socket: ABR [ini file] \n"           \
                "Capture TS to file (full path specified): ABR [ini file] \n" \
                "Capture chunks to separate files (in directory specified): ABR [ini file] \n");
        }

#ifdef TESTER_ENABLE_WEB_INTERFACE
    }
#endif

    return 0;
}

