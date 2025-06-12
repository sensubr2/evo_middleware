// Tester.cpp : Defines the entry point for the console application.

// Unsupported ABR-Client test application

// CryptoPP headers
#include <cryptopp/filters.h>
#include <cryptopp/modes.h>
#include <cryptopp/aes.h>

#include "IsSame.h"
#include "SystemCounter.h"

#include "TesterUtils.h"

#include "TSPacketSC.h"
#include "AbrDeliverProxySingleton.h"
#include "AlignmentChecker.h"
#include "DecryptionKeyRetriever.h"
#include "DeliveryVerifier.h"
#include "udpsender.h"
#include "ABRBridgeBase.h"
#include "Base64String.h"
#include "InitializationVector.h"

#include "SystemClockDrivenPts.h"
#include "StreamPcrDrivenPts.h"

#include "ID3TagParser.h"
#include "IsoBmffEncryptionDefs.h"
//#include "InitializationVector.h"
#include "M3u8Tag.h"

#include "MpegNumbers.h"
#include "CodecNumbers.h"

#include "PlayReadyCencBackwardsCompatibility.h"

#include "HttpTestControls.h"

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
#include <sstream>
#include <iomanip>
#include <csignal>
#include <vector>
#include <map>
#include <time.h>

#include "WorkThread.h"

#include "TesterOptions.h"

#include "SessionCreator.h"

// Global State!

abr::WorkThread<abr::WorkQueue<abr::porting::shared_ptr<AsyncOperation> > > _asyncDecryptThread;
abr::porting::mutex _decryptMutex;

// lock access to printf/std::cout to avoid races
abr::porting::mutex stdout_mutex;
Primitive<bool, true> _CBCProtection;

abr::porting::vector<abr::porting::shared_ptr<SessionCreator> > sessions;

// Global callback structure - so we can chain callbacks together or determine callback configuration from within a callback
static ABR_CALLBACKS callbacks;

// Access to Configured Options
// Reference to singleton config object
// initialised with default values and updated after parsing the ini file config
const Options& options = Config::get().option();

void exposeStats(ABR_SESSION, const ABR_FEEDBACK_DETAIL *const feedback) {
    std::stringstream stream;
    stream << "StreamStatistics:";
    stream << "\n_bufferLevelBytes " << feedback->_bufferLevelBytes;
    stream << "\n_bufferDuration " << feedback->_bufferDuration;
    stream << "\n_bufferFullnessPercentage " << feedback->_bufferFullnessPercentage;
    stream << "\n_observedBitrate " << feedback->_observedBitrate;
    stream << "\n_lowestBitrate " << feedback->_lowestBitrate;
    stream << "\n_highestBitrate " << feedback->_highestBitrate;
    stream << "\n_downloadedChunkNo " << feedback->_downloadedChunkNo;
    stream << "\n_decoderChunkNo " << feedback->_decoderChunkNo;
    stream << "\n_downloadedChunkSize " << feedback->_downloadedChunkSize;
    stream << "\n_decoderChunkSize " << feedback->_decoderChunkSize;
    stream << "\n_downloadedChunkBitrate " << feedback->_downloadedChunkBitrate;
    stream << "\n_decoderChunkBitrate " << feedback->_decoderChunkBitrate;
    stream << "\n_downloadedChunkObservedBitrate " << feedback->_downloadedChunkObservedBitrate;
    stream << "\n_decoderChunkObservedBitrate " << feedback->_decoderChunkObservedBitrate;
    stream << "\n_initialBufferingAmountMs " << feedback->_initialBufferingAmountMs;
    stream << "\n_acquiredByteCount " << feedback->_acquiredByteCount;
    stream << "\n_attainedPlaybackSpeed " << feedback->_attainedPlaybackSpeed;

    if(feedback->_activePlaylistUriList != NULL) {
        ABR_FEEDBACK_URI* uriDetails = feedback->_activePlaylistUriList;
        while(uriDetails != NULL && uriDetails->uri != NULL && uriDetails->uri[0] != 0) {
            stream << "\nActive Uri: " << uriDetails->streamID << " " << uriDetails->uri;
            ABR_FEEDBACK_HEADER* headerInfo = uriDetails->requestedPrivateHeaders;
            while(headerInfo != NULL) {
                stream << "\n\t" << headerInfo->header << " : " << headerInfo->value;
                headerInfo = headerInfo->nextHeader;
            }
            uriDetails = uriDetails->nextUriSource;
        }
    }
    LOG_LOW(stream.str());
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
            color = FOREGROUND_WHITE | FOREGROUND_INTENSITY; break;
        case ABR_LOG_TRACE:
            color = FOREGROUND_WHITE; break; // Grey
    }
    return color;
}

void consoleOutputEx(ABR_SESSION session, const char *threadName, const char *file, const int line, const int logLevel, const char *entry, bool enableColor) {
    // If you mix your paints they all go brown.
    abr::porting::mutex::scoped_lock l(stdout_mutex);
    abr::porting::string tn(threadName ? threadName : "");
    abr::porting::string otherType;
    if (tn == "Deliverer") {
        otherType = "<-";
    }

    unsigned long t = abr::porting::getMillisecondCounter();
    static unsigned long startTime = t;

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    std::ostringstream os;
    os << std::right << std::setw(9) << tn.substr(0,9) << ":0x" << std::hex << abr::porting::this_thread::get_id();

    const abr::porting::string threadId = os.str();
    const abr::porting::string sessionId = (session == NULL) ? "- no session -" : abr::porting::lexical_cast<abr::porting::string>(session);

    const bool isHostFilename = isHostFile(file);
    const bool isHTTPFilename = isHTTPFile(file);
    const char* const type = isHostFilename ? "(Host)" : (isHTTPFilename ? "(Http)" : otherType.c_str());

    const int& allowedLogLevel = isHostFilename ? options.lowestLogLevel_Host.value() : (isHTTPFilename ? options.lowestLogLevel_Http.value() : options.lowestLogLevel.value());
    if ((level <= allowedLogLevel && !options.productionOnlyLogs) | (ABR_LOG_PRIORITY_PRODUCTION == priority)) {
        const int messageColor = getLogColor(level);
        const int headerColor = isHostFilename ? (FOREGROUND_CYAN | FOREGROUND_INTENSITY) :
            (isHTTPFilename ? (FOREGROUND_MAGENTA | FOREGROUND_INTENSITY) : messageColor);
        // line header can be in a separate color
        printf("[%lu] [%16s] {%s}", t - startTime, sessionId.c_str(), threadId.c_str());
        if (enableColor)
        {
            {
                ColorOutput color(headerColor);
                printf("%s %6.6s", levels[priority][level], type);
            }
            {
                ColorOutput fileColor(FOREGROUND_YELLOW);
                printf(" %s:%d: ", file, line );
            }
            {
                ColorOutput color(messageColor);
                printf("%s", entry);
            }
        } else {
            printf("%s %6.6s", levels[priority][level], type);
            printf(" %s:%d: ", file, line );
            printf("%s", entry);
        }
    }
    FILE *const fh = fopen("tester.log", "a");
    if (fh != NULL) {
        fprintf(fh, "[%lu] [%16s] {%s}%s %6.6s %s:%d: %s", t - startTime, sessionId.c_str(), threadId.c_str(), levels[priority][level], type, file, line, entry);
        fclose(fh);
    }
}

void consoleOutputExColor(ABR_SESSION session, const char *threadName, const char *file, const int line, const int logLevel, const char *entry)
{
    consoleOutputEx(session, threadName, file, line, logLevel, entry, true);
}

void consoleOutputExNoColor(ABR_SESSION session, const char *threadName, const char *file, const int line, const int logLevel, const char *entry)
{
    consoleOutputEx(session, threadName, file, line, logLevel, entry, false);
}

void consoleOutput(const char *file, const int line, const int logLevel, const char *entry) {
    consoleOutputEx(NULL, NULL, file, line, logLevel, entry, true);
}

void catchEndChunk(ABR_SESSION s) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->catchEndChunk(s);
    }
}

void interruptHandler(int s) {
    // does not lock _mutex as called by signal and not safe to lock
    for (size_t sessionCount = 0; sessionCount < sessions.size(); ++sessionCount) {
        // does not lock _mutex as called by signal and not safe to lock
        sessions[sessionCount]->_signalledToStop = true;
        sessions[sessionCount]->_exitMainLoop = true;
        sessions[sessionCount]->_queryUriFinished = true;
        // this notify is not safe for posix?
        sessions[sessionCount]->_condition.notify_all();
    }
}

void handleReviewBufferExpiring(ABR_SESSION s, const unsigned long expiringInMs) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleReviewBufferExpiring(s, expiringInMs);
    }
}

void catchEndTransfer(ABR_SESSION s) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->catchEndTransfer(s);
    }
}

void catchStartData(ABR_SESSION s) {
    LOG_MESSAGE("Handling start of data");
}

void catchEndData(ABR_SESSION s) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->catchEndData(s);
    }
}

void catchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
        s->catchStartTransfer(session, assetInfo);
    }
}

RETRIEVAL_ERROR_ACTION handleIndexRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
        return s->handleIndexRetrievalError(session, abrStatus);
    }
    return ABR_DONT_RETRY;
}

RETRIEVAL_ERROR_ACTION handleContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
        return s->handleContentRetrievalError(session, abrStatus);
    }
    return ABR_DONT_RETRY;
}

void catchStatusNotification(ABR_SESSION s, ABR_STATUS status) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->catchStatusNotification(s, status);
    }
}

void handlePeriodTransition(ABR_SESSION s, ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo)
{
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handlePeriodTransition(s, periodTransitionInfo);
    }
}

void handleSegmentUriDetails(ABR_SESSION s, const ABR_URI_LIST* uriList) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleSegmentUriDetails(s, uriList);
    }
}

/**
 * Takes a buffer and XORs every byte to simulate bulk localisation
 * This function is reversable, calling it twice on the same buffer will return to the original state
 * @param dataBuffer Buffer to process
 * @param dataLength Length of buffer
 * @param xorValue Value to XOR with
 */
void localiseBuffer(unsigned char *const dataBuffer, const unsigned long dataLength, const unsigned char xorValue) {
    for(unsigned char *pos = dataBuffer; pos != dataBuffer + dataLength; ++pos) {
        *pos ^= xorValue;
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void dumpTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags) {
#else
void dumpTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
#endif
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
#ifdef ABR_USE_STREAM_FLAGS
        session->dumpTS(s, ts, tsLength, streamFlags);
#else
        session->dumpTS(s, ts, tsLength);
#endif
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void streamTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags) {
#else
void streamTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
#endif
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
#ifdef ABR_USE_STREAM_FLAGS
        session->streamTS(s, ts, tsLength, streamFlags);
#else
        session->streamTS(s, ts, tsLength);
#endif

    }
}

// hack to convert TS to PES, assumes one video stream
#ifdef ABR_USE_STREAM_FLAGS
void dumpTS2Pes(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags) {
#else
void dumpTS2Pes(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
#endif
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
#ifdef ABR_USE_STREAM_FLAGS
        session->dumpTS2Pes(s, ts, tsLength, streamFlags);
#else
        session->dumpTS2Pes(s, ts, tsLength);
#endif
    }
}

void dataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->dataIsReady(s, chunkInfo, followingFlush, followingEcmPsiChange);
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
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
        return s->checkUrlProximity(session, url, localThreshold);
    }
    return 0;
}

void AbrRefreshSubchannels(ABR_SESSION s, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->AbrRefreshSubchannels(s, subchannels, noOfSubchans, chunkDurationMs);
    }
}


void AbrRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->AbrRefreshStreams(s, streams, noOfStreams);
    }
}

ABR_PTS_90_KHZ getLastDisplayedPts(ABR_SESSION s) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        return session->getLastDisplayedPts(s);
    }
    return ABR_PTS_90_KHZ_UNDEFINED;
}

abr::porting::vector<EventQueuer> eventQueuers;

void handleStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleStartOfChunk(s, chunkInfo);
    }
}

void handleStartOfChunkedCapture(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleStartOfChunkedCapture(s, chunkInfo);
    }
}

/**
 * Provide a callback for delay start if required.
 * Simply output the ECMs specified to the output so that they appear "in the stream".
 */
void handleDelayStart(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleDelayStart(s, chunkInfo);
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void turnPesIntoTS(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {
#else
void turnPesIntoTS(ABR_SESSION session, const ABR_PES *const pes) {
#endif
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (session) {
#ifdef ABR_USE_STREAM_FLAGS
        s->turnPesIntoTS(session, pes, streamFlags);
#else
        s->turnPesIntoTS(session, pes);
#endif
    }
}

#define DASH_ES

#ifdef ABR_USE_STREAM_FLAGS
void handleAllPes(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags) {
#else
void handleAllPes(ABR_SESSION session, const ABR_PES* const pes) {
#endif

    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
#ifdef ABR_USE_STREAM_FLAGS
        s->handleAllPes(session, pes, streamFlags);
#else
        s->handleAllPes(session, pes);
#endif
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void handlePes(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags) {
#else
void handlePes(ABR_SESSION session, const ABR_PES* const pes) {
#endif
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
#ifdef ABR_USE_STREAM_FLAGS
        s->handlePes(session, pes, streamFlags);
#else
        s->handlePes(session, pes);
#endif
    }
}


void renderData(ABR_SESSION s, const ABR_RENDER_TYPE renderType) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->renderData(s, renderType);
    }
}

void handleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick) {
    LOG_LOW("tick is currently " + abr::porting::lexical_cast<abr::porting::string>(tick));
}

#ifdef ABR_USE_STREAM_FLAGS
void handleAudio(ABR_SESSION s, const ABR_PES *const pes, const unsigned int streamFlags) {
#else
void handleAudio(ABR_SESSION s, const ABR_PES *const pes) {
#endif
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
#ifdef ABR_USE_STREAM_FLAGS
        session->handleAudio(s, pes, streamFlags);
#else
        session->handleAudio(s, pes);
#endif
    }
}

void handleH264(ABR_SESSION s, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleH264(s, pes, nals, nalCount);
    }
}

void handleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleDemuxReady(s, nals, nalCount, audioSpecificConfig);
    }
}

void populateKeyFromRetrievedKey(ABR_SESSION s) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->populateKeyFromRetrievedKey(s);
    }
}

void seekComplete(ABR_SESSION s, const ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, const int lastSeekPosition) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->seekComplete(s, boundaryClipping, lastSeekPosition);
    }
}

void tryForPtsVideo(unsigned char* ptr, size_t length, ABR_PTS_90_KHZ& pts) {
    iso13818_1::PCR ptsAsPcr;
    unsigned short size = 0;
    unsigned char type = 0;
    iso13818_1::TSPacketSC packet(abr::ScatterCursor::makeCursor(ptr, length));
    packet.parsePesHeader(&size, &type, &ptsAsPcr);
    if(ptsAsPcr.isValid()) {
        pts = ptsAsPcr.getBase();
    }
}

void tryForPtsAudio(unsigned char* ptr, size_t length, ABR_PTS_90_KHZ& pts) {
    abr::id3::ID3v2Parser parser;
    pts = ABR_PTS_90_KHZ_UNDEFINED;
    if(parser.parse(abr::ScatterCursor::makeCursor(ptr, length))) {
        pts = parser.getPTS().getBase();
    }
}

void CencDecrypt::decrypt() {
    abr::porting::vector<unsigned char> buffer;
    for (size_t i = 0; i < m_dataLength; ++i) {
        buffer.insert(buffer.end(), m_data[i]._data, m_data[i]._data + m_data[i]._dataLength);
    }

    // Check for crypto++ throwing errors
    try {
        unsigned int bufferOffset = 0;
        for (size_t cencCount = 0; cencCount < m_cencCount; ++cencCount) {
            abr::porting::vector<unsigned char> cencKeyId;
            cencKeyId.insert(cencKeyId.begin(), m_cenc[cencCount]._keyId, m_cenc[cencCount]._keyId + sizeof(m_cenc[cencCount]._keyId));
            DecryptionKeyRetriever::instance().retrieveFromKeyId(m_session, cencKeyId);

            const std::vector<unsigned char> key = DecryptionKeyRetriever::instance().getRetrievedKey(cencKeyId);
            if (!key.empty() && m_cenc[cencCount]._ivSize != 0) {
                CryptoPP::CTR_Mode<CryptoPP::AES>::Decryption decryptor;
                if ((m_cenc[cencCount]._flags & 0x01) != 0) {
                    decryptor.SetKeyWithIV(&key[0], key.size(), m_cenc[cencCount]._iv, m_cenc[cencCount]._ivSize);
                }

                for (size_t i = 0; i < m_cenc[cencCount]._subsampleCount; ++i) {
                    bufferOffset += m_cenc[cencCount].subsamples[i]._clearByteCount;

                    if ((m_cenc[cencCount]._flags & 0x01) == 0) {
                        decryptor.SetKeyWithIV(&key[0], key.size(), m_cenc[cencCount]._iv, m_cenc[cencCount]._ivSize);
                    }

                    // Decrypt the encrypted data
                    if (m_cenc[cencCount].subsamples[i]._encryptedByteCount != 0) {
                        CryptoPP::ArraySink sink(&buffer[bufferOffset], m_cenc[cencCount].subsamples[i]._encryptedByteCount);
                        CryptoPP::ArraySource(&buffer[bufferOffset], m_cenc[cencCount].subsamples[i]._encryptedByteCount, true,
                            new CryptoPP::StreamTransformationFilter(decryptor, new CryptoPP::Redirector(sink)));
                        CryptoPP::lword decryptLength = sink.TotalPutLength();
                        if (decryptLength != m_cenc[cencCount].subsamples[i]._encryptedByteCount) {
                            LOG_ERROR("DECRYPT RESULTED IN SMALLER BUFFER");
                        }
                    }
                    bufferOffset += m_cenc[cencCount].subsamples[i]._encryptedByteCount;
                }
            }
        }
    }
    catch (const CryptoPP::Exception &e) {
        LOG_ERROR("decryption failed! crypto++ threw an error: " + e.what());
    }
    catch (...) {
        LOG_ERROR("decryption failed! crypto++ threw an error - check the decrypt key");
    }

    size_t bufferOffset = 0;
    for (size_t i = 0; i < m_dataLength; ++i) {
        memcpy((void*)m_data[i]._data, &buffer[bufferOffset], m_data[i]._dataLength);
        bufferOffset += m_data[i]._dataLength;
    }
}

PositionChecker::PositionChecker(ABR_SESSION session) : m_session(session) {
    abr::ThreadObject<PositionChecker>::start(*this);
}

PositionChecker::~PositionChecker() {
    {
        abr::porting::mutex::scoped_lock lock(m_condMutex);
        m_signalledToStop = true;
        m_condVar.notify_all();
    }
    abr::ThreadObject<PositionChecker>::join();
}

void PositionChecker::stop() {
    {
        abr::porting::mutex::scoped_lock lock(m_condMutex);
        m_signalledToStop = true;
        m_condVar.notify_all();
    }
    LOG_MESSAGE("Asked PositionChecker thread to stop");
    {
        abr::porting::mutex::scoped_lock lock(m_condMutex);
        m_condVar.wait(lock, abr::porting::make_until_true(m_stopped));
    }
}

void PositionChecker::operator()() {
#ifdef ABR_ENABLE_LOGGING
    int previousPosition = -1;
    unsigned long previousQueryTime = 0;

    bool endThread = false;
    while (!endThread) {
        unsigned long queryStarted = abr::porting::getMillisecondCounter();
        int position = ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT);
        int positionReviewBuffer = ::AbrGetCurrentPosition(m_session, ABR_POSITION_REVIEW_BUFFER_START);
        int positionEnd = ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT);
        unsigned long queryTook = abr::porting::getMillisecondCounter() - queryStarted;

        if (previousPosition == -1) {
            LOG_MILESTONE("Current Position: " + abr::porting::lexical_cast<abr::porting::string>(position)
                + " ms (request took: " + abr::porting::lexical_cast<abr::porting::string>(queryTook) + "ms)"
                + " ReviewBuffer: " + abr::porting::lexical_cast<abr::porting::string>(positionReviewBuffer) + "ms"
                + " FromEnd: " + abr::porting::lexical_cast<abr::porting::string>(positionEnd) + "ms");
        }
        else {
            unsigned long timeSinceLastRequest = queryStarted - previousQueryTime;
            int changeInPosition = position - previousPosition;

            LOG_MILESTONE("Current Position: " + abr::porting::lexical_cast<abr::porting::string>(position)
                + " ms (changed by: " + abr::porting::lexical_cast<abr::porting::string>(changeInPosition)
                + " ms after " + abr::porting::lexical_cast<abr::porting::string>(timeSinceLastRequest)
                + " ms) (request took: " + abr::porting::lexical_cast<abr::porting::string>(queryTook) + "ms)"
                + " ReviewBuffer: " + abr::porting::lexical_cast<abr::porting::string>(positionReviewBuffer) + "ms"
                + " FromEnd: " + abr::porting::lexical_cast<abr::porting::string>(positionEnd) + "ms");
        }

        previousQueryTime = queryStarted;
        previousPosition = position;

        {
            abr::porting::mutex::scoped_lock lock(m_condMutex);
            m_condVar.timed_wait(lock, abr::porting::milliseconds(10000), abr::porting::make_until_true(m_signalledToStop));
            endThread = m_signalledToStop;
        }
    }
#endif // ABR_ENABLE_LOGGING
    LOG_MESSAGE("Stopping PositionChecker thread");
    {
        abr::porting::mutex::scoped_lock lock(m_condMutex);
        m_stopped = true;
        m_condVar.notify_all();
    }
}

AsyncDecrypt::AsyncDecrypt(ABR_SESSION s,
    const ABR_PREPROCESS_INFO *const preProcessInfo,
    unsigned char *const dataBuffer,
    const unsigned long dataLength)
    : AsyncOperation(s)
    , m_startTime(abr::porting::getMillisecondCounter())
    , m_ctrModeDecryption(!_CBCProtection)
    , m_clearContent(false)
{
    m_preprocessInfo = *preProcessInfo;
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(m_session));

#ifdef ABR_INTERNAL_DRM_HANDLING
    // copy IV for async function call
    if (m_preprocessInfo.initialisationVector != NULL) {
        if (m_preprocessInfo.initialisationVectorLength <= 16) {
            memcpy(m_inIV, m_preprocessInfo.initialisationVector, m_preprocessInfo.initialisationVectorLength);
        }
        else {
            memcpy(m_inIV, m_preprocessInfo.initialisationVector, 16);
            m_preprocessInfo.initialisationVectorLength = 16;
            LOG_LOW("Can't use IV, bigger than 16 bytes!");
        }
        m_preprocessInfo.initialisationVector = m_inIV;
    }
    else {
        m_clearContent = true;
    }
    if (m_preprocessInfo.keyId != NULL && m_preprocessInfo.keyIdLength > 0) {
        m_keyId.assign(m_preprocessInfo.keyId, m_preprocessInfo.keyId + m_preprocessInfo.keyIdLength);
    }
#else
    // Get next IV reference
    IVBytes& nextIV = session->ivContainer.getIV(preProcessInfo->streamId);
    // Copy IV to local variable.
    if (m_preprocessInfo.initialisationVectorOverride != NULL) {
        if (static_cast<size_t>(m_preprocessInfo.initialisationVectorOverrideLength) <= sizeof(m_inIV)) {
            memcpy(m_inIV, m_preprocessInfo.initialisationVectorOverride, m_preprocessInfo.initialisationVectorOverrideLength);
        }
        else {
            memcpy(m_inIV, m_preprocessInfo.initialisationVectorOverride, sizeof(m_inIV));
            m_preprocessInfo.initialisationVectorOverrideLength = sizeof(m_inIV);
            LOG_LOW("Can't use IV, bigger than 16 bytes!");
        }
    }
    else {
        // Use previously stored 16 bytes for the IV
        memcpy(m_inIV, &nextIV[0], nextIV.size());
        m_preprocessInfo.initialisationVectorOverrideLength = sizeof(m_inIV);
    }
    m_preprocessInfo.initialisationVectorOverride = m_inIV;
    // Save last 16 bytes as the next IV
    if (dataLength >= nextIV.size()) {
        memcpy(&nextIV[0], dataBuffer + dataLength - nextIV.size(), nextIV.size());
    }

    // As this is asynchronous decryption, copy the key strings.
    if (m_preprocessInfo.drmMetadataEntries != NULL && m_preprocessInfo.drmMetadataEntriesCount > 0) {
        for (int i = 0; i < m_preprocessInfo.drmMetadataEntriesCount; ++i) {
            switch (m_preprocessInfo.drmMetadataTypes[i]) {
            case ABR_DRM_METADATA_CENC_KEYID:
                m_ctrModeDecryption = true;
                m_keyId.assign(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]);
                break;
            case ABR_DRM_METADATA_CENC_PSSH_BOX:
                m_dashPssh.push_back(std::vector<unsigned char>(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]));
                break;
            case ABR_DRM_METADATA_CENC_ALGORITHM:
                m_cencAlgorithm.assign(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]);
                break;
            case ABR_DRM_METADATA_HLS_LICENSE:
                m_hlsCsmLicense.assign(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]);
                break;
            case ABR_DRM_METADATA_HLS_KEY:
                m_hlsKeyTags.push_back(std::string(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]));
                break;
            }
        }

        m_preprocessInfo.drmMetadataEntries = NULL;
        m_preprocessInfo.drmMetadataEntriesCount = 0;
        m_preprocessInfo.drmMetadataLengths = NULL;
        m_preprocessInfo.drmMetadataTypes = NULL;
    }

    const std::string method("METHOD");
    const std::string uri("URI");
    const std::string keyformat("KEYFORMAT");
    const abr::StringOverlay defaultKeyFormat("identity", strlen("identity"));
    bool seenKeyTagVGDRM = false;
    for (std::vector<std::string>::const_iterator keyTag = m_hlsKeyTags.begin(); keyTag != m_hlsKeyTags.end(); ++keyTag) {
        const std::string::size_type colon = keyTag->find(':');
        if (colon != std::string::npos) {
            abr::StringOverlay tagAttribues(keyTag->c_str() + colon, keyTag->size() - colon);
            abr::m3u8::M3u8Tag::NVPCSVListParameter tagParser;
            abr::m3u8::M3u8Tag::NVPCSVListParameter::ResultType attributes;
            if (tagParser(tagAttribues, attributes)) {
                abr::StringOverlay uriStr = attributes[abr::StringOverlay(uri.c_str(), uri.size())];
                const abr::StringOverlay methodStr = attributes[abr::StringOverlay(method.c_str(), method.size())];

                if (methodStr == "AES-128") {
                    m_ctrModeDecryption = false;
                }
                if (methodStr == "SAMPLE-AES") {
                    m_ctrModeDecryption = false;
                }

                abr::StringOverlay keyFormatStr = attributes[abr::StringOverlay(keyformat.c_str(), keyformat.size())];
                if (keyFormatStr.empty()) {
                    // no KEYFORMAT is the same as "identity" KEYFORMAT
                    keyFormatStr = defaultKeyFormat;
                }
                else {
                    keyFormatStr.dequote('"');
                }
                bool ignoreKeyTag = false;
                if (keyFormatStr == abr::m3u8::VGDRM_KEYFORMAT) {
                    // Matched VG-DRM GUID
                    seenKeyTagVGDRM = true;
                }
                else if (keyFormatStr != defaultKeyFormat) {
                    // Not VG-DRM, not identity
                    ignoreKeyTag = true;
                }
                else {
                    // identity KEYFORMAT, allowed if no VG-DRM key seen
                    if (seenKeyTagVGDRM) {
                        ignoreKeyTag = true;
                    }
                }
                if (!uriStr.empty()) {
                    uriStr.dequote('"');
                }

                if (!ignoreKeyTag && !uriStr.empty()) {
                    m_keyUri.assign(uriStr.begin(), uriStr.end());
                }
            }
        }
    }
    if (m_hlsKeyTags.empty() && m_keyId.empty()) {
        m_clearContent = true;
    }
#endif
    m_dataBuffer = dataBuffer;
    m_dataLength = dataLength;

    if (!m_clearContent) {
        if (!m_keyId.empty()) {
            // start keyId fetch
            LOG_LOW("Fetching key with KeyId: " + abr::porting::formatUUID(&m_keyId[0], m_keyId.size()));
            DecryptionKeyRetriever::instance().retrieveFromKeyId(s, m_keyId);
        }
        else {
            if (!m_keyUri.empty() && m_keyUri.find("http://") != 0) {
                if (!session->latestKeyUrl.empty()) {
                    LOG_LOW("Got KeyUrl from key tags but is not absolute, ignoring! \'" + m_keyUri + "\' ");
                    m_keyUri.clear();
                }
                else {
                    LOG_LOW("Got KeyUrl from key tags but is not absolute, will not work without KeyStore keyid: \'" + m_keyUri + "\' ");
                }
            }

            if (m_keyUri.empty()) {
                if (!session->latestKeyUrl.empty()) {
                    LOG_LOW("Got latest KeyUrl from callback: " + session->latestKeyUrl);
                    m_keyUri = session->latestKeyUrl;
                }
            }
            else {
                LOG_LOW("Got KeyUrl from key tags: " + m_keyUri);
            }
            if (!m_keyUri.empty()) {
                // start uri fetch
                LOG_LOW("Fetching key with KeyUrl: " + m_keyUri);
                DecryptionKeyRetriever::instance().retrieveFromKeyTagUrl(s, m_keyUri);
            }
        }
    }
}

AsyncDecrypt::~AsyncDecrypt() {
}

void AsyncDecrypt::operator()() {
    abr::SessionLogGuard logGuard(m_session);

    int preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;
    unsigned long decryptedBufferLength = 0;
    std::vector<byte> decryptionKey;

    if (!m_clearContent) {
        if (!m_keyId.empty()) {
            // get keyId - should have already been fetched and be waiting, will block until retrieved if downlaod in progress
            const std::vector<unsigned char> key = DecryptionKeyRetriever::instance().getRetrievedKey(m_keyId);
            if (!key.empty()) {
                LOG_LOW("Got key from KeyId: " + abr::porting::formatUUID(&m_keyId[0], m_keyId.size()) +
                        " -> " + abr::porting::formatHex(&key[0], key.size()));
                decryptionKey = key;
            }
        } else {
            if (!m_keyUri.empty()) {
                const std::vector<unsigned char> key = DecryptionKeyRetriever::instance().getRetrievedKey(m_keyUri);
                if (!key.empty()) {
                    LOG_LOW("Got key from Url: " + m_keyUri +
                            " -> " + abr::porting::formatHex(&key[0], key.size()));
                    decryptionKey = key;
                }
            }
        }

        SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(m_session));
        if (decryptionKey.empty() && !session->decryptKey.empty()) {
            LOG_LOW("Using configured key: " + abr::porting::formatHex(&session->decryptKey[0], session->decryptKey.size()));
            decryptionKey = session->decryptKey;
        }

        if (decryptionKey.empty()) {
            LOG_ERROR("No Decryption Key!");
        }
    }

#ifdef ABR_INTERNAL_DRM_HANDLING
    // ivRef and ivLen will be always valid
    const unsigned char*& ivRef = m_preprocessInfo.initialisationVector;
    int& ivLen = m_preprocessInfo.initialisationVectorLength;
#else
    if(m_preprocessInfo.initialisationVectorOverrideLength == 0 ) {
        m_preprocessInfo.initialisationVectorOverride = m_inIV;
        m_preprocessInfo.initialisationVectorOverrideLength = sizeof(m_inIV);
    }
    // ivRef and ivLen will be only valid for the first fragment.
    const unsigned char*& ivRef = m_preprocessInfo.initialisationVectorOverride;
    int& ivLen = m_preprocessInfo.initialisationVectorOverrideLength;

#endif

    // sanity checks for encryption flags
    // Only for normal playback because seeking can trigger these asserts
    if(options.testScenario == Options::normalPlayback)
    {
        SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(m_session));
        const ABR_ENCRYPTION_FLAGS previousFlags = session->lastDecryptFlags[m_preprocessInfo.streamId];
        const bool previousHadFirst = ((previousFlags & ABR_FIRST_ENCRYPTED_SECTION) != 0); (void)previousHadFirst;
        const bool previousHadLast = ((previousFlags & ABR_LAST_ENCRYPTED_SECTION) != 0); (void)previousHadLast;
        const bool currentHasFirst = ((m_preprocessInfo.sectionInfoFlag & ABR_FIRST_ENCRYPTED_SECTION) != 0); (void)currentHasFirst;
        const bool currentHasLast = ((m_preprocessInfo.sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION) != 0); (void)currentHasLast;
        session->lastDecryptFlags[m_preprocessInfo.streamId] = (ABR_ENCRYPTION_FLAGS)m_preprocessInfo.sectionInfoFlag;
        if (previousHadLast) {
            // last flag before, must be first now
            LOG_ASSERT(currentHasFirst == true, "ABR_FIRST_ENCRYPTED_SECTION must follow ABR_LAST_ENCRYPTED_SECTION");
        }
        LOG_ASSERT(m_preprocessInfo.sectionInfoFlag != ABR_CLEAR_FLAGS_ENCRYPTED_SECTION, "ABR_CLEAR_FLAGS_ENCRYPTED_SECTION in preprocess call?");
    }
    // sanity check config sizes
    if(m_dataBuffer != NULL && m_dataLength > 0) {
        LOG_ASSERT(m_dataLength <= options.decryptBlockSizeMax, "Decrypt block larger than maximum");
        if (!(m_preprocessInfo.sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION)) {
            LOG_ASSERT(m_dataLength >= options.decryptBlockSizeMin, "Decrypt block smaller than minimum");
        }
    }

    // We can only decrypt if we have an iv...
    if ((!m_clearContent && ivLen > 0 && !decryptionKey.empty())) {

        if (m_preprocessInfo.sectionInfoFlag & ABR_FIRST_ENCRYPTED_SECTION) {
            if (m_ctrModeDecryption) {
                if (!m_keyId.empty()) {
                    LOG_LOW("CTR Decryption using KID: " + abr::porting::formatUUID(&m_keyId[0], m_keyId.size()));
#ifdef ABR_INTERNAL_DRM_HANDLING
#else
                    if (!m_cencAlgorithm.empty()) {
                        LOG_LOW("Decryption algorithm is " + m_cencAlgorithm);
                    }
#endif
                } else {
                    LOG_WARNING("CTR Decryption without KID!");
                }
#ifdef ABR_INTERNAL_DRM_HANDLING
#else
                int count = 0;
                for (std::vector<std::vector<unsigned char> >::const_iterator pssh = m_dashPssh.begin(); pssh != m_dashPssh.end(); ++pssh, ++count) {
                    LOG_LOW("PSSH " + abr::porting::lexical_cast<abr::porting::string>(count) + ":" +
                            " data len=" + abr::porting::lexical_cast<abr::porting::string>(pssh->size()) +
                            " base64=" + abr::Base64Encoder::fromArray(&(*pssh)[0], pssh->size()));
                }
#endif
            } else {
                LOG_MILESTONE("AES-128-CBC Decryption");
#ifdef ABR_INTERNAL_DRM_HANDLING
#else
                if (!m_hlsCsmLicense.empty()) {
                    LOG_MILESTONE("Got new license from CSM: " + m_hlsCsmLicense);
                    LOG_ASSERT(m_hlsCsmLicense.find(SessionCreator::VGDRM_LicenseStr) == 0, "CSM license must start with this identifier");
                }
                int count = 0;
                for (std::vector<std::string>::const_iterator keyTag = m_hlsKeyTags.begin(); keyTag != m_hlsKeyTags.end(); ++keyTag, ++count) {
                    LOG_LOW("KeyTag " + abr::porting::lexical_cast<abr::porting::string>(count) + ": " + *keyTag);
                }
#endif
            }
        }

        // Check for crypto++ throwing errors
        try {
            if(!m_ctrModeDecryption) { // HLS
                // Only the last decryptable chunk will be padded
                CryptoPP::BlockPaddingSchemeDef::BlockPaddingScheme padding = CryptoPP::BlockPaddingSchemeDef::NO_PADDING;
                if (m_preprocessInfo.sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION) {
                    padding = CryptoPP::BlockPaddingSchemeDef::PKCS_PADDING;
                }

                // Do the decrypt
                CryptoPP::CBC_Mode<CryptoPP::AES>::Decryption decryptor;
                decryptor.SetKeyWithIV(reinterpret_cast<byte*>(&(decryptionKey[0])), decryptionKey.size(), ivRef, ivLen);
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
            } else { // CENC / PIFF
                CryptoPP::CTR_Mode<CryptoPP::AES>::Decryption decryptor;
                decryptor.SetKeyWithIV(reinterpret_cast<byte*>(&(decryptionKey[0])), decryptionKey.size(), ivRef, ivLen);
                CryptoPP::ArraySink sink(m_dataBuffer, m_dataLength);
                CryptoPP::ArraySource(m_dataBuffer, m_dataLength, true, new CryptoPP::StreamTransformationFilter(decryptor, new CryptoPP::Redirector(sink)));
                CryptoPP::lword decryptLength = sink.TotalPutLength();
                if(decryptLength != m_dataLength) {
                    LOG_ERROR("DECRYPT RESULTED IN SMALLER BUFFER");
                }
                decryptedBufferLength = static_cast<unsigned long>(decryptLength);
            }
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

    if (options.decryptionCalculatesReferencePTS &&
        preprocessingResult != ABR_PREPROCESS_RESULT_FAILED &&
        m_preprocessInfo.referencePts == ABR_PTS_90_KHZ_UNDEFINED &&
        decryptedBufferLength > 0) {

        if (!m_ctrModeDecryption) { // HLS
            // This is the first portion of a downloadable segment, try and get a pts.
            ABR_PTS_90_KHZ pts = ABR_PTS_90_KHZ_UNDEFINED;
            int reqTsHits = (m_dataLength / iso13818_1::TS_PACKET_SIZE);
            if (reqTsHits > 5) {
                reqTsHits = 5;
            }
            bool isTS = true;
            for (int idx = 0; idx < reqTsHits; ++idx) {
                if (m_dataBuffer[idx] != iso13818_1::SYNC_BYTE) {
                    isTS = false;
                    break;
                }
            }
            bool isID3 = true;
            for (int idx = 0; idx < reqTsHits; ++idx) {
                if (m_dataBuffer[idx] == 'I') {
                    isID3 = false;
                    break;
                }
            }

            abr::ScatterCursor cursor = abr::ScatterCursor::makeCursor(m_dataBuffer, decryptedBufferLength);
            if (isTS) {
                while (pts == ABR_PTS_90_KHZ_UNDEFINED && cursor.getRemainingBytes() > iso13818_1::TS_PACKET_SIZE) {
                    iso13818_1::TSPacketSC packet(cursor);
                    iso13818_1::PCR ptsAsPcr;
                    unsigned short size = 0;
                    unsigned char type = 0;
                    packet.parsePesHeader(&size, &type, &ptsAsPcr);
                    if (ptsAsPcr.isValid()) {
                        pts = ptsAsPcr.getBase();
                    }
                    cursor.move(iso13818_1::TS_PACKET_SIZE);
                }
            } else if (isID3) {
                abr::id3::ID3v2Parser parser;
                pts = ABR_PTS_90_KHZ_UNDEFINED;
                if (parser.parse(cursor)) {
                    pts = parser.getPTS().getBase();
                }
            } else {
                // encrypted data?
            }
            m_preprocessInfo.referencePts = pts;
        } else {
            // DASH
            // Can't provide reference PTS value for ISO-BMFF content
        }
    }

    if(preprocessingResult == ABR_PREPROCESS_RESULT_SUCCESS && options.simulateBulkLocalisation) {
        localiseBuffer(m_dataBuffer, decryptedBufferLength, nextXorPreprocessValue);
        if(ivLen > 0) {
            memset(const_cast<unsigned char*>(ivRef), nextXorPreprocessValue, ivLen);
        } else {
            memset(m_outIV, nextXorPreprocessValue, 16);
            ivRef = m_outIV;
            ivLen = 16;
        }
        if (m_preprocessInfo.sectionInfoFlag & ABR_LAST_ENCRYPTED_SECTION) {
            ++nextXorPreprocessValue;
            if(nextXorPreprocessValue == 0) {
                nextXorPreprocessValue = 1;
            }
        }
    }

    if(preprocessingResult == ABR_PREPROCESS_RESULT_SUCCESS && options.decryptionMinimumDelay > 0) {
        unsigned long now = abr::porting::getMillisecondCounter();
        if(now - m_startTime < options.decryptionMinimumDelay) {
            LOG_MESSAGE("Slowing Decrypt to reach minimum delay");
            abr::porting::sleep(options.decryptionMinimumDelay - (now - m_startTime));
        }
    }

    // Notify ABR that decryption is done
    {
        ABR_PREPROCESS_INFO info;
        memset(&info, 0, sizeof(ABR_PREPROCESS_INFO));
        info.streamId = m_preprocessInfo.streamId;
        info.referencePts = m_preprocessInfo.referencePts;
        info.sectionInfoFlag = m_preprocessInfo.sectionInfoFlag;
#ifdef ABR_INTERNAL_DRM_HANDLING
        info.initialisationVector = ivRef;
        info.initialisationVectorLength = ivLen;
#else
        info.initialisationVectorOverride = ivRef;
        info.initialisationVectorOverrideLength = ivLen;
#endif
        AbrNotifyPreProcessingComplete(m_session, preprocessingResult, &info, decryptedBufferLength);
    }
}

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
int preProcessAsync(ABR_SESSION s, const ABR_PREPROCESS_INFO *const preProcessInfo, const unsigned char *const sourceData,
    unsigned char *const intermediateBuffer, unsigned char *const destinationBuffer, const unsigned long dataLength, ABR_PREPROCESS_RESULT *const result)
{
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        return session->preProcessAsync(s, preProcessInfo, sourceData, intermediateBuffer, destinationBuffer, dataLength, result);
    }
    return 0;
}

void handleKeyUriChange(ABR_SESSION s, const char *const uri) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleKeyUriChange(s, uri);
    }
}

AsyncLicense::AsyncLicense(ABR_SESSION s,
                           const ABR_PREPROCESS_INFO *const preProcessInfo,
                           int numberOfPreProcessInfo)
    : AsyncOperation(s)
{
    for (int i = 0; i < numberOfPreProcessInfo; ++i) {
#ifdef ABR_INTERNAL_DRM_HANDLING
#else
        // As this is asynchronous decryption, copy the key strings.
        if (preProcessInfo[i].drmMetadataEntries != NULL && preProcessInfo[i].drmMetadataEntriesCount > 0) {
            info streamInfo;
            for (int j = 0; j < preProcessInfo[i].drmMetadataEntriesCount; ++j) {
                switch (preProcessInfo[i].drmMetadataTypes[j]) {
                case ABR_DRM_METADATA_CENC_KEYID:
                    streamInfo.keyId.push_back(
                        std::vector<unsigned char>(
                            preProcessInfo[i].drmMetadataEntries[j],
                            preProcessInfo[i].drmMetadataEntries[j] + preProcessInfo[i].drmMetadataLengths[j]
                            )
                    );
                    // start early keyId fetch
                    DecryptionKeyRetriever::instance().retrieveFromKeyId(m_session, streamInfo.keyId.back());
                    break;
                case ABR_DRM_METADATA_CENC_PSSH_BOX:
                    streamInfo.pssh.push_back(
                        std::vector<unsigned char>(
                            preProcessInfo[i].drmMetadataEntries[j],
                            preProcessInfo[i].drmMetadataEntries[j] + preProcessInfo[i].drmMetadataLengths[j]
                            )
                    );
                    break;
                case ABR_DRM_METADATA_HLS_LICENSE:
                case ABR_DRM_METADATA_HLS_KEY:
                    break;
                }
            }
            streamToInfo[preProcessInfo[i].streamId] = streamInfo;
        }
#endif
    }

}

AsyncLicense::~AsyncLicense() {}

void AsyncLicense::operator()() {
    abr::SessionLogGuard logGuard(m_session);
    LOG_MILESTONE("License acquisition notification");
    int count;
    for (std::map<int, info>::const_iterator it = streamToInfo.begin(); it != streamToInfo.end(); ++it) {
        LOG_LOW("StreamId: " + abr::porting::lexical_cast<abr::porting::string>(it->first));
        count = 0;
        for (std::vector<std::vector<unsigned char> >::const_iterator keyId = it->second.keyId.begin(); keyId != it->second.keyId.end(); ++keyId, ++count) {
            LOG_LOW("Default KID " + abr::porting::lexical_cast<abr::porting::string>(count) +
                    ": " + abr::porting::formatUUID(&(*keyId)[0], keyId->size()));
        }
        count = 0;
        for (std::vector<std::vector<unsigned char> >::const_iterator pssh = it->second.pssh.begin(); pssh != it->second.pssh.end(); ++pssh, ++count) {
            const unsigned char* const psshData = &(*pssh)[0];

            LOG_LOW("PSSH " + abr::porting::lexical_cast<abr::porting::string>(count) + ":" +
                    " data len=" + abr::porting::lexical_cast<abr::porting::string>(pssh->size()) +
                    " base64=" + abr::Base64Encoder::fromArray(psshData, pssh->size()));

            // Test PlayReady PRO extraction from PSSH
            unsigned int proSize = 0;
            unsigned char *pro = PrCencFindPRO(psshData, psshData + pssh->size(), &proSize);

            if (pro != NULL && proSize >= 6) {
                LOG_LOW("Found PlayReady Header Object in PSSH data");
                // based on Microsoft PlayReady Header Object documentation
                // Length, DWORD, 32 bits LE
                unsigned int proLength = pro[0] + (pro[1] << 8) + (pro[2] << 16) + (pro[3] << 24);
                if (proSize == proLength) {
                    // Record Count, WORD, 16 bits LE
                    int recordCount = pro[4] + (pro[5] << 8);
                    // Records (variable)
                    unsigned char *record = pro + 6;
                    for (int i = 0; i < recordCount; ++i) {
                        // Record Type, WORD, 16 bits LE
                        int recType = record[0] + (record[1] << 8);
                        // Record Length, WORD, 16 bits LE
                        int recLength = record[2] + (record[3] << 8);
                        // Record Value (variable)
                        switch (recType)
                        {
                        case 1:
                        {
                            LOG_LOW("PlayReady PRO " + abr::porting::lexical_cast<abr::porting::string>(i) + ": Rights Management Header");
                            // proof of concept extraction of WRMHEADER xml data
                            abr::porting::string wrm;
                            unsigned char *wrm_utf16 = record + 4;
                            for (int j = 0; (j < recLength/2) && (wrm_utf16 + 2*j+1 < (psshData + pssh->size())); ++j) {
                                int ch_utf16 = wrm_utf16[2 * j] + (wrm_utf16[2 * j + 1] << 8);
                                // convert utf-16 to ASCII (lossy)
                                wrm.push_back((ch_utf16 <= 127) ? ch_utf16 : '?');
                            }
                            LOG_LOW(wrm);
                        }
                        break;
                        case 2:
                            LOG_LOW("PRO " + abr::porting::lexical_cast<abr::porting::string>(i) + ": Reserved");
                            break;
                        case 3:
                            LOG_LOW("PRO " + abr::porting::lexical_cast<abr::porting::string>(i) + ": Embedded license store");
                            break;
                        default:
                            LOG_LOW("PRO " + abr::porting::lexical_cast<abr::porting::string>(i) + ": Unknown record");
                            break;
                        }
                        record = record + 4 + recLength;
                        if (record >= pro + proSize || record >= psshData + pssh->size()) {
                            break;
                        }
                    }
                }
            }
        }
    }
    abr::porting::sleep(10);
    ::AbrNotifyLicenseAcquisitionComplete(m_session, ABR_LICENSE_ACQUISITION_SUCCESSFUL);
}

ABR_LICENSE_ACQUISITION_STATUS licenseAcquisition(ABR_SESSION s, const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreprocessInfo) {

    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        return session->licenseAcquisition(s, preProcessInfo, numberOfPreprocessInfo);
    }
    return ABR_LICENSE_ACQUISITION_NOT_NEEDED;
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
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleDeliveryModeChangeCompleteNotification(s, oldDeliveryMode, newDeliveryMode);
    }
}

/**
 * Callback to handle a flush-complete notification
 */
void handleFlushCompleteNotification(ABR_SESSION s) {
    SessionCreator* session = static_cast<SessionCreator*>(::AbrGetUserData(s));
    if (session) {
        session->handleFlushCompleteNotification(s);
    }
}

void makeDirectories(const std::string& dirs) {
#ifdef WIN32
    std::string directories = dirs;
    std::string mkdirCall;
    while(!directories.empty()) {
        std::string folder = directories.substr(0, directories.find('/'));
        {
            // Create the directory
            if(mkdirCall.empty()) {
                mkdirCall = folder;
            } else {
                mkdirCall += '\\';
                mkdirCall += folder;
            }
            DWORD folderAttributes = ::GetFileAttributes(mkdirCall.c_str());
            if(folderAttributes != INVALID_FILE_ATTRIBUTES && ((folderAttributes & FILE_ATTRIBUTE_DIRECTORY) == FILE_ATTRIBUTE_DIRECTORY)) {
                // already exists
            } else {
                ::CreateDirectory(mkdirCall.c_str(), NULL);
            }
        }
        if(directories.find('/') != std::string::npos) {
            directories = directories.substr(directories.find('/') + 1);
        } else {
            directories.clear();
        }
    }
#else
    // Create the content directory
    std::string mkDirCmd = std::string("mkdir -p \"") + dirs + "\"";
    int rc = system(mkDirCmd.c_str());
    (void)rc;
#endif
}

/**
 * Download callback to notify host app when the segment proximity has changed
 * @param[in] session handle to the current abr session
 * @param[in] oldProximity The previous proximity value
 * @param[in] newProximity The current proximity value
 * @return A value indicating whether playback should continue
 */
ABR_HANDLE_PROXIMITY_CHANGE_RETURNS handleProximityChange(ABR_SESSION session, const int oldProximity, const int newProximity) {
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
        return s->handleProximityChange(session, oldProximity, newProximity);
    }
    return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
}

void flushChunkTokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY* tokens, const int tokenCount) {
    SessionCreator* s = static_cast<SessionCreator*>(::AbrGetUserData(session));
    if (s) {
        s->flushChunkTokens(session, tokens, tokenCount);
    }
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
    if (keyStr.find(',') != std::string::npos) {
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
    }
    else {
        if (!abr::porting::hexStringToBytes(keyStr, key)) {
            LOG_ERROR("Failed converting key to hex: \'" + keyStr + "\'");
        }
    }
    if (!key.empty()) {
        LOG_LOW("Parsed DecryptKey from options");
    }
}

void parseStaticKeyIdMap(const std::map<std::string, std::string>& keyIdMap) {
    bool parseError = false;
    DecryptionKeyRetriever::KeyIdToKeyMap staticKeyIdMap;

    for (std::map<std::string, std::string>::const_iterator entry = keyIdMap.begin(); !parseError && entry != keyIdMap.end(); ++entry) {
        std::vector<unsigned char> keyid;
        std::vector<unsigned char> keyValue;
        if (abr::porting::hexStringToBytes(entry->first, keyid) && abr::porting::hexStringToBytes(entry->second, keyValue)) {
            staticKeyIdMap.insert(std::make_pair(keyid, keyValue));
        } else {
            LOG_ERROR("Failed converting to hex: \'" + entry->first + "\':\'" + entry->second + "\'");
            parseError = true;
        }
    }
    if (!parseError) {
        LOG_LOW("Parsed static KeyId mapping from options");
        DecryptionKeyRetriever::instance().setStaticKeyIdMap(staticKeyIdMap);
    }
}

// Makes copies of the config structure before passing in to ABR Client
// If ABR Client does not make copies it will access invalid locations
ABR_SESSION_CONFIG getConfig() {
    ABR_SESSION_CONFIG conf;
    Config::get().setupConfig(conf);
    return conf;
}

int main(int argc, char* argv[]) {
    const unsigned long timeTesterStarted = abr::porting::getMillisecondCounter();
    int rc = Config::get().munchCLOptions(argc, argv);
    if (rc)
        return rc;

    if (options.clearLogFile) {
        // blank out log file
        FILE *const fh = fopen("tester.log", "w");
        if (fh != NULL) {
            fclose(fh);
        }
    }

    // set up logging to go to the console
#ifdef WIN32
    ::AbrSetLoggerEx(&consoleOutputExNoColor, -1);
#else
    bool _color = options.colorOption == 1 ? /* 1: auto */ isatty(fileno(stdout)) : /* 2: force color, 0 no color */ (options.colorOption == 2);
    ::AbrSetLoggerEx(_color ? &consoleOutputExColor : &consoleOutputExNoColor, -1);
#endif

#ifdef TESTER_ENABLE_WEB_INTERFACE
    WebInterface webInterface;
#endif

    LOG_MILESTONE("Tester - Unsupported ABR-Client test application");
    {
        char startupTimeString[20];
        time_t now = time(NULL);
        strftime(startupTimeString, sizeof(startupTimeString), "%d-%m-%Y %H:%M:%S", gmtime(&now));
        LOG_MILESTONE("Tester - Program start at " + startupTimeString);
    }


    if (!options.staticKeyIdTable.empty()) {
        parseStaticKeyIdMap(options.staticKeyIdTable);
    }
    if (!options.keystoreHost.empty()) {
        DecryptionKeyRetriever::instance().setKeyStoreHost(options.keystoreHost);
    }

    if (options.useAsyncInterface) {
        LOG_MILESTONE("Requesting Async Http Client");
        ::AbrSetHttpApiType(ABR_HTTP_ASYNC_TYPE);

        int controls = 0;
        controls |= (options.useAsyncCircularBuffer) ? ABR_TEST_HTTP_USE_CIRCULAR_MEMORY : ABR_TEST_HTTP_USE_MALLOC_MEMORY;
        controls |= (options.useAsyncHttpFrees) ? ABR_TEST_HTTP_FREE_ALWAYS_ASYNC : ABR_TEST_HTTP_FREE_ALWAYS_SYNC;
        // Using internal control knobs for our HttpClient, not a public interface!
        TestEnableHttpAsyncControl(controls);
    } else {
        LOG_MILESTONE("Requesting Sync Http Client");
        ::AbrSetHttpApiType(ABR_HTTP_SYNC_TYPE);
    }

#ifdef TESTER_ENABLE_WEB_INTERFACE
    if (options.webPort < -1 || options.webPort > 65535) {
        LOG_ERROR("Invalid port number specified for web interface.");
    } else if (options.webPort != -1) {
        webInterface.run(options.webPort);
    } else {
#endif

        // Add the delivery verifier (slows things down)
        // abr::porting::shared_ptr<ReceiveProxy> deliveryVerifier(new DeliveryVerifier);
        // AbrDeliverProxySingleton::instance().addProxy(static_cast<DeliveryVerifier*>(deliveryVerifier.get()));
        // AbrReceiveProxySingleton::instance().addProxy(deliveryVerifier);

        bool showHelp = true;

        if (!options.mUri.empty()) {
            char ** headers = NULL;

            ::memset(&callbacks, 0, sizeof(callbacks));;
            callbacks._startOfContent = &catchStartData;
            callbacks._endOfChunk = &catchEndChunk;
            callbacks._statusCatcher = &catchStatusNotification;
            callbacks._handleStatistics = options.setHandleStatistics ? &exposeStats : 0;
            callbacks._network._startOfAssetDownload = &catchStartTransfer;
            callbacks._handleStreamingReady = &dataIsReady;
            callbacks._refreshSubchannels = &AbrRefreshSubchannels;
            callbacks._refreshStreams = &AbrRefreshStreams;
            callbacks._demux._handleAllPes = &handlePes; // for subtitle data or alternative audio streams
            callbacks._startOfChunk = &handleStartOfChunk;
            if (options.getLastDisplayPtsCallbackAvailable) {
                callbacks._getLastDisplayPts = &getLastDisplayedPts;
            }
            callbacks._handleReviewBufferExpiring = &handleReviewBufferExpiring;
            callbacks._network._endOfAssetDownload = &catchEndTransfer;
            callbacks._endOfContent = &catchEndData;
            callbacks._handleIndexingRetrievalError = &handleIndexRetrievalError;
            callbacks._handleContentRetrievalError = &handleContentRetrievalError;
            callbacks._handleDeliveryModeChangeCompleteNotification = &handleDeliveryModeChangeCompleteNotification;
            callbacks._handleFlushCompleteNotification = &handleFlushCompleteNotification;
            callbacks._licenseAcquisition = &licenseAcquisition;
            callbacks._seekComplete = &seekComplete;
            callbacks._handlePeriodTransition = &handlePeriodTransition;
            callbacks._handleSegmentUriDetails = &handleSegmentUriDetails;

            // Tester doesn't really support the chunk token / unpaced mode - needs to know the last displayed PTS
            // callbacks._flushChunkTokens = &flushChunkTokens;

            // Decide on preprocessing
            if (options.preProcessType == 1) {
                callbacks._network._preProcessAsync = &preProcessAsync;
                callbacks._network._handleKeyUriChange = &handleKeyUriChange;
            }

            // SessionCreators are created first in order to set their output
            // but the ABR sessions won't start until the callbacks are properly set.
            ABR_SESSION_CONFIG cfg = getConfig();

            if (!options.privateHeaders.empty()) {
                cfg._numberOfAdditionalPrivateHeaders = options.privateHeaders.size();
                headers = (char **)malloc(options.privateHeaders.size() * sizeof(char *));
                std::vector<std::string>::const_iterator header = options.privateHeaders.begin();
                for (unsigned int ctr = 0U; (ctr < options.privateHeaders.size()) && (header != options.privateHeaders.end()); ctr++) {
                    headers[ctr] = const_cast<char*>(header->c_str());
                    ++header;
                }
                cfg._additionalPrivateHeaders = headers;
            }

            for (size_t sessionCount = 0; sessionCount < options.numberOfSessions; ++sessionCount) {
                abr::porting::shared_ptr<SessionCreator> session(new SessionCreator(sessionCount, cfg, timeTesterStarted));
                sessions.push_back(session);
            }

            // Process the outputs and set the output callbacks.
            bool useChunkCapture = false;
            for (abr::porting::map<unsigned int, std::string>::const_iterator it = options.mDump.begin(); it != options.mDump.end(); ++it) {
                const char* dumpStr = it->second.c_str();
                if (_strnicmp(dumpStr, "udp://", 6) == 0) {
                    callbacks._handleData = &streamTS;
                    std::string socket = it->second.substr(6);
                    std::string port;
                    size_t pos = socket.find(':');
                    if (pos != std::string::npos) {
                        port = socket.substr(pos + 1);
                        socket = socket.substr(0, pos);
                    }
                    sessions[it->first]->_udpSocket = setupSocket(socket.c_str(), !port.empty() ? ::atoi(port.c_str()) : 5001);
                }
                else if (_strnicmp(dumpStr, "ves://", 6) == 0) {
                    callbacks._demux._handleTick = &handleDemuxTick;
                    callbacks._demux._handleH264Video = &handleH264;
                    callbacks._demux._handleReady = &handleDemuxReady;
                    sessions[it->first]->_dumpFile = ::fopen(dumpStr + 6, "wb");
                }
                else if (_strnicmp(dumpStr, "aes://", 6) == 0) {
                    callbacks._demux._handleTick = &handleDemuxTick;
                    callbacks._demux._handleAudioPes = &handleAudio;
                    callbacks._demux._handleReady = &handleDemuxReady;
                    sessions[it->first]->_dumpFile = ::fopen(dumpStr + 6, "wb");
                }
                else if (_strnicmp(dumpStr, "rawEs://", 8) == 0) {
                    callbacks._demux._handleTick = &handleDemuxTick;
                    callbacks._demux._handleAllPes = handleAllPes;
                    callbacks._demux._handleReady = &handleDemuxReady;
                    std::string filename = dumpStr + 8;
                    sessions[it->first]->_dumpFile = ::fopen(filename.c_str(), "wb");
                    sessions[it->first]->_dumpFile_audio.open((filename + ".audio").c_str(), std::ios::binary | std::ios::out);
                    sessions[it->first]->_dumpFile_video.open((filename + ".video").c_str(), std::ios::binary | std::ios::out);
                    sessions[it->first]->_dumpFile_subtitle.open((filename + ".subs").c_str(), std::ios::binary | std::ios::out);
                }
                else if (_strnicmp(dumpStr, "pes", 3) == 0) {
                    callbacks._demux._handleTick = &handleDemuxTick;
                    callbacks._demux._handleAllPes = handlePes;
                    callbacks._demux._handleReady = &handleDemuxReady;
                    callbacks._handleData = &dumpTS2Pes;
                    if (_strnicmp(dumpStr, "pes+udp://", 7) == 0) {
                        std::string socket = it->second.substr(10);
                        std::string port;
                        size_t pos = socket.find(':');
                        if (pos != std::string::npos) {
                            port = socket.substr(pos + 1);
                            socket = socket.substr(0, pos);
                        }
                        sessions[it->first]->_udpSocket = setupSocket(socket.c_str(), !port.empty() ? ::atoi(port.c_str()) : 5001);
                    }
                    else {
                        sessions[it->first]->_dumpFile = ::fopen(dumpStr + 6, "wb");
                    }
                }
                else {
                    sessions[it->first]->_dumpFile = ::fopen(dumpStr, "wb");
                    if (sessions[it->first]->_dumpFile != 0) {
                        callbacks._handleData = &dumpTS;
                        if (options.delayStart == 0) {
                            //no need to do segmented output to file ... just get whole chunks and maintain a fake timer
                            if (options.getLastDisplayPtsCallbackAvailable) {
                                callbacks._getLastDisplayPts = &getLastDisplayedPts;
                            }
                            callbacks._startOfChunk = &handleStartOfChunk;
                        }
                        else {
                            callbacks._handleDelayStart = &handleDelayStart;
                        }

                    }
                    else {
#ifdef WIN32
                        if (FALSE == ::CreateDirectoryA(dumpStr, 0)) {
                            if (ERROR_ALREADY_EXISTS == ::GetLastError()) {
                                useChunkCapture = true;
                            }
                        }
                        else {
                            useChunkCapture = true;
                        }
#else
                        useChunkCapture = mkdir(dumpStr, 0755) || errno == EEXIST;
#endif
                        if (useChunkCapture) {
                            SessionCreator::captureDirectory = dumpStr;
                            callbacks._startOfChunk = &handleStartOfChunkedCapture;
                            callbacks._handleData = &dumpTS;
                        }
                    }
                }
            }

            callbacks._checkUrlProximity = &checkUrlProximity;
            if (options.handleProximityChange) {
                callbacks._handleProximityChange = &handleProximityChange;
            }

            if (options.useUnpacedDeliverer) {
                callbacks._flushChunkTokens = &flushChunkTokens;
            }

            // Add the callbacks propery
            AbrDeliverProxySingleton::install(callbacks);

            // Start the decrypt thread
            _asyncDecryptThread.setSessionAndName(NULL, "Decrypt");
            _asyncDecryptThread.start();

            signal(SIGINT, interruptHandler); // stop cleanly on interrupt (Ctrl-C)

            bool atLeastOneNonEmptyDumpFile = false;
            bool atLeastOneNonEmptyUdpSocket = false;
            for (size_t sessionCount = 0; sessionCount < options.numberOfSessions; ++sessionCount) {
                atLeastOneNonEmptyDumpFile |= (sessions[sessionCount]->_dumpFile != 0);
                atLeastOneNonEmptyUdpSocket |= (sessions[sessionCount]->_udpSocket != 0);
            }

            if (atLeastOneNonEmptyDumpFile || atLeastOneNonEmptyUdpSocket || useChunkCapture) {
                showHelp = false;
#ifndef ABR_INTERNAL_DRM_HANDLING
                // DASH and HLS decryption parameters can be extracted from DrmMetadataEntries
#endif

#ifdef ABR_INTERNAL_DRM_HANDLING
                _CBCProtection = true;
                for (abr::porting::map<unsigned int, std::string>::const_iterator it = options.mUri.begin(); it != options.mUri.end(); ++it) {
                    // Only CTR encryption is currently supported in DASH at the mo...
                    // Horrible hack but until API is extended to show algorithmId will have to do
                    // anything not PTR or HLS must be DASH CTR mode?
                    // can't check for .mpd as some Microsoft Azure encoders
                    // generate dash files with SmoothStreaming naming conventions
                    // eg. "http://mediaserviceone.streaming.mediaservices.windows.net/2ec6fec3-7a09-43fe-b152-517cf1ecc30c/tearsofsteel.ism/Manifest(format=mpd-time-csf)"
                    if (it->second.find(".m3u8") == std::string::npos && it->second.find(".ptr") == std::string::npos) {
                        _CBCProtection = false;
                    }
                }
#endif
            }

            // SessionCreators will now set the callbacks, create the ABR sessions and start their testing thread.
            for (size_t sessionCount = 0; sessionCount < options.numberOfSessions; ++sessionCount) {
                sessions[sessionCount]->start(callbacks);
            }

            if (headers != NULL) {
                free(headers);
            }

            // Wait for the sessions to finish
            for (size_t sessionCount = 0; sessionCount < options.numberOfSessions; ++sessionCount) {
                abr::porting::mutex::scoped_lock l(sessions[sessionCount]->_mutex);
                sessions[sessionCount]->_condition.wait(l, abr::porting::make_until_true(sessions[sessionCount]->_exitMainLoop));
            }
            sessions.clear();
        }
        if (showHelp) {
            ::printf(
                "Deliver TS to udp socket: ABR [ini file] \n"           \
                "Capture TS to file (full path specified): ABR [ini file] \n" \
                "Capture chunks to separate files (in directory specified): ABR [ini file] \n");
        }

        // Stop the decrypt thread
        {
            abr::porting::mutex::scoped_lock l(_decryptMutex);
            _asyncDecryptThread.shutdown();
        }

#ifdef TESTER_ENABLE_WEB_INTERFACE
    }
#endif

    return EXIT_SUCCESS;
}
