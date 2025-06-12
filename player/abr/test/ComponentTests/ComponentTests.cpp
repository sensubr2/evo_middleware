#include "ComponentTests.h"
#include "ABRBridgeFactory.h"

#include "HttpAsyncContentDownload.h"
#include "SystemClockDrivenPts.h"
#include "StreamPcrDrivenPts.h"
#include "HttpCurlUtils.h"
#include "HttpTypesAsync.h"

#include "../src/inc/AbrCommon.h"
#include "../src/inc/SystemCounter.h"
#include "../src/inc/ThreadObject.h"
#include "../src/inc/TSPacket.h"

#include "CircularBuffer.h"
#include "Uri.h"

#include "HttpAsyncContentDownloadInternal.h"

#include "UrlBuilderAdaptor.h"
#include "UrlRedirection.h"

#ifndef SKIP_CRYPTOPP
// CryptoPP headers
#include <cryptopp/filters.h>
#include <cryptopp/modes.h>
#include <cryptopp/aes.h>
#endif

#ifdef WIN32

#if (_MSC_VER >= 1700)
//broken on earlier versions as they don't understand the types
#include "vgc_drm.h"
#include "vgcdrm_mock.h"
#else
#define STUPID_WINDOWS_TYPES_ONLY_IM_AFRAID
#include <time.h>
#endif
#include "Windows.h"
// Linux uses seconds, Windows uses milliseconds
/// @TODO: Replace all calls to sleep() with calls to abr::porting::sleep() instead
inline void sleep(int seconds) { ::Sleep(1000 * seconds); }
#else
#include "vgc_drm.h"
#include "vgcdrm_mock.h"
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
#include <cmath>

#if defined(__GNUC__) && defined(PRINT_STACK_TRACE)
#include <execinfo.h>
#endif

#include "StatDumper.h"

std::string latestKeyUrl;

#ifdef ABR_INTERNAL_DRM_HANDLING
#else
// Marker used for passing license data via HTTP header and DRM Metadata entries
static const char* VGDRM_LicenseStr = "X-VGDRM-License:";
#endif

std::string GetCurrentTestName() {
    const ::testing::TestInfo* const test_info = ::testing::UnitTest::GetInstance()->current_test_info();
    return std::string(test_info->test_case_name()) + "." + std::string(test_info->name());
}

#define FAIL_NO_RETURN() GTEST_MESSAGE_("Failure", ::testing::TestPartResult::kFatalFailure)

namespace abr {
namespace test {
porting::auto_ptr<StatDumper> statDumper = createStatDumper("ComponentTests_stats" STAT_DUMPER_EXTENSION, "ComponentTests");

static AbsoluteTimeValue startTime = 0;
static abr::porting::mutex mutex;
}; //namespace test
}; //namespace abr


#ifndef MIN_LOG_LEVEL
#define MIN_LOG_LEVEL 5
#endif

abr::porting::string printThreadIdEx(const abr::porting::thread::id& threadId, const char *threadName) {
    // boost::thread::id is an opaque type with a stream operator, use lexical cast to get something we can log
    if (threadName[0] != '\0') {
        return abr::porting::string(threadName) + ":" + abr::porting::lexical_cast<abr::porting::string>(threadId);
    } else {
        return abr::porting::lexical_cast<abr::porting::string>(threadId);
    }
}

void LocalStdOutLoggerEx(ABR_SESSION session, const char *threadName, const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(abr::test::mutex);

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    static abr::SystemCounter sc(0);
    static AbsoluteTimeValue startTime = sc.get(true);
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Error")("Warning")("Milestone")("Message")("Trace");

    if (level <= MIN_LOG_LEVEL) {
        const abr::porting::string threadId = printThreadIdEx(abr::porting::this_thread::get_id(), threadName);

        std::cout << "[" << (sc.get(true) - startTime) << "] {" << threadId.c_str() << "} "<< file << ":" << line << "\t" << logLevelLabels[level] << (ABR_LOG_PRIORITY_PRODUCTION == priority ? "-PROD" : "") << ":" << logEntry;
    }
}



// Local function definitions
// Callback handlers

int _firstChunkAfterChangeTime = 0;
short ptsBurstAdaptationMs = 0;

namespace abr {

ClockProvider *clockProvider = 0;
// Global pointer to the active component test instance, for callbacks to use
ComponentTests * f_pComponentTests = 0;

#if defined(__GNU__) && defined(PRINT_STACK_TRACE)
void printStackTrace(){
    void* tracePtrs[100];
    int count = backtrace( tracePtrs, 100 );
    char** funcNames = backtrace_symbols( tracePtrs, count );
    for( int ii = 0; ii < count; ii++ )
        std::cout<<" [--]  " << funcNames[ii]<< "   hilo :"<<pthread_self()<<std::endl;
    free( funcNames );
}
#endif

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

// RAII helper to set the HTTP API flavour used in a test
class AbrHttpApiChanger
{
    ABR_HTTP_API_TYPE defaultType;
public:
    AbrHttpApiChanger(ABR_HTTP_API_TYPE testType)
        : defaultType(::AbrGetHttpApiType())
    {
        ::AbrSetHttpApiType(testType);
    }
    ~AbrHttpApiChanger() {
        ::AbrSetHttpApiType(defaultType);
    }
};

////////////////////////////////////////////////////////////////
// <HTTP download callbacks
//
extern "C" {

    // For HttpContentDownloadNoProxy
ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    return (ABR_HEADER_PARSE_STATUS)f_pComponentTests->m_responseHeaderCatcher.execute(downloadHandle, responseHeader, responseValue);
}


/// Async Http

ABR_HTTP_HANDLE AbrAsyncCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize, const MemoryPoolType memoryPoolType, int *supportedUsage) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    ABR_HTTP_HANDLE handle = DoAbrAsyncCreateHttpContentDownload(session, maximumMemoryPoolSize, memoryPoolType, supportedUsage);
    f_pComponentTests->m_asyncIssueHttpRequestCatcher.linkPoolToHandle(memoryPoolType, handle);
    return handle;
}

ABR_ASYNC_ACTION_RESULT AbrAsyncDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_asyncIssueHttpRequestCatcher.unlinkHandle(downloadHandle);
    return DoAbrAsyncDestroyHttpContentDownload(downloadHandle);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncIssueHttpRequest(ABR_HTTP_HANDLE handle, OBJECT_TYPE type, const DOWNLOAD_REQUEST_DETAIL *const requestDetails) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    return f_pComponentTests->m_asyncIssueHttpRequestCatcher.execute(handle, type, requestDetails);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncUpdateDataReceived(ABR_HTTP_HANDLE handle) {
    return DoAbrAsyncUpdateDataReceived(handle);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncCancelHttpRequest(ABR_HTTP_HANDLE handle) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    if (f_pComponentTests->m_failIfTransferCancelled)
    {
        ADD_FAILURE() << "Http request cancelled when not expected";
    }
    return DoAbrAsyncCancelHttpRequest(handle);
}

ABR_ASYNC_ACTION_RESULT AbrAsyncFreeMultipleObjectData(ABR_HTTP_HANDLE handle, const OBJECT_TYPE type, const ABR_HTTP_TRANSFER_PIECE *objectData, size_t objectCount) {
    return DoAbrAsyncFreeMultipleObjectData(handle, type, objectData, objectCount);
}

} // extern "C"

//
//
////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////
// <Base callbacks>
//
void proxyStartOfContent(ABR_SESSION session) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_startOfContentCatcher.execute(session);
}

void proxyEndOfContent(ABR_SESSION session) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_endOfContentCatcher.execute(session);
}

void proxyStartOfChunk(ABR_SESSION session, const ABR_CHUNK_INFO *const chunkInfo) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_startOfChunkCatcher.execute(session, chunkInfo);
}

void proxyEndOfChunk(ABR_SESSION session) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_endOfChunkCatcher.execute(session);
}

#ifdef ABR_USE_STREAM_FLAGS
void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_handleDataCatcher.execute(session, data, dataLength, streamFlags);
#else
void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_handleDataCatcher.execute(session, data, dataLength);
#endif
}

struct pcrClockHandlePes :
#ifdef ABR_USE_STREAM_FLAGS
    public CallbackProxy3<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const, const unsigned int> {
    void execute (ABR_SESSION session, const ABR_PES *const data, const unsigned int streamFlags) {
        ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
        static_cast<StreamPcrDrivenPts*>(clockProvider)->handlePes(session, data, streamFlags);
    }
#else
    public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> {
    void execute (ABR_SESSION session, const ABR_PES *const data) {
        ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
        static_cast<StreamPcrDrivenPts*>(clockProvider)->handlePes(session, data);
    }
#endif
};

void proxyRenderData(ABR_SESSION session, const enum ABR_RENDER_TYPE renderType) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_renderDataCatcher.execute(session, renderType);
}

void proxyStatusNotification(ABR_SESSION session, const ABR_STATUS status) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_statusCatcher.execute(session, status);
}

void proxyStatistics(ABR_SESSION session, const ABR_FEEDBACK_DETAIL *const feedback) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));

    if(feedback != NULL && abr::test::statDumper.get() != NULL) {
        abr::test::statDumper->dump(abr::porting::getMillisecondCounter() - abr::test::startTime, *feedback);
    }

    f_pComponentTests->m_statisticsCatcher.execute(session, feedback);
}

void proxyStreamingReady(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_streamingReadyCatcher.execute(session, chunkInfo, followingFlush, followingEcmPsiChange);
}

void proxyRefreshSubchannels(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_refreshSubChannelsCatcher.execute(session, subchannels, noOfSubchans, chunkDurationMs);
}

void proxyRefreshStreams(ABR_SESSION session, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_refreshStreamsCatcher.execute(session, streams, noOfStreams);
}

ABR_PTS_90_KHZ proxyGetLastDisplayPts(ABR_SESSION) {
    ABR_PTS_90_KHZ lastPts;
    EXPECT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
    if (clockProvider) {
        lastPts = clockProvider->lastDisplayedPts();
    } else {
        lastPts = ABR_PTS_90_KHZ_UNDEFINED;
    }
    return lastPts;
}

void proxyReviewBufferExpiring(ABR_SESSION session, const unsigned long expiringInMs) {
    f_pComponentTests->m_reviewBufferExpiringCatcher.execute(session, expiringInMs);
}

void proxyInitialContentUnavailable(ABR_SESSION session) {
    CallbackProxySingleton1<ABR_INITIAL_CONTENT_UNAVAILABLE, ABR_SESSION>::instance().execute(session);
}

void proxyDeliveryModeChangeCompleteNotification(ABR_SESSION session, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_deliveryModeChangeCatcher.execute(session, oldDeliveryMode, newDeliveryMode);
}

void proxyFlushCompleteNotification(ABR_SESSION session) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_flushCompleteCatcher.execute(session);
}

enum RETRIEVAL_ERROR_ACTION proxyIndexingRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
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

enum RETRIEVAL_ERROR_ACTION dontRetry(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    return ABR_DONT_RETRY;
}

enum RETRIEVAL_ERROR_ACTION proxyContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action = dontRetry(session, abrStatus);

    return action;
}

int proxyCheckUrlProximity(ABR_SESSION session, const char *url, int *localThreshold) {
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

enum ABR_HANDLE_PROXIMITY_CHANGE_RETURNS proxyProximityChange(ABR_SESSION session, const int oldProximity, const int newProximity) {
    // Refuse if we were local but now are not
    if ((oldProximity == 0) && (newProximity == 1)) {
        return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
    }

    return ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK;
}

void proxyDelayStart(ABR_SESSION session,  const ABR_CHUNK_INFO * const chunkInfo) {
    CallbackProxySingleton2<ABR_DELAY_START, ABR_SESSION, const ABR_CHUNK_INFO * const>::instance().execute(session, chunkInfo);
}

void proxySeekComplete(ABR_SESSION session, const ABR_SEEK_BOUNDARY_CLIPPING clipping, const int attainedSeekPosition) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_seekCompleteCatcher.execute(session, clipping, attainedSeekPosition);
}

//
// </Base callbacks>
////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////
// <Demux callbacks>
//
void proxyHandleReady(ABR_SESSION session, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    f_pComponentTests->m_handleReadyCatcher.execute(session, nals, nalCount, audioSpecificConfig);
}

void proxyHandleTick(ABR_SESSION session, const ABR_PTS_90_KHZ tick) {
    CallbackProxySingleton2<ABR_HANDLE_DEMUX_TICK, ABR_SESSION, const ABR_PTS_90_KHZ>::instance().execute(session, tick);
}

void proxyHandleH264Video(ABR_SESSION session, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
     CallbackProxySingleton4<ABR_HANDLE_H264_PICTURE, ABR_SESSION, const ABR_PES *const, const ABR_H264_NAL *const, const unsigned long>::instance().execute(session, pes, nals, nalCount);
}

#ifdef ABR_USE_STREAM_FLAGS
void proxyHandleAllPES(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {
     f_pComponentTests->m_handleAllPESCatcher.execute(session, pes, streamFlags);
     if(clockProvider->getType() == ClockType::STREAMPCRDRIVENPTS){
        f_pComponentTests->m_handlePesCatcher.execute(session, pes, streamFlags);
     }
}
#else
void proxyHandleAllPES(ABR_SESSION session, const ABR_PES *const pes) {
    f_pComponentTests->m_handleAllPESCatcher.execute(session, pes);
    if(clockProvider->getType() == ClockType::STREAMPCRDRIVENPTS){
       f_pComponentTests->m_handlePesCatcher.execute(session, pes);
    }
}
#endif

void proxyFlushChunkTokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY* tokens, int tokenCount) {
    f_pComponentTests->m_flushChunkCatcher.execute(session, tokens, tokenCount);
}

//
// </Demux callbacks>
////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////
// <Network callbacks>
//
void proxyStartOfAssetDownload(ABR_SESSION session, const ABR_ASSET_INFO* assetInfo) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_startOfAssetCatcher.execute(session, assetInfo);
}

void proxyEndOfAssetDownload(ABR_SESSION session) {
    CallbackProxySingleton1<ABR_END_OF_ASSET_DOWNLOAD, ABR_SESSION>::instance().execute(session);
}

/// Next IV
#ifdef ABR_INTERNAL_DRM_HANDLING
#else
/**
 * A Singleton class for IV storage
 * With no ABR_INTERNAL_DRM_HANDLING definition, IV is only provided for the first fragment of the segment.
 * Therefore host needs to keep it.
 */
typedef std::vector<unsigned char> IVBytes;
const int IV_LENGTH = 16;
class IVContainer {
public:
    static IVBytes& getCurrentIV(int streamID) {
        IVContainer& c = get();
        return c.getIV(c.currentIVs, streamID);
    }
    static IVBytes& getNextIV(int streamID) {
        IVContainer& c = get();
        return c.getIV(c.nextIVs, streamID);
    }
private:
    static IVContainer& get() {
        // static creation might not be safe in multi-thread in some compiler so put a mutex here.
        abr::porting::mutex::scoped_lock l(objectMutex);
        static IVContainer ivContainer;
        return ivContainer;
    }
    IVContainer(){};
    ~IVContainer(){};
    typedef std::map<int, IVBytes> IVMap;
    IVBytes& getIV(IVMap& m, int streamID) {
        abr::porting::mutex::scoped_lock l(ivMutex);
        IVMap::iterator itr = m.find(streamID);
        if(itr == m.end()) {
            itr = m.insert(std::make_pair(streamID, IVBytes(IV_LENGTH, 0x0))).first;
        }
        return itr->second;
    }
    static abr::porting::mutex objectMutex;
    abr::porting::mutex ivMutex;
    IVMap currentIVs;
    IVMap nextIVs;
};
abr::porting::mutex IVContainer::objectMutex;
#endif

class FakeAsyncPreprocess : public AsynchronousCall<FakeAsyncPreprocess> {
public:

    FakeAsyncPreprocess(ABR_SESSION s,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    unsigned char *const dataBuffer,
                    const unsigned long dataLength) {
        m_session = s;
        m_preprocessInfo = *preProcessInfo;
        m_dataBuffer = dataBuffer;
        m_dataLength = dataLength;
    }

private:
    virtual void exec() {

        int preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;

        // Sleep to simulate the time the real system would take to decrypt a block

        abr::porting::sleep(10);

        // Notify ABR that decryption is done
        AbrNotifyPreProcessingComplete(m_session, preprocessingResult, &m_preprocessInfo, m_dataLength);
    }

    ABR_SESSION m_session;
    ABR_PREPROCESS_INFO m_preprocessInfo;
    unsigned char *m_dataBuffer;
    unsigned long m_dataLength;
};

class AsyncPreprocess : public AsynchronousCall<AsyncPreprocess> {
public:
    AsyncPreprocess(ABR_SESSION s,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    unsigned char *const dataBuffer,
                    const unsigned long dataLength);

private:
    virtual void exec();

    ABR_SESSION m_session;
    ABR_PREPROCESS_INFO m_preprocessInfo;
    unsigned char *m_dataBuffer;
    unsigned long m_dataLength;

    const unsigned long m_startTime;
    bool m_ctrModeDecryption;
    bool m_clearContent;

    unsigned char m_inIV[16];
    unsigned char m_outIV[16];

    std::vector<unsigned char> m_keyId;
    std::string m_keyUri;
#ifdef ABR_INTERNAL_DRM_HANDLING
    // define nothing (Didn't use #ifndef for the consistency)
#else
    /// Copy of the DRM metadata;
    std::vector<std::string> m_hlsKeyTags;
    std::string m_hlsCsmLicense;
    std::vector< std::vector<unsigned char> > m_dashPssh;
    std::vector<std::string> m_dashDrmSystemIds;
#endif
};

AsyncPreprocess::AsyncPreprocess(ABR_SESSION s,
                                 const ABR_PREPROCESS_INFO *const preProcessInfo,
                                 unsigned char *const dataBuffer,
                                 const unsigned long dataLength)
    : m_session(s)
    , m_startTime(abr::porting::getMillisecondCounter())
    , m_ctrModeDecryption(false)
    , m_clearContent(false) {

    m_preprocessInfo = *preProcessInfo;
#ifdef ABR_INTERNAL_DRM_HANDLING
    // copy IV for async function call
    if(m_preprocessInfo.initialisationVector != NULL) {
        if(m_preprocessInfo.initialisationVectorLength <= 16) {
            memcpy(m_inIV, m_preprocessInfo.initialisationVector, m_preprocessInfo.initialisationVectorLength);
        } else {
            memcpy(m_inIV, m_preprocessInfo.initialisationVector, 16);
            m_preprocessInfo.initialisationVectorLength = 16;
            LOG_LOW("Can't use IV, bigger than 16 bytes!");
        }
        m_preprocessInfo.initialisationVector = m_inIV;
    } else {
        m_clearContent = true;
    }
    if (m_preprocessInfo.keyId != NULL && m_preprocessInfo.keyIdLength > 0) {
        m_keyId.assign(m_preprocessInfo.keyId, m_preprocessInfo.keyId + m_preprocessInfo.keyIdLength);
    }
#else
    // Get next IV reference
    IVBytes& nextIV = IVContainer::getCurrentIV(preProcessInfo->streamId);
    // Copy IV to local variable.
    if(m_preprocessInfo.initialisationVectorOverride != NULL) {
        if(static_cast<size_t>(m_preprocessInfo.initialisationVectorOverrideLength) <= sizeof(m_inIV)) {
            memcpy(m_inIV, m_preprocessInfo.initialisationVectorOverride, m_preprocessInfo.initialisationVectorOverrideLength);
        } else {
            memcpy(m_inIV, m_preprocessInfo.initialisationVectorOverride, sizeof(m_inIV));
            m_preprocessInfo.initialisationVectorOverrideLength = sizeof(m_inIV);
            LOG_LOW("Can't use IV, bigger than 16 bytes!");
        }
    } else {
        // Use previously stored 16 bytes for the IV
        memcpy(m_inIV, &nextIV[0], nextIV.size());
        m_preprocessInfo.initialisationVectorOverrideLength = sizeof(m_inIV);
    }
    m_preprocessInfo.initialisationVectorOverride = m_inIV;
    // Save last 16 bytes as the next IV
    if(dataLength >= nextIV.size()) {
        memcpy(&nextIV[0], dataBuffer + dataLength - nextIV.size(), nextIV.size());
    }

    // As this is asynchronous decryption, copy the key strings.
    if(m_preprocessInfo.drmMetadataEntries != NULL && m_preprocessInfo.drmMetadataEntriesCount > 0) {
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
                break; // for now
            case ABR_DRM_METADATA_HLS_LICENSE:
                m_hlsCsmLicense.assign(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]);
                break;
            case ABR_DRM_METADATA_HLS_KEY:
                m_hlsKeyTags.push_back(std::string(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]));
                break;
            case ABR_DRM_METADATA_CENC_SYSTEM_ID:
                m_dashDrmSystemIds.push_back(std::string(m_preprocessInfo.drmMetadataEntries[i], m_preprocessInfo.drmMetadataEntries[i] + m_preprocessInfo.drmMetadataLengths[i]));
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
                } else {
                    keyFormatStr.dequote('"');
                }
                bool ignoreKeyTag = false;
                if (keyFormatStr == abr::m3u8::VGDRM_KEYFORMAT) {
                    // Matched VG-DRM GUID
                    seenKeyTagVGDRM = true;
                } else if (keyFormatStr != defaultKeyFormat) {
                    // Not VG-DRM, not identity
                    ignoreKeyTag = true;
                } else {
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
}

void AsyncPreprocess::exec() {
#ifndef SKIP_CRYPTOPP
    int preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;
    unsigned long decryptedBufferLength = 0;
    std::vector<byte> decryptionKey;

    if (!m_clearContent) {
        // we currently have only one test with encrypted content, so the key is hard-coded.
        decryptionKey = testDecryptionKey;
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

    // We can only decrypt if we have an iv...
    if (!m_clearContent && ivLen > 0 && !decryptionKey.empty()) {

        if (m_preprocessInfo.sectionInfoFlag & ABR_FIRST_ENCRYPTED_SECTION) {
            if (m_ctrModeDecryption) {
                if (!m_keyId.empty()) {
                    LOG_LOW("CTR Decryption using KID: " + abr::porting::formatUUID(&m_keyId[0], m_keyId.size()));
                } else {
                    LOG_WARNING("CTR Decryption without KID!");
                }
#ifndef ABR_INTERNAL_DRM_HANDLING
                if(!m_dashDrmSystemIds.empty()) {
                    LOG_LOW("CTR Decryption using DRM system Id: " + m_dashDrmSystemIds[0]);
                } else {
                    LOG_WARNING("CTR Decryption without DRM System Id!");
                }
#endif
            } else {
                LOG_MILESTONE("AES-128-CBC Decryption");
#ifdef ABR_INTERNAL_DRM_HANDLING
#else
                if (!m_hlsCsmLicense.empty()) {
                    LOG_MILESTONE("Got new license from CSM: " + m_hlsCsmLicense);
                    LOG_ASSERT(m_hlsCsmLicense.find(VGDRM_LicenseStr) == 0, "CSM license must start with this identifier");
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

    if (preprocessingResult != ABR_PREPROCESS_RESULT_FAILED &&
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
#else // #ifndef SKIP_CRYPTOPP
    int preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;

    // Sleep to simulate the time the real system would take to decrypt a block

    abr::porting::sleep(10);

    // Notify ABR that decryption is done
    AbrNotifyPreProcessingComplete(m_session, preprocessingResult, &m_preprocessInfo, m_dataLength);
#endif // SKIP_CRYPTOPP
}

class AsyncPreprocessWithDummyInfo : public AsynchronousCall<AsyncPreprocessWithDummyInfo> {
public:

    AsyncPreprocessWithDummyInfo(ABR_SESSION s,
                    const ABR_PREPROCESS_INFO *const preProcessInfo,
                    unsigned char *const dataBuffer,
                    const unsigned long dataLength) {
        m_session = s;
        m_preprocessInfo = *preProcessInfo;
        m_dataLength = dataLength;
    }

private:
    virtual void exec() {
        int preprocessingResult = ABR_PREPROCESS_RESULT_SUCCESS;

        // Fill PreProcess info with dummy values
        const unsigned char temp[] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                      0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
        const porting::string metadata1 = "test:metadata1";
        const porting::string metadata2 = "test:metadata2";
        const porting::vector<const char*> metadataArray = porting::list_of<const char*>(metadata1.c_str())(metadata2.c_str());
#ifdef ABR_INTERNAL_DRM_HANDLING
        m_preprocessInfo.initialisationVector = temp;
        m_preprocessInfo.initialisationVectorLength = 16;
        m_preprocessInfo.ecmPolarity = 0x01;
        m_preprocessInfo.sectionInfoFlag = 1;
#else
        m_preprocessInfo.initialisationVectorOverride = temp;
        m_preprocessInfo.initialisationVectorOverrideLength = 16;
        m_preprocessInfo.drmMetadataEntries = const_cast<char**>(&metadataArray[0]);
        m_preprocessInfo.drmMetadataEntriesCount = metadataArray.size();
        m_preprocessInfo.sectionInfoFlag = 1;
#endif

        // Notify ABR that decryption is done
        AbrNotifyPreProcessingComplete(m_session, preprocessingResult, &m_preprocessInfo, m_dataLength);
    }

    ABR_SESSION m_session;
    ABR_PREPROCESS_INFO m_preprocessInfo;
    unsigned long m_dataLength;

};

int proxyPreProcessAsync(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result) {

    f_pComponentTests->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_PREPROCESS_CHUNK);

    // Kick off the async preprocess thread
#ifndef SKIP_CRYPTOPP
    AsynchronousCall<AsyncPreprocess>::makeCall(session, preProcessInfo, destinationBuffer, dataLength);
#else
    AsynchronousCall<FakeAsyncPreprocess>::makeCall(session, preProcessInfo, destinationBuffer, dataLength);
#endif

    *result = ABR_PREPROCESS_RESULT_SUCCESS;
    f_pComponentTests->m_asyncPreprocessCatcher.execute(session, preProcessInfo, sourceData, intermediateBuffer, destinationBuffer, dataLength, result);

    return PREPROCESSING_SUCCESSFUL;

}

int fakeProxyPreProcessAsync(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result) {

    f_pComponentTests->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_PREPROCESS_CHUNK);
    // Kick off the async preprocess thread
    AsynchronousCall<FakeAsyncPreprocess>::makeCall(session, preProcessInfo, destinationBuffer, dataLength);

    *result = ABR_PREPROCESS_RESULT_SUCCESS;

    return PREPROCESSING_SUCCESSFUL;

}

int proxyPreProcessWithDummyInfo(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result) {

    f_pComponentTests->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_PREPROCESS_CHUNK);
    // Kick off the async preprocess thread
    AsynchronousCall<AsyncPreprocessWithDummyInfo>::makeCall(session, preProcessInfo, destinationBuffer, dataLength);
    *result = ABR_PREPROCESS_RESULT_SUCCESS;
    return PREPROCESSING_SUCCESSFUL;

}

int proxyPreProcessAsyncFailed(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result) {

    f_pComponentTests->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_PREPROCESS_CHUNK);
    *result = ABR_PREPROCESS_RESULT_SUCCESS;
    return PREPROCESSING_NOT_DONE;
}

void proxyKeyUriChange(ABR_SESSION session, const char *const uri) {
    CallbackProxySingleton2<ABR_HANDLE_KEY_URI_CHANGE, ABR_SESSION, const char *const>::instance().execute(session, uri);
}
//
// </Network callbacks>
////////////////////////////////////////////////////////////////


#ifdef ABR_USE_STREAM_FLAGS
void proxyPesData(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_handlePesCatcher.execute(session, pes, streamFlags);
}
#else
void proxyPesData(ABR_SESSION session, const ABR_PES *const pes) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_handlePesCatcher.execute(session, pes);
}
#endif

void ComponentTests::SetUp() {
    if (::testing::UnitTest::GetInstance()->current_test_info()->value_param()) { // is a parameterised test, so we can access GetParam()
        ::AbrSetHttpApiType(GetParam().httpType);

        //For http URLs, issue a HEAD request
        if (memcmp(GetParam().uri.c_str(), "http", 4) == 0) {
            ASSERT_TRUE(issueHeadRequest(GetParam().uri.c_str())) << " " << GetParam().uri.c_str() << " is not available so you need to run the tests again!";
        }
#ifdef ABR_USE_DECODER_CLOCK
        clockProvider = new StreamPcrDrivenPts;
        LOG_MESSAGE("USING DECODER CLOCK\n");
#else
        clockProvider = new SystemClockDrivenPts;
        LOG_MESSAGE("USING NDS-ABR SYSTEM CLOCK\n");
#endif
    }
#ifndef WRITE_STREAM_STATISTICS
    LOG_MESSAGE("STREAM STATISTICS WRITING TO FILE IS DISABLED\n");
#endif

};

void ComponentTests::TearDown() {
    delete clockProvider;
    clockProvider = NULL;

    if (!m_bailout) {
        EXPECT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
    } else {
        LOG_MESSAGE("BAILED OUT of tests - final status " + paramToStr<ABR_STATUS>(m_callbackMonitor.getCurrentStatus()));
    }
    if(m_session != NULL) {
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
};



void ComponentTests::SetDefaultCallbacks() {
    AbrSetLoggerEx(LocalStdOutLoggerEx, -1);
    /*
     Only call SetDefaultCallbacks once!

     Calling this twice is usually a mistake as each test gets a fresh ComponentTests instance
     and the callbacks are set automatically in the constructor. Calling it twice will add multiple
     proxy instances to the callback proxies and give odd results.

     If you really need to call this function twice you need to reset this counter
     */
    ASSERT_EQ(m_setDefaultCallbacksCounter, 0);
    ++m_setDefaultCallbacksCounter;

    memset(&m_callbacks, 0, sizeof(m_callbacks));

    //
    // Base callbacks
    //
    m_callbacks._startOfContent = &proxyStartOfContent;
    m_callbacks._endOfContent = &proxyEndOfContent;
    m_callbacks._startOfChunk = &proxyStartOfChunk;
    m_callbacks._endOfChunk = &proxyEndOfChunk;
    m_callbacks._handleData = &proxyHandleData;
    m_callbacks._renderData = &proxyRenderData;
    m_callbacks._statusCatcher = &proxyStatusNotification;
    m_callbacks._handleStatistics = &proxyStatistics;
    m_callbacks._handleStreamingReady = &proxyStreamingReady;
    m_callbacks._refreshSubchannels = &proxyRefreshSubchannels;
    m_callbacks._refreshStreams= &proxyRefreshStreams;
    m_callbacks._getLastDisplayPts = &proxyGetLastDisplayPts;
    m_callbacks._handleReviewBufferExpiring = &proxyReviewBufferExpiring;
    m_callbacks._handleIndexingRetrievalError = &proxyIndexingRetrievalError;
    m_callbacks._handleContentRetrievalError = &proxyContentRetrievalError;
    m_callbacks._checkUrlProximity = &proxyCheckUrlProximity;
    m_callbacks._handleDeliveryModeChangeCompleteNotification = &proxyDeliveryModeChangeCompleteNotification;
    m_callbacks._handleFlushCompleteNotification = &proxyFlushCompleteNotification;
    m_callbacks._seekComplete = &proxySeekComplete;

    //by default all tests will use unpaced deliverer
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    //
    // Demux callbacks
    //
    m_callbacks._demux._handleReady = &proxyHandleReady;
    m_callbacks._demux._handleAllPes = &proxyHandleAllPES;
    // Don't use the low level frame demux by default
 // m_callbacks._demux._handleTick = &proxyHandleTick;
 // m_callbacks._demux._handleAudioPes = &proxyPesData;
 // m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    //
    // Network callbacks
    //
    m_callbacks._network._startOfAssetDownload = &proxyStartOfAssetDownload;
    m_callbacks._network._endOfAssetDownload = &proxyEndOfAssetDownload;
    // Leave the preProcess callbacks NULL by default...
    //m_callbacks._network._preProcessChunk = &proxyPreProcessChunk;
    //m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;
    m_callbacks._network._handleKeyUriChange = &proxyKeyUriChange;

    // Add a No Connection Status checker, which will fail the test if there is no connection.
    //m_noConnectionStatusCatcher = porting::shared_ptr<CallbackProxy>(new FailTestStatusCatcher (ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION));
    //m_statusCatcher.addProxy(m_noConnectionStatusCatcher);

    // Async proxies
    m_asyncIssueHttpRequestCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new ComponentTestsAsyncIssueHttpRequest()));


    m_downloadCancelled = 0;
};

ComponentTests::ComponentTests()
    : m_startOfContentCatcher(this)
    , m_endOfContentCatcher(this)
    , m_flushCompleteCatcher(this)
    , m_statisticsCatcher(this)
    , m_statusCatcher(this)
    , m_startOfAssetCatcher(this)
    , m_startOfChunkCatcher(this)
    , m_endOfChunkCatcher(this)
    , m_handlePesCatcher(this)
    , m_deliveryModeChangeCatcher(this)
    , m_handleDataCatcher(this)
    , m_refreshStreamsCatcher(this)
    , m_refreshSubChannelsCatcher(this)
    , m_streamingReadyCatcher(this)
    , m_seekCompleteCatcher(this)
    , m_renderDataCatcher(this)
    , m_reviewBufferExpiringCatcher(this)
    , m_handleReadyCatcher(this)
    , m_handleAllPESCatcher(this)
    , m_flushChunkCatcher(this)
    , m_asyncPreprocessCatcher(this)
    , m_session(NULL)
    , m_setDefaultCallbacksCounter(0)
    , m_bailout(false)
{
    abr::test::startTime = abr::porting::getMillisecondCounter();
    abr::test::statDumper->startTestCase();

    EXPECT_NO_FATAL_FAILURE(SetDefaultCallbacks());

#ifdef ABR_USE_DECODER_CLOCK
       // handleData and handlePes proxies for the PCR driven clock
#ifdef ABR_USE_STREAM_FLAGS
       struct pcrClockHandleData :
           public CallbackProxy4<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long, const unsigned int> {

            void execute (ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags) {
                ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
                static_cast<StreamPcrDrivenPts*>(clockProvider)->handleData(session, data, dataLength, streamFlags);
            }
       };
#else
       struct pcrClockHandleData :
           public CallbackProxy3<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long> {

            void execute (ABR_SESSION session, const char* const data, const unsigned long dataLength) {
                ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
                static_cast<StreamPcrDrivenPts*>(clockProvider)->handleData(session, data, dataLength);
            }
       };
#endif
       m_handleDataCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy*>(new pcrClockHandleData())));

       m_handlePesCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new pcrClockHandlePes()));
#endif

    f_pComponentTests = this;
}

ComponentTests::~ComponentTests() {
    // reset global variable, any callbacks will fail but all callbacks should have ended by now
    f_pComponentTests = NULL;
    abr::test::statDumper->endTestCase();
}

// Catcher to check if noConnection status is received
struct badFormatStatusCatcher : public CallbackProxy2<ABR_STATUS_CATCHER, ABR_SESSION, const ABR_STATUS> {
    bool m_badFormatStatusReceived;

    badFormatStatusCatcher () : m_badFormatStatusReceived(false) {}

    void execute (ABR_SESSION session, const ABR_STATUS status) {
        if(ABR_STATUS_MALFORMED_URI == status) {
            m_badFormatStatusReceived = true;
        }
    }
};

bool ComponentTests::expectAbleToPlay(porting::string uriStr) {
    const porting::string ext = porting::to_lower_copy(Uri(uriStr).getExtension());
    bool ableToPlay = false;
    if (GetParam().httpType == ABR_HTTP_ASYNC_TYPE) {
        if  (ext.find("m3u") != porting::string::npos) {
            ableToPlay = true;
        }
#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
        if (ext.find("mpd") != porting::string::npos) {
            ableToPlay = true;
        }
#endif
    }
    return ableToPlay;
}


void ComponentTests::waitForDeliveryModeChange(const ABR_DELIVERY_MODE from, const ABR_DELIVERY_MODE to, int timeoutMs) {
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, &m_bailout, timeoutMs)) <<
        "ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION,not received, and no error status update seen";
    if (!m_bailout) {
        ASSERT_EQ(from, m_deliveryModeChangeCatcher.m_previousDeliveryMode);
        ASSERT_EQ(to, m_deliveryModeChangeCatcher.m_currentDeliveryMode);
    }
}

void ComponentTests::doNormalMediaStreamerCreateAndSetSource() {
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    ::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
    } else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) <<
            "ABR_START_OF_CONTENT not received, and no error status update seen";

        if(m_callbacks._demux._handleTick != NULL) {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_HANDLE_DEMUX_READY, &m_bailout)) <<
                "ABR_HANDLE_DEMUX_READY not received, and no error status update seen";
        } else {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
                "ABR_STREAMING_READY not received, and no error status update seen";
        }

    }
}

void ComponentTests::doNormalStopAndDestroy() {

    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    // because waitEventOrStatusError() will stop waiting as soon as one of these events is found in the event queue
    // we expect that they are not present in the queue at this point, otherwise we will exit from our waits early
    // this breaks the test expectations!
    // Check for missing checks in tests that will allow events to remain in the queue, call clearEvents() as a last resort
    EXPECT_FALSE(m_callbackMonitor.eventQueueContains(CallbackMonitor::ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION)) <<
        "ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION was not waited for during test, still active in doNormalStopAndDestroy()";
    EXPECT_FALSE(m_callbackMonitor.eventQueueContains(CallbackMonitor::ABR_FLUSH_COMPLETE_NOTIFICATION)) <<
        "ABR_FLUSH_COMPLETE_NOTIFICATION was not waited for during test, still active in doNormalStopAndDestroy()";
    m_callbackMonitor.clearEvents();

    ::AbrStop(m_session, ABR_STOP_MOSTLY);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));

    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    // ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION - happens even when the library is not delivering.
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));

    // ABR_FLUSH_COMPLETE_NOTIFICATION
    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_FLUSH_COMPLETE_NOTIFICATION, &m_bailout)) <<
        "ABR_FLUSH_COMPLETE_NOTIFICATION,not received, and no error status update seen";

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

void ComponentTests::basicStreamingTest(bool bTestPosition) {

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        int streamingStart = 0; // Not using current position since that could include a burst in  ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);

        porting::shared_ptr<PositionNotify> positionNotify = porting::shared_ptr<PositionNotify>(new PositionNotify());
        positionNotify->m_session = m_session;
        positionNotify->m_position = streamingStart;

        struct predicate : public porting::ConditionPredicate::Predicate {
            porting::shared_ptr<PositionNotify> m_positionNotify;
            int m_targetTime;
            predicate(porting::shared_ptr<PositionNotify> positionNotify, int targetTime)
                : m_positionNotify(positionNotify)
                , m_targetTime(targetTime) {}
            bool operator ()() {
                return (m_positionNotify->m_position >= m_targetTime);
            }
        };

        // Make an asynchrnous call 5 seconds from now, and expect that the current position at that time will be at
        // least 5 seconds from the start of the asset.
        predicate p(positionNotify, streamingStart + 5000);
        AsynchronousCall<AsyncGetPosition>::makeCall(positionNotify, ABR_POSITION_START_POINT, 5500);
        porting::mutex::scoped_lock l(positionNotify->m_lock);
        EXPECT_TRUE(positionNotify->m_cond.timed_wait(l, porting::milliseconds(6000), porting::ConditionPredicate(p))) <<
            "Failed to achieve expected streaming position";

        // Now pause playback
        ::AbrPause(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED));

        if (bTestPosition){

        /*As test migrated to Unpaced deliverer observed a behaviour where Unpaced deliverer updates the
          DeliveryPosition based on pending duration of next segment even if Abr is paused until buffer level not reached to zero.
          why buffer level reached to zero? during pause because ABR shrinking the buffer level using valide LDPTS.
          the above behaviour makes ABR advacing the current position even pause.
          on other hand Paced deliverer had safeGuard if(m_acknowledgedDeliveryMode != ABR_DELIVERY_MODE_PAUSE)
          to protect deliveryPosition from update*/

          // Check that the position change while we're paused
          positionNotify->m_position = ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);
          sleep(30);
          EXPECT_GT(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),positionNotify->m_position);

          // Check that the position does not change because buffer level reached to zero
          positionNotify->m_position = ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);
          sleep(2);
          EXPECT_EQ(positionNotify->m_position,::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));
        }

        // Now a longer sleep to check that we don't cancel any transfers while paused
        f_pComponentTests->m_failIfTransferCancelled = true;
        sleep(30);

        // Now start up again
        ::AbrResume(m_session);
        f_pComponentTests->m_failIfTransferCancelled = false;
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING));

        // Expect that the position will advance again.
        predicate p2(positionNotify, positionNotify->m_position + 2000);
        AsynchronousCall<AsyncGetPosition>::makeCall(positionNotify, ABR_POSITION_START_POINT, 2500);
        EXPECT_TRUE(positionNotify->m_cond.timed_wait(l, porting::milliseconds(3000), porting::ConditionPredicate(p2))) <<
            "Failed to achieve expected streaming position";

        doNormalStopAndDestroy();
    }
}

void ComponentTests::useSystemClockDrivenPts() {
      ASSERT_TRUE(NULL != clockProvider);
      delete clockProvider;
      clockProvider = new SystemClockDrivenPts;
    }

/**
 * Basic check to fire up a VOD streaming session, pause, resume and stop
 */
TEST_P(ComponentTests, DISABLED_StartStreamABitPauseResumeAndStop) {

    SCOPED_TRACE("StartStreamABitPauseResumeAndStop");
    ASSERT_NO_FATAL_FAILURE(basicStreamingTest());
}

/**
 * Basic check on seek functionality within VOD content.
 */
TEST_P(ComponentTests, SeekTest) {

    struct seekTestHandleStartOfAssetDownload : public CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO*> {
        int m_assetDurationMs;

        void execute(ABR_SESSION session, const ABR_ASSET_INFO* assetInfo) {
            m_assetDurationMs = static_cast<int>(assetInfo->_assetDurationMs);
        }
    };

    porting::shared_ptr<CallbackProxy> myCatcher(static_cast<CallbackProxy *>(new seekTestHandleStartOfAssetDownload()));

    m_startOfAssetCatcher.addProxy(myCatcher);

    porting::shared_ptr<CallbackProxy> seekCompleteProxy(static_cast<CallbackProxy *>(new SeekCompleteProxy()));
    m_seekCompleteCatcher.addProxy(seekCompleteProxy);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    ::AbrSeek(m_session, 1000, ABR_POSITION_START_POINT);
    ABR_SEEK_BOUNDARY_CLIPPING clipping;
    EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

    // check seekComplete callback
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_clipping);
    EXPECT_EQ(0, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_attainedSeekPosition);

    // The AbrSeek and AbrGetLastSeekPosition above test that the library seeks, even if it has a URL it cannot
    // handle. As such, we don't need the rest of these checks.
    if (expectAbleToPlay(GetParam().uri)) {
        ::AbrSeek(m_session, -10000, ABR_POSITION_START_POINT); // Seek to before the beginning of the asset
        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);

        // check seekComplete callback
        EXPECT_EQ(ABR_SEEK_CLIPPED_START, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_clipping);
        EXPECT_EQ(0, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_attainedSeekPosition);

        // Changes were made to sync HTTP (Jan 2016) which breaks these tests in those code paths
        // The end point of an asset is now considered to be the END of the last segment
        // instead of the BEGINNING of the last segment.
        //    ::AbrSeek(m_session, -1000, ABR_POSITION_END_POINT);
        //    sleep(1);
        //    EXPECT_EQ(-GetParam().penultimateSegmentDurationMs, ::AbrGetLastSeekPosition(m_session, &clipping));
        //    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
        //
        //    ::AbrSeek(m_session, 1000, ABR_POSITION_END_POINT);
        //    sleep(1);
        //    EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        //    EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);

        ::AbrSeek(m_session, 1000, ABR_POSITION_RESTART);
        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        // check seekComplete callback
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_clipping);
        EXPECT_EQ(0, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_attainedSeekPosition);

        // There is a problem here with stream statistics: m_firstPcrInSegment comes back as a bad value when
        //                                                 m_streamStatistics.getCurrentPlaybackPosition() is
        //                                                 is called in BufferReceiver::positionForSeekRequest()
        //    ::AbrSeek(session, -1000, ABR_POSITION_RELATIVE);
        //    sleep(1);
        //    EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        //    EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);

        ::AbrSeek(m_session, 1000, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, &clipping));
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
        ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);

        // check seekComplete callback
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_clipping);
        EXPECT_EQ(0, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_attainedSeekPosition);

        ::AbrSeek(m_session, 30000, ABR_POSITION_REVIEW_BUFFER_START);
        int lastSeekPosition = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_NE(0, lastSeekPosition);

        // check seekComplete callback
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_clipping);
        EXPECT_NE(0, static_cast<SeekCompleteProxy*>(seekCompleteProxy.get())->m_attainedSeekPosition);

        ::AbrStart(m_session);

        // ensure playback position has moved on from seek position
        int counter = 0;
        while(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT) <= lastSeekPosition) {
            sleep(10);
            if(++counter == 100) {
                break;
            }
        }
        EXPECT_LT(counter, 100);

        int currentPosition = ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);
        EXPECT_GT(currentPosition, lastSeekPosition);

        // Try to get last position with a short timeout without blocking
        ::AbrSeek(m_session, 50000, ABR_POSITION_REVIEW_BUFFER_START);

        // query timeouts before seek completes and returns default -1 position
        EXPECT_EQ(-1, ::AbrGetLastSeekPositionWithTimeout(m_session, &clipping, 0));
        EXPECT_EQ(ABR_SEEK_TIMEOUT, clipping); // last value in the test

        // Previous query has timed out. So previous one will fail and be replaced by the the new one.
        lastSeekPosition = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_NE(0, lastSeekPosition);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        // stopping does not invalidate the latest seek position
        EXPECT_EQ(lastSeekPosition, ::AbrGetLastSeekPosition(m_session, &clipping));

        EXPECT_NE(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));
    }

    ::AbrDestroySession(m_session);
    m_session = NULL;

    //f_callbackSequenceVector.clear();
}

/**
 * Blocks the configured playlist download with 404, defaults to first if no value passed
 */
struct BlockNthPlaylistAsyncState
{
    Primitive<int, 1> m_requestToBlock;
    Primitive<int, 0> m_requestCount;
    bool shouldBlock() {return m_requestCount == m_requestToBlock;}
    BlockNthPlaylistAsyncState(int reqToBlock): m_requestToBlock(reqToBlock){}
};

struct BlockNthPlaylistAsyncRequest : public ChainedAsyncRequest
{
private:
    porting::shared_ptr<BlockNthPlaylistAsyncState> m_state;

    BlockNthPlaylistAsyncRequest(const BlockNthPlaylistAsyncRequest& other)
        : m_state(other.m_state)
    {}

    bool isPlaylist(const porting::string& url);

public:
    BlockNthPlaylistAsyncRequest(int reqToBlock = 1)
        : m_state(new BlockNthPlaylistAsyncState(reqToBlock))
    {}

    virtual Ptr cloneForNewRequest(Ptr nextInList);

    virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);
};

ChainedAsyncRequest::Ptr BlockNthPlaylistAsyncRequest::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<BlockNthPlaylistAsyncRequest> newRequest(new BlockNthPlaylistAsyncRequest(*this));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool BlockNthPlaylistAsyncRequest::isPlaylist(const porting::string& url) {
    bool playlist = false;
    if ((url.find("m3u") != porting::string::npos) || (url.find("mpd") != porting::string::npos)) {
        playlist = true;
    }
    return playlist;
}

bool BlockNthPlaylistAsyncRequest::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {

    if(isPlaylist(request->getUrl())) {
        ++m_state->m_requestCount;
        if (m_state->shouldBlock()) {
            return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, 404);
        } else {
            return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
        }
    } else {
        return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
    }
}



/**
 * Check that a seek after a tune failure triggers a retry of the failed tune.
 */
TEST_P(ComponentTests, SeekAfterTuneFailureTest) {

    // don't retry automatically
    m_callbacks._handleIndexingRetrievalError = dontRetry;

    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<BlockNthPlaylistAsyncRequest> blockPlaylist(new BlockNthPlaylistAsyncRequest());
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(blockPlaylist);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    if (expectAbleToPlay(GetParam().uri)) {

        ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitStatus(ABR_STATUS_POINTER_NOT_FOUND, &m_bailout)) <<
            "ABR_STATUS_POINTER_NOT_FOUND not received";

        // sleep to let everything stop after the status notificaton
        porting::sleep(250);

        // This seek should retry the initial tune
        // proxy is configured to allow the download the second time
        ::AbrSeek(m_session, 5000, ABR_POSITION_START_POINT);

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, and no error status update seen";

        EXPECT_GE(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT), 4500);
        ABR_SEEK_BOUNDARY_CLIPPING clipping;
        EXPECT_GE(::AbrGetLastSeekPosition(m_session, &clipping), 4500);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
    }

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

/**
 * General check on trick speed API (this does not check output at this time).
 */
TEST_P(ComponentTestsGeneral, TrickSpeedConfigTest) {
    //Both Sync and Async APIs supports trick mode
    ABR_SET_TRICK_SPEED_RESULT expectedIframeResult = ABR_SET_TRICK_SPEED_OK;

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    EXPECT_EQ(expectedIframeResult, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 2000));
    EXPECT_EQ(expectedIframeResult, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 4000));
    EXPECT_EQ(expectedIframeResult, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, -2000));
    EXPECT_EQ(expectedIframeResult, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, -4000));

    EXPECT_EQ(ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_NONE, 2000));
    EXPECT_EQ(ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_NONE, 4000));
    EXPECT_EQ(ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_NONE, -2000));
    EXPECT_EQ(ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_NONE, -4000));

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

/**
 * General check on user data API
 */
TEST_P(ComponentTestsGeneral, UserDataTest) {
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    ABR_USER_DATA data = 0;
    ::AbrSetUserData(m_session, data);
    EXPECT_EQ(::AbrGetUserData(m_session), data);
    ::AbrDestroySession(m_session);
    m_session = NULL;
}

class DeliveryModeCallbackTester
{
    porting::mutex m_mutex;
    porting::condition m_condition;
    int m_counter;
    bool m_seenChangeToSameMode;
    bool m_callbackWaiting;
public:
    DeliveryModeCallbackTester()
        : m_counter(0)
        , m_seenChangeToSameMode(0)
        , m_callbackWaiting(0)
    {}

    porting::mutex& getMutex() {
        return m_mutex;
    }

    int getNumberOfCallbacksSeen() {
        return m_counter;
    }
    bool seenChangeToSameMode() {
        return m_seenChangeToSameMode;
    }

    bool waitForCallback(porting::mutex::scoped_lock& lock, porting::milliseconds timeout) {
        bool result = m_condition.timed_wait(lock, timeout, porting::make_until_true(m_callbackWaiting));
        m_callbackWaiting = false;
        return result;
    }

    void changeCompleteNotification(const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
        porting::mutex::scoped_lock lock(m_mutex);
        m_callbackWaiting = true;
        m_condition.notify_all();
        m_counter += 1;
        if (oldDeliveryMode == newDeliveryMode) {
            m_seenChangeToSameMode = true;
        }
    }

    static void handleDeliveryModeChangeCompleteNotification(ABR_SESSION s, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
        DeliveryModeCallbackTester* tester = (DeliveryModeCallbackTester*)::AbrGetUserData(s);
        tester->changeCompleteNotification(oldDeliveryMode, newDeliveryMode);
    }
};

TEST_P(ComponentTestsGeneral, DeliveryModeNotificationsAlwaysCalledOnBackgroundThreadTest) {
    DeliveryModeCallbackTester callbackTester;
    m_callbacks._handleDeliveryModeChangeCompleteNotification = DeliveryModeCallbackTester::handleDeliveryModeChangeCompleteNotification;
    ABR_SESSION_CONFIG config = GetParam().config;
    config._userData = (ABR_USER_DATA)&callbackTester;
    m_session = ::AbrCreateSession(m_callbacks, config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    ASSERT_NE(::AbrGetUserData(m_session), static_cast<ABR_USER_DATA>(NULL));

    {
        // lock
        porting::mutex::scoped_lock lock(callbackTester.getMutex());
        // change delivery mode
        ::AbrPause(m_session);
        // unlock and wait
        EXPECT_TRUE(callbackTester.waitForCallback(lock, porting::milliseconds(1000)));
        // unchanging delivery mode - triggered callback on same thread (now fixed to use different thread)
        // because we have a locked mutex and the callback also locks the same mutex, using the same thread will report an error
        // our mutex class fires an assert if you attempt to lock it from the same thread that already has it locked
        // (test may not work correctly in release, where asserts are compiled out!)
        ::AbrPause(m_session);
        EXPECT_TRUE(callbackTester.waitForCallback(lock, porting::milliseconds(1000)));
        ASSERT_EQ(callbackTester.getNumberOfCallbacksSeen(), 2);
        ASSERT_EQ(callbackTester.seenChangeToSameMode(), true);
    }

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

/**
 * Ensure that serialise / restore API functions work.
 * Note, that it isn't possible to check that the result of the restoration causes the right thing to happen as that
 * is sensitive to network conditions which are too variable in CT. However, the inner capabilities are checked in
 * the unit tests.
 */
TEST_P(ComponentTestsGeneral, CheckSessionSerialisation) {

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    //This is the number of bytes produced by the library today
    static const int latestSerialisationSize = sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t) + sizeof(BitsPerSecond);
    //Allocate a buffer that is double the size to check that passing in a larger buffer is coolio with the library
    const int bufferSize = latestSerialisationSize * 2;
    //Passing null pointers will fail
    EXPECT_EQ(ABR_SERIALISE_SESSION_FAILED, ::AbrSerialiseSession(m_session, NULL, NULL));
    int length = 0;
    //A null pointer with non-null but zero length will fail but update the length to what is needed
    EXPECT_EQ(ABR_SERIALISE_SESSION_FAILED, ::AbrSerialiseSession(m_session, NULL, &length));
    EXPECT_EQ(latestSerialisationSize, length);
    char buf[latestSerialisationSize];
    //try with insufficient
    length = latestSerialisationSize / 2;
    EXPECT_EQ(ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE, ::AbrSerialiseSession(m_session, buf, &length));
    //Library should advertise what size it needs
    EXPECT_EQ(latestSerialisationSize, length);
    //try with larger buffer
    length = bufferSize;
    EXPECT_EQ(ABR_SERIALISE_SESSION_SUCCESS, ::AbrSerialiseSession(m_session, buf, &length));
    EXPECT_EQ(latestSerialisationSize, length);
    //try with minimum
    length = latestSerialisationSize;
    EXPECT_EQ(ABR_SERIALISE_SESSION_SUCCESS, ::AbrSerialiseSession(m_session, buf, &length));
    EXPECT_EQ(latestSerialisationSize, length);
    //restoring null pointers is just dumb
    EXPECT_EQ(ABR_SERIALISE_SESSION_FAILED, ::AbrRestoreSession(m_session, NULL, NULL));
    //restoring a null pointer with good length isn't cricket and deserves to fail
    length = latestSerialisationSize;
    EXPECT_EQ(ABR_SERIALISE_SESSION_FAILED, ::AbrRestoreSession(m_session, NULL, &length));
    //restoring half the needed bytes is plain rude and should be rejected
    length = latestSerialisationSize / 2;
    EXPECT_EQ(ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE, ::AbrRestoreSession(m_session, buf, &length));
    //this is just right
    length = latestSerialisationSize;
    EXPECT_EQ(ABR_SERIALISE_SESSION_SUCCESS, ::AbrRestoreSession(m_session, buf, &length));

    ::AbrDestroySession(m_session);
    m_session = NULL;
    //Confirm that serialisation of that data works for a different session handle too
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    length = latestSerialisationSize;
    EXPECT_EQ(ABR_SERIALISE_SESSION_SUCCESS, ::AbrRestoreSession(m_session, buf, &length));

    ::AbrDestroySession(m_session);
    m_session = NULL;
}



/*
 * Let's confirm that the circular buffer implementation is sound before trying to test anything else :)
 */
TEST_F(ComponentTestsGeneral, CircularBufferCheck) {
    static const unsigned stepSize = 188 * 4;
    abr::CircularBuffer cb(stepSize * 2);
    static const unsigned  littleBufferSize = 200;
    static const unsigned  bigBufferSize = stepSize + 1;
    static char buf[bigBufferSize];

    for(unsigned x=0;x<bigBufferSize;++x) {
        //don't care about contents but let's do something predictable
        buf[x] = static_cast<char>(x);
    }

    EXPECT_LT(littleBufferSize, bigBufferSize);
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(littleBufferSize);
    EXPECT_EQ(littleBufferSize, cb.getCurrentDownloadExpectedSize());
    EXPECT_TRUE(cb.addContent(buf, littleBufferSize));
    ABR_CIRCULAR_BUFFER_ENTRY firstEntry, secondEntry, thirdEntry;
    cb.updateCircularBufferEntry(firstEntry);
    EXPECT_EQ(littleBufferSize, firstEntry.buff_length);
    EXPECT_EQ(0U, firstEntry.buff_aux_length);
    cb.finaliseDownload();
    //this will move the position on to the next step
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(littleBufferSize);
    EXPECT_EQ(littleBufferSize, cb.getCurrentDownloadExpectedSize());
    EXPECT_TRUE(cb.addContent(buf, littleBufferSize));
    cb.updateCircularBufferEntry(secondEntry);
    cb.finaliseDownload();
    EXPECT_EQ(cb.getBuffer() + stepSize, secondEntry.p_buff);
    EXPECT_EQ(littleBufferSize, secondEntry.buff_length);
    EXPECT_EQ(0U, secondEntry.buff_aux_length);
    EXPECT_TRUE(cb.freeContent(firstEntry));
    //the next entry will trigger a wrap to zero
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(littleBufferSize);
    EXPECT_EQ(littleBufferSize, cb.getCurrentDownloadExpectedSize());
    EXPECT_TRUE(cb.addContent(buf, littleBufferSize));
    cb.updateCircularBufferEntry(thirdEntry);
    cb.finaliseDownload();
    EXPECT_EQ(cb.getBuffer(), thirdEntry.p_buff);
    EXPECT_EQ(littleBufferSize, thirdEntry.buff_length);
    //at this point, the buffer is "full" { third, second }
    //Now, record the download point (which is in the middle) and then free all the space in the buffer
    cb.initialiseDownloadPoint();
    EXPECT_TRUE(cb.freeContent(secondEntry));
    EXPECT_TRUE(cb.freeContent(thirdEntry));
    //From the mid point, try to add big buffer; this will cause a wrap
    cb.setCurrentDownloadExpectedSize(bigBufferSize);
    EXPECT_EQ(bigBufferSize, cb.getCurrentDownloadExpectedSize());
    EXPECT_TRUE(cb.addContent(buf, bigBufferSize));
    cb.updateCircularBufferEntry(firstEntry);
    cb.finaliseDownload();
    EXPECT_EQ(cb.getBuffer() + stepSize, firstEntry.p_buff);
    EXPECT_EQ(bigBufferSize, firstEntry.buff_length + firstEntry.buff_aux_length);
    EXPECT_EQ(bigBufferSize - stepSize, firstEntry.buff_aux_length);
    EXPECT_TRUE(cb.freeContent(firstEntry));

    //Check that bad allocator usage is tracked correctly
    cb.reset();
    //null
    EXPECT_FALSE(cb.addContent(0, 0));
    //not null, zero length
    EXPECT_FALSE(cb.addContent(buf, 0));
    //too big
    EXPECT_FALSE(cb.addContent(buf, stepSize * 50));
    //trying to add data before initialising download point
    EXPECT_FALSE(cb.addContent(buf, littleBufferSize));
    //out of order free
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(littleBufferSize);
    EXPECT_TRUE(cb.addContent(buf, littleBufferSize));
    cb.updateCircularBufferEntry(firstEntry);
    cb.finaliseDownload();
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(littleBufferSize);
    EXPECT_TRUE(cb.addContent(buf, littleBufferSize));
    cb.updateCircularBufferEntry(secondEntry);
    cb.finaliseDownload();
    EXPECT_TRUE(cb.freeContent(secondEntry));
    EXPECT_TRUE(cb.freeContent(firstEntry));
    EXPECT_EQ(4, cb.getBadAllocationCount(true));
    EXPECT_EQ(0, cb.getBadAllocationCount());
    //Finally try to cancel mid "transfer"
    cb.reset();
    //Add the buffers in pieces, cancel the second transfer and ensure that the download point is restored
    const unsigned littlePieceSize = littleBufferSize / 4;
    EXPECT_EQ(littlePieceSize * 4, littleBufferSize);
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(littleBufferSize);
    for(unsigned x=0;x<littleBufferSize;x+=littlePieceSize) {
        EXPECT_TRUE(cb.addContent(buf + x, littlePieceSize));
        cb.updateCircularBufferEntry(firstEntry);
        EXPECT_EQ(x + littlePieceSize, firstEntry.buff_length);
    }
    cb.finaliseDownload();
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(littleBufferSize);
    EXPECT_TRUE(cb.addContent(buf, littlePieceSize));
    cb.updateCircularBufferEntry(secondEntry);
    EXPECT_EQ(littlePieceSize, secondEntry.buff_length);
    cb.cancelDownloadInProgress();
    cb.freeCurrentDownload();
    //use thirdEntry to check that the recorded download position is discarded
    cb.updateCircularBufferEntry(thirdEntry);
    EXPECT_EQ(0U, thirdEntry.buff_length);
    //having cancelled, it won't be possible to add more content
    EXPECT_FALSE(cb.addContent(buf, littlePieceSize));
    cb.initialiseDownloadPoint();
    EXPECT_TRUE(cb.addContent(buf, littleBufferSize));
    cb.updateCircularBufferEntry(thirdEntry);
    EXPECT_EQ(secondEntry.p_buff, thirdEntry.p_buff);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(firstEntry));
    //second was never completed so is not to be freed
    EXPECT_TRUE(cb.freeContent(thirdEntry));
    //An attempt was made to add content above after cancelling so there will be one error
    EXPECT_EQ(1, cb.getBadAllocationCount(true));
}



TEST_F(ComponentTestsGeneral, CircularBufferWrapOnZero) {
    //
    // the CB can fit 2 segments and 2/5 of a segment, so
    // the thrid one will wrap in the second addContent but
    // buf will completily fit in the CB and next addContent
    // will start in 0, CB is recording the endPoint, no the startpoint
    // so we avoid to use 0 as entry index.
    //

    static const unsigned stepSize = 188 * 4;
    abr::CircularBuffer cb(stepSize * 12);
    static char buf     [stepSize+1];


    for(unsigned x=0;x<stepSize;++x) {
        //don't care about contents but let's do something predictable
        buf[x] = static_cast<char>(x);
    }


    ABR_CIRCULAR_BUFFER_ENTRY firstEntry, secondEntry, thirdEntry;

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(stepSize);
    for (int i = 0 ; i < 5 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf, stepSize));
    }
    cb.updateCircularBufferEntry(firstEntry);
    cb.finaliseDownload();


    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(stepSize);
    for (int i = 0 ; i < 5 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf, stepSize));
    }
    cb.updateCircularBufferEntry(secondEntry);
    cb.finaliseDownload();

    // free the first entry to give room to the next segment
    EXPECT_TRUE(cb.freeContent(firstEntry));
    cb.initialiseDownloadPoint();

    //
    // now we have room to add ane segment the fist 2 addContent
    // will be at the end on the CB, the next three at the begining of the buffer
    //
    cb.setCurrentDownloadExpectedSize(stepSize);
    for (int i = 0 ; i < 5 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf, stepSize));
    }
    cb.updateCircularBufferEntry(thirdEntry);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(secondEntry));

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(stepSize);
    for (int i = 0 ; i < 5 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf, stepSize));
    }
    cb.updateCircularBufferEntry(firstEntry);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(thirdEntry));

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(stepSize);
    for (int i = 0 ; i < 5 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf, stepSize));
    }
    cb.updateCircularBufferEntry(secondEntry);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(firstEntry));

}


TEST_F(ComponentTestsGeneral, CircularBufferCancelDownloads) {
    //
    //   s1        s2    cancel  current
    //  _______ _______ _______  _______
    // [[35344] [35344] [17672]  [35344] ] total = 141376 - 17672
    //
    // then we continue the download get next segment wrapped
    // and cancel it in the same way to test the cancelation
    // in both places, not wrapped and wrapped.
    //
    //  deleted  deleted cancel     s4    s1 wrapped
    //  _______ _______ _______  _______  ______
    // [[35344] [35344] [17672]  [35344] [17672]] total = 141376 - 17672
    //
    //  rest        (s2)current
    // __________   ________
    // [[2209 * 2]  [35344]]
    //
    static const unsigned size = 188 * 752; // 141376;
    static const int downloadSize = size/4;
    //static const int downloadCancelSize = size/8;
    static int step = ( size/4 ) / 16 ; // 2209
    abr::CircularBuffer cb(size);

    static char buf[size];

    ABR_CIRCULAR_BUFFER_ENTRY firstEntry, secondEntry, thirdEntry,fourthEntry;

    for(unsigned x=0;x<size;++x) {
        //don't care about contents but let's do something predictable
        buf[x] = static_cast<char>(x);
    }

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(firstEntry);
    cb.finaliseDownload();

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(secondEntry);
    cb.finaliseDownload();

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 8 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(thirdEntry);
    EXPECT_TRUE(cb.freeContent(firstEntry));
    // cancel the entry
    cb.cancelDownloadInProgress();

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    // freeing the cancelled entry
    // this is an error, we can not free in this point.
    // we are doing it and logging an error
    EXPECT_FALSE(cb.freeContent(thirdEntry));
    cb.updateCircularBufferEntry(fourthEntry);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(secondEntry));
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(firstEntry);
    cb.finaliseDownload();

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(secondEntry);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(fourthEntry));

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(thirdEntry);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(firstEntry));

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(fourthEntry);
    cb.finaliseDownload();

    EXPECT_TRUE(cb.freeContent(secondEntry));
    EXPECT_TRUE(cb.freeContent(thirdEntry));

    // this entry is wrapping so lets cancel it to see if everithing is ok in this situation.
    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 10 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(firstEntry);
    cb.cancelDownloadInProgress();

    cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 8 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    // this is an error , we cannnot free in this point.
    // we are doing it and logging an error.
    EXPECT_FALSE(cb.freeContent(firstEntry));
    for (int i = 0 ; i < 8 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(secondEntry);

    cb.cancelDownloadInProgress();
    // lets initialize the next download before cancel the current one.
    cb.initialiseDownloadPoint();
    EXPECT_TRUE(cb.freeContent(secondEntry));


    //cb.initialiseDownloadPoint();
    cb.setCurrentDownloadExpectedSize(downloadSize);
    for (int i = 0 ; i < 16 ; ++i) {
        EXPECT_TRUE(cb.addContent(buf+(i*step), step));
    }
    cb.updateCircularBufferEntry(secondEntry);
    cb.cancelDownloadInProgress();
    EXPECT_TRUE(cb.freeContent(secondEntry));
}

TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, IsoBmffDemuxAuStreamAndStop) {

    SCOPED_TRACE("IsoBmffDemuxAuStreamAndStop");

    //using SystemDrivenPts
    useSystemClockDrivenPts();

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    ASSERT_NO_FATAL_FAILURE(basicStreamingTest(true));
}

TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, IsoBmffDemuxManifestFailureOnInitialTune) {

    SCOPED_TRACE("IsoBmffDemuxManifestFailureOnInitialTune");

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    m_callbacks._demux._handleAllPes = NULL;

    // add handler to select streams during DEMUX
    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;
    ::AbrSetSourceURI(session, "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/iDontExist.mpd", 0, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STATUS_CATCHER, &m_bailout)) <<
            "ABR_STATUS_CATCHER not received, and no error status update seen";

    ASSERT_TRUE(m_callbackMonitor.getCurrentStatus() == ABR_STATUS_POINTER_NOT_FOUND);

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, IsoBmffDemuxManifestFailureOnReload) {

    SCOPED_TRACE("IsoBmffDemuxManifestFailureOnReload");

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    m_callbacks._demux._handleAllPes = NULL;

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<BlockNthPlaylistAsyncRequest> blockPlaylist(new BlockNthPlaylistAsyncRequest(2));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(blockPlaylist);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);


    // add handler to select streams during DEMUX
    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    ::AbrSetSourceURI(session, "file://TestSource/fakeLive.mpd", 0, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

    if (!m_bailout) {

        // Start
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        sleep(5);

        // 2nd mpd request will fail, but we do not raise status checks for failures in live, and we will never refetch for VOD
        ASSERT_FALSE(m_callbackMonitor.getCurrentStatus() == ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT);

        doNormalStopAndDestroy();
    }
}


TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, IsoBmffDemuxManifestFailureOnVODChangeBR) {

    SCOPED_TRACE("IsoBmffDemuxManifestFailureOnVODChangeBR");

    //using SystemDrivenPts
    useSystemClockDrivenPts();

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    m_callbacks._demux._handleAllPes = NULL;

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<BlockNthPlaylistAsyncRequest> blockPlaylist(new BlockNthPlaylistAsyncRequest(2));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(blockPlaylist);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    // add handler to select streams during DEMUX
    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    ::AbrSetSourceURI(session, "file://TestSource/test.mpd", 0, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

    if (!m_bailout) {

        // Start
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        sleep(5);

        // 2nd mpd request will fail, but we do not raise status checks for failures in live, and we will never refetch for VOD
        ASSERT_TRUE(m_callbackMonitor.getCurrentStatus() == ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT);

        doNormalStopAndDestroy();
    }
   else {
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, IsoBmffDemuxPesStreamAndStop) {

    SCOPED_TRACE("IsoBmffDemuxPesStreamAndStop");

   //using SystemDrivenPts
   useSystemClockDrivenPts();

   //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = NULL;
    m_callbacks._demux._handleH264Video = NULL;
    FrameTracker tracker;


/** TODO: Still need this?!
            ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
#ifdef ABR_USE_DECODER_CLOCK
#ifdef ABR_USE_STREAM_FLAGS
            static_cast<StreamPcrDrivenPts*>(clockProvider)->handlePes(session, pes, streamFlags);
#else
            static_cast<StreamPcrDrivenPts*>(clockProvider)->handlePes(session, pes);
#endif
#else
#endif
*/

    // This proxy will be counting how many video and audio handleAllPes callbacks we get, and checking start code for video
    porting::shared_ptr<CallbackProxy> pesCatcher(static_cast<CallbackProxy *>(new PesCatcher(&tracker)));
    m_handleAllPESCatcher.addProxy(pesCatcher);

    // This proxy will be checking that we had the right number of handleAllPes calls and restarting the counters for every new chunk
    // For this particular asset, trun values are 60 for video and 94 for audio, but audio data gets coalesced into 19 non-empty PES calls
    startOfChunkFrameCountChecker* frameCounterChecker = new startOfChunkFrameCountChecker(&tracker, 60, 19);
    //Test expectation does not depends on missing chunk so chose to ignore
    frameCounterChecker->setIgnoreMissingChunk(true);
    porting::shared_ptr<CallbackProxy> startOfChunkProxy(static_cast<CallbackProxy *>(frameCounterChecker));
    m_startOfChunkCatcher.addProxy(startOfChunkProxy);

    // Add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    ASSERT_NO_FATAL_FAILURE(basicStreamingTest());

    // Make sure we actually pushed data to the HOST
    EXPECT_GT(static_cast<startOfChunkFrameCountChecker *>(startOfChunkProxy.get())->getTotalFrames(), 200);

    // Note to reviewer, previous checks now done in proxy
}

TEST_P(ComponentTestsIsoBmffH264DemuxDownload, IsoBmffDemuxPesDownloadAsNRTRECORDINGSessionType) {

    SCOPED_TRACE("IsoBmffDemuxPesDownloadAsNRTRECORDINGSessionType");

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = NULL;
    m_callbacks._demux._handleH264Video = NULL;

    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    porting::shared_ptr<CallbackProxy> bufferLevelStatusCatcher(static_cast<CallbackProxy*>(new BufferLevelStatusCatcher()));
    m_statusCatcher.addProxy(bufferLevelStatusCatcher);

    FrameTracker tracker;

    // Add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Don't wait for START_OF_CONTENT since an NRT_RECORDING will internally discard data and generate missing chunks.
    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    ::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
    } else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";
    }

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Wait for 3 chunks to be delivered
        for (int i = 0; i < 3; i++) {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout)) <<
                "ABR_START_OF_CHUNK not received, and no error status update seen";
        }

        // Check that we flush the buffer levels as we go
        EXPECT_TRUE(static_cast<BufferLevelStatusCatcher*>(bufferLevelStatusCatcher.get())->bufferHasDataStatusRaised);
        EXPECT_TRUE(static_cast<BufferLevelStatusCatcher*>(bufferLevelStatusCatcher.get())->bufferIsEmptyStatusRaised);

        doNormalStopAndDestroy();
    }

}


TEST_P(ComponentTestsIsoBmffH265DemuxDelivery, IsoBmffDemuxPesStreamAndStop) {

    SCOPED_TRACE("IsoBmffDemuxPesStreamAndStop");

    //using SystemDrivenPts
    useSystemClockDrivenPts();

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = NULL;
    m_callbacks._demux._handleH264Video = NULL;

    porting::shared_ptr<CallbackProxy> handleAllPesProxy(static_cast<CallbackProxy *>(new PesCatcher()));
    m_handleAllPESCatcher.addProxy(handleAllPesProxy);

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    ASSERT_NO_FATAL_FAILURE(basicStreamingTest());

    // Make sure we actually pushed data to the HOST
    EXPECT_GT(static_cast<PesCatcher*>(handleAllPesProxy.get())->getCallbackCount(), 200);
}

TEST_P(ComponentTestsIsoBmffH265DemuxDelivery, IsoBmffH265DemuxAuStreamAndStop) {

    SCOPED_TRACE("IsoBmffH265DemuxAuStreamAndStop");

    //using SystemDrivenPts
    useSystemClockDrivenPts();

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    m_callbacks._demux._handleAllPes = NULL;

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    ASSERT_NO_FATAL_FAILURE(basicStreamingTest());
}

/**
 * This seems to be a bucket of tests to make the API coverage happy!
 */
TEST_P(ComponentTestsGeneral, VariousTestsWithSegmentDeliverer) {

    //Force the branch where the block size is defaulted in session creation
    ABR_SESSION_CONFIG configCopy = GetParam().config;
    configCopy._decrypt._blockSizeMax = 0;
    m_session = ::AbrCreateSession(m_callbacks, configCopy);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
        "ABR_STREAMING_READY not received, and no error status update seen";

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ::AbrTriggerSubchannelRefresh(m_session);

        ::AbrTriggerStreamRefresh(m_session);

        ::AbrHandleDecoderUnderflow(m_session);

        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;

    }
}

TEST_P(ComponentTestsGeneral, VariousTestsWithUnpacedDelivererAndNoLDPTS) {

    //Force the branch where the block size is defaulted in session creation
    ABR_SESSION_CONFIG configCopy = GetParam().config;
    configCopy._decrypt._blockSizeMax = 0;

    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;
    m_callbacks._getLastDisplayPts = NULL;

    m_session = ::AbrCreateSession(m_callbacks, configCopy);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), 0);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
        "ABR_STREAMING_READY not received, and no error status update seen";

    porting::shared_ptr<CallbackProxy> bufferLevelStatusCatcher(static_cast<CallbackProxy*>(new BufferLevelStatusCatcher()));
    m_statusCatcher.addProxy(bufferLevelStatusCatcher);

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ::AbrTriggerSubchannelRefresh(m_session);

        ::AbrTriggerStreamRefresh(m_session);

        ::AbrHandleDecoderStart(m_session);
        ::AbrHandleDecoderUnderflow(m_session);

        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;

        EXPECT_TRUE(static_cast<BufferLevelStatusCatcher*>(bufferLevelStatusCatcher.get())->bufferHasDataStatusRaised);
        EXPECT_TRUE(static_cast<BufferLevelStatusCatcher*>(bufferLevelStatusCatcher.get())->bufferIsEmptyStatusRaised);
    }
}

/**
 * Seek to UTC date/time in DASH stream
 */
TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, IsoBmffSeekToUtc) {
    SCOPED_TRACE("IsoBmffSeekToUtc");

    //using SystemDrivenPts
    useSystemClockDrivenPts();

    UtcTimeInstant manifestAvailabilityStart("2013-02-06T15:46:18Z");    // asset only has 9 available segments: end=15:46:36
    UtcTimeInstant startBound("2013-02-06T15:46:22Z");
    UtcTimeInstant endBound("2013-02-06T15:46:32Z");
    const int maxOffset = 1500;   // allowed error in position due to alignment with segments
    const int mask32 = 0xffffffff;
    DurationMs startBoundMs = (startBound() - manifestAvailabilityStart()) & mask32;
    DurationMs endBoundMs = (endBound() - manifestAvailabilityStart()) & mask32;

    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAllPes = NULL;    // prepare session - no need to catch chunks for this test

    // Can't use doNormalMediaStreamerCreateAndSetSource as bounds must be set during startup
    // Modified copy inserted here
    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;
    // Set bounds - must be set before session is started
    ::AbrSetSeekBounds(m_session, startBound(), endBound());
    ::AbrSetSourceURI(session, GetParam().uri.c_str(), static_cast<int>(startBoundMs), ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
    } else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) <<
            "ABR_START_OF_CONTENT not received, and no error status update seen";

        if(m_callbacks._demux._handleTick != NULL) {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_HANDLE_DEMUX_READY, &m_bailout)) <<
                "ABR_HANDLE_DEMUX_READY not received, and no error status update seen";
        } else {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
                "ABR_STREAMING_READY not received, and no error status update seen";
        }
    }

    if(!m_bailout) {
        ::AbrStart(m_session);
        // Expect a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Seek into the bounded section of the manifest
        UtcTimeInstant seekTarget("2013-02-06T15:46:30Z");
        DurationMs seekTargetMs = (seekTarget() - manifestAvailabilityStart()) & mask32;

        ::AbrSeekToDate(m_session, seekTarget());
        ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
        int position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_EQ(position, seekTargetMs);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
        position = ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT);
        EXPECT_GE(position, seekTargetMs - maxOffset);

        // Set tighter bounds - these should be ignored because session is already started
        UtcTimeInstant startBound2("2013-02-06T15:46:28Z");
        ::AbrSetSeekBounds(m_session, startBound2(), endBound());

        // Seek within original bounds but outside tighter bounds - no clipping to new bounds
        seekTarget = UtcTimeInstant(startBound() + 2000);
        seekTargetMs = (seekTarget() - manifestAvailabilityStart()) & mask32;
        ::AbrSeekToDate(m_session, seekTarget());
        clipping = ABR_SEEK_NOT_CLIPPED;
        position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_EQ(position, seekTargetMs);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
        position = ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT);
        EXPECT_GE(position, seekTargetMs - maxOffset);
        EXPECT_LE(position, seekTargetMs + maxOffset);

        // Seek in manifest but before bounds - clip to original bounds
        seekTarget = UtcTimeInstant(manifestAvailabilityStart() + 2000);
        ::AbrSeekToDate(m_session, seekTarget());
        clipping = ABR_SEEK_NOT_CLIPPED;
        position = ::AbrGetLastSeekPosition(m_session, &clipping);
        EXPECT_EQ(position, startBoundMs);
        EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);
        position = ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT);
        EXPECT_GE(position, startBoundMs - maxOffset);

        // seek in manifest after bounds - clip to original bound
        seekTarget = UtcTimeInstant(endBound() + 2000);
        ::AbrSeekToDate(m_session, seekTarget());
        clipping = ABR_SEEK_NOT_CLIPPED;
        position = ::AbrGetLastSeekPosition(m_session, & clipping);
        EXPECT_EQ(position, endBoundMs);
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);
        position = ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT);
        EXPECT_LE(position, endBoundMs + maxOffset);

        doNormalStopAndDestroy();
    }
}


/**
 * Tune to non-zero initial position and then immediately seek after that.
 */
TEST_P(ComponentTests, SeekToStartAfterOffsettedTune) {

    abr::porting::vector<ConfigAndUri> theUris = getConfigsAndUris(SHORT_FILE_CONTENT);

    for (abr::porting::vector<ConfigAndUri>::const_iterator uriIter = theUris.begin();
        uriIter != theUris.end();
        ++uriIter) {

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

        ::AbrSetSourceURI(m_session, uriIter->uri.c_str(), 20000, ABR_POSITION_START_POINT);

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, and no error status update seen";

        if (!m_bailout) {
            ::AbrStart(m_session);
            ::AbrGetLastSeekPosition(m_session, 0);
            ::AbrSeek(m_session, 0, ABR_POSITION_START_POINT);

            EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, 0));
            /*
                Check that we are able to seek to an earlier point than the initial tune position.
                We do not compare to 0, as if the first bit of data was delivered before the
                getCurrentPosition was processed, (which waits for info from deliverer)
                then the contents a/v gap would be used as a burst, and our current
                position would start from roughly 700ms
            */
            EXPECT_LT(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), 1000);

            ::AbrStop(m_session, ABR_STOP_MOSTLY);
        }
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

/**
 * @brief TEST_P
 *
 * Old Name : CQ1561566progressSinceStartMsNotWorkingTest
 *
 * Intent:
 *  This test try to check that after a tune, the initial value of _msFromStart is
 *  the attainedSeekPosition.
 *
 */
TEST_P(ComponentTests, CQ1561566_msFromStartShouldBeSetToSeekPositionAfterANewTune) {

    if (expectAbleToPlay(GetParam().uri)) {

        /**no reuse so will leave here for now*/
        struct CQ1561566HandleStartOfChunkCatcher: public CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> {

            CQ1561566HandleStartOfChunkCatcher(const abr::porting::vector<unsigned long>& seekPositions):
                m_listOfStarts(seekPositions){
                    m_current = m_listOfStarts.begin();
                    m_next = m_listOfStarts.begin();
                    ++m_next;
            }
            void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo){
                ASSERT_TRUE(chunkInfo != NULL);
                if (m_next != m_listOfStarts.end() && *m_next == chunkInfo->_msFromStart) {
                    ++m_current;
                    ++m_next;
                }
                EXPECT_GE(chunkInfo->_msFromStart,*m_current);
            }
            const abr::porting::vector<unsigned long>& m_listOfStarts;
            abr::porting::vector<unsigned long>::const_iterator m_current;
            abr::porting::vector<unsigned long>::const_iterator m_next;
        };
        bool isPtrFile = GetParam().uri.find(".ptr") != porting::string::npos;
        porting::shared_ptr<CallbackProxy> myOtherCatcher(static_cast<CallbackProxy *>(new CQ1561566HandleStartOfChunkCatcher(GetParam().seekPositions)));
        m_startOfChunkCatcher.addProxy(myOtherCatcher);

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session,0),0);
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, and no error status update seen";
        if (!m_bailout) {
            ::AbrStart(m_session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

            // Wait for one START_OF_CHUNK callback so that our handler can check them
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) <<
                "ABR_START_OF_CHUNK not received, and no error status update seen";

            ::AbrSeek(m_session, 30000*5, ABR_POSITION_START_POINT);
            EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0),((!isPtrFile)?148800:30000*5));

            // Wait for one START_OF_CHUNK callback so that our handler can check them
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) <<
                "ABR_START_OF_CHUNK not received, and no error status update seen";

            ::AbrSeek(m_session, 1000, ABR_POSITION_START_POINT);
            EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0), 0);

            // Wait for one START_OF_CHUNK callback so that our handler can check them
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) <<
                "ABR_START_OF_CHUNK not received, and no error status update seen";

            ::AbrSeek(m_session, 60000*15, ABR_POSITION_START_POINT);
            EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0),((!isPtrFile)?895360:60000*15) );

            // Wait for one START_OF_CHUNK callback so that our handler can check them
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) <<
                "ABR_START_OF_CHUNK not received, and no error status update seen";

            ::AbrSeek(m_session, 1000, ABR_POSITION_START_POINT);
            EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0),0);

            // Wait for one START_OF_CHUNK callback so that our handler can check them
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CHUNK, &m_bailout, 30000)) <<
                "ABR_START_OF_CHUNK not received, and no error status update seen";

            doNormalStopAndDestroy();
        }
    }
}

/**
 * Ensure that the values restored into the session are propagated to the statistic reporting ASAP
 */
TEST_P(ComponentTests, DISABLED_CheckSessionRestoredNotification) {

    struct StatisticsCatcher : public CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*> {
        porting::condition m_condAcquiredBytesChange;
        porting::mutex m_lockAcquiredBytesChange;
        bool m_hasBeenDone;

        StatisticsCatcher() {
            m_hasBeenDone = false;
        }

        void execute (ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback) {
            porting::mutex::scoped_lock l(m_lockAcquiredBytesChange);
            if (!m_hasBeenDone) {
                EXPECT_EQ(1600000U,feedback->_observedBitrate);
                m_hasBeenDone = true;
                m_condAcquiredBytesChange.notify_one();
            }
        }

        bool waitAcquiredBytesChange(int timeout) {
            porting::mutex::scoped_lock l(m_lockAcquiredBytesChange);
            return m_condAcquiredBytesChange.timed_wait(l, porting::milliseconds(timeout), porting::make_until_true(m_hasBeenDone));
        }
    };


    porting::shared_ptr<CallbackProxy> myCatcher(static_cast<CallbackProxy*>(new StatisticsCatcher));

    m_statisticsCatcher.addProxy(myCatcher);
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);

    // Set sessionInfo to change subchannel
    SessionInfo sessionInfo(ABR_SERIALISE_SESSION_TYPE_HLS, 3, 1600000);
    int outLen = sessionInfo.len();
    ::AbrRestoreSession(m_session,sessionInfo,&outLen);
    EXPECT_TRUE(static_cast<StatisticsCatcher*>(myCatcher.get())->waitAcquiredBytesChange(2000));
    ::AbrDestroySession(m_session);
    m_session = NULL;

}

/*
 * Test the Windows 8 Simple Demux feature by checking that
 * the HandleReady and HandleAllPES callbacks are received.
 */
TEST_P(ComponentTestsSyncHttpApi, Windows8SimpleDemux) {

    // Enable demux deliverer
    m_callbacks._demux._handleTick = &proxyHandleTick;
    ASSERT_TRUE(NULL != clockProvider);
    //There is no need to test with a synthesised clock as this is Windows API specific
    useSystemClockDrivenPts();
    // Create Session
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Add Proxies
    porting::shared_ptr<CallbackProxy> handleReadyProxy(static_cast<CallbackProxy *>(new HandleDemuxReadyCallbackProxy()));
    m_handleReadyCatcher.addProxy(porting::shared_ptr<CallbackProxy>(handleReadyProxy));

    porting::shared_ptr<CallbackProxy> handleAllPESProxy(static_cast<CallbackProxy *>(new PesCatcher()));
    m_handleAllPESCatcher.addProxy(handleAllPESProxy);

    porting::shared_ptr<CallbackProxy> waitingCatcher(static_cast<CallbackProxy *>(new StartOfChunkWaitingFor()));
    m_startOfChunkCatcher.addProxy(waitingCatcher);

    // Start
    ::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);
    ::AbrStart(m_session);

    // wait a bit
    static_cast<StartOfChunkWaitingFor*>(waitingCatcher.get())->wait(90000,5);

    EXPECT_TRUE(!static_cast<PesCatcher*>(handleAllPESProxy.get())->m_idMap.empty());
    EXPECT_TRUE(static_cast<HandleDemuxReadyCallbackProxy*>(handleReadyProxy.get())->wasCalled());

    // Stop
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrDestroySession(m_session);
    m_session = NULL;
}

// This test seeks out of bounds while in stop mode, with burst larger than a segment's length.
// handleStreamingReady and endOfContent notifications should be sent. CQ2070111.
TEST_P(ComponentTestsLongBurst, JumpToOutOfBoundsWhileStopped_CorrectNotificationSent) {

    porting::shared_ptr<CallbackProxy> myReadyCatcher(static_cast<StreamingReadyProxy*>(new checkChunkInfo()));
    m_streamingReadyCatcher.addProxy(myReadyCatcher);


    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ::AbrStop(m_session, 0);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, when expected";
        EXPECT_EQ(0, (static_cast<checkChunkInfo*>(myReadyCatcher.get()))->getFollowingFlushValue());
        EXPECT_EQ(0, (static_cast<checkChunkInfo*>(myReadyCatcher.get()))->getFollowingEcmPsiChangeValue());

        // Now let's seek out of bounds. We will publish an end of stream segment, and should raise streamingReady (so this segment can be delivered).
        ::AbrSeek(m_session, 12000000, ABR_POSITION_REVIEW_BUFFER_START); // out of bounds
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
            "ABR_STREAMING_READY not received, when expected";
        EXPECT_EQ(1, (static_cast<checkChunkInfo*>(myReadyCatcher.get()))->getFollowingFlushValue());
        EXPECT_EQ(0, (static_cast<checkChunkInfo*>(myReadyCatcher.get()))->getFollowingEcmPsiChangeValue());

        // As we received streamingReady, let's start ABR. We should then be able to send endOfContent.
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_END_OF_CONTENT, &m_bailout)) <<
            "ABR_END_OF_CONTENT not received, and no error status update seen";
        doNormalStopAndDestroy();
    }
}

void ComponentTestsIFrame::SetUp() {
    ComponentTests::SetUp();

    // add a handler to check renderData callbacks and allow them to be checked / waited for
    m_statusCheckRenderDataCatcher.reset(new statusCheckRenderDataCatcher());
    m_renderDataCatcher.addProxy(m_statusCheckRenderDataCatcher);
}

void ComponentTestsIFrameRealContent::SetUp() {
    ComponentTests::SetUp();

    // add a handler to check renderData callbacks and allow them to be checked / waited for
    m_statusCheckRenderDataCatcher.reset(new statusCheckRenderDataCatcher());
    m_renderDataCatcher.addProxy(m_statusCheckRenderDataCatcher);
}

void ComponentTestsAsyncUnpaced::SetUp() {
    ComponentTests::SetUp();
    // adds flushChunkTokens callback to enable UnpacedDeliverer
    m_callbacks._flushChunkTokens = proxyFlushChunkTokens;
}

void ComponentTestsAsyncUnpacedIFrame::SetUp() {
    ComponentTestsAsyncUnpaced::SetUp();

    // add a handler to check renderData callbacks and allow them to be checked / waited for
    m_statusCheckRenderDataCatcher.reset(new statusCheckRenderDataCatcher());
    m_renderDataCatcher.addProxy(m_statusCheckRenderDataCatcher);
}

void ComponentTestsAsyncUnpacedIFrameRealContent::SetUp() {
    ComponentTestsAsyncUnpaced::SetUp();

    // add a handler to check renderData callbacks and allow them to be checked / waited for
    m_statusCheckRenderDataCatcher.reset(new statusCheckRenderDataCatcher());
    m_renderDataCatcher.addProxy(m_statusCheckRenderDataCatcher);
}

void ComponentTestsEncrypted::SetUp() {
    ComponentTests::SetUp();

    // add a handler to check renderData callbacks and allow them to be checked / waited for
    m_statusCheckRenderDataCatcher.reset(new statusCheckRenderDataCatcher());
    m_renderDataCatcher.addProxy(m_statusCheckRenderDataCatcher);
}

void ComponentTestsChangeMasterPlaylist::SetUp() {
    ComponentTests::SetUp();
}

/**
 * Tests I-frame playback using Paced Deliverer
 * Uses ABR_FEEDBACK_DETAIL::_attainedPlaybackSpeed to determine that test is using trickmode
 */
TEST_P(ComponentTestsIFrame, TrickSpeedMultipleConfig) {

    // Catcher to check statistics values
    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        porting::vector<int> trickSpeeds = porting::list_of<int>(64000)(30000)(10000)(2000)(-2000)(-10000)(-30000)(-64000);
        for (porting::vector<int>::const_iterator iter = trickSpeeds.begin(); iter != trickSpeeds.end() ; ++iter) {

            EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, *iter), ABR_SET_TRICK_SPEED_OK);

            ::AbrStart(m_session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_RENDER_DATA, &m_bailout)) <<
                "ABR_RENDER_DATA not received, and no error status update seen";
            ASSERT_TRUE(m_statusCheckRenderDataCatcher->checkRenderNotification(ABR_RENDER_TYPE_STEP)) <<
                "ABR_RENDER_TYPE_STEP not received";


            int maxWait = 10;
            int sleepCounter = 0;
            while (static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_attainedPlaybackSpeed != *iter && sleepCounter < maxWait) {
                porting::sleep(1000);
                sleepCounter++;
            }
            EXPECT_EQ(*iter, static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_attainedPlaybackSpeed);


            //Once delivery starts, stop and make sure we can continue regular playback again
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
            ::AbrStart(m_session);
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
            sleepCounter = 0;
            while (static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_attainedPlaybackSpeed != 1000 && sleepCounter < maxWait) {
                porting::sleep(1000);
                sleepCounter++;
            }
            EXPECT_EQ(1000, static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_attainedPlaybackSpeed);

            // Stop in preperation for the next TM change
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        }

        // Start again so we can use the doNormalStopAndDestroy method
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        doNormalStopAndDestroy();
    }
}

/**
 * Tests I-frame playback using Unpaced Deliverer
 * Uses ABR_FEEDBACK_DETAIL::_attainedPlaybackSpeed to determine that test is using trickmode
 */
TEST_P(ComponentTestsAsyncUnpacedIFrame, TrickSpeedMultipleConfig) {

    // Catcher to check statistics values
    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        porting::vector<int> trickSpeeds = porting::list_of<int>(64000)(30000)(10000)(2000)(-2000)(-10000)(-30000)(-64000);
        for (porting::vector<int>::const_iterator iter = trickSpeeds.begin(); iter != trickSpeeds.end(); ++iter) {
            SCOPED_TRACE(porting::string("TrickSpeed = ") + porting::lexical_cast<porting::string>(*iter));

            EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, *iter), ABR_SET_TRICK_SPEED_OK);

            ::AbrStart(m_session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_RENDER_DATA, &m_bailout)) <<
                "ABR_RENDER_DATA not received, and no error status update seen";
            ASSERT_TRUE(m_statusCheckRenderDataCatcher->checkRenderNotification(ABR_RENDER_TYPE_STEP)) <<
                "ABR_RENDER_TYPE_STEP not received";


            int maxWait = 10;
            int sleepCounter = 0;
            while (static_cast<StatisticsCatcher*>(statisticsCatcher.get())->m_attainedPlaybackSpeed != *iter && sleepCounter < maxWait) {
                porting::sleep(1000);
                sleepCounter++;
            }
            EXPECT_EQ(*iter, static_cast<StatisticsCatcher*>(statisticsCatcher.get())->m_attainedPlaybackSpeed);


            //Once delivery starts, stop and make sure we can continue regular playback again
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
            ::AbrStart(m_session);
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
            sleepCounter = 0;
            while (static_cast<StatisticsCatcher*>(statisticsCatcher.get())->m_attainedPlaybackSpeed != 1000 && sleepCounter < maxWait) {
                porting::sleep(1000);
                sleepCounter++;
            }
            EXPECT_EQ(1000, static_cast<StatisticsCatcher*>(statisticsCatcher.get())->m_attainedPlaybackSpeed);

            // Stop in preperation for the next TM change
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        }

        // Start again so we can use the doNormalStopAndDestroy method
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        doNormalStopAndDestroy();
    }
}

/**
 * Check that we don't deliver the same Iframe multiple times when trick speeds are changed after delivery of a
 * single Iframe.
 */
TEST_P(ComponentTestsAsyncUnpacedIFrame, TrickSpeedRapidSpeedChangePositionAdvances) {

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> asyncTrickSpeedProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads(new DownloadRecorderCommon);
    asyncTrickSpeedProxy->addDownloadRecorder(recordedDownloads);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(asyncTrickSpeedProxy);

    ABR_PTS_90_KHZ lastIFramePts = ABR_PTS_90_KHZ_UNDEFINED;

    StartOfChunkPtsTrack *ptsTrack = new StartOfChunkPtsTrack(1);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        porting::vector<int> trickSpeeds = porting::list_of<int>(2000)(6000)(12000)(32000);

        for (porting::vector<int>::const_iterator iter = trickSpeeds.begin(); iter != trickSpeeds.end(); ++iter) {
            SCOPED_TRACE(porting::string("TrickSpeed = ") + porting::lexical_cast<porting::string>(*iter));

            EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, *iter), ABR_SET_TRICK_SPEED_OK);

            ::AbrStart(m_session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_RENDER_DATA, &m_bailout)) <<
                "ABR_RENDER_DATA not received, and no error status update seen";
            ASSERT_TRUE(m_statusCheckRenderDataCatcher->checkRenderNotification(ABR_RENDER_TYPE_STEP)) <<
                "ABR_RENDER_TYPE_STEP not received";

            // Now we've had a step we want to change speed to the next, ensuring that the fragment just delivered
            // does not get downloaded again

            EXPECT_NE(lastIFramePts, ptsTrack->getLastVideoPts());
            lastIFramePts = ptsTrack->getLastVideoPts();

            // Stop in preperation for the next TM change
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        }

        // Start again so we can use the doNormalStopAndDestroy method
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        doNormalStopAndDestroy();
    }
}



/**
 * US6253
 * Check that we raise an end of content notification when we reach the end of the review buffer
 * during trick mode playback.
 * Using paced deliverer
 */
TEST_P(ComponentTestsIFrameRealContent, TrickMode_endOfContent) {

    // Catcher to check statistics values
    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    // add a flushChunkTokens callback to enable UnpacedDeliverer
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    // need this to use access unit deliverer
    m_callbacks._demux._handleTick = &proxyHandleTick;

    porting::vector<int> trickSpeeds = porting::list_of<int>(-30000)(-10000)(-2000)(2000)(10000)(30000);
    for (porting::vector<int>::const_iterator iter = trickSpeeds.begin(); iter != trickSpeeds.end() ; ++iter) {
        ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

        if (!m_bailout) {
            if (*iter > 0) {
                ::AbrSeek(m_session, -*iter * 3, ABR_POSITION_END_POINT);
            } else {
                ::AbrSeek(m_session, -*iter * 3, ABR_POSITION_START_POINT);
            }
            ::AbrGetLastSeekPosition(m_session, 0);

            EXPECT_EQ(ABR_SET_TRICK_SPEED_OK, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, *iter));

            ::AbrStart(m_session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
            if (GetParam().uri.find("m3u8") == porting::string::npos) {
                ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_RENDER_DATA, &m_bailout)) <<
                    "ABR_RENDER_DATA not received, and no error status update seen for trickspeed " << porting::lexical_cast<porting::string>(*iter);
                ASSERT_TRUE(m_statusCheckRenderDataCatcher->checkRenderNotification(ABR_RENDER_TYPE_STEP)) <<
                    "ABR_RENDER_TYPE_STEP not received for trickspeed " << porting::lexical_cast<porting::string>(*iter);
            }

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_END_OF_CONTENT, &m_bailout, 10000UL)) <<
                "ABR_END_OF_CONTENT not received, and no error status update seen for trickspeed " << porting::lexical_cast<porting::string>(*iter);

            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        }

        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        doNormalStopAndDestroy();
    }
}

/**
 * US6253
 * Check that we raise an end of content notification when we reach the end of the review buffer
 * during trick mode playback.
 * Using unpaced deliverer
 */
TEST_P(ComponentTestsAsyncUnpacedIFrameRealContent, TrickMode_endOfContent) {

    // Catcher to check statistics values
    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    // add a flushChunkTokens callback to enable UnpacedDeliverer
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;

    // need this to use access unit deliverer
    m_callbacks._demux._handleTick = &proxyHandleTick;

    porting::vector<int> trickSpeeds = porting::list_of<int>(-30000)(-10000)(-2000)(2000)(10000)(30000);
    for (porting::vector<int>::const_iterator iter = trickSpeeds.begin(); iter != trickSpeeds.end(); ++iter) {
        ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

        if (!m_bailout) {
            if (*iter > 0) {
                ::AbrSeek(m_session, -*iter * 3, ABR_POSITION_END_POINT);
            } else {
                ::AbrSeek(m_session, -*iter * 3, ABR_POSITION_START_POINT);
            }
            ::AbrGetLastSeekPosition(m_session, 0);

            EXPECT_EQ(ABR_SET_TRICK_SPEED_OK, ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, *iter));

            ::AbrStart(m_session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
            if (GetParam().uri.find("m3u8") == porting::string::npos) {
                ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_RENDER_DATA, &m_bailout)) <<
                    "ABR_RENDER_DATA not received, and no error status update seen for trickspeed " << porting::lexical_cast<porting::string>(*iter);
                ASSERT_TRUE(m_statusCheckRenderDataCatcher->checkRenderNotification(ABR_RENDER_TYPE_STEP)) <<
                    "ABR_RENDER_TYPE_STEP not received for trickspeed " << porting::lexical_cast<porting::string>(*iter);
            }

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_END_OF_CONTENT, &m_bailout, 10000UL)) <<
                "ABR_END_OF_CONTENT not received, and no error status update seen for trickspeed " << porting::lexical_cast<porting::string>(*iter);

            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        }

        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        doNormalStopAndDestroy();
    }
}

TEST_P(ComponentTestsAsyncUnpaced, StartStreamABitAndStop) {
    if (expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

        porting::shared_ptr<StreamInfoFlagChecker> streamInfoFlagChecker(new StreamInfoFlagChecker());
        m_handleDataCatcher.addProxy(streamInfoFlagChecker);

        ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
        m_session = session;

        ::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
            "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

        if (!expectAbleToPlay(GetParam().uri)) {
            ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
            LOG_MESSAGE("BAILING OUT of test due to incompatible format");
        } else {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
                "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) <<
                "ABR_START_OF_CONTENT not received, and no error status update seen";

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
                "ABR_STREAMING_READY not received, and no error status update seen";


            ::AbrStart(session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

            doNormalStopAndDestroy();

            EXPECT_TRUE(streamInfoFlagChecker->seenAnyFlags());
        }
    }
}

TEST_P(ComponentTestsAsyncUnpaced, VodMissingSegmentUnpaced) {

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    clockProvider->setInitialPtsValue(1911600);

    //Set up a proxy to make a specific segment 404.
    int notFoundCounter = 0;
    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<ObjectNotFoundOnFileName> onfOnSeg(new ObjectNotFoundOnFileName("5.ts", &notFoundCounter));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(onfOnSeg);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 20000, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
        "ABR_STREAMING_READY not received, and no error status update seen";

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        // Will play out the first segment
        porting::sleep(5000);

        // Host app triggers the decoder underflow notification as we would currently be playing the missing segment
        ::AbrHandleDecoderUnderflow(m_session);

        porting::sleep(15000);


        EXPECT_EQ(notFoundCounter, 1);
        EXPECT_GE(m_startOfChunkCatcher.m_startCounter, 6);
        EXPECT_EQ(m_startOfChunkCatcher.m_missingChunkCount, 1);


        doNormalStopAndDestroy();
    }

}

TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, AudioParseFailureStillInSync) {

    //Prepare session
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    m_callbacks._demux._handleAllPes = NULL;

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    clockProvider->setInitialPtsValue(1911600);

    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    porting::shared_ptr<ChangeDataForSegment> changeSegData(new ChangeDataForSegment("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/bbc/audio/160kbps/000018.m4s"
        , "TestSource/000018.m4s"));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(changeSegData);


    StartOfChunkPtsTrack *ptsTrack = new StartOfChunkPtsTrack(1);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Ideally wouldnt use remote content, but our local BBB content differs?!
    ::AbrSetSourceURI(m_session, "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/bbc/client_manifest-separate_init.mpd", 60000, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_HANDLE_DEMUX_READY, &m_bailout, 10000)) <<
        "ABR_STREAMING_READY not received, and no error status update seen";

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        porting::sleep(15000);

        EXPECT_EQ(ptsTrack->numVideoChunksSeen(), ptsTrack->numAudioChunksSeen() + 1);
        EXPECT_TRUE(ptsTrack->getLastAudioPts() == ptsTrack->getLastVideoPts());

        doNormalStopAndDestroy();
    }

}

/**
 * IsoBmffSegmentParser depends on the fragment type inside the segment to decide which parser to use
 * If we parse data as video and later try to deliver it as audio (because it was downloaded from audio stream)
 * then we corruptly access AccessUnitSegment as AudioSegment and die when we interpret random stuff as a vector
 * To avoid this we now convert chunks to missing data.
 * This test induces this failure state by delivering video init segment instead of audio init segment!
 */
TEST_P(ComponentTestsIsoBmffH264DemuxDelivery, AudioParseAsVideoIsRejected) {

    //Prepare session
    // adds flushChunkTokens callback to enable UnpacedDeliverer
    m_callbacks._flushChunkTokens = &proxyFlushChunkTokens;
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    m_callbacks._demux._handleAllPes = NULL;

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    clockProvider->setInitialPtsValue(1911600);

    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    porting::shared_ptr<UrlRedirection> m_redirector(new UrlRedirection);
    // replace audio init segment with video init segment
    m_redirector->addRedirectSpecificUrl("http://ci2-streams.cicf.synamedialabs.com/streams/ABR/bbc/audio/160kbps/IS.mp4", "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/bbc/avc3/512x288p25/IS.mp4");

    porting::shared_ptr<CallbackProxy> m_customResponseHeader;
    m_customResponseHeader.reset(static_cast<CallbackProxy*>(new ResponseHeaderProxy(*m_redirector, false, false)));
    m_responseHeaderCatcher.addProxy(m_customResponseHeader);

    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);

    porting::shared_ptr<RedirectionUpdateProxy> redirectProxy(new RedirectionUpdateProxy(m_redirector));
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(redirectProxy);

    StartOfChunkPtsTrack* ptsTrack = new StartOfChunkPtsTrack(1);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Ideally wouldnt use remote content, but our local BBB content differs?!
    ::AbrSetSourceURI(m_session, "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/bbc/client_manifest-separate_init.mpd", 60000, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_HANDLE_DEMUX_READY, &m_bailout, 10000)) <<
        "ABR_STREAMING_READY not received, and no error status update seen";

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        porting::sleep(10000);

        // see some video. but all audio is missing due to bad init segment
        EXPECT_GT(ptsTrack->numVideoChunksSeen(), 0);
        EXPECT_EQ(0, ptsTrack->numAudioChunksSeen());

        doNormalStopAndDestroy();
    }

}

// This test checks that we request correct byte ranges and that preprocessed data is packet-alinged and packets contain sync bytes.
TEST_P(ComponentTestsEncrypted, TrickSpeed_EncryptedContent) {
#ifndef SKIP_CRYPTOPP // In some cases we cannot compile Crypto++, and then there is no point to run this test.
    ASSERT_EQ(GetParam().httpType, ABR_HTTP_ASYNC_TYPE);
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;

    // Check that data is packet-aligned (divisible by 188) and contains sync bytes
    porting::shared_ptr<CallbackProxy> syncByteChecker(static_cast<CallbackProxy *>(new SyncByteChecker()));
    m_handleDataCatcher.addProxy(syncByteChecker);

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> requestProxy(new ComponentTestsAsyncIssueHttpRequest());

    ByteRangeMap byteRangeMap;
    porting::string data = "";

    porting::shared_ptr<ExtractByteRangesFromPlaylist> extractByteRangesFromPlaylist(new ExtractByteRangesFromPlaylist(&byteRangeMap, &data));
    requestProxy->appendChainedAsyncRequestBeforeAbr(extractByteRangesFromPlaylist);

    bool rangeTooShort = false;
    porting::shared_ptr<CheckRequestedByteRangesProxy> checkRequestedByteRangesProxy(new CheckRequestedByteRangesProxy(&byteRangeMap, &rangeTooShort));
    requestProxy->appendChainedAsyncRequestBeforeAbr(checkRequestedByteRangesProxy);

    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(requestProxy);

    // Catcher to check statistics values
    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {

        int trickSpeeds[] = {30000, 10000, 2000, -2000, -10000, -30000};
        for (unsigned int i = 0; i < sizeof(trickSpeeds) / sizeof(int); i++) {

            EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, trickSpeeds[i]), ABR_SET_TRICK_SPEED_OK);

            ::AbrStart(m_session);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_RENDER_DATA, &m_bailout)) <<
                "ABR_RENDER_DATA not received, and no error status update seen";
            ASSERT_TRUE(m_statusCheckRenderDataCatcher->checkRenderNotification(ABR_RENDER_TYPE_STEP)) <<
                "ABR_RENDER_TYPE_STEP not received";

            //byteRangeProxy->waitUntil5RequestsSeen(1000);

            EXPECT_FALSE(rangeTooShort);

            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            // Expect to get a delivery mode change notification
            ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));
        }

        // Check that we were always getting right amount of handleAllPes calls for video.
        EXPECT_TRUE(static_cast<SyncByteChecker*>(syncByteChecker.get())->dataWasSynced());

        // Start again so we can use the doNormalStopAndDestroy method
        ::AbrStart(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));
        doNormalStopAndDestroy();
    }
#else // #ifndef SKIP_CRYPTOPP
    std::cout << "Ignoring test " << GetCurrentTestName() << ". It requires Crypto++ support." << std::endl;
#endif // SKIP_CRYPTOPP
}

//Negative Test: do not create Abr session if _flushChunkTokens == NULL and _handleTick == NULL
TEST_P(ComponentTests, TestDeprecatedPacedSegmentDeliveryIfHandleTickNull) {

    m_callbacks._flushChunkTokens = NULL;
    m_callbacks._demux._handleTick = NULL;
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
}

//Negative Test: do not create Abr session if _flushChunkTokens == NULL and _handleTick != NULL
TEST_P(ComponentTests, TestDeprecatedPacedSegmentDeliveryIfhandletickNotNull) {

    m_callbacks._flushChunkTokens = NULL;
    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
}

TEST_P(ComponentTestsBadFileExt, TestBadFileExt) {

    SCOPED_TRACE("TestBadFileExt");
    ASSERT_NO_FATAL_FAILURE(basicStreamingTest());
}

TEST_P(ComponentTests, TestRetrieveCustomPrivateHeaders) {

    /// Set the required custom headers in a copy of the config
    ABR_SESSION_CONFIG configCopy = GetParam().config;
    configCopy._decrypt._blockSizeMax = 0;

    /// Set the headers and expected values for the test.
    /// Use two of the pre-existing headers to make the test easier
    char * privateHeaders[] = {(char *)"Accept-Ranges", (char *)"Content-Type"};
    configCopy._numberOfAdditionalPrivateHeaders = (sizeof(privateHeaders) / sizeof(char *));
    configCopy._additionalPrivateHeaders = privateHeaders;

    porting::vector<porting::pair<porting::string, porting::string> > expectedValues;
    expectedValues.push_back(porting::make_pair(porting::string("Accept-Ranges"), porting::string("bytes")));
    expectedValues.push_back(porting::make_pair(porting::string("Content-Type"), porting::string("application/vnd.apple.mpegurl")));

    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    // Create and register a response header proxy so that the test gets some response headers
    porting::shared_ptr<CallbackProxy > responseHeaderProxy(new ComponentTestsGetResponseHeader());
    m_responseHeaderCatcher.addProxy(responseHeaderProxy);

    m_session = ::AbrCreateSession(m_callbacks, configCopy);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
        "ABR_STREAMING_READY not received, and no error status update seen";

    porting::shared_ptr<CallbackProxy> bufferLevelStatusCatcher(static_cast<CallbackProxy*>(new BufferLevelStatusCatcher()));
    m_statusCatcher.addProxy(bufferLevelStatusCatcher);

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(static_cast<StatisticsCatcher *>(statisticsCatcher.get())->waitNewPrivateHeaderSeen(2000));

        porting::vector<porting::pair<porting::string, porting::string> >& actual = (static_cast<StatisticsCatcher *>(statisticsCatcher.get()))->getCustomPrivateHeadersSeen();
        EXPECT_EQ(expectedValues.size(), actual.size());

        /// Check that the values of the custom headers are correct
        for (porting::vector<porting::pair<porting::string, porting::string> >::const_iterator expectedIter = expectedValues.begin(); expectedIter != expectedValues.end() ; ++expectedIter) {
            porting::vector<porting::pair<porting::string, porting::string> >::const_iterator actualIter = actual.begin();
            bool found = false;

            LOG_MESSAGE("Looking for match for header: " + expectedIter->first + " with value: " + expectedIter->second);

            while ((actualIter != actual.end()) && (found != true)) {
                LOG_MESSAGE("Actual Header: " + actualIter->first + " Value: " + actualIter->second)
                if (expectedIter->first == actualIter->first) {
                    found = true;
                    EXPECT_EQ(expectedIter->second, actualIter->second);
                }
                ++actualIter;
            }

            EXPECT_EQ(found, true);
        }

        /// Stop and tear down the session
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

TEST_P(ComponentTestsGeneral, CheckPositionAfterSeek) {

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    StartOfChunkPtsTrack *ptsTrack = new StartOfChunkPtsTrack(1);
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    porting::shared_ptr<CallbackProxy> seekCompleteProxy(static_cast<CallbackProxy *>(new SeekCompleteProxy()));
    m_seekCompleteCatcher.addProxy(seekCompleteProxy);

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        EXPECT_TRUE(ptsTrack->NVideosSeen(1, 15 * 1000));

        int posBeforeSeek = ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);

        ::AbrSeek(m_session, 30000, ABR_POSITION_START_POINT);

        EXPECT_GT(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT), posBeforeSeek);

        doNormalStopAndDestroy();
    }
}

enum RETRIEVAL_ERROR_ACTION proxyIndexingRetrievalError_Retry(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action;
    switch (abrStatus) {
    case ABR_STATUS_POINTER_FILE_CORRUPT:
        action = ABR_RETRY;
        break;
    default:
        action = ABR_RETRY;
        break;
    }
    return action;
}

/**
 * Test for DE4038: Hang on AbrStop
 * Check that after seeking to a bad channel, AbrStop does not hang (check for 1 min).
 */
TEST_P(ComponentTests, SeekToBadChannel) {

    m_callbacks._handleIndexingRetrievalError = &proxyIndexingRetrievalError_Retry;
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    ::AbrSetSourceURI(m_session, "http://badchannel", 0, ABR_POSITION_START_POINT);
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));

    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:30Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    EXPECT_EQ(position, -1);
    EXPECT_EQ(ABR_SEEK_FAILED, clipping);

    abr::SystemCounter sc(0);
    AbsoluteTimeValue timeBeforeStop = sc.get(true);
    ::AbrStop(m_session, ABR_STOP_FULLY);
    AbsoluteTimeValue timeAfterStop = sc.get(true);
    EXPECT_LT(timeAfterStop - timeBeforeStop, 60000U);

    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING));

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_FLUSH_COMPLETE_NOTIFICATION, &m_bailout)) <<
        "ABR_FLUSH_COMPLETE_NOTIFICATION,not received, and no error status update seen";

    // Start again. This time don't wait for AbrGetLastSeekPosition after seek
    ::AbrSetSourceURI(m_session, "http://badchannel", 0, ABR_POSITION_START_POINT);
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));
    ::AbrStart(m_session);

    // Expect to get a delivery mode change notification
    ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:30Z")());

    AbsoluteTimeValue timeBeforeSecondStop = sc.get(true);
    ::AbrStop(m_session, ABR_STOP_FULLY);
    AbsoluteTimeValue timeAfterSecondStop = sc.get(true);
    EXPECT_LT(timeAfterSecondStop - timeBeforeSecondStop, 60000U);

    ::AbrDestroySession(m_session);
    m_session = NULL;
}
/**
 * Check that sequential TS files are requested.
 */
struct CheckTSFileRequestsAreSequentialState
{
    Primitive<int, -1> m_tsSequenceIdx;
    Primitive<int, -1> m_aacSequenceIdx;
};

struct CheckTSFileRequestsAreSequential : public ChainedAsyncRequest
{
private:
    porting::shared_ptr<CheckTSFileRequestsAreSequentialState> m_state;

    CheckTSFileRequestsAreSequential(const CheckTSFileRequestsAreSequential& other)
        : m_state(other.m_state)
    {}

public:
    CheckTSFileRequestsAreSequential()
        : m_state(new CheckTSFileRequestsAreSequentialState)
    {}

    virtual Ptr cloneForNewRequest(Ptr nextInList);

    virtual bool responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode);

};

ChainedAsyncRequest::Ptr CheckTSFileRequestsAreSequential ::cloneForNewRequest(ChainedAsyncRequest::Ptr nextInList) {
    porting::shared_ptr<CheckTSFileRequestsAreSequential > newRequest(new CheckTSFileRequestsAreSequential (*this));
    newRequest->m_nextInChain = nextInList;
    return newRequest;
}

bool CheckTSFileRequestsAreSequential::responseReceived(const AsyncRequestDetails* request, const AbsoluteTimeValue arrivedTime, ABR_HTTP_HANDLE handle, const int statusCode) {

    // If this is for a .ts file, convert the file name to a number and check that it is greater than the
    // sequence number of the previously requested .ts file

    enum Suffix {
        TS,
        AAC,
        UNKNOWN,
    };

    Suffix suffix = UNKNOWN;
    Primitive<int, -1> *previousSequenceId_ptr = NULL;
    size_t suffixPos = porting::string::npos;

    // look for a suffix of interest
    suffixPos = request->getUrl().find(".ts");
    if (suffixPos != porting::string::npos) {
        suffix = TS;
        previousSequenceId_ptr = &(m_state->m_tsSequenceIdx);
    } else { // otherwise look for an aac suffix
        suffixPos = request->getUrl().find(".aac");
        if (suffixPos != porting::string::npos) {
            suffix = AAC;
            previousSequenceId_ptr = &(m_state->m_aacSequenceIdx);
        }
    }

    if (suffix != UNKNOWN)  {
        // assume the fragment filename will always start the sequence number with '000'
        size_t lastZeros = request->getUrl().rfind("000");

        // assume all filename numbers are in hex except for the multi-audio asset which is decimal
        int base = strstr(request->getUrl().c_str(),"testMultiAudio") ? 10 : 16;
        int thisIndex = strtol(request->getUrl().substr(lastZeros, suffixPos - lastZeros).c_str(), NULL, base);

        *previousSequenceId_ptr = (suffix == TS) ? m_state->m_tsSequenceIdx : m_state->m_aacSequenceIdx;
        // only check when the previous sequence ID is known
        if (*previousSequenceId_ptr > -1) {
            EXPECT_EQ(*previousSequenceId_ptr + 1, thisIndex);
        }

        *previousSequenceId_ptr = thisIndex;
    }

    return ChainedAsyncRequest::responseReceived(request, arrivedTime, handle, statusCode);
}

// helper to assert that audio chunks are seen after the switch
static void expectMoreAudioSeen(StartOfChunkPtsTrack *ptsTrack) {
    static int lastNumAudioSeen = 0;
    int numAudioSeen = ptsTrack->numAudioChunksSeen();
    EXPECT_LT(lastNumAudioSeen, numAudioSeen);
    lastNumAudioSeen = numAudioSeen;
}

TEST_P(ComponentTestsChangeMasterPlaylist, TestNewMasterPlaylist) {

    porting::shared_ptr<ComponentTestsAsyncIssueHttpRequest> m_asyncProxy(new ComponentTestsAsyncIssueHttpRequest());
    porting::shared_ptr<CheckTSFileRequestsAreSequential> checkTSFilesSequential(new CheckTSFileRequestsAreSequential());
    m_asyncProxy->appendChainedAsyncRequestBeforeAbr(checkTSFilesSequential);
    m_asyncIssueHttpRequestCatcher.m_proxies.clear();
    m_asyncIssueHttpRequestCatcher.addProxy(m_asyncProxy);

    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    streamCatcher->setRequiredAudioSeq(0); // use Italian language audio stream if avaialble
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack(16384); // expected audio stream ID if available
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    UrlBuilderAdaptor::UrlBuilderAdaptorHelper helper;
    bool isMultiAudioAsset = GetParam().uri == "http://ci2-streams.cicf.synamedialabs.com/streams/ABR/ABR_Test_Source/testMultiAudio/index.m3u8";

    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    bool allowAllSubchannels = !GetParam().urlBaseChangeOnPlaylist;

    struct customFilterChannelCallbackProxy: public CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>{
        customFilterChannelCallbackProxy(bool * p_allowAllSubchannels)
            : m_timesCalled(0)
            , m_pAllowAllSubchannels(p_allowAllSubchannels)
        {

        }
        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
            LOG_MESSAGE("DURATION: " + porting::lexical_cast<porting::string>(chunkDurationMs));
            // Filter off the highest bitrate on the first callback, and then add it back in on subsequent calls
            if (! *m_pAllowAllSubchannels ) {
                ++m_timesCalled;
                for(int counter = 0; counter < noOfSubchans; ++counter) {
                    if (subchannels[counter]._bitrate==2000){
                        subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        LOG_MESSAGE("Filtering subchannel: " +porting::lexical_cast<porting::string>(subchannels[counter]._bitrate));
                    }
                    else{
                        LOG_MESSAGE("bitrate "+porting::lexical_cast<porting::string>(subchannels[counter]._bitrate)+" is a subchannel option.\n"+);
                    }
                }
            }
        }
        unsigned m_timesCalled;
        bool * m_pAllowAllSubchannels;
    };

    porting::shared_ptr<CallbackProxy>
        firstTimeHighestFilterChannel(( CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>*)
                new customFilterChannelCallbackProxy(&allowAllSubchannels));

    porting::shared_ptr<CallbackProxy>
        useLowestFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));

    // only use lowest subchannel with the multi-audio asset because the highest bitrate has empty segments
    if (isMultiAudioAsset) {
        m_refreshSubChannelsCatcher.addProxy(useLowestFilterChannel);
    } else if (GetParam().urlBaseChangeOnPlaylist) {
        m_refreshSubChannelsCatcher.addProxy(firstTimeHighestFilterChannel);
    } else {
        // default to all offered subchannels
    }

    // Set the source to use the shorter media playlist so that when the url builder switches it sees an extnded media playlist
    ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);

    ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_REFRESH_SUBCHANNELS, &m_bailout)) <<
        "ABR_REFRESH_SUBCHANNELS not received, and no error status update seen";

    if (!expectAbleToPlay(GetParam().uri)) {
        ASSERT_EQ(ABR_STATUS_MALFORMED_URI, m_callbackMonitor.getCurrentStatus());
        LOG_MESSAGE("BAILING OUT of test due to incompatible format");
        m_bailout = true;
    } else {
        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD, &m_bailout)) <<
            "ABR_START_OF_ASSET_DOWNLOAD not received, and no error status update seen";

        ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_START_OF_CONTENT, &m_bailout)) <<
            "ABR_START_OF_CONTENT not received, and no error status update seen";

        if(m_callbacks._demux._handleTick != NULL) {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_HANDLE_DEMUX_READY, &m_bailout)) <<
                "ABR_HANDLE_DEMUX_READY not received, and no error status update seen";
        } else {
            ASSERT_TRUE(m_bailout || m_callbackMonitor.waitEventOrStatusError(CallbackMonitor::ABR_STREAMING_READY, &m_bailout)) <<
                "ABR_STREAMING_READY not received, and no error status update seen";
        }
    }

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        porting::shared_ptr<CallbackProxy> waitingCatcher(static_cast<CallbackProxy *>(new StartOfChunkWaitingFor()));
        m_startOfChunkCatcher.addProxy(waitingCatcher);

        // wait for two start of chunk notifications, to ensure that we are at least a little way through the stream
        static_cast<StartOfChunkWaitingFor*>(waitingCatcher.get())->wait(10000,2);

        if (isMultiAudioAsset) {
            expectMoreAudioSeen(ptsTrack);
        }

        int position = ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);

        if (GetParam().urlBaseChangeOnPlaylist) {
            allowAllSubchannels = true;
            AbrTriggerSubchannelRefresh(m_session);
        }

        // Trigger a change from the UrlBuilder
        helper.builder->stateChangeOnPlaylist(GetParam().urlBaseChangeOnPlaylist);
        helper.builder->changeBaseAndToken(GetParam().newBase, GetParam().newToken);
        helper.builder->waitOnSubsequentDownloadPostUpdatingURI();
        // wait for two start of chunk notification
        static_cast<StartOfChunkWaitingFor*>(waitingCatcher.get())->wait(10000,2);

        // Tracking receiver thread's progress slightly better by counting the UrlBuilder calls.
        if (!GetParam().urlBaseChangeOnPlaylist)
            helper.builder->waitForSoManyURIPatches(10000, 2);

        // Check that the current position is after the previously read position
        int newPosition = ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT);

        LOG_MESSAGE("position " + porting::lexical_cast<porting::string>(position) + " new position " + porting::lexical_cast<porting::string>(newPosition));
        EXPECT_LT(position, newPosition);

        if (isMultiAudioAsset) {
            expectMoreAudioSeen(ptsTrack);
        }

        // Stop
        doNormalStopAndDestroy();
    }
}

int g_errorCount404 = 0;
enum RETRIEVAL_ERROR_ACTION Vod404ContentRetrievalErrorEx(ABR_SESSION session, const enum ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS* downloadStatusInfo) {

    if (abrStatus == ABR_STATUS_OBJECT_NOT_AVAILABLE && ++g_errorCount404 < 10) {

        return ABR_RETRY;
    }
    return ABR_DONT_RETRY;
}

// taken from DMS_0881_3 test failure
TEST_P(ComponentTestsIsoBmffVod, IsoBmffVod404Trickmode) {

    SCOPED_TRACE("IsoBmffVod404Trickmode");

    //using SystemDrivenPts
    useSystemClockDrivenPts();

    //Prepare session

    m_callbacks._demux._handleTick = &proxyHandleTick;
    m_callbacks._demux._handleAudioPes = &proxyPesData;
    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    m_callbacks._demux._handleAllPes = NULL;

    g_errorCount404 = 0;
    m_callbacks._handleContentRetrievalError = NULL;
    m_callbacks._handleContentRetrievalErrorEx = &Vod404ContentRetrievalErrorEx;

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalMediaStreamerCreateAndSetSource());

    if (!m_bailout) {
        ::AbrStart(m_session);

        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING));

        int streamingStart = 0; // Not using current position since that could include a burst in  ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);

        porting::shared_ptr<PositionNotify> positionNotify = porting::shared_ptr<PositionNotify>(new PositionNotify());
        positionNotify->m_session = m_session;
        positionNotify->m_position = streamingStart;

        struct predicate : public porting::ConditionPredicate::Predicate {
            porting::shared_ptr<PositionNotify> m_positionNotify;
            int m_targetTime;
            predicate(porting::shared_ptr<PositionNotify> positionNotify, int targetTime)
                : m_positionNotify(positionNotify)
                , m_targetTime(targetTime) {}
            bool operator ()() {
                return (m_positionNotify->m_position >= m_targetTime);
            }
        };

        // Make an asynchrnous call 5 seconds from now, and expect that the current position at that time will be at
        // least 5 seconds from the start of the asset.
        predicate p(positionNotify, streamingStart + 5000);
        AsynchronousCall<AsyncGetPosition>::makeCall(positionNotify, ABR_POSITION_START_POINT, 5500);
        porting::mutex::scoped_lock l(positionNotify->m_lock);
        EXPECT_TRUE(positionNotify->m_cond.timed_wait(l, porting::milliseconds(6000), porting::ConditionPredicate(p))) <<
            "Failed to achieve expected streaming position";

        // Now pause playback
        ::AbrPause(m_session);
        // Expect to get a delivery mode change notification
        ASSERT_NO_FATAL_FAILURE(waitForDeliveryModeChange(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED));

        ::AbrSeek(m_session, 1800000, ABR_POSITION_START_POINT);
        ::AbrGetLastSeekPositionWithTimeout(m_session, NULL, 10000);
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 2000);

        porting::sleep(10000);

        EXPECT_GT(g_errorCount404, 2);

        ::AbrStop(m_session, ABR_STOP_FULLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

INSTANTIATE_TEST_CASE_P(General, ComponentTestsGeneral, testing::ValuesIn(getConfigsAndUris(ONLY_FOR_HLS, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTests, testing::ValuesIn(getConfigsAndUris(NORMAL_HTTP_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsAsyncUnpaced, testing::ValuesIn(getConfigsAndUris(NORMAL_HTTP_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsNotExistingManifest, testing::ValuesIn(getConfigsAndUris(NOT_EXISTING_MANIFEST, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsIsoBmffH264DemuxDelivery, testing::ValuesIn(getConfigsAndUris(DASH_ISOBMFF_H264_DEMUX_VOD_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsIsoBmffH265DemuxDelivery, testing::ValuesIn(getConfigsAndUris(DASH_ISOBMFF_H265_DEMUX_VOD_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsIFrame, testing::ValuesIn(getConfigsAndUris(IFRAME_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsIFrameRealContent, testing::ValuesIn(getConfigsAndUris(IFRAME_CONTENT_REAL_ASSET, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsAsyncUnpacedIFrame, testing::ValuesIn(getConfigsAndUris(IFRAME_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsAsyncUnpacedIFrameRealContent, testing::ValuesIn(getConfigsAndUris(IFRAME_CONTENT_REAL_ASSET, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsEncrypted, testing::ValuesIn(getConfigsAndUris(ENCRYPTED_CONTENT, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsBadFileExt, testing::ValuesIn(getConfigsAndUris(INCORRECT_FILE_TYPE, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsChangeMasterPlaylist, testing::ValuesIn(getConfigsAndUris(CHANGE_MASTER_IDENTICAL_URL, CHANGE_MASTER_IDENTICAL_CONTENT, CHANGE_MASTER_SUBCHANNEL_DELETED, CHANGE_MASTER_MULTI_AUDIO)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsIsoBmffH264DemuxDownload, testing::ValuesIn(getConfigsAndUris(DASH_ISOBMFF_H264_DEMUX_VOD_CONTENT_DOWNLOAD, ABR_HTTP_ASYNC_TYPE)));
INSTANTIATE_TEST_CASE_P(AsyncHttpClient, ComponentTestsIsoBmffVod, testing::ValuesIn(getConfigsAndUris(DASH_ISOBMFF_VOD_CONTENT, ABR_HTTP_ASYNC_TYPE)));

}; // namespace abr
