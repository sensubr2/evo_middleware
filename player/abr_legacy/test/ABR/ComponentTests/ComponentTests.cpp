#include "ComponentTests.h"
#include "ComponentTestProxies.h"

#include "HttpContentDownload.h"
#include "SystemClockDrivenPts.h"
#include "StreamPcrDrivenPts.h"

#include "../src/inc/AbrCommon.h"
#include "../src/inc/SystemCounter.h"
#include "../src/inc/ThreadObject.h"
#include "../src/inc/TSPacket.h"

#include "CircularBuffer.h"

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
// TODO: Replace all calls to sleep() with calls to abr::porting::sleep() instead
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

// Smooth Stream constants
#define CDEFAULTSSLIVEBACKOFFSECONDS      -3
#define CDEFAULTLIVEPLAYBACKOFFSETSECONDS -7
#define FIRSTBURSTDELAYSECONDS            -2

#if defined(__GNUC__) && defined(PRINT_STACK_TRACE)
#include <execinfo.h>
#endif

#include "StatDumper.h"
static int f_persistFullManifestCounter = 0;
static abr::porting::string f_segmentUrl = "";
static ABR_PROTOCOL_TYPE f_protocolType = ABR_PROTOCOL_TYPE_NDS;
static const int usualSegmentDurationMs = 5000;

#ifndef WIN32
static abr::porting::vector<abr::porting::string> f_createdDirectories;
#endif

#define FAIL_NO_RETURN() GTEST_MESSAGE_("Failure", ::testing::TestPartResult::kFatalFailure)

namespace abr {
namespace test {
porting::auto_ptr<StatDumper> statDumper = createStatDumper("ComponentTests_stats" STAT_DUMPER_EXTENSION, "ComponentTests");

static AbsoluteTimeValue startTime = 0;
static abr::porting::mutex mutex;
};
};


#ifndef MIN_LOG_LEVEL
#define MIN_LOG_LEVEL 3
#endif

void LocalStdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(abr::test::mutex);

    static abr::SystemCounter sc(0);
    static unsigned long startTime = sc.get(true);
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Error")("Warning")("Milestone")("Message")("Trace");

    if (logLevel <= MIN_LOG_LEVEL) {
        std::cout << "[" << (sc.get(true) - startTime) << "]" << file << ":" << line << "\t" << logLevelLabels[logLevel] << ":" << logEntry;
    }
}



// Local function definitions
// Callback handlers
void proxyStatusNotification(ABR_SESSION session, ABR_STATUS status);

int _firstChunkAfterChangeTime = 0;
short ptsBurstAdaptationMs = 0;

namespace abr {

static ClockProvider *clockProvider = 0;

static ComponentTests * f_pComponentTests;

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

    abr::ThreadObject<AsynchronousCall<T> >::detach();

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


void ComponentTests::addSetSourceCheckers() {
    // ABR_REFRESH_SUBCHANNELS
    m_refreshSubChannelsCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleRefreshSubchannels(this)));
    // ABR_START_OF_ASSET_DOWNLOAD
    m_startOfAssetCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStartOfAssetDownload(this)));
    // ABR_START_OF_CONTENT
    m_startOfContentCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new startOfContent(this)));
    // ABR_STREAMING_READY
    m_streamingReadyCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStreamingReady(this)));

}

void ComponentTests::addSetSourceExpectations() {

    // ABR_REFRESH_SUBCHANNELS
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                                                                  NULL, 0, 0) // Add in the expected subchannels etc. later...
        )
    );

    // ABR_START_OF_ASSET_DOWNLOAD
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfAssetDownload(Param1Check<const ABR_ASSET_INFO *, DontCheck>(),
                                                                    NULL)
        )
    );

    // ABR_START_OF_CONTENT
    addExpectation<ExactlyOne_Swappable>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfData()
        ), 
        3 * usualSegmentDurationMs  // use a less aggressive timeout
    );

    // ABR_REFRESH_SUBCHANNELS
    addExpectation<AnyAmount>(//1,0
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                                                                  NULL, 0, 0) // Add in the expected subchannels etc. later...
        ), usualSegmentDurationMs  // needs same timeout as ABR_STREAMING_READY, if this callback doesn't arrive it will be the ABR_STREAMING_READY callback that needs the extra time
    );


    // ABR_STREAMING_READY
    addExpectation<ExactlyOne>(//3
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );

}

void ComponentTests::addSetSourceExpectationsForNDSDownload() {
    // ABR_REFRESH_SUBCHANNELS
    addExpectation<AtLeastOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long,
                                                                  DontCheck, CheckNotEqual, CheckNotEqual>(), NULL, 0, 0
            )
        )
    );

    // ABR_START_OF_ASSET_DOWNLOAD
    addExpectation<ExactlyOne_Swappable>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfAssetDownload(Param1Check<const ABR_ASSET_INFO *, DontCheck>(), NULL)
        )
    );

    // ABR_PERSIST_FULL_MANIFEST
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedPersistFullManifest(
                Param3Check<const char *, const int, const char *, CheckNotEqual, CheckNonZero, DontCheck>(), "", 0, ""
            )
        )
    );

    // ABR_START_OF_CONTENT
    addExpectation<ExactlyOne_Swappable>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfData()
        ),
        3 * usualSegmentDurationMs  // use a less aggressive timeout
    );

    // ABR_STREAMING_READY
    addExpectation<ExactlyOne>(//3
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */
            )
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );
}

void ComponentTests::addSetSourceExpectationsForSSDownload() {
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedPersistFullManifest(
                Param3Check<const char *, const int, const char *, CheckNotEqual, CheckNonZero, DontCheck>(), "", 0, ""
            )
        )
    );

    // ABR_REFRESH_SUBCHANNELS
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long,
                                                                  CheckNotEqual, CheckNotEqual, CheckNotEqual>(), NULL, 0, 0
            )
        )
    );

    // ABR_START_OF_ASSET_DOWNLOAD
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfAssetDownload(Param1Check<const ABR_ASSET_INFO *, DontCheck>(), NULL)
        )
    );

    // ABR_START_OF_CONTENT
    addExpectation<ExactlyOne_Swappable>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfData()
        ),
        3 * usualSegmentDurationMs  // use a less aggressive timeout
    );

    // ABR_STREAMING_READY
    addExpectation<ExactlyOne>(//3
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                                NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */
            )
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );
}

void ComponentTests::addDownloadCheckers() {
    m_persistFullManifestCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handlePersistFullManifest(this)));

    m_persistFullManifestCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handlePersistFullManifestCounter(&f_persistFullManifestCounter)));

    m_persistFullSegmentCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handlePersistFullSegment(this)));

    m_persistFullSegmentCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handlePersistFullSegmentData(&f_segmentUrl, GetParam().config._protocolType)));
}

void ComponentTests::addPESSetSourceCheckers() {
    // ABR_REFRESH_SUBCHANNELS
    m_refreshSubChannelsCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleRefreshSubchannels(this)));
    // ABR_REFRESH_STREAMS
    m_refreshStreamsCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleRefreshStreams(this)));
    // ABR_START_OF_ASSET_DOWNLOAD
    m_startOfAssetCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStartOfAssetDownload(this)));
    // ABR_START_OF_CONTENT
    m_startOfContentCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new startOfContent(this)));
    // ABR_STREAMING_READY
    m_streamingReadyCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStreamingReady(this)));

}

void ComponentTests::addPESSetSourceExpectations() {

    // ABR_REFRESH_STREAMS
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshStreams(Param2Check<ABR_STREAM_DETAIL *, const int, DontCheck, CheckNotEqual>(),
                                                                  NULL, 0) // Add in the expected subchannels etc. later...
        )
    );

    // ABR_REFRESH_SUBCHANNELS
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, DontCheck>(),
                                                                  NULL, 0, 0) // Add in the expected subchannels etc. later...
        )
    );

    // ABR_START_OF_ASSET_DOWNLOAD
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfAssetDownload(Param1Check<const ABR_ASSET_INFO *, DontCheck>(),
                                                                    NULL)
        )
    );

    // ABR_START_OF_CONTENT
    addExpectation<ExactlyOne_Swappable>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfData()
        ),
        3 * usualSegmentDurationMs  // use a less aggressive timeout
    );

    // ABR_STREAMING_READY
    addExpectation<ExactlyOne>(//3
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );

}

void ComponentTests::addSubtitlePESSetSourceCheckers() {
    // ABR_REFRESH_SUBCHANNELS
    m_refreshSubChannelsCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleRefreshSubchannels(this)));
    // ABR_REFRESH_STREAMS
    m_refreshStreamsCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleRefreshStreams(this)));
    // ABR_START_OF_ASSET_DOWNLOAD
    m_startOfAssetCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStartOfAssetDownload(this)));
    // ABR_START_OF_CONTENT
    m_startOfContentCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new startOfContent(this)));
    // ABR_STREAMING_READY
    m_streamingReadyCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStreamingReady(this)));
}

void ComponentTests::addSubtitlePESSetSourceExpectations(bool pesDataIsSelected) {
        
    // ABR_REFRESH_SUBCHANNELS
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                                                                  NULL, 0, 0) // Add in the expected subchannels etc. later...
        )
    );

    // ABR_START_OF_ASSET_DOWNLOAD
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfAssetDownload(Param1Check<const ABR_ASSET_INFO *, DontCheck>(),
                                                                    NULL)
        )
    );
        
    // ABR_REFRESH_SUBCHANNELS
    // Getting called twice?
    addExpectation<UptoOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                                                                  NULL, 0, 0) // Add in the expected subchannels etc. later...
        ), 3 * usualSegmentDurationMs  // needs same timeout as ABR_START_OF_CONTENT, if this callback doesn't arrive it will be the ABR_START_OF_CONTENT callback that needs the extra time
    );

    // ABR_START_OF_CONTENT
    addExpectation<ExactlyOne_Swappable>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfData()
        ), 
        3 * usualSegmentDurationMs  // use a less aggressive timeout
    );
    
    // ABR_REFRESH_STREAMS
    if (pesDataIsSelected)
    {
        addExpectation<ExactlyOne>(//1
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshStreams(Param2Check<ABR_STREAM_DETAIL *, const int, DontCheck, CheckNotEqual>(),
                                                                  NULL, 0) // Add in the expected subchannels etc. later...
         ),
            3 * usualSegmentDurationMs  // use a less aggressive timeout
        );
    }
    
    // ABR_REFRESH_SUBCHANNELS
    addExpectation<AnyAmount>(//1,0
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                                                                  NULL, 0, 0) // Add in the expected subchannels etc. later...
        ), usualSegmentDurationMs  // needs same timeout as ABR_STREAMING_READY, if this callback doesn't arrive it will be the ABR_STREAMING_READY callback that needs the extra time
    );


    // ABR_STREAMING_READY
    addExpectation<ExactlyOne>(//3
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );
    
}

void ComponentTests::addDeliveryChangeCheckers() {
    // ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION
    m_deliveryModeChangeCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleDeliveryModeChangeCompleteNotification(this)));
}

void ComponentTests::addDeliveryChangeExpectations(const ABR_DELIVERY_MODE from, const ABR_DELIVERY_MODE to, int timeoutMs) {
    // ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<const ABR_DELIVERY_MODE, const ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(),
                                                                                      from, to)
        ), timeoutMs
    );
}

void ComponentTests::addStopSequenceCheckers() {
    // Assumes that a deliver change handler has already been added.
    // ABR_FLUSH_COMPLETE_NOTIFICATION
    m_flushCompleteCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleFlushCompleteNotification(this)));

}

void ComponentTests::addStopSequenceExpectations() {
    // ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION - happens even when the library is not delivering.
    addExpectation<ExactlyOne_Swappable>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleDeliveryModeChangeCompleteNotification(Param2Check<const ABR_DELIVERY_MODE, const ABR_DELIVERY_MODE, CheckEqual, CheckEqual>(),
                                                                                      ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING)
        ), 
        // This delay is added for the ComponentTestsMSSSContent.StartStreamABitAndStop to
        // wait for this callback raised in AbrStop. On STB it is received later than the 
        // default time window (1000ms). See CQ1822890 for details.
        3000
    );
    // ABR_FLUSH_COMPLETE_NOTIFICATION
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleFlushCompleteNotification()
        ),
        3000
    );

}


////////////////////////////////////////////////////////////////
// <HTTP download callbacks
//

#include "HttpContentDownloadInternal.h"

extern "C" {

ABR_HTTP_HANDLE AbrCreateHttpContentDownload(const ABR_SESSION session, const unsigned long maximumMemoryPoolSize) {
    ABR_HTTP_HANDLE handle = DoAbrCreateHttpContentDownload(session, maximumMemoryPoolSize);
    return handle;
}

void AbrDestroyHttpContentDownload(ABR_HTTP_HANDLE downloadHandle) {
    DoAbrDestroyHttpContentDownload(downloadHandle);
}

void AbrSetRequestTimeout(ABR_HTTP_HANDLE downloadHandle, const unsigned int millisecondTimeout) {
    DoAbrSetRequestTimeout(downloadHandle, millisecondTimeout);
}

enum ABR_DOWNLOAD_STATUS AbrContinueDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    return f_pComponentTests->m_contentContinueDownloadCatcher.execute(downloadHandle, timeoutMs, maximumTransferAmount, objectData, objectSize);
}

int AbrGetPendingDownloadCyclicObjectSize(ABR_HTTP_HANDLE downloadHandle, ABR_DOWNLOAD_OBJECT_SIZE *objectSize) {
    return DoAbrGetPendingDownloadCyclicObjectSize(downloadHandle, objectSize);
}

#ifdef ABR_BYTE_RANGE_SUPPORTED
enum ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData, const abr_uint64_t* byteRangeOffset = NULL, const abr_uint64_t* byteRangeLength = NULL) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    return f_pComponentTests->m_contentDownloadCatcher.execute(downloadHandle, objectURI, objectData, byteRangeOffset, byteRangeLength);
}
#else
enum ABR_DOWNLOAD_STATUS AbrDownloadCyclicObject(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    return f_pComponentTests->m_contentDownloadCatcher.execute(downloadHandle, objectURI, objectData);
}
#endif

void AbrFreeCyclicObjectData(ABR_SESSION session, ABR_CIRCULAR_BUFFER_ENTRY* objectData) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_freeDownloadObjectCatcher.execute(session, objectData);
}

int AbrDownloadObject(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    return f_pComponentTests->m_objectDownloadCatcher.execute(downloadHandle, objectURI, objectData, objectDataLength);
}

void AbrFreeObjectData(ABR_SESSION session, char *objectData) {
    DoAbrFreeObjectData(session, objectData);
}

void AbrCancelDownload(ABR_HTTP_HANDLE downloadHandle) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_downloadCancelled++;
    DoAbrCancelDownload(downloadHandle);
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED

ABR_HEADER_PARSE_STATUS AbrGetResponseHeader(ABR_HTTP_HANDLE downloadHandle, const char *const responseHeader, const char ** const responseValue) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    return (ABR_HEADER_PARSE_STATUS)f_pComponentTests->m_responseHeaderCatcher.execute(downloadHandle, responseHeader, responseValue);
}
#endif
}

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
    CallbackProxySingleton1<ABR_END_OF_CHUNK, ABR_SESSION>::instance().execute(session);
}

void proxyHandleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_handleDataCatcher.execute(session, data, dataLength);
}

struct pcrClockHandlePes : public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> {

    void execute (ABR_SESSION session, const ABR_PES *const data) {
        ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
        static_cast<StreamPcrDrivenPts*>(clockProvider)->handlePes(session, data);
    }
};

struct handleRenderDataClockControl: public CallbackProxy2<ABR_RENDER_DATA, ABR_SESSION, const ABR_RENDER_TYPE> {

    // Control the starting of the clock based on receipt of a renderData(PLAY) callback from the library.
    // This is done because in the real system (STB) data does not start being consumed until the renderData(PLAY)
    // callback is made (ensuring there is some data buffered up) and if we don't do the same in our test harness
    // we end up with the SSPK thinking it has underflowed and re-buffering some data.
    // In the case we are using a system clock rather than a simulated decoder clock we still need to stop and start
    // that clock based on the renderData callbacks to ensure that the PTS values that the library receives don't jump.
    void execute(ABR_SESSION session, const ABR_RENDER_TYPE renderType) {
#ifdef ABR_USE_DECODER_CLOCK
        if (!f_pComponentTests->m_SSPKPesBufferingDone && renderType != ABR_RENDER_TYPE_STOP) {
            // Add any PES callbacks that have been buffered up 
            ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
            while (!f_pComponentTests->m_SSPKPesBuffer.empty()) {
                static_cast<StreamPcrDrivenPts*>(clockProvider)->handlePes(session, &f_pComponentTests->m_SSPKPesBuffer.front());
                f_pComponentTests->m_SSPKPesBuffer.pop_front();
            }
            f_pComponentTests->m_handlePesCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new pcrClockHandlePes()));
            f_pComponentTests->m_SSPKPesBufferingDone = true;
        }
#else
        // MS Smooth streaming clock hack to imitate getLatestDisplayPts
        SystemClockDrivenPtsSSPK *p = static_cast<SystemClockDrivenPtsSSPK*>(clockProvider);
        if (renderType == ABR_RENDER_TYPE_STOP) {
            p->RenderDataStop(p->lastDisplayedPts());
        } else {
            p->RenderDataPlay(p->lastDisplayedPts());
        }
#endif
    }

};

struct handlePesForBuffering: public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> {
    // execute handler for handlePes callbacks
    void execute (ABR_SESSION session, const ABR_PES *const data) {
        if (!f_pComponentTests->m_SSPKPesBufferingDone) {
            f_pComponentTests->m_SSPKPesBuffer.push_back(*data);
        }
    }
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

ABR_PERSIST_FULL_MANIFEST_RETURNS proxyPersistFullManifest(ABR_SESSION session, const char * data, const int dataLength, const char * manifestUri) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_persistFullManifestCatcher.execute(session, data, dataLength, manifestUri);

    ABR_PERSIST_FULL_MANIFEST_RETURNS result = ABR_PERSIST_FULL_MANIFEST_FAILED;

    abr::porting::string mpdDownloadFile("local.mpd");
    std::ofstream file(mpdDownloadFile.c_str());
    if (file) {
        file.write(data, dataLength);
        file.close();
        result = ABR_PERSIST_FULL_MANIFEST_SUCCESS;
    }

    return result;
}

ABR_PERSIST_FULL_SEGMENT_RETURNS proxyPersistFullSegment(ABR_SESSION session, const unsigned char * data, const unsigned long dataLength,
                                                         const ABR_CHUNK_INFO * chunkInfo, ABR_SEGMENT_INFO * segmentInfo, ABR_DOWNLOAD_PROGRESS * downloadProgress) {
    ABR_PERSIST_FULL_SEGMENT_RETURNS result = ABR_PERSIST_FULL_SEGMENT_FAILED;

    abr::porting::string segmentURL(segmentInfo->_segmentURL);
    abr::porting::string path;

    if (f_protocolType == ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) {

        // strip off the protocol
        if (segmentURL.substr(0, 7) == "file://") {
            segmentURL = segmentURL.substr(7);
        }

        // Create the full path
        path = segmentURL;

#ifndef WIN32
        // Create the content directory
        int posLastSlash = path.rfind('/');
        abr::porting::string dir = path.substr(0, posLastSlash);
        abr::porting::string mkDirTemp = "mkdir -p \"";
        abr::porting::string mkDirCmd = mkDirTemp + dir + "\"";
        system(mkDirCmd.c_str());
        f_createdDirectories.push_back(dir);
#endif
    } else {
        // Find the name of this segment
        size_t pos1 = segmentURL.rfind('/');
        if (pos1 == abr::porting::string::npos) {
            pos1 = 0;
        }
        size_t pos2 = segmentURL.rfind('\\');
        if (pos2 == abr::porting::string::npos) {
            pos2 = 0;
        }
        size_t pos = pos1 > pos2 ? pos1 : pos2;

        // Build the local path name
        path = segmentURL.substr(pos + 1);
    }

    // Work out whether we should overwrite or append to the file
    std::ios_base::openmode openMode = std::ios_base::trunc;
    if (segmentInfo->_segmentType == ABR_PERSIST_SEGMENT_MULTIPART ||
        segmentInfo->_segmentType == ABR_PERSIST_SEGMENT_MULTIPART_LAST) {
        openMode = std::ios_base::app;
    }

    // Store the segment locally
    std::ofstream file(path.c_str(), std::ios_base::binary | openMode);
    if (file) {
        file.write((const char*)data, dataLength);
        file.close();
        result = ABR_PERSIST_FULL_SEGMENT_SUCCESS;

        // Fill out the segment info structure with the new segment url and segment duration
        abr::porting::string temp("file://");
        f_segmentUrl = temp + path;

        strcpy(segmentInfo->_segmentURL, f_segmentUrl.c_str());
    }

    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_persistFullSegmentCatcher.execute(session, data, dataLength, chunkInfo, segmentInfo, downloadProgress);

    return result;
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
    EXPECT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
    return clockProvider->lastDisplayedPts();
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

enum RETRIEVAL_ERROR_ACTION proxyContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action = ABR_DONT_RETRY;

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

void proxyHandleAllPES(ABR_SESSION session, const ABR_PES *const pes) {
    f_pComponentTests->m_handleAllPESCatcher.execute(session, pes);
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

int proxyPreProcessChunk(ABR_SESSION,
                         ABR_CIRCULAR_BUFFER_ENTRY *const chunk,
                         const ABR_PREPROCESS_INFO *const preProcessInfo) {
    return ABR_PREPROCESS_RESULT_SUCCESS;
}

class AsyncPreprocess : public AsynchronousCall<AsyncPreprocess> {
public:

    AsyncPreprocess(ABR_SESSION s,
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

int proxyPreProcessAsync(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result) {

    // Kick off the async preprocess thread
    AsynchronousCall<AsyncPreprocess>::makeCall(session, preProcessInfo, destinationBuffer, dataLength);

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

    *result = ABR_PREPROCESS_RESULT_SUCCESS;
    return PREPROCESSING_NOT_DONE;
}

void proxyKeyUriChange(ABR_SESSION session, const char *const uri) {
    CallbackProxySingleton2<ABR_HANDLE_KEY_URI_CHANGE, ABR_SESSION, const char *const>::instance().execute(session, uri);
}

void proxyAssetDetailChange(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_assetDetailChangeCatcher.execute(session, assetInfo);
}
//
// </Network callbacks>
////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////
// <SmoothStreaming callbacks>
//
// </SmoothStreaming callbacks>
////////////////////////////////////////////////////////////////

void proxyPesData(ABR_SESSION session, const ABR_PES *const pes) {
    ASSERT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));
    f_pComponentTests->m_handlePesCatcher.execute(session, pes);
}


void ComponentTests::SetDefaultCallbacks() {
    AbrSetLogger(LocalStdOutLogger);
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

    //
    // Demux callbacks
    //
    m_callbacks._demux._handleReady = &proxyHandleReady;
    m_callbacks._demux._handleAllPes = &proxyHandleAllPES;
    // Don't use the low level frame demux by default
//    m_callbacks._demux._handleTick = &proxyHandleTick;
//    m_callbacks._demux._handleAudioPes = &proxyPesData;
//    m_callbacks._demux._handleH264Video = &proxyHandleH264Video;
    //
    // Network callbacks
    //
    m_callbacks._network._startOfAssetDownload = &proxyStartOfAssetDownload;
    m_callbacks._network._endOfAssetDownload = &proxyEndOfAssetDownload;
    // Leave the preProcess callbacks NULL by default...
    //m_callbacks._network._preProcessChunk = &proxyPreProcessChunk;
    //m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;
    m_callbacks._network._handleKeyUriChange = &proxyKeyUriChange;
    m_callbacks._network._handleAssetDetailChange = &proxyAssetDetailChange;

    //
    // Download callbacks
    //
    m_callbacks._download._persistFullManifest = &proxyPersistFullManifest;
    m_callbacks._download._persistFullSegment = &proxyPersistFullSegment;

    //
    // SmoothStreaming callbacks
    //
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
    m_callbacks._smoothStreaming._handlePes = &proxyPesData;
#endif

    m_contentDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new ComponentTestsDownloadCyclicObject()));
    m_contentContinueDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new ComponentTestsContinueDownloadCyclicObject()));
    m_freeDownloadObjectCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new ComponentTestsFreeCyclicObjectData()));
    m_objectDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new ComponentTestsDownloadObject()));

    m_downloadCancelled = 0;
};

ComponentTests::ComponentTests() : m_session(NULL), m_setDefaultCallbacksCounter(0)
{
    abr::test::startTime = abr::porting::getMillisecondCounter();
    abr::test::statDumper->startTestCase();

    EXPECT_NO_FATAL_FAILURE(SetDefaultCallbacks());

#ifdef ABR_USE_DECODER_CLOCK
       // handleData and handlePes proxies for the PCR driven clock
       struct pcrClockHandleData : public CallbackProxy3<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long> {

            void execute (ABR_SESSION session, const char* const data, const unsigned long dataLength) {
                ASSERT_NE(clockProvider, static_cast<ClockProvider*>(NULL));
                static_cast<StreamPcrDrivenPts*>(clockProvider)->handleData(session, data, dataLength);
            }
       };
       m_handleDataCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new pcrClockHandleData()));

       // For smooth streaming, we don't want to add the pes catcher until the SSPK has sent a renderData(PLAY) notification, 
       // because in a real system the decoders should not start consuming data until this notification is sent.
       // Determine whether we should add a pcrClockHandlePes() handler at the initialisation of the test (in the case on non-HSS) 
       // or whether we should wait (in the HSS case) until sufficient data has been buffered and we have received the renderData(PLAY) callback. 
       // If we wait, the handler will be added in handleRenderDataClockControl::execute method.
       if (::testing::UnitTest::GetInstance()->current_test_info()->value_param()) { // is a parameterised test, so we can access GetParam()
           if (GetParam().config._protocolType != ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) {
               m_handlePesCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new pcrClockHandlePes()));
           }
       } else {
           m_handlePesCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new pcrClockHandlePes()));
       }
#endif

    if (!m_receivedCallbacks.empty()) {
        LOG_MESSAGE("Received Callbacks is not empty!!!");
    }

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
    bool ableToPlay = true;

    if (!ext.empty() && ext != "ptr") {
        // If we've been give a manifest type that we don't support, now is the ideal time to check it and say so...
#ifndef ABR_ENABLE_HLS_M3U8_SUPPORT
        if  (ext.find("m3u") != porting::string::npos) {
            ableToPlay = false;
        } else
#endif
#ifndef ABR_ENABLE_DASH_MPD_SUPPORT
        if (ext.find("mpd") != porting::string::npos) {
            ableToPlay = false;
        } else
#endif
        {
            // Intentionally empty to match up with the conditionally compiled code above
        }
    } 
    return ableToPlay;
}

void ComponentTests::doCreateAndSetSourceInvalidManifest() {
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    addSetSourceCheckers();

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
}


void ComponentTests::doNormalCreateAndSetSource() {
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    // Add a No Connection Status checker
    porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
    m_statusCatcher.addProxy(statusCatcher);

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    addSetSourceCheckers();
    if (expectAbleToPlay(GetParam().uri)) {
        addSetSourceExpectations();
    }

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(session,ABR_POSITION_START_POINT),0);

    ASSERT_NE(static_cast<badFormatStatusCatcher*>(statusCatcher.get())->m_badFormatStatusReceived, expectAbleToPlay(GetParam().uri));

    awaitExpectations();
}

void ComponentTests::doPESDeliveryCreateAndSetSource() {
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));

    m_session = session;

    addPESSetSourceCheckers();
    addPESSetSourceExpectations();

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);

    awaitExpectations();
}

void ComponentTests::doNormalPlusSubtitlePESCreateAndSetSource() {
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    addSubtitlePESSetSourceCheckers();
    addSubtitlePESSetSourceExpectations();

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(session,ABR_POSITION_START_POINT),0);

    awaitExpectations();
}




void ComponentTests::doNormalStopAndDestroy() {
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    addStopSequenceCheckers();

    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);

    ::AbrStop(m_session, ABR_STOP_MOSTLY);

    awaitExpectations();

    addStopSequenceExpectations();

    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

void ComponentTests::doMSSSNormalStopAndDestroy() {
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    addStopSequenceCheckers();

    addExpectation<ExactlyOne>(porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_STOP)), 2000);
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);

    ::AbrStop(m_session, ABR_STOP_MOSTLY);

    awaitExpectations();

    addStopSequenceExpectations();

    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

void checkDownloadExpectation(const char *const filename, int lineNum, const DownloadRecorderProxy* downloadRecorder, const porting::string &url, int expectCount) {
    int successCount = downloadRecorder->getCommonData()->getSuccessCount(url);
    //int downloadCount = downloadRecorder->getDownloadCount(url);
    if(successCount != expectCount) {
       GTEST_MESSAGE_AT_(filename, lineNum, "Failure", ::testing::TestPartResult::kNonFatalFailure) << "Manifest " << url.c_str() << " downloaded " << successCount << " expected: " << expectCount;
    }
}
#define CHECK_DownloadExpectation(downloadRecorder, url, expectCount) checkDownloadExpectation(__FILE__, __LINE__, downloadRecorder, url, expectCount)

void checkDownloadRangeExpectation(const char *const filename, int lineNum, const DownloadRecorderProxy* downloadRecorder, const porting::string &url, int expectCountMin, int expectCountMax) {
    int successCount = downloadRecorder->getCommonData()->getSuccessCount(url);
    //int downloadCount = downloadRecorder->getDownloadCount(url);
    if(successCount < expectCountMin) {
       GTEST_MESSAGE_AT_(filename, lineNum, "Failure", ::testing::TestPartResult::kNonFatalFailure) << "Manifest " << url.c_str() << " downloaded " << successCount << " expected at least: " << expectCountMin;
    } else if(successCount > expectCountMax) {
       GTEST_MESSAGE_AT_(filename, lineNum, "Failure", ::testing::TestPartResult::kNonFatalFailure) << "Manifest " << url.c_str() << " downloaded " << successCount << " expected no more than: " << expectCountMax;
    }
}
#define CHECK_DownloadRangeExpectation(downloadRecorder, url, expectCountMin, expectCountMax) checkDownloadRangeExpectation(__FILE__, __LINE__, downloadRecorder, url, expectCountMin, expectCountMax)

struct filterChannelCallbackProxy: public RefreshSubchannelsProxy
{
    enum FilterMode { FILTER_LOWEST_ONLY, FILTER_HIGHEST_ONLY, FILTER_ALL };

    filterChannelCallbackProxy()
        : m_filterIsDone(false)
        , m_filterMode(FILTER_LOWEST_ONLY)
        , m_hasPendingFilterMode(false)
        , m_nextFilterMode(FILTER_LOWEST_ONLY)
    {
    }
    void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
        for(int counter = 0; counter < noOfSubchans; ++counter) {
            printf("bitrate %lu is a subchannel option.\n", subchannels[counter]._bitrate);
        }
        porting::mutex::scoped_lock l(m_lockFilterIsDone);
        switch(m_filterMode)
        {
        case FILTER_LOWEST_ONLY: // filter higher subchannels
            {
                unsigned long bitrate = (noOfSubchans > 0 ? subchannels[0]._bitrate : 0);
                int lowestSubchannel = -1;
                for(int i = 0; i < noOfSubchans; ++i) {
                    if(subchannels[i]._bitrate <= bitrate) {
                        bitrate = subchannels[i]._bitrate;
                        lowestSubchannel = i;
                    }
                }
                printf("Only allow bitrate %lu\n", bitrate);
                for(int i = 0; i < noOfSubchans; ++i) {
                    subchannels[i]._canBeSelected = IGNORE_SUBCHANNEL;
                    if(i == lowestSubchannel) {
                        subchannels[i]._canBeSelected = USE_SUBCHANNEL;
                    }
                }
            }
            break;
        case FILTER_HIGHEST_ONLY: // filter lower subchannels
            {
                unsigned long bitrate = (noOfSubchans > 0 ? subchannels[0]._bitrate : 0);
                int highestSubchannel = -1;
                for(int i = 0; i < noOfSubchans; ++i) {
                    if(subchannels[i]._bitrate >= bitrate) {
                        bitrate = subchannels[i]._bitrate;
                        highestSubchannel = i;
                    }
                }
                printf("Only allow bitrate %lu\n", bitrate);
                for(int i = 0; i < noOfSubchans; ++i) {
                    subchannels[i]._canBeSelected = IGNORE_SUBCHANNEL;
                    if(i == highestSubchannel) {
                        subchannels[i]._canBeSelected = USE_SUBCHANNEL;
                    }
                }
            }
            break;
        default: // let everything through
            printf("Allow any bitrate\n");
            break;
        }
        if(m_hasPendingFilterMode) {
            m_filterMode = m_nextFilterMode;
            m_hasPendingFilterMode = false;
        }
        m_filterIsDone = true;
        m_condFilterIsDone.notify_one();
   }

    bool waitUntilFilterIsDone(int timeout) {
        porting::mutex::scoped_lock l(m_lockFilterIsDone);
        bool success = true;
        while (!m_filterIsDone){
            if(!m_condFilterIsDone.timed_wait(l, porting::milliseconds(timeout))){
                success = false;
                break;
            }
        }
        return success;
    }

    void changeFilterMode(FilterMode newMode) {
        porting::mutex::scoped_lock l(m_lockFilterIsDone);
        m_filterIsDone = false;
        m_filterMode = newMode;
        m_hasPendingFilterMode = false;
    }

    void automaticallyChangeFilterMode(FilterMode newMode) {
        porting::mutex::scoped_lock l(m_lockFilterIsDone);
        m_nextFilterMode = newMode;
        m_hasPendingFilterMode = true;
            }
private:
    porting::condition m_condFilterIsDone;
    porting::mutex m_lockFilterIsDone;
    bool m_filterIsDone;
    FilterMode m_filterMode;
    bool m_hasPendingFilterMode;
    FilterMode m_nextFilterMode;
};

// Select first A/V indexes from list of streams
struct selectFirstStreamCatcher: public RefreshStreamsProxy {
    void execute (ABR_SESSION session, ABR_STREAM_DETAIL* streams, const int noOfStreams) {
        int video_index = -1;
        int audio_index = -1;
        int text_index = -1;

        for (int i = 0; i < noOfStreams; i++){
            streams[i]._isSelected = IGNORE_STREAM;

            switch (streams[i]._type) {
                case ABR_STREAM_VIDEO:
                    if (video_index == -1) {
                        video_index = i;
                    }
                    break;

                case ABR_STREAM_AUDIO:
                    if (audio_index == -1) {
                        audio_index = i;
                    }
                    break;

                case ABR_STREAM_SUBTITLE:
                    if (text_index == -1) {
                        text_index = i;
                    }
                    break;

                default:
                  // default case ignored, comment required by Klocwork/MISRA
                    break;
            }
        }
        
        if (audio_index > -1) {
            streams[audio_index]._isSelected = USE_STREAM;
            m_audioId = streams[audio_index]._id;
        }
        if (video_index > -1) {
            streams[video_index]._isSelected = USE_STREAM;
            m_videoId = streams[video_index]._id;
        }
        if (text_index > -1) {
            streams[text_index]._isSelected = USE_STREAM;
            m_subsId = streams[text_index]._id;

        }
    }

    Primitive<abr_uint16_t,0> m_audioId;
    Primitive<abr_uint16_t,0> m_videoId;
    Primitive<abr_uint16_t,0> m_subsId;
    
};
// Select last A/V indexes from list of streams
struct selectLastStreamCatcher: public RefreshStreamsProxy {
    void execute (ABR_SESSION session, ABR_STREAM_DETAIL* streams, const int noOfStreams) {
        int video_index = -1;
        int audio_index = -1;
        int text_index = -1;

        /* When a stream has more than one audio or video TS then picking the last
        fakes making a real decision about what we want to use
         */
        for (int i = 0; i < noOfStreams; i++){
            streams[i]._isSelected = IGNORE_STREAM;

            if (streams[i]._type == ABR_STREAM_VIDEO) {
                video_index = i;
            } else if (streams[i]._type == ABR_STREAM_AUDIO) {
                audio_index = i;
            } else if (streams[i]._type == ABR_STREAM_SUBTITLE) {
                text_index = i;
            }
        }

        if (audio_index > -1)
            streams[audio_index]._isSelected = USE_STREAM;
        if (video_index > -1)
            streams[video_index]._isSelected = USE_STREAM;
        if (text_index > -1)
            streams[text_index]._isSelected = USE_STREAM;
    }
};

// Catcher to check if a status is received
struct StatusCatcher : public CallbackProxy2<ABR_STATUS_CATCHER, ABR_SESSION, const ABR_STATUS> {

    StatusCatcher(const ABR_STATUS& expectedStatus) : 
        m_expectedStatus(expectedStatus),
        m_statusReceived(false),
        m_statusReceivedCount(0) {}

    void execute (ABR_SESSION session, const ABR_STATUS status) {
        if (m_expectedStatus == status) {
            m_statusReceived = true;
            m_statusReceivedCount++;
        }
    }

    ABR_STATUS m_expectedStatus;
    bool       m_statusReceived;
    int        m_statusReceivedCount;
};

struct WaitableStatusCatcher : public StatusCatcher
{
    WaitableStatusCatcher(const ABR_STATUS& expectedStatus) : StatusCatcher(expectedStatus) {}
    
    void execute (ABR_SESSION session, const ABR_STATUS status) {
        porting::mutex::scoped_lock lock(m_mutex);
        bool oldStatus = m_statusReceived;
        StatusCatcher::execute(session, status);
        if(m_statusReceived != oldStatus) {
            m_condition.notify_one();
        }
    }

    bool waitForStatusArrival(porting::milliseconds timeout) {
        porting::mutex::scoped_lock lock(m_mutex);
        if(!m_statusReceived) {
            m_condition.timed_wait(lock, timeout);
        }
        return m_statusReceived;
    }
private:
    porting::mutex m_mutex;
    porting::condition m_condition;
};

void ComponentTests::SetUp() {
    if (::testing::UnitTest::GetInstance()->current_test_info()->value_param()) { // is a parameterised test, so we can access GetParam()
        #ifdef ABR_USE_DECODER_CLOCK
           clockProvider = new StreamPcrDrivenPts();
           ::printf("USING DECODER CLOCK\n");
        #else
            if (GetParam().config._protocolType == ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) {
                clockProvider = new SystemClockDrivenPtsSSPK();
                ::printf("USING SSPK-ABR SYSTEM CLOCK\n");
            } else {
                clockProvider = new SystemClockDrivenPts();
                ::printf("USING NDS-ABR SYSTEM CLOCK\n");
            }
        #endif
            if (GetParam().config._protocolType == ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) {
                // Add a renderData handler to start and stop the clock at the right time
                m_renderDataCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleRenderDataClockControl()));
                m_handlePesCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handlePesForBuffering()));
            }
    }
#ifndef WRITE_STREAM_STATISTICS
    ::printf("STREAM STATISTICS WRITING TO FILE IS DISABLED\n");
#endif
};

void ComponentTests::TearDown() {
    delete clockProvider;
    clockProvider = NULL;

    EXPECT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
    if(m_session != NULL) {
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
};

/*
 * Let's confirm that the circular buffer implementation is sound before trying to test anything else :)
 */
TEST_F(ComponentTestsLiveContent, CircularBufferCheck) {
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



TEST_F(ComponentTestsLiveContent, CircularBufferWrapOnZero) {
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


TEST_F(ComponentTestsLiveContent, CircularBufferCancelDownloads) {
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
    // freeing the canceled entry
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


/*
 * Test scenario for a live asset:
 * Start ABR. Wait 15 seconds, then stop ABR. Current Position should always be 0.
 */

TEST_P(ComponentTestsLiveContent, NormalPlayback_TenSegments) {

    time_t startTime = time(0);

    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 10, GetParam().uri));

    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
    m_objectDownloadCatcher.addProxy(downloadRecorder);

    porting::shared_ptr<CallbackProxy>
            myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Add a handler for "decryption"
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;

    // Add a No Connection Status checker
    porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
    m_statusCatcher.addProxy(statusCatcher);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    ASSERT_NE(static_cast<badFormatStatusCatcher*>(statusCatcher.get())->m_badFormatStatusReceived, expectAbleToPlay(GetParam().uri));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    sleep(15);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);
    unsigned int lowerUriMaxDownload = static_cast<unsigned int>((time(0)-startTime)/(4.800)+2);
    unsigned int manifestUriExpDownload = 1; // Normally expect the manifest downloaded once
    if (!expectAbleToPlay(GetParam().uri)) {
        // Shouldn't even try the manifest if we don't support the format
        manifestUriExpDownload = 0;
        lowerUriMaxDownload  = 0;
    }
    //
    // The number of segments that could be asked for in the elapsed time from the beginning of the test ,
    // I mean the number of times the manifest will be reload is the time (elapsed/segment duration),
    // in the test the segment duration is 4800ms, if the test takes let's say 15 seconds until it checks the number of times the manifest has been reload,
    // then the library have almost reload the manifest (15/4)+ 1 = 4 times. It also takes into account the duration of the current buffer so
    // we need to add one more besides the target duration is 8000, so we maybe received 7000 ms segments.
    // Now it can be (15/4)+ 2 = 5
    //
    // Only download the main manifest once
    CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, manifestUriExpDownload);
    if(GetParam().hasSeparateSubchannelManifests) {
        if (lowerUriMaxDownload) {
            // lowest bitrate has somewhere between 1 and lowerUriMaxDownload downloads
            CHECK_DownloadRangeExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 1, lowerUriMaxDownload);
        } else {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 0);
        }
        // highest bitrate has no downloads
        CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriHighest, 0);
        // other bitrates have no downloads
        for(porting::set<porting::string>::const_iterator uri = GetParam().subchannelUriOther.begin(); uri != GetParam().subchannelUriOther.end(); ++uri) {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), *uri, 0);
        }
    }

    static_cast<filterChannelCallbackProxy*>(myFilterChannel.get())->changeFilterMode(filterChannelCallbackProxy::FILTER_HIGHEST_ONLY);
    ::AbrTriggerSubchannelRefresh(m_session);
    startTime = time(0);
    sleep(15);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);
    unsigned int highestUriMaxDownload = static_cast<unsigned int>((time(0)-startTime)/(4.800)+2);
    if (!expectAbleToPlay(GetParam().uri)) {
        highestUriMaxDownload   = 0;
    }
    doNormalStopAndDestroy();

    // Only download the main manifest once
    CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, manifestUriExpDownload);
    if(GetParam().hasSeparateSubchannelManifests) {
        if (lowerUriMaxDownload) {
            // lowest bitrate has somewhere between 1 and lowerUriMaxDownload+1 downloads
            CHECK_DownloadRangeExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 1, lowerUriMaxDownload+1);
        } else {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 0);
        }
        if (highestUriMaxDownload) {
            // highest bitrate has one or highestUriMaxDownload downloads
            CHECK_DownloadRangeExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriHighest, 1, highestUriMaxDownload);
        } else {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriHighest, 0);
        }
        // other bitrates have no downloads
        for(porting::set<porting::string>::const_iterator uri = GetParam().subchannelUriOther.begin(); uri != GetParam().subchannelUriOther.end(); ++uri) {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), *uri, 0);
        }
    }
}
/*
 * Test scenario for a live asset:
 * live asset first chunk is not zero
 * Start ABR. Wait 13 seconds, then stop ABR. Current Position should always be 0.
 */
TEST_P(ComponentTestsLiveContent, Playback_TenSegments_NotChunkZero) {

    const time_t startTime = time(0) - 20000; // simulate live starting a while ago (only affects m3u8, ptr live generation not affected)

    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 10, GetParam().uri));

    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
    m_objectDownloadCatcher.addProxy(downloadRecorder);

    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Add a handler for "decryption"
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;

    // Add a No Connection Status checker
    porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
    m_statusCatcher.addProxy(statusCatcher);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    ASSERT_NE(static_cast<badFormatStatusCatcher*>(statusCatcher.get())->m_badFormatStatusReceived, expectAbleToPlay(GetParam().uri));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    //EXPECT_EQ(::AbrGetCurrentPosition(session,ABR_POSITION_END_POINT), 0);

    awaitExpectations();

    sleep(13);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);
    unsigned int lowestUriMaxDownload = static_cast<unsigned int>((time(0)-startTime)/(4.800) +2);
    unsigned int manifestUriExpDownload = 1; // Normally expect the manifest downloaded once
    if (!expectAbleToPlay(GetParam().uri)) {
        // Shouldn't even try the manifest if we don't support the format
        manifestUriExpDownload = 0;
        lowestUriMaxDownload  = 0;
    }
    doNormalStopAndDestroy();

    // Only download the main manifest once
    CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, manifestUriExpDownload);
    if(GetParam().hasSeparateSubchannelManifests) {
        if (manifestUriExpDownload ) { 
            // lowest bitrate has two-four downloads as live point is obtained
            CHECK_DownloadRangeExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 2, lowestUriMaxDownload);
        } else {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 0);
        }
        // highest bitrate has no downloads
        CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriHighest, 0);
        // other bitrates have no downloads
        for(porting::set<porting::string>::const_iterator uri = GetParam().subchannelUriOther.begin(); uri != GetParam().subchannelUriOther.end(); ++uri) {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), *uri, 0);
        }
    }
}
/*
 * Test scenario for a live asset:
 * live asset first chunk is not zero, 5 chunks in live manifest
 * Start ABR. Wait 13 seconds, then stop ABR. Current Position should always be 0.
 */
TEST_P(ComponentTestsLiveContent, Playback_FiveSegments_NotChunkZero) {

    const time_t startTime = time(0) - 1000; // simulate live starting a while ago (only affects m3u8, ptr live generation not affected)
    const time_t startTime2 = time(0);
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 5, GetParam().uri));

    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
    m_objectDownloadCatcher.addProxy(downloadRecorder);

    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Add a handler for "decryption"
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;

    // Add a No Connection Status checker
    porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
    m_statusCatcher.addProxy(statusCatcher);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    ASSERT_NE(static_cast<badFormatStatusCatcher*>(statusCatcher.get())->m_badFormatStatusReceived, expectAbleToPlay(GetParam().uri));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    //EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);

    awaitExpectations();

    sleep(13);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);
    unsigned int lowestUriMaxDownload = static_cast<unsigned int>((time(0)-startTime2)/(4.800)+2);
    unsigned int manifestUriExpDownload = 1; // Normally expect the manifest downloaded once
    if (!expectAbleToPlay(GetParam().uri)) {
        // Shouldn't even try the manifest if we don't support the format
        manifestUriExpDownload = 0;
        lowestUriMaxDownload  = 0;
    }
    doNormalStopAndDestroy();

    // Only download the main manifest once
    CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, manifestUriExpDownload);
    if(GetParam().hasSeparateSubchannelManifests) {
        if (manifestUriExpDownload) {  
            // lowest bitrate has two-four downloads
            CHECK_DownloadRangeExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 2, lowestUriMaxDownload);
        } else {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 0);
        }
        // highest bitrate has no downloads
        CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriHighest, 0);
        // other bitrates have no downloads
        for(porting::set<porting::string>::const_iterator uri = GetParam().subchannelUriOther.begin(); uri != GetParam().subchannelUriOther.end(); ++uri) {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), *uri, 0);
        }
    }
}
/*
 * Test scenario for a live asset:
 * Start ABR. Wait until network becomes unavailable, then stop ABR. Wait until network recovers and restart ABR. Current Position should always be 0.
 */
TEST_P(ComponentTestsLiveContent, NetworkLoss) {

    if (expectAbleToPlay(GetParam().uri)) {
        const time_t startTime = time(0);

        const static int networkLossStart = 5;
        // Set this to a large enough number that the current segment will no longer be present in the new
        // manifest (for m3u8 manifest) when the library is started again to trigger resetting of the current
        // segment.
        const static int networkLossEnd = networkLossStart + 42;

        // set up content network loss
        m_contentDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadProxy(startTime, networkLossStart, networkLossEnd))));

        // set up manifest network loss
        porting::shared_ptr<CallbackProxy> networkProxy = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadObjectProxy(startTime, networkLossStart, networkLossEnd)));
        m_objectDownloadCatcher.addProxy(networkProxy);
        // set up manifest vod-to-live conversion
        m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 10, GetParam().uri));

        porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
        m_objectDownloadCatcher.addProxy(downloadRecorder);

        porting::shared_ptr<CallbackProxy>
            myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        // add handler to select streams during DEMUX
        porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
        m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

        // Add a handler for "decryption"
        m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;

        // Add a No Connection Status checker
        porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
        m_statusCatcher.addProxy(statusCatcher);

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

        ::AbrStart(m_session);
        //EXPECT_EQ(::AbrGetCurrentPosition(session,ABR_POSITION_END_POINT), 0);

        // Wait until network becomes unavailable, then stop ABR
        // should take networkLossStart seconds, fail test if extra 10 seconds pass without change
        EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkProxy.get())->waitForNetworkUnavailable(networkLossStart + 10));

        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);

        unsigned int manifestUriExpDownload = 1; // Normally expect the manifest downloaded once

        // Only download the main manifest once
        CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, manifestUriExpDownload);
        if(GetParam().hasSeparateSubchannelManifests) {
            if (manifestUriExpDownload) {
                // lowest bitrate has one-three downloads
                CHECK_DownloadRangeExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 1, 3);
            } else {
                CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 0);
            }
            // highest bitrate has no downloads
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriHighest, 0);
            // other bitrates have no downloads
            for(porting::set<porting::string>::const_iterator uri = GetParam().subchannelUriOther.begin(); uri != GetParam().subchannelUriOther.end(); ++uri) {
                CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), *uri, 0);
            }
        }

        sleep(10); // ensure buffer is drained before stopping (m3u8 positioning is different to ptr positioning)
        ::AbrStop(m_session, ABR_STOP_DELIVERY);

        // Wait until network recovers, then restart ABR
        // should take (networkLossEnd - networkLossStart) seconds (networkLossEnd seconds from start), fail test if extra 10 seconds pass without change
        EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkProxy.get())->waitForNetworkAvailable(networkLossEnd - networkLossStart + 10));

        ::AbrStart(m_session);

        // allow some time for re-tune to live point ???
        sleep(8);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);

        ::AbrStop(m_session, 0);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT), 0);

        ::AbrDestroySession(m_session);
        m_session = NULL;


        if(GetParam().hasSeparateSubchannelManifests) {
            // Successfully download the main manifest twice
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, manifestUriExpDownload);
            if (manifestUriExpDownload) {
                // lowest bitrate has from two to six downloads, first covers 50 seconds, second once this network returns
                CHECK_DownloadRangeExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 2, 6);
            } else {
                CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriLowest, 0);
            }
            // highest bitrate has no downloads
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().subchannelUriHighest, 0);
            // other bitrates have no downloads
            for(porting::set<porting::string>::const_iterator uri = GetParam().subchannelUriOther.begin(); uri != GetParam().subchannelUriOther.end(); ++uri) {
                CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), *uri, 0);
            }
        } else {
            // Successfully download the main manifest twice
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, 2);
        }
    }
}

TEST_P(ComponentTestsShortFileContent, StartStreamToEndAndStop) {

    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    if (expectAbleToPlay(GetParam().uri)) {
        // Expect the content to play until the bitter end...
        m_endOfContentCatcher.addProxy(
            porting::shared_ptr<CallbackProxy>(new handleEndOfContent(this)));
        addExpectation<ExactlyOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleEndOfContent()
            ), 700000  // The short content is a minute long.
            );
    }

    ::AbrStart(m_session);

    awaitExpectations();

    doNormalStopAndDestroy();
}

TEST_P(ComponentTests, StartStreamABitAndStop) {

    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    sleep(5);

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsIsoBmffFileDelivery, IsobmffStreamABitAndStop) {

    //Prepare session
    abr::porting::vector<ConfigAndUri> theUris = getConfigsAndUris(DASH_ISOBMFF_VOD_CONTENT);
    abr::porting::vector<ConfigAndUri>::const_iterator uriIter = theUris.begin();
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    addSetSourceCheckers();

    ::AbrSetSourceURI(m_session, uriIter->uri.c_str(), 20000, ABR_POSITION_START_POINT);
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    //add expectations
    if (expectAbleToPlay(GetParam().uri)) 
    {
        // ABR_REFRESH_SUBCHANNELS
        addExpectation<ExactlyOne>(//1
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *,
                                                                                  const int,
                                                                                  const unsigned long,
                                                                                  DontCheck,
                                                                                  CheckNotEqual,
                                                                                  CheckNotEqual>(),
                                                                      NULL, 0, 0) // Add in the expected subchannels etc. later...
            )
        , 2000);  // it may need more than 1000 sec on STB

        // ABR_START_OF_ASSET_DOWNLOAD
        addExpectation<ExactlyOne>(//1
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleStartOfAssetDownload(Param1Check<const ABR_ASSET_INFO *, DontCheck>(),
                                                                        NULL)
            )
        );
        // ABR_START_OF_CONTENT
        addExpectation<ExactlyOne_Swappable>(//1
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleStartOfData()
            ),
            3 * usualSegmentDurationMs  // use a less aggressive timeout
        );
        // ABR_REFRESH_SUBCHANNELS
        addExpectation<AnyAmount>(//1,0
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                                                                      NULL, 0, 0) // Add in the expected subchannels etc. later...
            ), usualSegmentDurationMs  // needs same timeout as ABR_STREAMING_READY, if this callback doesn't arrive it will be the ABR_STREAMING_READY callback that needs the extra time
        );

        // ABR_STREAMING_READY
        addExpectation<Range<1,2> >(//3
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                                  NULL, static_cast<int>(false) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
            ), usualSegmentDurationMs
        );
    }

    //Run
    ::AbrStart(m_session);
    ::AbrSeek(m_session, 0, ABR_POSITION_START_POINT);

    awaitExpectations();
    sleep(5);
    doNormalStopAndDestroy();
}

TEST_P(ComponentTests, SeekTest) {

    struct seekTestHandleStartOfAssetDownload : public CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO*> {
        int m_assetDurationMs;

        void execute(ABR_SESSION session, const ABR_ASSET_INFO* assetInfo) {
            m_assetDurationMs = static_cast<int>(assetInfo->_assetDurationMs);
        }
    };

    porting::shared_ptr<CallbackProxy> myCatcher(static_cast<CallbackProxy *>(new seekTestHandleStartOfAssetDownload()));

    m_startOfAssetCatcher.addProxy(myCatcher);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    ::AbrSeek(m_session, 1000, ABR_POSITION_START_POINT);
    ABR_SEEK_BOUNDARY_CLIPPING clipping;
    EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

    // The AbrSeek and AbrGetLastSeekPosition above test that the library seeks, even if it has a URL it cannot
    // handle. As such, we don't need the rest of these checks.
    if (expectAbleToPlay(GetParam().uri)) {
        ::AbrSeek(m_session, -10000, ABR_POSITION_START_POINT); // Seek to before the beginning of the asset
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
        EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);

        ::AbrSeek(m_session, -1000, ABR_POSITION_END_POINT);
        sleep(1);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), -GetParam().penultimateSegmentDurationMs);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        ::AbrSeek(m_session, 1000, ABR_POSITION_END_POINT);
        sleep(1);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
        EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);

        ::AbrSeek(m_session, 1000, ABR_POSITION_RESTART);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);

        // There is a problem here with stream statistics: m_firstPcrInSegment comes back as a bad value when
        //                                                 m_streamStatistics.getCurrentPlaybackPosition() is
        //                                                 is called in BufferReceiver::positionForSeekRequest()
        //    ::AbrSeek(session, -1000, ABR_POSITION_RELATIVE);
        //    sleep(1);
        //    EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
        //    EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);

        ::AbrSeek(m_session, 1000, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, &clipping), 0);
        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
    }

    ::AbrDestroySession(m_session);
    m_session = NULL;

    //f_callbackSequenceVector.clear();

}

TEST_P(ComponentTests, TrickSpeedTest) {

    //f_callbackSequenceVector = f_callbackSequenceVectorTrickSpeedTest;
    //f_callbackSequenceVectorIterator = f_callbackSequenceVector.begin();

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    ::AbrStart(m_session);
    sleep(1);
#ifdef ABR_ENABLE_TRICK_MODE_SUPPORT
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_SMOOTH, 5000), ABR_SET_TRICK_SPEED_OK);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_SMOOTH, -5000), ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 2000), ABR_SET_TRICK_SPEED_OK);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 2000), ABR_SET_TRICK_SPEED_OK);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_NONE, 2000), ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION);
#else
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_SMOOTH, 5000), ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_SMOOTH, -5000), ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 2000), ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, 2000), ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION);
    sleep(1);
    EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_NONE, 2000), ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION);
#endif
    sleep(1);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrDestroySession(m_session);
    m_session = NULL;

    //f_callbackSequenceVector.clear();
}

TEST_P(ComponentTests, PauseResumeTest) {

    // Create session and set source
    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    // Start things going
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);

    awaitExpectations();

    sleep(3);

    // Now Pause
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED);
    ::AbrPause(m_session);
    awaitExpectations();

    // Check that the position doesn't change while we're paused
    int currentPosition = ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT);

    sleep(2);

    EXPECT_EQ(currentPosition,::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    // Now start up again
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrResume(m_session);
    awaitExpectations();

    // Stop normally
    doNormalStopAndDestroy();
}

TEST_P(ComponentTests, UserDataTest) {

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_USER_DATA data = 0;

    ::AbrSetUserData(m_session, data);
    EXPECT_EQ(::AbrGetUserData(m_session), data);

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

/**
 * Ensure that serialise / restore API functions work.
 * Note, that it isn't possible to check that the result of the restoration causes the right thing to happen as that
 * is sensitive to network conditions which are too variable in CT. However, the inner capabilities are checked in
 * the unit tests.
 */
TEST_P(ComponentTests, CheckSessionSerialisation) {

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    //This is the number of bytes produced by the library today
    static const int latestSerialisationSize = 12;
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


#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
/**
 * Try to seek by UTC time in HLS content.
 */
TEST_P(ComponentTestsLiveM3u8, UtcSeekCheck) {
    const time_t startTime = time(0);
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new M3U8UtcReloadProxy(refTime, startTime, 10)));

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);

    awaitExpectations();
    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:30Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //Expect some rounding down to the nearest segment; can't know exactly how much so
    //pick a safe guard
    EXPECT_GE(position,20000);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
    doNormalStopAndDestroy();
}

/**
 * Try to limit upper and lower bounds in the content using UTC time to allow VOD navigation of a review buffer.
 */
TEST_P(ComponentTestsLiveM3u8, UtcBoundsCheck) {
    const time_t startTime = time(0);
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    const abr::UtcTimeInstant lower("2014-01-01T00:01:00Z"); //fixed UTC time for predictability
    const abr::UtcTimeInstant upper("2014-01-01T00:01:30Z"); //fixed UTC time for predictability
    // set up manifest vod-to-live conversion ... ~5s segments x 24
    m_objectDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new M3U8UtcReloadProxy(refTime, startTime, 24)));

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    ::AbrSetSeekBounds(m_session, lower(), upper());
    //TODO: this behaviour is wrong but the expectations are met "by accident". As bounds are
    //set, the correct behaviour would be to seek to the start of the lower bound (like a VOD
    //asset). However, it seeks as though live ... but this gives the same position result!
    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);

    awaitExpectations();
    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:50Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //The seek will be clipped to the lower bound
    EXPECT_GE(position,0);
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, clipping);
    //This position is reported relative to live so is very negative
    //but it should be zero (as it should behave like VOD)
    EXPECT_GE(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));
    //NB: this is wrong ... as with setting the initial URL, general seek takes no notice of bounds
    //The checks are commented out as they should work but don't.
    /*
    ::AbrSeek(m_session, 60000, ABR_POSITION_START_POINT);
    position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //The seek will be clipped to the upper bound
    EXPECT_GE(position,30);
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, clipping);
    EXPECT_GE(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));
    */
    doNormalStopAndDestroy();
}

/**
 * Notification function supplied below to check (non) use of the UTC notify API.
 * The user data is just an int pointer ... when called, the int is incremented.
 */
void notHit(ABR_SESSION session, const int notificationHandle, const abr_uint64_t notificationTime, ABR_USER_DATA opaqueData) {
    int *counter = reinterpret_cast<int *>(opaqueData);
    (*counter)++;
}

/**
 * There's a user story to implement the notification capabilities.
 * For now, try to check that nothing happens so if something does, it's caught.
 */
TEST_P(ComponentTestsLiveM3u8, UtcNotificationsNotImplementedCheck) {
    const time_t startTime = time(0);
    const abr::UtcTimeInstant refTime("2014-01-01T00:00:00Z"); //fixed UTC time for predictability
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new M3U8UtcReloadProxy(refTime, startTime, 10)));
    m_callbacks._handleUTCNotification = &notHit;
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);

    awaitExpectations();
    int callbackCount = 0;
    //check that the callback actually works ...
    notHit(m_session, 0, startTime, reinterpret_cast<ABR_USER_DATA>(&callbackCount));
    EXPECT_EQ(1, callbackCount);
    callbackCount = 0;
    int handle = ::AbrRegisterUtcNotification(m_session, abr::UtcTimeInstant("2014-01-01T00:00:32Z")(), reinterpret_cast<ABR_USER_DATA>(&callbackCount));
    EXPECT_EQ(0, handle);
    //Ask to seek 30s after the timestamp advertised in the playlist
    ::AbrSeekToDate(m_session, abr::UtcTimeInstant("2014-01-01T00:00:30Z")());
    ABR_SEEK_BOUNDARY_CLIPPING clipping = ABR_SEEK_NOT_CLIPPED;
    int position = ::AbrGetLastSeekPosition(m_session, &clipping);
    //Expect some rounding down to the nearest segment; can't know exactly how much so
    //pick a safe guard
    EXPECT_GE(position,20000);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, clipping);
    sleep(20);
    EXPECT_EQ(0, callbackCount);
    //Can't check it but at least I can confirm it doesn't crash by calling it (not to mention the API coverage will increase)
    ::AbrUnregisterUtcNotification(m_session, handle);
    doNormalStopAndDestroy();
}

#endif

/**
 * This seems to be a bucket of tests to make the API coverage happy!
 */
TEST_P(ComponentTests, VariousTests) {

    //f_callbackSequenceVector = f_callbackSequenceVectorVariousTests;
    //f_callbackSequenceVectorIterator = f_callbackSequenceVector.begin();
    //Force the branch where the block size is defaulted in session creation
    ABR_SESSION_CONFIG configCopy = GetParam().config;
    configCopy._decrypt._blockSizeMax = 0;
    m_session = ::AbrCreateSession(m_callbacks, configCopy);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    ::AbrStart(m_session);

    ::AbrTriggerSubchannelRefresh(m_session);

    ::AbrTriggerStreamRefresh(m_session);

    ::AbrSetTuneTime(m_session, 600);

    ::AbrHandleDecoderUnderflow(m_session);

    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrDestroySession(m_session);
    m_session = NULL;

    //f_callbackSequenceVector.clear();
}

TEST_P(ComponentTests, SetNextUriTest) {

    //f_callbackSequenceVector = f_callbackSequenceVectorSetNextUriTest;
    //f_callbackSequenceVectorIterator = f_callbackSequenceVector.begin();

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);

    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    ::AbrSetNextSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT);

    ::AbrStart(m_session);

    sleep(3);

    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrDestroySession(m_session);
    m_session = NULL;

    //f_callbackSequenceVector.clear();
}

class FailFirstChunkDownload : public ContinueDownloadProxy
{
    Primitive<ABR_DOWNLOAD_STATUS, ABR_DOWNLOAD_COMPLETE> m_firstError;
    Primitive<int> m_counter;
public:

     enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle, const int timeoutMs, const unsigned long maximumTransferAmount, ABR_CIRCULAR_BUFFER_ENTRY *objectData, ABR_DOWNLOAD_OBJECT_SIZE *totalObjectSize, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
         ABR_DOWNLOAD_STATUS result = previousStatus;
         if(m_counter++ == 0) {
             // first segment, say it failed
             ::AbrCancelDownload(downloadHandle);
             result = m_firstError;
             // clean up remains of this download
             ::AbrFreeCyclicObjectData(NULL, objectData);
             objectData->buff_length = 0;
             objectData->buff_aux_length = 0;
             objectData->p_buff = NULL;
             objectData->p_buff_aux = NULL;
         }
         return result;
     }

     void resetFirstError(ABR_DOWNLOAD_STATUS firstError) {
         m_firstError = firstError;
         m_counter = 0;
     }
};

class TimeoutOnDownloadProxy : public DownloadProxy
{
public:
#ifdef ABR_BYTE_RANGE_SUPPORTED
    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, const abr_uint64_t* byteRangeOffset = NULL, const abr_uint64_t* byteRangeLength = NULL, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
#else
    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle, const char* const objectURI, ABR_CIRCULAR_BUFFER_ENTRY *objectData, enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
#endif
        return ABR_DOWNLOAD_TIMEOUT;
     }
};

/* This test simulates an ABR_DOWNLOAD_TIMEOUT on the download of the manifest file */
/* We're expecting the ABR library to cancel the download in this situation */
TEST_P(ComponentTestsLiveContent, DownloadFails_TIMEOUT) {

    porting::shared_ptr<CallbackProxy> TimeoutOnDownload(static_cast<CallbackProxy *>(new TimeoutOnDownloadProxy()));
    m_objectDownloadCatcher.addProxy(TimeoutOnDownload);

    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    // attempt to load the manifest - it should fail with a cancel download callback
    EXPECT_EQ(0, ::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

    porting::sleep(1000);

    // check that a canceldownload happened
    EXPECT_EQ(1, m_downloadCancelled);

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

TEST_P(ComponentTestsLiveContent, FirstChunkDownloadFails_EmptyChunk) {

    porting::shared_ptr<CallbackProxy> firstChunkErrorSetter(static_cast<CallbackProxy *>(new FailFirstChunkDownload()));
    m_contentContinueDownloadCatcher.addProxy(firstChunkErrorSetter);
    
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(::time(NULL), 10, GetParam().uri));

    doNormalCreateAndSetSource();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveContent, FirstChunkDownloadFails_TIMEOUT) {

    porting::shared_ptr<CallbackProxy> firstChunkErrorSetter(static_cast<CallbackProxy *>(new FailFirstChunkDownload()));
    m_contentContinueDownloadCatcher.addProxy(firstChunkErrorSetter);

    static_cast<FailFirstChunkDownload*>(firstChunkErrorSetter.get())->resetFirstError(ABR_DOWNLOAD_TIMEOUT);
    
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(::time(NULL), 10, GetParam().uri));

    doNormalCreateAndSetSource();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveContent, FirstChunkDownloadFails_CANCELLED) {

    porting::shared_ptr<CallbackProxy> firstChunkErrorSetter(static_cast<CallbackProxy *>(new FailFirstChunkDownload()));
    m_contentContinueDownloadCatcher.addProxy(firstChunkErrorSetter);

    static_cast<FailFirstChunkDownload*>(firstChunkErrorSetter.get())->resetFirstError(ABR_DOWNLOAD_CANCELLED);
    
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(::time(NULL), 10, GetParam().uri));

    doNormalCreateAndSetSource();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveContent, FirstChunkDownloadFails_NOT_CONNECTED) {

    porting::shared_ptr<CallbackProxy> firstChunkErrorSetter(static_cast<CallbackProxy *>(new FailFirstChunkDownload()));
    m_contentContinueDownloadCatcher.addProxy(firstChunkErrorSetter);

    static_cast<FailFirstChunkDownload*>(firstChunkErrorSetter.get())->resetFirstError(ABR_DOWNLOAD_NOT_CONNECTED);
    
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(::time(NULL), 10, GetParam().uri));

    doNormalCreateAndSetSource();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveContent, FirstChunkDownloadFails_OBJECT_NOT_FOUND) {

    porting::shared_ptr<CallbackProxy> firstChunkErrorSetter(static_cast<CallbackProxy *>(new FailFirstChunkDownload()));
    m_contentContinueDownloadCatcher.addProxy(firstChunkErrorSetter);

    static_cast<FailFirstChunkDownload*>(firstChunkErrorSetter.get())->resetFirstError(ABR_DOWNLOAD_OBJECT_NOT_FOUND);
    
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(::time(NULL), 10, GetParam().uri));

    doNormalCreateAndSetSource();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveContent, FirstChunkDownloadFails_INSUFFICIENT_MEMORY) {

    porting::shared_ptr<CallbackProxy> firstChunkErrorSetter(static_cast<CallbackProxy *>(new FailFirstChunkDownload()));
    m_contentContinueDownloadCatcher.addProxy(firstChunkErrorSetter);

    static_cast<FailFirstChunkDownload*>(firstChunkErrorSetter.get())->resetFirstError(ABR_DOWNLOAD_INSUFFICIENT_MEMORY);
    
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(::time(NULL), 10, GetParam().uri));

    doNormalCreateAndSetSource();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    doNormalStopAndDestroy();
}

/**
 * catcher for handleStatistics
 * can record if _acquiredByteCount has been change and if it has been reset
 */
struct StatisticsCatcher : public CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*> {
    ABR_FEEDBACK_DETAIL m_previousFeedback;
    bool m_hasAcquiredBytesCountBeenReset;
    porting::condition m_condAcquiredBytesChange;
    porting::mutex m_lockAcquiredBytesChange;
    bool m_bytesChanged;
    bool m_bufferFullnessPercentageHasGrown;
    porting::string m_uri;
    int m_feedbackCounter;
    porting::vector<unsigned long> m_downloadedChunkBitrates;

    StatisticsCatcher() :
        m_hasAcquiredBytesCountBeenReset(false),
        m_bytesChanged(false),
        m_bufferFullnessPercentageHasGrown(false),
        m_feedbackCounter(0) {

        memset(&m_previousFeedback, 0, sizeof(ABR_FEEDBACK_DETAIL));
    }

    void execute (ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback) {
        m_feedbackCounter++;

        if (feedback->_activePlaylistUriList != NULL && feedback->_activePlaylistUriList->uri != NULL) {
            m_uri = feedback->_activePlaylistUriList->uri;
        }

        if (m_previousFeedback._bufferFullnessPercentage == 0 && feedback->_bufferFullnessPercentage > 0) {
            m_bufferFullnessPercentageHasGrown = true;
        }

        porting::mutex::scoped_lock l(m_lockAcquiredBytesChange);
        if (m_previousFeedback._acquiredByteCount>feedback->_acquiredByteCount){
            m_hasAcquiredBytesCountBeenReset = true;
        }

        if (m_previousFeedback._acquiredByteCount!=feedback->_acquiredByteCount) {
            m_bytesChanged = true;

            m_condAcquiredBytesChange.notify_one();
        }

        if (m_previousFeedback._downloadedChunkBitrate != feedback->_downloadedChunkBitrate) {
            m_downloadedChunkBitrates.push_back(feedback->_downloadedChunkBitrate);
        }

        LOG_MESSAGE("old acquired byte count = " + porting::lexical_cast<porting::string>(m_previousFeedback._acquiredByteCount) + " new acquired byte count = " + porting::lexical_cast<porting::string>(feedback->_acquiredByteCount) );
        LOG_MESSAGE("old buffer fullness = " + porting::lexical_cast<porting::string>(m_previousFeedback._bufferFullnessPercentage) + ", new buffer fullness = " + porting::lexical_cast<porting::string>(feedback->_bufferFullnessPercentage) );
        m_previousFeedback = *feedback;
    }

    bool waitAcquiredBytesChange(int timeout) {
        porting::mutex::scoped_lock l(m_lockAcquiredBytesChange);
        bool changeSeen = m_bytesChanged;
        while(!m_bytesChanged) {
           if(!m_condAcquiredBytesChange.timed_wait(l, porting::milliseconds(timeout))){
                changeSeen = false;
                break;
           } else {
                changeSeen = true;
           }
        }
        m_bytesChanged = false;
        return changeSeen;
    }

};

/**
 * @brief The StartOfChunkWaitingFor struct
 *
 *  helper struct used for waiting for an number of
 *  chunk to be published as started for delivery.
 *
 */
struct StartOfChunkWaitingFor: public CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> {
    StartOfChunkWaitingFor() {
    }
    void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo){
         porting::mutex::scoped_lock l(m_lock);
         ++m_executedTimes;
         if (m_executedTimes >= m_times ) {
             m_cond.notify_one();
         }
    }
    bool wait(int timeout,unsigned times) {
        porting::mutex::scoped_lock l(m_lock);
        m_executedTimes = 0;
        m_times = times;
        bool success = true;
        while(m_executedTimes < m_times) {
           if(!m_cond.timed_wait(l, porting::milliseconds(timeout))){
               success = false;
               break;
           }
        }
        return success;
    }
    porting::condition m_cond;
    porting::mutex m_lock;
    Primitive<unsigned,0> m_executedTimes;
    Primitive<unsigned, 10> m_times;
};

class SessionInfo {
public:
    SessionInfo(abr_uint32_t state,abr_uint64_t bsp):
        m_len(sizeof(abr_uint32_t)+sizeof(abr_uint64_t)),m_state(state),m_bsp(bsp){
        memcpy(m_buff, &m_state, sizeof(abr_uint32_t));
        memcpy(m_buff+sizeof(abr_uint32_t), &m_bsp, sizeof(abr_uint64_t));
    }
    void setState(abr_uint32_t state) {
        m_state = state;
        memcpy(m_buff, &m_state, sizeof(abr_uint32_t));
    }
    void setBps(abr_uint64_t bsp) {
        m_bsp = bsp;
        memcpy(m_buff+sizeof(abr_uint32_t), &m_bsp, sizeof(abr_uint64_t));
    }
    operator char* () {
        return &m_buff[0];
    }
    const size_t& len() const {
        return m_len;
    }

    const abr_uint32_t& state() const {
        return m_state;
    }

    const abr_uint64_t& bsp() const {
        return m_bsp;
    }
private:
    size_t m_len;
    abr_uint32_t m_state;
    abr_uint64_t m_bsp;
    char m_buff[sizeof(abr_uint32_t)+sizeof(abr_uint64_t)];
};

/*
 * Test scenario for CQ1582122:
 * The review buffer should expire and the ReviewBufferExpiringCallback 
 * should be raised when the event is paused and the bitrate/subchannel 
 * changes
 */
TEST_P(ComponentTestsLiveM3u8, ReviewBufferExpiringCallbackRaisedWhenPauseAndBitrateChange) {

    if (expectAbleToPlay(GetParam().uri)) {
        struct ReviewBufferExpiringCallbackProxy : public CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO*> {
            bool m_CallbackIsCalled;
            ReviewBufferExpiringCallbackProxy() : m_CallbackIsCalled(false) {}

            void execute(ABR_SESSION session, const ABR_ASSET_INFO* assetInfo) {
                m_CallbackIsCalled = true;
            }
        };

        // Add StartOfChunkWaitingFor callback to wait for the review buffer to expire
        porting::shared_ptr<CallbackProxy> waitingCatcher(static_cast<CallbackProxy *>(new StartOfChunkWaitingFor()));
        m_startOfChunkCatcher.addProxy(waitingCatcher);

        // Vod to Live conversion
        m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 10, GetParam().uri));

        // Add ReviewBufferExpiringCallbackProxy
        porting::shared_ptr<CallbackProxy> ReviewBufferExpiring(static_cast<CallbackProxy *>(new ReviewBufferExpiringCallbackProxy()));
        m_reviewBufferExpiringCatcher.addProxy(ReviewBufferExpiring);

        // Create session
        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

        addDeliveryChangeCheckers();

        // Set sessionInfo to change subchannel
        SessionInfo sessionInfo(3,1600000);
        int outLen = sessionInfo.len();
        ::AbrRestoreSession(m_session,sessionInfo,&outLen);

        // Start
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
        ::AbrStart(m_session);
        awaitExpectations();

        // Change subchannel
        sessionInfo.setBps(1000000);

        // Pause
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED);
        ::AbrPause(m_session);
        awaitExpectations();

        // Wait for the review buffer to expire (time and segments are random as it is Live)
        static_cast<StartOfChunkWaitingFor*>(waitingCatcher.get())->wait(90000,5);

        // Check that the ReviewBufferExpiringCallback is received
        EXPECT_TRUE(static_cast<ReviewBufferExpiringCallbackProxy*>(ReviewBufferExpiring.get())->m_CallbackIsCalled);

        // Stop
        addStopSequenceCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_NOT_DELIVERING);
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        awaitExpectations();

        addStopSequenceExpectations();
        ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
        awaitExpectations();

        ::AbrDestroySession(m_session);
        m_session = NULL;
    }

}

// Check all 3 manifest types for seeking to start after an offsetted tune
TEST_P(ComponentTests, SeekToStartAfterOffsettedTune) {

    abr::porting::vector<ConfigAndUri> theUris = getConfigsAndUris(SHORT_FILE_CONTENT);

    for (abr::porting::vector<ConfigAndUri>::const_iterator uriIter = theUris.begin();
        uriIter != theUris.end();
        ++uriIter) {

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

        ::AbrSetSourceURI(m_session, uriIter->uri.c_str(), 20000, ABR_POSITION_START_POINT);


        ::AbrStart(m_session);
        ::AbrGetLastSeekPosition(m_session, 0);
        ::AbrSeek(m_session, 0, ABR_POSITION_START_POINT);

        EXPECT_EQ(0, ::AbrGetLastSeekPosition(m_session, 0));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT));

        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

/**
 * @brief TEST_P
 * Old Name : ConvivaNotResetAcquiredBytesCountTest
 *
 * intent:
 *  This test try to show that if no tune is done, acquiredBytesCount is not Reset.
 */

TEST_P(ComponentTestsShortFileContent, NoNewTune_acquiredBytesCountIsNotReset) {

    if (expectAbleToPlay(GetParam().uri)) {
        porting::shared_ptr<CallbackProxy> myCatcher(new StatisticsCatcher());

        m_statisticsCatcher.addProxy(myCatcher);

        ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

        ::AbrStart(m_session);
        // Now we're delivering, we wait for another segment to be downloaded.
        EXPECT_TRUE(static_cast<StatisticsCatcher *>(myCatcher.get())->waitAcquiredBytesChange(5000));
        // The byte count should keep increasing if we don't seek to a new position.
        EXPECT_EQ(static_cast<StatisticsCatcher *>(myCatcher.get())->m_hasAcquiredBytesCountBeenReset,false);// the stats are cleared at exit, so check it before...
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

/**
 * @brief TEST_P
 * Old Name : UsingDefaultSegmentDurationOnHlsShouldResultInTwoCallsToRefreshSubChannelsIfTheHighestBitRatesAreFiltered
 *
 * intent:
 *      Due to the lack of information of the Segment Duration in hls, the first call to
 *      Refresh Subchannel is done with the default segment Duration, so we expect another call
 *      to refesh sunchannel once the stimated durationm of the segment is known to know if the
 *      highest rates were eliminated just because the default duration.
 */

TEST_P(ComponentTestsOnlyForHls, DefaultSegmentDuration1) {

    if (expectAbleToPlay(GetParam().uri)) {
        // This test checks for a bitrate change ensure that we are filtering the highest one and wait until the
        // until the first change is done (Low-->next && next!=high)
        // this
        // - we will use a local file as source for it so we can guarantee the bitrate that we will get.


        struct filterChannelCallbackProxy: public CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>{
            filterChannelCallbackProxy():m_timesCalled(0){

            }
            void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
                LOG_MESSAGE("DURATION: " + porting::lexical_cast<porting::string>(chunkDurationMs));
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
            unsigned m_timesCalled;
        };

        porting::shared_ptr<CallbackProxy>
            myFilterChannel(( CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>*)new filterChannelCallbackProxy());

        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

        ::AbrStart(m_session);
        porting::sleep(5000);

        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;

        EXPECT_EQ(((filterChannelCallbackProxy*)(myFilterChannel.get()))->m_timesCalled,2U);
    }
}



/**
 * @brief TEST_P
 *
 * Old Name : UsingDefaultSegmentDurationShouldResultInSeveralCallsToRefreshSubchannel
 *
 * intent:
 *   this test check that if a host app cannot afford segment duration over 1000 ms due to bitrates
 *   of the segments, the libary retries the filterCallback until a proper subchannel is selected.
 *   It is not a ralistic values but a realistic scenario
 *
 *   the test is not making any calculus based on duration and bitrates, it only filters all subchannel
 *   until the libray call the callback with a values < 1000 for the duration of the chunk.
 *   We cannot use the doNormalCreateAndSetSource, this time the first callback (RefreshSubchannels) is going to be called
 *   several times.
 *
 */


TEST_P(ComponentTestsOnlyForHls, DefaultSegmentDuration2) {

       struct filterChannelCallbackProxy: public CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>{
        filterChannelCallbackProxy():m_subchannelSelected(0){

        }
        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
            LOG_MESSAGE("DURATION: " + porting::lexical_cast<porting::string>(chunkDurationMs));
            if (m_subchannelSelected!=0) {
                return;
            }
            for(int counter = 0; counter < noOfSubchans; ++counter) {
                if (subchannels[counter]._bitrate<1000){
                    if (chunkDurationMs>2500){
                        subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        LOG_MESSAGE("Filtering subchannel: " + porting::lexical_cast<porting::string>(subchannels[counter]._bitrate));
                    }else{
                        LOG_MESSAGE("Allowing subchannel: " +porting::lexical_cast<porting::string>(subchannels[counter]._bitrate));
                        m_subchannelSelected = 512;
                    }
                }
                else{
                    subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                    LOG_MESSAGE("Filtering subchannel: " +porting::lexical_cast<porting::string>(subchannels[counter]._bitrate));
                }
            }

       }
       unsigned int m_subchannelSelected;
    };

    porting::shared_ptr<CallbackProxy>
            myFilterChannel(( CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>*)new filterChannelCallbackProxy());

    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);


    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    // ABR_REFRESH_SUBCHANNELS
    m_refreshSubChannelsCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleRefreshSubchannels(this)));
    // ABR_START_OF_ASSET_DOWNLOAD
    m_startOfAssetCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStartOfAssetDownload(this)));
    // ABR_START_OF_CONTENT
    m_startOfContentCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new startOfContent(this)));
    // ABR_STREAMING_READY
    m_streamingReadyCatcher.addProxy(
        porting::shared_ptr<CallbackProxy>(new handleStreamingReady(this)));

    if (expectAbleToPlay(GetParam().uri)) {
        addExpectation<AtLeastOne>(//1
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
            NULL, 0, 0) // Add in the expected subchannels etc. later...
            ), usualSegmentDurationMs
            );
        // ABR_START_OF_ASSET_DOWNLOAD
        addExpectation<ExactlyOne>(//1
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfAssetDownload(Param1Check<const ABR_ASSET_INFO *, DontCheck>(),
            NULL)
            )
            );
        // ABR_START_OF_CONTENT
        addExpectation<ExactlyOne_Swappable>(//1
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStartOfData()
            ),
            3 * usualSegmentDurationMs  // use a less aggressive timeout
            );
        // ABR_REFRESH_SUBCHANNELS
        addExpectation<AnyAmount>(//1,0
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
            NULL, 0, 0) // Add in the expected subchannels etc. later...
            ), usualSegmentDurationMs  // needs same timeout as ABR_STREAMING_READY, if this callback doesn't arrive it will be the ABR_STREAMING_READY callback that needs the extra time
            );
        // ABR_STREAMING_READY
        addExpectation<ExactlyOne>(//3
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
            NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
            ), usualSegmentDurationMs
            );
    }
    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    awaitExpectations();

    ::AbrStart(m_session);

    porting::sleep(5000);

    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrDestroySession(m_session);
    m_session = NULL;

    if (expectAbleToPlay(GetParam().uri)) {
        EXPECT_EQ(((filterChannelCallbackProxy*)(myFilterChannel.get()))->m_subchannelSelected,512U);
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
TEST_P(ComponentTests, CQ1561566_msFromStartShouldbeSettedToSeekPositionAfterANewTune) {

    if (expectAbleToPlay(GetParam().uri)) {
        struct CQ1561566HandleStartOfChunkCatcher: public CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> {

            CQ1561566HandleStartOfChunkCatcher(const abr::porting::vector<unsigned long>& seekPositions):
                m_listOfStarts(seekPositions){
                    m_current = m_listOfStarts.begin();
                    m_next = m_listOfStarts.begin();
                    ++m_next;
            }
            void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo){
                if (m_next != m_listOfStarts.end() && chunkInfo != NULL && *m_next == chunkInfo->_msFromStart) {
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
        EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session,0),0);
        ::AbrStart(m_session);
        sleep(10);
        ::AbrSeek(m_session, 30000*5, ABR_POSITION_START_POINT);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0),((!isPtrFile)?148800:30000*5));

        sleep(10);
        ::AbrSeek(m_session, 1000, ABR_POSITION_START_POINT);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0), 0);
        sleep(10);
        ::AbrSeek(m_session, 60000*15, ABR_POSITION_START_POINT);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0),((!isPtrFile)?895360:60000*15) );
        sleep(10);
        ::AbrSeek(m_session, 1000, ABR_POSITION_START_POINT);
        EXPECT_EQ(::AbrGetLastSeekPosition(m_session, 0),0);
        sleep(10);

        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

/**
 * @brief TEST_P
 *
 * Old Name : CQ1193446_ConvivaInitialBufferingAmountMsTest
 *
 * Intent:
 *  this test try to conform that after the _initialBufferingAmountMs
 *  (the amount of data in milliseconds before start delivering)
 *  has been published it will not be modify if not retune has made.
 *
 *
 */
TEST_P(ComponentTests, CQ1193446_initialBufferingAmountMsShouldNotChangedAfterItHasBeenPublished) {

    if (expectAbleToPlay(GetParam().uri)) {
        static const int SEGMENT_DURATION_MS = 10000;
        struct CQ1193446_ConvivaInitialBufferingAmountMStatusCatcher: public CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*> {
            /**
            *  This mock is checking that after the _initialBufferingAmountMs has changed, it will be the same in the next call
            *  Note that after this next call the test will do a seek and cycle will start again.
            */
            void execute (ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback) {
                porting::mutex::scoped_lock l(m_lockValueChange);
                if (NULL!=feedback){
                    if (m_lastValue != feedback->_initialBufferingAmountMs){
                        LOG_MESSAGE("_initialBufferingAmountMs has changed from: "+porting::lexical_cast<porting::string>(m_lastValue)+
                            "  To : " + porting::lexical_cast<porting::string>(feedback->_initialBufferingAmountMs) );
                        m_hasChanged = true;
                        m_lastValue = feedback->_initialBufferingAmountMs;

                    }
                    if (m_hasChanged) {
                        m_notifiedTimes++;
                    }
                    if (m_notifiedTimes == 2) {
                        m_condValeChange.notify_one();
                    }
                    LOG_MESSAGE(" ----------- _initialBufferingAmountMs:  "+porting::lexical_cast<porting::string>(feedback->_initialBufferingAmountMs));
                    LOG_MESSAGE(" -----------  lastvalue:  "+porting::lexical_cast<porting::string>(m_lastValue));
                    EXPECT_EQ(feedback->_initialBufferingAmountMs,m_lastValue);
                }
            }
            bool waitForChange(int timeout) {
                porting::mutex::scoped_lock l(m_lockValueChange);
                bool changeSeen = m_hasChanged;
                while(!m_hasChanged && m_notifiedTimes < 2) {
                    if(!m_condValeChange.timed_wait(l, porting::milliseconds(timeout))){
                        return false;
                    }
                    changeSeen = true;
                }
                m_hasChanged = false;
                m_notifiedTimes = 0;
                return changeSeen;
            }
            porting::condition m_condValeChange;
            porting::mutex m_lockValueChange;
            Primitive<bool,false> m_hasChanged;
            Primitive<unsigned,0> m_lastValue;
            Primitive<unsigned,0> m_notifiedTimes;
        };

        porting::shared_ptr<CallbackProxy> myStatusCatcher((CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*>*) new CQ1193446_ConvivaInitialBufferingAmountMStatusCatcher());
        CQ1193446_ConvivaInitialBufferingAmountMStatusCatcher& catcher = *(static_cast<CQ1193446_ConvivaInitialBufferingAmountMStatusCatcher*>(myStatusCatcher.get()));
        m_statisticsCatcher.addProxy(myStatusCatcher);
        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);
        ::AbrStart(m_session);

        struct SseekAndCheckinitialBufferingAmountMs {
            SseekAndCheckinitialBufferingAmountMs(ABR_SESSION& session,CQ1193446_ConvivaInitialBufferingAmountMStatusCatcher& catcher):
                m_session(session),m_catcher(catcher){}
            void operator()(int seekPos) {
                ::AbrSeek(m_session,seekPos, ABR_POSITION_START_POINT);
                // The exact value of the position is not our goal
                // we only want to know that the seek has been done and the current position
                // is around the requested one.
                EXPECT_GT(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), (seekPos)-SEGMENT_DURATION_MS);
                EXPECT_LT(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), (seekPos)+SEGMENT_DURATION_MS);
                m_catcher.waitForChange(10000);
            }
            ABR_SESSION& m_session;
            CQ1193446_ConvivaInitialBufferingAmountMStatusCatcher& m_catcher;
        }seekAndCheckinitialBufferingAmountMs(m_session,catcher);

        seekAndCheckinitialBufferingAmountMs(60000*5);
        seekAndCheckinitialBufferingAmountMs(20000);
        seekAndCheckinitialBufferingAmountMs(60000*15);
        seekAndCheckinitialBufferingAmountMs(0);

        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}


/**
 * @brief The Checker struct
 *
 * Helper struct to handle status notification, statistics callbacks and refresh subchanel
 * It is used to activate or deactivate checks in :
 *
 *  restoredAfilteredSubchannelShouldEndUpChoosingTheLowerHighestOne
 *
 */

struct Checker {
    struct Refresh: public  CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>{
        Refresh(Checker& checker):m_checker(checker){}
        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
            m_checker.execute(session,subchannels,noOfSubchans,chunkDurationMs);
        }
        Checker& m_checker;
    };
    struct Statistics : public  CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*> {
        Statistics(Checker& checker):m_checker(checker){}
        void execute (ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback) {
            m_checker.execute(session,feedback);
        }
        Checker& m_checker;
    };
    Checker() {
        init();
    }
    void init() {
        m_refresh.reset((CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL*, const int, const unsigned long>*) new Refresh(*this));
        m_statistics.reset((CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*> *) new Statistics(*this));
    }

    void virtual execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
        porting::mutex::scoped_lock l(m_lock);
        if (m_doFilter){
            LOG_MESSAGE("Filter higher subchannel.");
           // filter 1500 subchannel
           subchannels[1]._canBeSelected = IGNORE_SUBCHANNEL;
           // filter 2000 subchannel
           subchannels[2]._canBeSelected = IGNORE_SUBCHANNEL;
           m_checkBitRate = true;
        }
    }
    void virtual execute (ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback) {
        porting::mutex::scoped_lock l(m_lock);
        if(m_checkBitRate && m_lastValue != feedback->_downloadedChunkBitrate) {
            LOG_MESSAGE("checking expected bitrate.");
            EXPECT_EQ(1000000UL, feedback->_downloadedChunkBitrate);
            m_checkBitRate = false;
            m_error = false;
        } else {
            m_lastValue = feedback->_downloadedChunkBitrate;
        }
    }
    virtual ~Checker(){}

    Primitive<bool,false> m_doFilter;
    Primitive<bool,false> m_filterIsDone;
    Primitive<bool,false> m_checkBitRate;
    porting::mutex m_lock;
    porting::shared_ptr<CallbackProxy> m_refresh;
    porting::shared_ptr<CallbackProxy> m_statistics;
    Primitive<unsigned,0> m_lastValue;
    Primitive<bool, true> m_error;

};

// The following test parses the log messages to determine the selected bitrate - if we are running in a release mode without
// logging this will not be effective.
#ifndef NDEBUG
/**
 * @brief TEST_P
 * Old Name : Conviva_RestoredFilteredSubchannel_test
 *
 * Intent.
 *  If the libray is told to restore a subchannel and then the host app filters it, then the subchannel
 *  selected has to be the the higher one of the lowers.
 *
 */
TEST_P(ComponentTests, restoredAfilteredSubchannelShouldEndUpChoosingTheLowerHighestOne) {

    if (expectAbleToPlay(GetParam().uri)) {
        if (GetParam().hasMasterIndexFile) {
            struct LogChecker;
            static LogChecker* staticLogChecker = NULL;
            struct LogChecker : public Checker {

                void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
                    porting::mutex::scoped_lock l(m_lock);
                    if (m_doFilter){
                        LOG_MESSAGE("Filter highest subchannel.");
                        // filter 2000 subchannel
                        subchannels[2]._canBeSelected = IGNORE_SUBCHANNEL;
                        m_checkBitRate = true;
                    }
                }

                void execute (ABR_SESSION session, const ABR_FEEDBACK_DETAIL* feedback) {
                    porting::mutex::scoped_lock l(m_lock);
                    if(m_checkBitRate && m_lastValue != feedback->_downloadedChunkBitrate) {
                        LOG_MESSAGE("checking expected bitrate.");
                        //
                        // we cannot check the value of the selected subchannel due to network issues.
                        // It could be timed out and a lower bitrate could be selected.
                        // EXPECT_EQ(feedback->_downloadedChunkBitrate,1500000UL);
                        //

                        EXPECT_EQ(1500000UL, m_selectedBitRate);
                        m_checkBitRate = false;
                        m_error = false;
                    } else {
                        m_lastValue = feedback->_downloadedChunkBitrate;
                    }
                }
                void checkBandWidthSelected(abr::porting::string& line) {
                    int bitrate = 0;
                    if (1 == sscanf(line.c_str(),"Choosing BR labelled %*s actual BR is %d", &bitrate)) {
                        LOG_MESSAGE("Restored value to be checked  : " + porting::lexical_cast<porting::string>(bitrate));
                        m_selectedBitRate = bitrate;
                    }
                }
                // ok, i now , i now... but for now... this is what we have... sorry.
                static void MilestoneOutPutChecker(const char *file, const int line, const int logLevel, const char *logEntry) {
                    abr::porting::string thisLine(logEntry);

                    if ( logLevel == 2 && thisLine.find("Choosing BR labelled")!=abr::porting::string::npos) {
                        if (NULL != staticLogChecker) {
                            staticLogChecker->checkBandWidthSelected(thisLine);
                        }
                    }
                    LocalStdOutLogger(file,line,logLevel,logEntry);
                }
                Primitive<unsigned,0> m_selectedBitRate;
            };
            ::AbrSetLogger(LogChecker::MilestoneOutPutChecker);
            LogChecker checker;
            staticLogChecker = &checker;

            porting::shared_ptr<CallbackProxy> myStartOfChunCatcher(static_cast<CallbackProxy *>(new StartOfChunkWaitingFor()));

            m_refreshSubChannelsCatcher.addProxy(checker.m_refresh);
            m_statisticsCatcher.addProxy(checker.m_statistics);
            m_startOfChunkCatcher.addProxy(myStartOfChunCatcher);

            ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());
            ::AbrStart(m_session);

            //wait for the first 3 segments.
            static_cast<StartOfChunkWaitingFor*>(myStartOfChunCatcher.get())->wait(60000,3);

            // change bit rate
            SessionInfo sessionInfo(BandwidthPolicyState::NORMAL_PLAYBACK,1600000);
            int outLen = sessionInfo.len();
            checker.m_doFilter = true;
            EXPECT_EQ(ABR_SERIALISE_SESSION_SUCCESS, ::AbrRestoreSession(m_session,sessionInfo,&outLen));
            // ABR_REFRESH_SUBCHANNELS
            addExpectation<ExactlyOne>(//1
                porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshSubchannels(Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                NULL, 0, 0) // Add in the expected subchannels etc. later...
                )
                );
            ::AbrTriggerSubchannelRefresh(m_session);
            //wait for the next 2 segments.
            static_cast<StartOfChunkWaitingFor*>(myStartOfChunCatcher.get())->wait(60000,3);
            ::AbrStop(m_session, ABR_STOP_MOSTLY);
            ::AbrDestroySession(m_session);
            m_session = NULL;
            EXPECT_FALSE(checker.m_error);
            staticLogChecker = NULL;
            ::AbrSetLogger(LocalStdOutLogger);
        }
    }
}


TEST_P(ComponentTests, CheckSessionRestoredNotification) {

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
            while(!m_hasBeenDone) {
               if(!m_condAcquiredBytesChange.timed_wait(l, porting::milliseconds(timeout))){
                   return false;
               }
            }
            return true;
        }
    };


    porting::shared_ptr<CallbackProxy> myCatcher(static_cast<CallbackProxy*>(new StatisticsCatcher));

    m_statisticsCatcher.addProxy(myCatcher);
    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);

    // Set sessionInfo to change subchannel
    SessionInfo sessionInfo(3,1600000);
    int outLen = sessionInfo.len();
    ::AbrRestoreSession(m_session,sessionInfo,&outLen);
    EXPECT_TRUE(static_cast<StatisticsCatcher*>(myCatcher.get())->waitAcquiredBytesChange(2000));
    ::AbrDestroySession(m_session);
    m_session = NULL;

}


#endif



// Define a callback to handle PreProcessChunk calls from ABR
int myPreProcessChunkHandler (ABR_SESSION,
                              ABR_CIRCULAR_BUFFER_ENTRY *const chunk,
                              const ABR_PREPROCESS_INFO *const preProcessInfo) {
    EXPECT_NE(f_pComponentTests, static_cast<ComponentTests*>(NULL));

    // check we have some preprocess info to use
    EXPECT_NE(static_cast<const ABR_PREPROCESS_INFO*>(NULL), preProcessInfo);

    // check the ecm polarity
    EXPECT_EQ(f_pComponentTests->GetParam().isOddPolarity, preProcessInfo->ecmPolarity == 1);

    // check the IV length
    EXPECT_EQ(16, preProcessInfo->initialisationVectorLength);

    return ABR_PREPROCESS_RESULT_SUCCESS;
}

TEST_P(ComponentTestsScrambledContent, StartStreamAndStop) {

    // add the PreProcessChunk handler (above) to the callback list (before the ABR session is created below)
    // this is done here because there is no default proxy handler defined in the callback list used to create the ABR session
    m_callbacks._network._preProcessChunk = &myPreProcessChunkHandler;

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);

    awaitExpectations();

    sleep(5);

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsScrambledContent, LiveM3u8) {

    // add the PreProcessChunk handler (above) to the callback list (before the ABR session is created below)
    // this is done here because there is no default proxy handler defined in the callback list used to create the ABR session
    m_callbacks._network._preProcessChunk = &myPreProcessChunkHandler;

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    const time_t startTime = time(0) - 20000; // simulate live starting a while ago (only affects m3u8, ptr live generation not affected)

    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 10, GetParam().uri));

    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);

    awaitExpectations();

    sleep(5);

    doNormalStopAndDestroy();
}

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
/**
 * Implement redirection support.
 */
struct UrlRedirection : UrlRewriterInterface, UrlRedirectionInterface, UrlRedirectionHeaderInterface
{
    UrlRedirection() {}
    ~UrlRedirection() {}

    virtual void addRewriteUrl(const porting::string& source, const porting::string& destination) {
        m_rewriteMap[source] = destination;
    }

    virtual porting::string getRewriteUrl(const porting::string& original) const {
        porting::string result = original;
        size_t matchLength = 0;
        porting::map<porting::string, porting::string>::const_iterator rewriteUrl = m_rewriteMap.begin();
        while(rewriteUrl != m_rewriteMap.end()) {
            if(original.size() >= rewriteUrl->first.size()) {
                const porting::string uriStem = original.substr(0, rewriteUrl->first.size());
                if(uriStem == rewriteUrl->first) {
                    const porting::string newUrl = rewriteUrl->second + original.substr(rewriteUrl->first.size());
                    if(matchLength < rewriteUrl->first.size()) {
                        matchLength = rewriteUrl->first.size();
                        result = newUrl;
                    }
                }
            }
            ++rewriteUrl;
        }
        return result;
    }
    
    virtual void addRedirectSpecificUrl(const porting::string& source, const porting::string& destination) {
        m_specificRedirectMap[source] = destination;
    }
    virtual void addRedirectStemUrl(const porting::string& source, const porting::string& destination) {
        m_stemRedirectMap[source] = destination;
    }
    
    virtual porting::string getRedirectUrl(const porting::string& original) const {
        porting::string redirect;
        porting::map<porting::string, porting::string>::const_iterator specificRedirect = m_specificRedirectMap.find(original);
        if(specificRedirect != m_specificRedirectMap.end()) {
            redirect = specificRedirect->second;
        } else {
            for(porting::map<porting::string, porting::string>::const_iterator stem = m_stemRedirectMap.begin(); stem != m_stemRedirectMap.end(); ++stem) {
                if(original.find(stem->first.c_str()) == 0) {
                    redirect = stem->second + original.substr(stem->first.size());
                    break;
                }
            }
        }
        return redirect;
    }

    virtual bool setLastDownloadLocation(const porting::string& url) {
        m_redirectionDownloadLocation = getRedirectUrl(url);
        return !m_redirectionDownloadLocation.empty();
    }

    virtual const char* getLocationHeader() const  {
        return m_redirectionDownloadLocation.c_str();
    }

private:
    porting::map<porting::string, porting::string> m_rewriteMap;
    porting::map<porting::string, porting::string> m_specificRedirectMap;
    porting::map<porting::string, porting::string> m_stemRedirectMap;

    porting::string m_redirectionDownloadLocation;
};

// A test to check that LIVE master manifest redirection works
TEST_P(ComponentTestsLiveRedirected, MasterManifestRedirected) {

    m_objectDownloadCatcher.m_proxies.clear();
    m_contentDownloadCatcher.m_proxies.clear();
    
    porting::string::size_type lastSlash = GetParam().uri.find_last_of("/")+1;
    const porting::string uriStem = GetParam().uri.substr(0, lastSlash);
    const porting::string masterPlaylist = GetParam().uri.substr(lastSlash);
    const porting::string subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(lastSlash) : "";
    const porting::string subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(lastSlash) : "";

    const porting::string redirect = "http://redirector.invalid/redirect/";
    const porting::string original = "http://redirector.invalid/original/";

    UrlRedirection redirector;

    // Downloads to http://redirector.invalid/redirect/ actually download from http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/
    redirector.addRewriteUrl(redirect, uriStem);
    
    // redirection of master playlist
    redirector.addRedirectStemUrl(original, redirect);
    
    // Ensure redirector is before actual download attempts, avoids downloads when we are going to redirect anyway (url is invalid anyway)
    porting::shared_ptr<CallbackProxy> downloadRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRedirectorProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadRedirector);
    porting::shared_ptr<CallbackProxy> downloadContentRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRedirectorProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRedirector);

    porting::shared_ptr<CallbackProxy> downloadObjectRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRewriterProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRewriter);
    porting::shared_ptr<CallbackProxy> downloadContentRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRewriterProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRewriter);

    porting::shared_ptr<CallbackProxy> customResponseHeader = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new ResponseHeaderProxy(redirector)));
    m_responseHeaderCatcher.addProxy(customResponseHeader);
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 4, GetParam().uri));

    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads(new DownloadRecorderCommon);
    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy(recordedDownloads)));
    m_objectDownloadCatcher.addProxy(downloadRecorder);
    porting::shared_ptr<CallbackProxy> downloadContentRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadContentRecorderProxy(recordedDownloads)));
    m_contentDownloadCatcher.addProxy(downloadContentRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (original + masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(15);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    awaitExpectations();

    addStopSequenceExpectations();
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;

    // master manifest fails with redirection
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(original + masterPlaylist));
    EXPECT_EQ(1, recordedDownloads->getFailureCount(original + masterPlaylist));
    // download from redirection location
    EXPECT_EQ(1, recordedDownloads->getSuccessCount(redirect + masterPlaylist));

    const char* const m3u8 = ".m3u8";
    size_t pos = GetParam().uri.find(m3u8);
    if (pos != porting::string::npos) {
        EXPECT_GT(recordedDownloads->getSuccessCount(redirect + subchannelPlaylistLow), 0);

        // no attempts to download subchannel m3u8 from original URL
        EXPECT_EQ(0, recordedDownloads->getSuccessCount(original + subchannelPlaylistLow));
        EXPECT_EQ(0, recordedDownloads->getFailureCount(original + subchannelPlaylistLow));
    } else {
        // successfully downloaded at least 1 segment
        const porting::string tsUriLowest = GetParam().tsUriLowest.substr(lastSlash);
        EXPECT_EQ(1, recordedDownloads->getSuccessCount(redirect + tsUriLowest));
    }
}

// A test to check that VOD DASH master manifest redirection works
// Use this as we don't have a live DASH asset.
TEST_P(ComponentTestsVodDashRedirected, MasterManifestRedirected) {
    m_objectDownloadCatcher.m_proxies.clear();
    m_contentDownloadCatcher.m_proxies.clear();
    
    porting::string::size_type lastSlash = GetParam().uri.find_last_of("/")+1;
    const porting::string uriStem = GetParam().uri.substr(0, lastSlash);
    const porting::string masterPlaylist = GetParam().uri.substr(lastSlash);
    const porting::string subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(lastSlash) : "";
    const porting::string subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(lastSlash) : "";

    const porting::string redirect = "http://redirector.invalid/redirect/";
    const porting::string original = "http://redirector.invalid/original/";

    UrlRedirection redirector;

    // Downloads to http://redirector.invalid/redirect/ actually download from http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/
    redirector.addRewriteUrl(redirect, uriStem);
    
    // redirection of master playlist
    redirector.addRedirectStemUrl(original, redirect);
    
    // Ensure redirector is before actual download attempts, avoids downloads when we are going to redirect anyway (url is invalid anyway)
    porting::shared_ptr<CallbackProxy> downloadRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRedirectorProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadRedirector);
    porting::shared_ptr<CallbackProxy> downloadContentRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRedirectorProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRedirector);

    porting::shared_ptr<CallbackProxy> downloadObjectRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRewriterProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRewriter);
    porting::shared_ptr<CallbackProxy> downloadContentRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRewriterProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRewriter);

    porting::shared_ptr<CallbackProxy> customResponseHeader = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new ResponseHeaderProxy(redirector)));
    m_responseHeaderCatcher.addProxy(customResponseHeader);

    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads(new DownloadRecorderCommon);
    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy(recordedDownloads)));
    m_objectDownloadCatcher.addProxy(downloadRecorder);
    porting::shared_ptr<CallbackProxy> downloadContentRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadContentRecorderProxy(recordedDownloads)));
    m_contentDownloadCatcher.addProxy(downloadContentRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (original + masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(15);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    awaitExpectations();

    addStopSequenceExpectations();
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;

    // master manifest fails with redirection
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(original + masterPlaylist));
    EXPECT_EQ(1, recordedDownloads->getFailureCount(original + masterPlaylist));
    // download from redirection location
    EXPECT_EQ(1, recordedDownloads->getSuccessCount(redirect + masterPlaylist));
}

// A test to check that m3u8 master manifest redirection handles an infinite redirection loop
TEST_P(ComponentTestsLiveRedirected, MasterManifestRedirected_InfiniteLoop) {
    
    m_objectDownloadCatcher.m_proxies.clear();
    m_contentDownloadCatcher.m_proxies.clear();

    porting::string::size_type lastSlash = GetParam().uri.find_last_of("/")+1;
    const porting::string uriStem = GetParam().uri.substr(0, lastSlash);
    const porting::string masterPlaylist = GetParam().uri.substr(lastSlash);
    const porting::string subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(lastSlash) : "";
    const porting::string subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(lastSlash) : "";

    const porting::string redirectStart = "http://redirector.invalid/0/";
    const porting::string redirectNever = "http://redirector.invalid/999/";

    UrlRedirection redirector;

    // we will never get to a url that we can rewrite
    redirector.addRewriteUrl(redirectNever, "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/");

    // redirection loop, client will loop forever or fail the download?
    redirector.addRedirectStemUrl(redirectStart, "http://redirector.invalid/1/");
    redirector.addRedirectStemUrl("http://redirector.invalid/1/", "http://redirector.invalid/2/");
    redirector.addRedirectStemUrl("http://redirector.invalid/2/", "http://redirector.invalid/3/");
    redirector.addRedirectStemUrl("http://redirector.invalid/3/", "http://redirector.invalid/4/");
    redirector.addRedirectStemUrl("http://redirector.invalid/4/", "http://redirector.invalid/5/");
    redirector.addRedirectStemUrl("http://redirector.invalid/5/", "http://redirector.invalid/6/");
    redirector.addRedirectStemUrl("http://redirector.invalid/6/", "http://redirector.invalid/7/");
    redirector.addRedirectStemUrl("http://redirector.invalid/7/", "http://redirector.invalid/8/");
    redirector.addRedirectStemUrl("http://redirector.invalid/8/", "http://redirector.invalid/9/");
    redirector.addRedirectStemUrl("http://redirector.invalid/9/", "http://redirector.invalid/10/");
    redirector.addRedirectStemUrl("http://redirector.invalid/10/", "http://redirector.invalid/11/");
    redirector.addRedirectStemUrl("http://redirector.invalid/11/", "http://redirector.invalid/12/");
    redirector.addRedirectStemUrl("http://redirector.invalid/12/", redirectStart);
    
    // Ensure redirector is before actual download attempts, avoids downloads when we are going to redirect anyway (url is invalid anyway)
    porting::shared_ptr<CallbackProxy> downloadRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRedirectorProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadRedirector);

    // Downloads to http://redirector.invalid/999/ actually download from http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/
    porting::shared_ptr<CallbackProxy> downloadObjectRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRewriterProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRewriter);
    porting::shared_ptr<CallbackProxy> downloadContentRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRewriterProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRewriter);

    // redirect to same location
    porting::shared_ptr<CallbackProxy> customResponseHeader = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new ResponseHeaderProxy(redirector)));
    m_responseHeaderCatcher.addProxy(customResponseHeader);
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 4, GetParam().uri));

    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
    m_objectDownloadCatcher.addProxy(downloadRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (redirectStart + masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(15);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    awaitExpectations();

    addStopSequenceExpectations();
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
    
    // Check Manifest downloads
    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads = static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData();
    // master manifest fails with redirection
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirectStart + masterPlaylist));
    EXPECT_GT(recordedDownloads->getFailureCount(redirectStart + masterPlaylist), 0);

    porting::string redirect1 = "http://redirector.invalid/1/";
    porting::string redirect2 = "http://redirector.invalid/2/";
    porting::string redirect12 = "http://redirector.invalid/12/";

    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirect1 + masterPlaylist));
    EXPECT_GT(recordedDownloads->getFailureCount(redirect1 + masterPlaylist), 0);

    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirect2 + masterPlaylist));
    EXPECT_GT(recordedDownloads->getFailureCount(redirect2 + masterPlaylist), 0);

    // This check shows that more than 10 redirections are not allowed.
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirect12 + masterPlaylist));
    EXPECT_EQ(0, recordedDownloads->getFailureCount(redirect12 + masterPlaylist));

}

// A test to check that VOD DASH master manifest redirection handles an infinite redirection loop
// Use this as we don't have a live DASH asset.
TEST_P(ComponentTestsVodDashRedirected, MasterManifestRedirected_InfiniteLoop_tt) {
    m_objectDownloadCatcher.m_proxies.clear();
    m_contentDownloadCatcher.m_proxies.clear();

    porting::string::size_type lastSlash = GetParam().uri.find_last_of("/")+1;
    const porting::string uriStem = GetParam().uri.substr(0, lastSlash);
    const porting::string masterPlaylist = GetParam().uri.substr(lastSlash);
    const porting::string subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(lastSlash) : "";
    const porting::string subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(lastSlash) : "";

    const porting::string redirectStart = "http://redirector.invalid/0/";
    const porting::string redirectNever = "http://redirector.invalid/999/";

    UrlRedirection redirector;

    // we will never get to a url that we can rewrite
    redirector.addRewriteUrl(redirectNever, "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/");

    // redirection loop, client will loop forever or fail the download?
    redirector.addRedirectStemUrl(redirectStart, "http://redirector.invalid/1/");
    redirector.addRedirectStemUrl("http://redirector.invalid/1/", "http://redirector.invalid/2/");
    redirector.addRedirectStemUrl("http://redirector.invalid/2/", "http://redirector.invalid/3/");
    redirector.addRedirectStemUrl("http://redirector.invalid/3/", "http://redirector.invalid/4/");
    redirector.addRedirectStemUrl("http://redirector.invalid/4/", "http://redirector.invalid/5/");
    redirector.addRedirectStemUrl("http://redirector.invalid/5/", "http://redirector.invalid/6/");
    redirector.addRedirectStemUrl("http://redirector.invalid/6/", "http://redirector.invalid/7/");
    redirector.addRedirectStemUrl("http://redirector.invalid/7/", "http://redirector.invalid/8/");
    redirector.addRedirectStemUrl("http://redirector.invalid/8/", "http://redirector.invalid/9/");
    redirector.addRedirectStemUrl("http://redirector.invalid/9/", "http://redirector.invalid/10/");
    redirector.addRedirectStemUrl("http://redirector.invalid/10/", "http://redirector.invalid/11/");
    redirector.addRedirectStemUrl("http://redirector.invalid/11/", "http://redirector.invalid/12/");
    redirector.addRedirectStemUrl("http://redirector.invalid/12/", redirectStart);
    
    // Ensure redirector is before actual download attempts, avoids downloads when we are going to redirect anyway (url is invalid anyway)
    /*0*/porting::shared_ptr<CallbackProxy> downloadRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRedirectorProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadRedirector);

    // Downloads to http://redirector.invalid/999/ actually download from http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/
    /*1*/porting::shared_ptr<CallbackProxy> downloadObjectRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRewriterProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRewriter);
    porting::shared_ptr<CallbackProxy> downloadContentRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRewriterProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRewriter);

    // redirect to same location
    porting::shared_ptr<CallbackProxy> customResponseHeader = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new ResponseHeaderProxy(redirector)));
    m_responseHeaderCatcher.addProxy(customResponseHeader);

    /*4*/porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
    m_objectDownloadCatcher.addProxy(downloadRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (redirectStart + masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(15);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    awaitExpectations();

    addStopSequenceExpectations();
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
    
    // Check Manifest downloads
    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads = static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData();
    // master manifest fails with redirection
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirectStart + masterPlaylist));
    EXPECT_GT(recordedDownloads->getFailureCount(redirectStart + masterPlaylist), 0);

    porting::string redirect1 = "http://redirector.invalid/1/";
    porting::string redirect2 = "http://redirector.invalid/2/";
    porting::string redirect12 = "http://redirector.invalid/12/";

    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirect1 + masterPlaylist));
    EXPECT_GT(recordedDownloads->getFailureCount(redirect1 + masterPlaylist), 0);

    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirect2 + masterPlaylist));
    EXPECT_GT(recordedDownloads->getFailureCount(redirect2 + masterPlaylist), 0);

    // This check shows that more than 10 redirections are not allowed.
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirect12 + masterPlaylist));
    EXPECT_EQ(0, recordedDownloads->getFailureCount(redirect12 + masterPlaylist));
}

// A test to check that m3u8 subchannel manifest redirection works
TEST_P(ComponentTestsLiveRedirectedM3u8, SubchannelManifestRedirected) {

    m_objectDownloadCatcher.m_proxies.clear();
    m_contentDownloadCatcher.m_proxies.clear();
    
    porting::string::size_type lastSlash = GetParam().uri.find_last_of("/")+1;
    const porting::string uriStem = GetParam().uri.substr(0, lastSlash);
    const porting::string masterPlaylist = GetParam().uri.substr(lastSlash);
    const porting::string subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(lastSlash) : "";
    const porting::string subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(lastSlash) : "";

    const porting::string original = "http://redirector.invalid/original/"; // actual downloads
    const porting::string redirect = "http://redirector.invalid/redirect/"; // subchannel
    const porting::string redirect2 = "http://redirector.invalid/redirect2/"; // subchannel after switching bitrates

    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    UrlRedirection redirector;

    // Downloads to http://redirector.invalid/original/ actually download from http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/
    redirector.addRewriteUrl(original, uriStem);
    redirector.addRewriteUrl(redirect, uriStem);
    redirector.addRewriteUrl(redirect2, uriStem);
    
    // redirection of subchannel playlist
    redirector.addRedirectSpecificUrl(original + subchannelPlaylistLow, redirect + subchannelPlaylistLow); // http://redirector.invalid/original/1000.m3u8, http://redirector.invalid/redirect/1000.m3u8 
    
    // Ensure redirector is before actual download attempts, avoids downloads when we are going to redirect anyway (url is invalid anyway)
    porting::shared_ptr<CallbackProxy> downloadRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRedirectorProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadRedirector);

    porting::shared_ptr<CallbackProxy> downloadObjectRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRewriterProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRewriter);
    porting::shared_ptr<CallbackProxy> downloadContentRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRewriterProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRewriter);

    porting::shared_ptr<CallbackProxy> customResponseHeader = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new ResponseHeaderProxy(redirector)));
    m_responseHeaderCatcher.addProxy(customResponseHeader);
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 4, GetParam().uri));

    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads(new DownloadRecorderCommon);
    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy(recordedDownloads)));
    m_objectDownloadCatcher.addProxy(downloadRecorder);
    porting::shared_ptr<CallbackProxy> downloadContentRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadContentRecorderProxy(recordedDownloads)));
    m_contentDownloadCatcher.addProxy(downloadContentRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (original + masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(5);

    static_cast<filterChannelCallbackProxy*>(myFilterChannel.get())->changeFilterMode(filterChannelCallbackProxy::FILTER_HIGHEST_ONLY);
    ::AbrTriggerSubchannelRefresh(m_session);

    // Check Manifest downloads
    // master manifest succeeds
    EXPECT_EQ(1, recordedDownloads->getSuccessCount(original + masterPlaylist));
    EXPECT_EQ(0, recordedDownloads->getFailureCount(original + masterPlaylist));
    // subchannel fails with redirection
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(original + subchannelPlaylistLow));
    EXPECT_EQ(1, recordedDownloads->getFailureCount(original + subchannelPlaylistLow));

    redirector.addRedirectSpecificUrl(original + subchannelPlaylistLow, redirect2 + subchannelPlaylistLow); // http://redirector.invalid/original/1000.m3u8, http://redirector.invalid/redirect2/1000.m3u8 

    sleep(10);

    // downloads from first redirection location
    int redirect1_count = recordedDownloads->getSuccessCount(redirect + subchannelPlaylistLow);
    EXPECT_GT(redirect1_count, 0);

    static_cast<filterChannelCallbackProxy*>(myFilterChannel.get())->changeFilterMode(filterChannelCallbackProxy::FILTER_LOWEST_ONLY);
    ::AbrTriggerSubchannelRefresh(m_session);

    sleep(20);

    // check that the uri was set correctly in the stream statistics
    char const *statsUri = static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_uri.c_str();
    porting::vector<porting::string>::const_iterator mediaPlayList;
    bool uri_matches_statistics = false;
    for (mediaPlayList = GetParam().mediaPlaylists.begin(); mediaPlayList != GetParam().mediaPlaylists.end(); ++mediaPlayList) {
        porting::string uri = redirect2 + *mediaPlayList;
        if (strcmp(uri.c_str(), statsUri) == 0) {
            uri_matches_statistics = true;
            break;
        }
    }
    EXPECT_TRUE(uri_matches_statistics);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    awaitExpectations();

    addStopSequenceExpectations();
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
    
    // Check Manifest downloads
    // master manifest succeeds
    EXPECT_EQ(1, recordedDownloads->getSuccessCount(original + masterPlaylist));
    EXPECT_EQ(0, recordedDownloads->getFailureCount(original + masterPlaylist));
    // subchannel fails with redirection
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(original + subchannelPlaylistLow));
    EXPECT_EQ(2, recordedDownloads->getFailureCount(original + subchannelPlaylistLow));
    // no more downloads from original redirection location
    EXPECT_EQ(redirect1_count, recordedDownloads->getSuccessCount(redirect + subchannelPlaylistLow));
    // download from second redirection location
    EXPECT_GT(recordedDownloads->getSuccessCount(redirect2 + subchannelPlaylistLow), 0);

    // Iterate the downloads vector
    bool checkFirstLowBitrate = true;   // check the first sefment of the first set of low bitrates
    bool checkSecondLowBitrate = false; // check the first  sefment of the second set of low bitrates
    for(DetailsVector::const_iterator it = recordedDownloads->getDetailsVector().begin();
        it != recordedDownloads->getDetailsVector().end(); ++it) {

        // check that the first segment is downloaded from redirect/1000
        if (checkFirstLowBitrate &&
            it->first.find("1000") != porting::string::npos &&
            it->first.find(".ts") != porting::string::npos &&
            it->second == DOWNLOADED) {

            EXPECT_TRUE(it->first.find((redirect + "1000").c_str()) != porting::string::npos);
            checkFirstLowBitrate = false;  // don't check it again

        } else if (it->first.find("2000") != porting::string::npos &&
                   it->first.find(".ts") != porting::string::npos) {

            checkSecondLowBitrate = true;  // now we can check the second set of low bitrates

        } else if (checkSecondLowBitrate &&
                   it->first.find("1000") != porting::string::npos &&
                   it->first.find(".ts") != porting::string::npos &&
                   it->second == DOWNLOADED) {

            EXPECT_TRUE(it->first.find((redirect2 + "1000").c_str()) != porting::string::npos);
            checkSecondLowBitrate = false;  // don't check it again
        }
    }
}

// A test to check that redirection of a single TS works
TEST_P(ComponentTestsLiveRedirected, SingleTSRedirected) {

    m_objectDownloadCatcher.m_proxies.clear();
    m_contentDownloadCatcher.m_proxies.clear();

    porting::string::size_type lastSlash = GetParam().uri.find_last_of("/")+1;
    const porting::string uriStem = GetParam().uri.substr(0, lastSlash);
    const porting::string masterPlaylist = GetParam().uri.substr(lastSlash);
    const porting::string subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(lastSlash) : "";
    const porting::string subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(lastSlash) : "";
    const porting::string tsUriLowest = GetParam().tsUriLowest.substr(lastSlash);

    const porting::string main = "http://redirector.invalid/main/"; // actual downloads
    const porting::string redirect = "http://redirector.invalid/redirect/"; // ts

    UrlRedirection redirector;

    // Downloads to http://redirector.invalid/main/ actually download from http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/
    redirector.addRewriteUrl(main, uriStem);
    redirector.addRewriteUrl(redirect, uriStem);
    
    // redirection of subchannel playlist
    redirector.addRedirectSpecificUrl(main + tsUriLowest, redirect + tsUriLowest);
    
    // Ensure redirector is before actual download attempts, avoids downloads when we are going to redirect anyway (url is invalid anyway)
    porting::shared_ptr<CallbackProxy> downloadObjectRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRedirectorProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRedirector);
    porting::shared_ptr<CallbackProxy> downloadRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRedirectorProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadRedirector);

    porting::shared_ptr<CallbackProxy> downloadObjectRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRewriterProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRewriter);
    porting::shared_ptr<CallbackProxy> downloadContentRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRewriterProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRewriter);

    porting::shared_ptr<CallbackProxy> customResponseHeader = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new ResponseHeaderProxy(redirector)));
    m_responseHeaderCatcher.addProxy(customResponseHeader);
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 4, GetParam().uri));

    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads(new DownloadRecorderCommon);
    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy(recordedDownloads)));
    m_objectDownloadCatcher.addProxy(downloadRecorder);
    porting::shared_ptr<CallbackProxy> downloadContentRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadContentRecorderProxy(recordedDownloads)));
    m_contentDownloadCatcher.addProxy(downloadContentRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (main + masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(15);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    awaitExpectations();

    addStopSequenceExpectations();
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
    
    // master manifest succeeds
    EXPECT_EQ(1, recordedDownloads->getSuccessCount(main + masterPlaylist));
    EXPECT_EQ(0, recordedDownloads->getFailureCount(main + masterPlaylist));

    // check ts download?
    EXPECT_EQ(1, recordedDownloads->getFailureCount(main + tsUriLowest));
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(main + tsUriLowest));
    EXPECT_EQ(0, recordedDownloads->getFailureCount(redirect + tsUriLowest));
    EXPECT_EQ(1, recordedDownloads->getSuccessCount(redirect + tsUriLowest));
}

// A test to check that TS redirection handles an infinite redirection loop
TEST_P(ComponentTestsLiveRedirected, TSRedirected_InfiniteLoop) {

    m_objectDownloadCatcher.m_proxies.clear();
    m_contentDownloadCatcher.m_proxies.clear();

    porting::string::size_type lastSlash = GetParam().uri.find_last_of("/")+1;
    const porting::string uriStem = GetParam().uri.substr(0, lastSlash);
    const porting::string masterPlaylist = GetParam().uri.substr(lastSlash);
    const porting::string subchannelPlaylistLow = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriLowest.substr(lastSlash) : "";
    const porting::string subchannelPlaylistHigh = (GetParam().hasSeparateSubchannelManifests) ? GetParam().subchannelUriHighest.substr(lastSlash) : "";
    const porting::string tsUriLowest = GetParam().tsUriLowest.substr(lastSlash);

    const porting::string main = "http://redirector.invalid/main/"; // actual downloads
    const porting::string redirect = "http://redirector.invalid/redirect/"; // ts

    UrlRedirection redirector;

    // Downloads to http://redirector.invalid/main/ actually download from http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/
    redirector.addRewriteUrl(main, uriStem);
    redirector.addRewriteUrl(redirect, uriStem);

    const porting::string mainTs = main + tsUriLowest;
    const porting::string mainTs1 = main + "1/" + tsUriLowest;
    const porting::string mainTs2 = main + "2/" + tsUriLowest;
    const porting::string mainTs3 = main + "3/" + tsUriLowest;
    const porting::string mainTs4 = main + "4/" + tsUriLowest;
    const porting::string mainTs5 = main + "5/" + tsUriLowest;
    const porting::string mainTs6 = main + "6/" + tsUriLowest;
    const porting::string mainTs7 = main + "7/" + tsUriLowest;
    const porting::string mainTs8 = main + "8/" + tsUriLowest;
    const porting::string mainTs9 = main + "9/" + tsUriLowest;
    const porting::string mainTs10 = main + "10/" + tsUriLowest;
    const porting::string mainTs11 = main + "11/" + tsUriLowest;
    const porting::string redirectTs = redirect + tsUriLowest;


    // redirection of subchannel playlist
    redirector.addRedirectSpecificUrl(mainTs, mainTs1);
    redirector.addRedirectSpecificUrl(mainTs1, mainTs2);
    redirector.addRedirectSpecificUrl(mainTs2, mainTs3);
    redirector.addRedirectSpecificUrl(mainTs3, mainTs4);
    redirector.addRedirectSpecificUrl(mainTs4, mainTs5);
    redirector.addRedirectSpecificUrl(mainTs5, mainTs6);
    redirector.addRedirectSpecificUrl(mainTs6, mainTs7);
    redirector.addRedirectSpecificUrl(mainTs7, mainTs8);
    redirector.addRedirectSpecificUrl(mainTs8, mainTs9);
    redirector.addRedirectSpecificUrl(mainTs9, mainTs10);
    redirector.addRedirectSpecificUrl(mainTs10, mainTs11);
    redirector.addRedirectSpecificUrl(mainTs11, redirectTs);
    
    // Ensure redirector is before actual download attempts, avoids downloads when we are going to redirect anyway (url is invalid anyway)
    porting::shared_ptr<CallbackProxy> downloadObjectRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRedirectorProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRedirector);
    porting::shared_ptr<CallbackProxy> downloadRedirector = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRedirectorProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadRedirector);

    porting::shared_ptr<CallbackProxy> downloadObjectRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadObjectRewriterProxy(redirector)));
    m_objectDownloadCatcher.addProxy(downloadObjectRewriter);
    porting::shared_ptr<CallbackProxy> downloadContentRewriter = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRewriterProxy(redirector)));
    m_contentDownloadCatcher.addProxy(downloadContentRewriter);

    porting::shared_ptr<CallbackProxy> customResponseHeader = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new ResponseHeaderProxy(redirector)));
    m_responseHeaderCatcher.addProxy(customResponseHeader);
    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 4, GetParam().uri));

    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads(new DownloadRecorderCommon);
    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy(recordedDownloads)));
    m_objectDownloadCatcher.addProxy(downloadRecorder);
    porting::shared_ptr<CallbackProxy> downloadContentRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadContentRecorderProxy(recordedDownloads)));
    m_contentDownloadCatcher.addProxy(downloadContentRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, (main + masterPlaylist).c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(15);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    awaitExpectations();

    addStopSequenceExpectations();
    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
    
    // Check Manifest downloads
    // master manifest succeeds
    EXPECT_EQ(1, recordedDownloads->getSuccessCount(main + masterPlaylist));
    EXPECT_EQ(0, recordedDownloads->getFailureCount(main + masterPlaylist));

    const char* const m3u8 = ".m3u8";
    size_t pos = GetParam().uri.find(m3u8);
    if (pos != porting::string::npos) {
        // subchannel succeeds
        EXPECT_GT(recordedDownloads->getSuccessCount(main + subchannelPlaylistLow), 0);
        EXPECT_EQ(0, recordedDownloads->getFailureCount(main + subchannelPlaylistLow));
    }

    // check ts download?
    EXPECT_EQ(1, recordedDownloads->getFailureCount(mainTs));
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(mainTs));

    EXPECT_EQ(1, recordedDownloads->getFailureCount(mainTs1));
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(mainTs1));

    EXPECT_EQ(1, recordedDownloads->getFailureCount(mainTs2));
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(mainTs2));

    EXPECT_EQ(0, recordedDownloads->getFailureCount(redirectTs));
    EXPECT_EQ(0, recordedDownloads->getSuccessCount(redirectTs));
}
#endif

// A test to check that m3u8 manifest gets reloaded and callbacks are raised while ABR is paused. 
// CQ1816397 and CQ1582122
TEST_P(ComponentTestsLiveContent, ManifestReloadsWhilePaused) {

    if (expectAbleToPlay(GetParam().uri)) {
        struct ReviewBufferExpiringCallbackProxy : public CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO*> {
            bool m_CallbackIsCalled;
            ReviewBufferExpiringCallbackProxy() : m_CallbackIsCalled(false) {}

            void execute(ABR_SESSION session, const ABR_ASSET_INFO* assetInfo) {
                m_CallbackIsCalled = true;
            }
        }; 

        bool isPtrFile = GetParam().uri.find(".ptr") != porting::string::npos;

        // Add StartOfChunkWaitingFor callback to wait for the review buffer to expire
        porting::shared_ptr<CallbackProxy> waitingCatcher(static_cast<CallbackProxy *>(new StartOfChunkWaitingFor()));
        m_startOfChunkCatcher.addProxy(waitingCatcher);

        // set up manifest vod-to-live conversion
        m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 10, GetParam().uri));

        porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
        m_objectDownloadCatcher.addProxy(downloadRecorder);

        porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        porting::shared_ptr<CallbackProxy> ReviewBufferExpiring(static_cast<CallbackProxy *>(new ReviewBufferExpiringCallbackProxy()));
        m_reviewBufferExpiringCatcher.addProxy(ReviewBufferExpiring);

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

        addDeliveryChangeCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
        ::AbrStart(m_session);
        awaitExpectations();

        sleep(5);

        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED);
        ::AbrPause(m_session);
        awaitExpectations();

        sleep(3); // give ABR a chance to properly pause before checking how many reloads we had

        int reloadsWhenPaused = static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData()->getSuccessCount(GetParam().subchannelUriLowest);

        // Wait for the review buffer to expire (time and segments are random as it is Live)
        static_cast<StartOfChunkWaitingFor*>(waitingCatcher.get())->wait(90000,5);

        // Manifest was reloaded while ABR was paused
        if (!isPtrFile) {
            EXPECT_GT(static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData()->getSuccessCount(GetParam().subchannelUriLowest), reloadsWhenPaused);
        } else {
            EXPECT_EQ(1, static_cast<DownloadRecorderProxy*>(downloadRecorder.get())->getCommonData()->getSuccessCount(GetParam().uri));
        }

        EXPECT_TRUE(static_cast<ReviewBufferExpiringCallbackProxy*>(ReviewBufferExpiring.get())->m_CallbackIsCalled);

        addStopSequenceCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_NOT_DELIVERING);
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        awaitExpectations();

        addStopSequenceExpectations();
        ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
        awaitExpectations();

        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

// A test to check that position from ABR_POSITION_END_POINT is reported correctly while ABR is paused. CQ1820457.
TEST_P(ComponentTestsLiveM3u8, PositionFromEndReportedCorrectlyWhilePaused) {
    if (expectAbleToPlay(GetParam().uri)) {

        // set up manifest vod-to-live conversion
        m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 10, GetParam().uri));

        porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
        m_objectDownloadCatcher.addProxy(downloadRecorder);

        porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

        addDeliveryChangeCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
        ::AbrStart(m_session);
        awaitExpectations();

        sleep(5);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT), 0);

        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED);

        ::AbrPause(m_session);
        awaitExpectations();

        sleep(10);

        int positionBeforeSleep = ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT);
        sleep(10); // wait enough to make sure that the manifest has been reloaded
        int positionAfterSleep = positionBeforeSleep - 2500; // the end position moved by at least one segment's length (some segments are short!)
        EXPECT_LE(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT), positionAfterSleep);

        positionBeforeSleep = ::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT);
        sleep(10);
        positionAfterSleep = positionBeforeSleep - 2500;
        EXPECT_LE(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT), positionAfterSleep);

        sleep(10);
        positionAfterSleep = positionBeforeSleep - 2500;
        EXPECT_LE(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT), positionAfterSleep);

        sleep(10);
        positionAfterSleep = positionBeforeSleep - 2500;
        EXPECT_LE(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT), positionAfterSleep);

        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING);
        ::AbrResume(m_session);
        awaitExpectations();

        doNormalStopAndDestroy();
    }
}

TEST_P(ComponentTestsLiveContent, PositionFromStartReportedCorrectlyWhilePaused) {

    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(time(0), 10, GetParam().uri));

    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
    m_objectDownloadCatcher.addProxy(downloadRecorder);

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
    EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(5);

    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED);

    ::AbrPause(m_session);
    awaitExpectations();

    sleep(4);

    int positionBeforeSleep = ::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT);
    sleep(4); // Wait 4 seconds each time, so there will be a mix of the same manifest and a new manifest being used.
    EXPECT_EQ(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), positionBeforeSleep);

    sleep(4);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), positionBeforeSleep);

    sleep(4);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), positionBeforeSleep);
    
    sleep(4);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), positionBeforeSleep);

    sleep(4);
    EXPECT_EQ(::AbrGetCurrentPosition(m_session, ABR_POSITION_START_POINT), positionBeforeSleep);

    //  I would make this test longer, but HLS position reporting from start will be partially estimated
    //  after the start position falls off the review buffer which happens after about 28 seconds (approximately 5 segment durations for the HLS asset).

    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrResume(m_session);
    awaitExpectations();

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsScrambledContent, LiveM3u8DuplicateKey) {

    // add the PreProcessChunk handler (above) to the callback list (before the ABR session is created below)
    // this is done here because there is no default proxy handler defined in the callback list used to create the ABR session
    m_callbacks._network._preProcessChunk = &myPreProcessChunkHandler;

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    const time_t startTime = time(0) - 20000; // simulate live starting a while ago (only affects m3u8, ptr live generation not affected)

    // set up manifest vod-to-live conversion
    m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 10, GetParam().uri));
    // SSP can create m3u8 files with multiple key tags for the same URL (only the last key tag should be used) CQ1187532
    m_objectDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new M3U8DuplicateKeyProxy())));

    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);

    awaitExpectations();

    sleep(5);

    doNormalStopAndDestroy();
}

#ifndef STUPID_WINDOWS_TYPES_ONLY_IM_AFRAID
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING

void ComponentTests::doStandardMSSSStartup() {
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Add a handler for "decryption"
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;

    // Set up a playready "licence ok" response
    changeStatus(VGC_DRM_PLAYREADY_STATUS_FLAGS_OK, false);

    ASSERT_NO_FATAL_FAILURE(doPESDeliveryCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    // Add a No Connection Status checker
    porting::shared_ptr<CallbackProxy> statusCatcher(new StatusCatcher(ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION));
    m_statusCatcher.addProxy(statusCatcher);

    // Add a renderData checker
    m_renderDataCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleRenderData(this)));
    
    // Add a renderData expectation
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_PLAY)
        ), 2000
    );

    ::AbrStart(m_session);

   // It can take a while to start a smooth streaming session as we have to buffer a couple of seconds of data...
    awaitExpectations();
    //
    // if No Connection notification is received, stop the test
    ASSERT_FALSE(static_cast<StatusCatcher*>(statusCatcher.get())->m_statusReceived);

 }


TEST_P(ComponentTestsMSSSContent, TrickSpeedTest) {

    // Test that we reach end of content at the right time while playing at trick speed.
    {
        SCOPED_TRACE("TrickSpeedTest");
        doStandardMSSSStartup();
        if (HasFatalFailure() || HasNonfatalFailure()) {
            ::AbrDestroySession(m_session);
            m_session = NULL;
            return; 
        }
    }

    int trickSpeeds[] = {-30000, -12000, -6000, -2000, 2000, 6000, 12000, 30000};

    m_endOfContentCatcher.addProxy(
            porting::shared_ptr<CallbackProxy>(new handleEndOfContent(this)));

    addExpectation<ExactlyOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_STOP)
                )
            );
    for (int i = 0; i < 8; i++) {
        int speed = trickSpeeds[i];
        unsigned long absSpeed = std::abs(speed);
        SCOPED_TRACE(testing::Message() << "TrickSpeedTest speed " << speed);

        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);
        ::AbrStop(m_session, ABR_STOP_DELIVERY);
        awaitExpectations();

#ifdef ABR_USE_DECODER_CLOCK
        // Clear out the list of PTS values held in the decoder clock
        static_cast<StreamPcrDrivenPts*>(clockProvider)->resetClock();
#endif

        // Seek to what should be 5 seconds from the end of the asset, at the trick speed
        if (speed < 1) {
            ::AbrSeek(m_session, -1 * speed * 5, ABR_POSITION_START_POINT);
        } else {
            ::AbrSeek(m_session, -1 * speed * 5, ABR_POSITION_END_POINT);
        }

        EXPECT_EQ(::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, speed), ABR_SET_TRICK_SPEED_OK);

        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
        // Add a renderData expectation - at 4 fps we would expect to get to the end of the file from 5 seconds out in 20 callbacks
        // x2 is lower than the nominally supported speed so slacked off the expectations for that one
        if (absSpeed == 2000) {
            addExpectation<Range<12,21> >(
                    porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                        new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_STEP)
                        )
                    );
        } else {
            addExpectation<Range<15,21> >(
                    porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                        new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_STEP)
                        )
                    );
        }
        addExpectation<ExactlyOne>(
                porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                    new CallbackChecker::ReceivedHandleEndOfContent()
                    )
                );
        addExpectation<ExactlyOne>(
                porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                    new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_STOP)
                    )
                );
 
        ::AbrStart(m_session);
        // This will check that we don't do our trick speed slower than we expect
        awaitExpectations();

        // Break out of the loop if we've had a failure, since we won't be able to recover it.
        if (HasFatalFailure() || HasNonfatalFailure()) {
            break;
        }
    }    
    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsMSSSContent, StartStreamABitAndStop) {

    {
        SCOPED_TRACE("StartStreamABitAndStop");
        doStandardMSSSStartup();
        if (HasFatalFailure() || HasNonfatalFailure()) {
            ::AbrDestroySession(m_session);
            m_session = NULL;
            return;
        }
    }
    sleep(5);

    doMSSSNormalStopAndDestroy();
}

TEST_P(ComponentTestsMSSSContent, CurrentBitrateReportedCorectly) {

    struct GetSubchannelsProxy : public CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long> {
        porting::vector<unsigned long> m_expectedBitrates;

        GetSubchannelsProxy() {}

        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
            for(int counter = 0; counter < noOfSubchans; ++counter) {
                m_expectedBitrates.push_back(subchannels[counter]._bitrate);
            }
        }

        porting::vector<unsigned long>* getExpectedBitrates() {
            return &m_expectedBitrates;
        }
    };

    porting::shared_ptr<CallbackProxy> getSubchannelsProxy(new GetSubchannelsProxy());
    m_refreshSubChannelsCatcher.addProxy(getSubchannelsProxy);

    {
        SCOPED_TRACE("CurrentBitrateReportedCorectly");
        doStandardMSSSStartup();
        if (HasFatalFailure() || HasNonfatalFailure()) {
            ::AbrDestroySession(m_session);
            m_session = NULL;
            return;
        }
    }

    // Catcher to check statistics values
    porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
    m_statisticsCatcher.addProxy(statisticsCatcher);

    sleep(5);

    // In 5 seconds we should have received at least 4 statistics updates.
    EXPECT_GE(static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_feedbackCounter, 4);

    // And now let's check that all the bitrates that were seen in the stats exist in these specific manifests.
    porting::vector<unsigned long> downloadedChunkBitrates = static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_downloadedChunkBitrates;
    bool allBitratesWereExpected = true;
    bool thisBitrateFound = false;

    porting::vector<unsigned long>* expectedBitrates = static_cast<GetSubchannelsProxy *>(getSubchannelsProxy.get())->getExpectedBitrates();

    for (size_t i = 0; (i < downloadedChunkBitrates.size()) && allBitratesWereExpected; i++) {
        thisBitrateFound = false;
        for (size_t j = 0; (j < expectedBitrates->size() ) && !thisBitrateFound; j++) {
            if (downloadedChunkBitrates.at(i) == expectedBitrates->at(j)) {
                thisBitrateFound = true;
            }
        }
        allBitratesWereExpected = thisBitrateFound;
    }

    EXPECT_TRUE(allBitratesWereExpected);

    doMSSSNormalStopAndDestroy();
}

#ifdef MS_SMOOTH_STREAMING_ABR_TEST_CODE_ONLY
extern "C"
{
    // can't use include pkSockets.h in this file because it would 
    // try to include other header files with incorrect paths
    // so make making the required extern declaration instead
    extern void SSPKSimulateNetworkLoss(int state);

    void doSimulateNetworkLoss(int state) {
        SSPKSimulateNetworkLoss(state);
    }
}

TEST_P(ComponentTestsMSSSContent, ResumePlaybackAfterNetworkLoss) {

    {
        SCOPED_TRACE("ResumePlaybackAfterNetworkLoss");
        doStandardMSSSStartup();
        if (HasFatalFailure() || HasNonfatalFailure()) {
            ::AbrDestroySession(m_session);
            m_session = NULL;
            return;
        }
    }

    sleep(5);

    // before we "unplug" the network cable, add a checker for the No Connection notification
    porting::shared_ptr<CallbackProxy> myStatusCatcher(new StatusCatcher(ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION));
    m_statusCatcher.addProxy(myStatusCatcher);

    LOG_MESSAGE("unplugging the network cable");

    // now simulate the network going down
    doSimulateNetworkLoss(1);

    /* The SSPK tries to reconnect once after the first socket timeout so the
       ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION status notification won't happen until
       there have been two timeouts of the network socket */

    // sleep long enough to trigger two 5 second socket timeouts but also expect a renderData STOP to occur due to a buffer underrun
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
        new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_STOP)
        ), 12000
    );
    sleep(12);

    // check that the ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION status notification has occurred
    ASSERT_TRUE(static_cast<StatusCatcher*>(myStatusCatcher.get())->m_statusReceived);

    // then sleep some more and check that no extra ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION status notifications occur */
    sleep(10);
    ASSERT_EQ(1, static_cast<StatusCatcher*>(myStatusCatcher.get())->m_statusReceivedCount);

    LOG_MESSAGE("replugging the network cable");

    // simulate the network coming back up
    doSimulateNetworkLoss(0);

    // we should now expect to get a streamingReady, deliveryModeChange and finally a RenderData PLAY callback to occur
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
        new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_PLAY)
        ), 5000
    );
    awaitExpectations();

    doMSSSNormalStopAndDestroy();
}
#endif

TEST_P(ComponentTestsMSSSLiveContent, StartLiveStreamABitAndStop) {
    {
        SCOPED_TRACE("StartLiveStreamABitAndStop");
        doStandardMSSSStartup();
        if (HasFatalFailure() || HasNonfatalFailure()) {
            ::AbrDestroySession(m_session);
            m_session = NULL;
            return;
        }
    }
    
    // Expect to be behind the live point when we get the renderData callback and still be there after 5 seconds
    // The distance behind live is governed by the default SSPK values for sslivebackoffsec and ssliveplaybackoffsetsec
    // and the firstBurstDelay constant set during construction of the AbrBridgeSmoothStream.
    // The current position should not fall outside this time range behind live.

    const int max_backoff_time = ((CDEFAULTSSLIVEBACKOFFSECONDS) + (CDEFAULTLIVEPLAYBACKOFFSETSECONDS) + (FIRSTBURSTDELAYSECONDS)) * 1000;

    EXPECT_LT(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT),0);
    EXPECT_GE(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT), max_backoff_time);

    sleep(5);

    EXPECT_LT(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT),0);
    EXPECT_GE(::AbrGetCurrentPosition(m_session, ABR_POSITION_END_POINT), max_backoff_time);

    doMSSSNormalStopAndDestroy();
}
#endif
#endif

// Checks the validity of the ABR_DOWNLOAD_PROGRESS structure
struct CheckValidDownloadProgress {
    const bool m_checkAcquiredTime;
    CheckValidDownloadProgress() : m_checkAcquiredTime(f_protocolType == ABR_PROTOCOL_TYPE_NDS)
    {}

    bool operator()(ABR_DOWNLOAD_PROGRESS* const expected, ABR_DOWNLOAD_PROGRESS* const actual) {
        bool valid = false;
        SCOPED_TRACE("CheckValidDownloadProgress");
        // Needs to be non-null
        EXPECT_NE(actual, static_cast<ABR_DOWNLOAD_PROGRESS*>(NULL));
        if(actual != 0) {
            EXPECT_NE(actual->_totalObjectsCount, 0u); // needs some segments
            EXPECT_GE(actual->_totalObjectsCount, actual->_acquiredObjectsCount); // acquired can't be bigger than total
            valid = (actual->_totalObjectsCount != 0 &&
                    actual->_totalObjectsCount >= actual->_acquiredObjectsCount);

            // smooth streaming has a different idea of what is valid and starts these values at 0, instead of one segment length
            if(m_checkAcquiredTime) {
                EXPECT_NE(actual->_acquiredDurationMs, 0u); // duration must be more than 0
                EXPECT_NE(actual->_acquisitionRate, 0u); // acquiring at non-zero rate
                // could also check for total changing or acquired values going backwards?

                valid = (valid &&
                    actual->_acquiredDurationMs > 0 &&
                    actual->_acquisitionRate > 0);
            }
        }
        return valid;
    }
};

TEST_P(ComponentTestsDownload, DownloadContent) {

    porting::shared_ptr<CallbackProxy> myStatusCatcher(new StatusCatcher(ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION));
    m_statusCatcher.addProxy(myStatusCatcher);

    #ifndef WIN32
    f_createdDirectories.clear(); // just in case
    #endif
    f_persistFullManifestCounter = 0;
    f_segmentUrl = "";

    if (GetParam().config._protocolType == ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING) {
        f_protocolType = ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING;
    } else {
        f_protocolType = ABR_PROTOCOL_TYPE_NDS;
    }

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));  // will be deleted when m_refreshSubChannelsCatcher cleans up
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

    addSetSourceCheckers();
    addDownloadCheckers();
    addDeliveryChangeCheckers();

    static_cast<filterChannelCallbackProxy*>(myFilterChannel.get())->changeFilterMode(filterChannelCallbackProxy::FILTER_HIGHEST_ONLY);

    if (f_protocolType == ABR_PROTOCOL_TYPE_NDS) {
        addSetSourceExpectationsForNDSDownload();
    } else {
        addSetSourceExpectationsForSSDownload();
    }

    EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

    awaitExpectations();

    // if No Connection notification is received, stop the test
    if(static_cast<StatusCatcher*>(myStatusCatcher.get())->m_statusReceived) {
        ::AbrDestroySession(m_session);
        m_session = NULL;
        FAIL_NO_RETURN() << "No Connection Status Received. Test will be terminated.";
        return;
    }

    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, 3000);

    // Minimum download expectations
    for (int i = 0; i < 10; i++) {
        addExpectation<ExactlyOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedPersistFullSegment(
                    Param5Check<const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, ABR_DOWNLOAD_PROGRESS *,
                    CheckNotEqual, CheckNonZero, CheckNonZero, CheckNonZero, CheckValidDownloadProgress>(),
                    NULL, 0, NULL, NULL, NULL
                )
            ), usualSegmentDurationMs
        );
        if (f_protocolType == ABR_PROTOCOL_TYPE_NDS) {
            addExpectation<ExactlyOne>(
                porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                    new CallbackChecker::ReceivedPersistFullManifest(
                        Param3Check<const char *, const int, const char *, CheckNotEqual, CheckNonZero, DontCheck>(),
                        "", 0, ""
                    )
                ), usualSegmentDurationMs
            );
        }
    }

    ::AbrStart(m_session);

    // This only checks that we have had AT LEAST 10 calls to persistFullManifest.
    // This will give the proxies of m_persistFullSegmentCatcher enough data for testing (segmentIndex, segmetnUrl, etc will be checked).
    // The calls come so quickly that the number might actually be much bigger by the time when we catch it.
    // In HSS download there is only one call to persist the manifest, so we will just wait for our expected 10 segment downloads
   awaitExpectations();

    // some expectations might still be coming while we are stopping
    for (int i = 0; i < 10; i++) {
        addExpectation<UptoOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedPersistFullSegment(
                    Param5Check<const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, ABR_DOWNLOAD_PROGRESS *,
                    CheckNotEqual, CheckNonZero, CheckNonZero, CheckNonZero, CheckValidDownloadProgress>(),
                    NULL, 0, NULL, NULL, NULL
                )
            )
        );
        if (f_protocolType == ABR_PROTOCOL_TYPE_NDS) {
            addExpectation<UptoOne>(
                porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                    new CallbackChecker::ReceivedPersistFullManifest(
                        Param3Check<const char *, const int, const char *, CheckNotEqual, CheckNonZero, DontCheck>(),
                        "", 0, ""
                    )
                )
            );
        }
    }

    addStopSequenceCheckers();

    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING, 3000);
   
    ::AbrStop(m_session, ABR_STOP_MOSTLY);

    awaitExpectations();


    // There may be one more before we stop, as stopping isnt instantaneous.
    for (int i = 0; i <= 2; i++) {
        addExpectation<UptoOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedPersistFullSegment(
                    Param5Check<const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, ABR_DOWNLOAD_PROGRESS *,
                    DontCheck, DontCheck, DontCheck, DontCheck, DontCheck>(),
                    NULL, 0, NULL, NULL, NULL
                    )
                )
            );
        if (f_protocolType == ABR_PROTOCOL_TYPE_NDS) {
            addExpectation<UptoOne>(
                porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                    new CallbackChecker::ReceivedPersistFullManifest(
                        Param3Check<const char *, const int, const char *, DontCheck, DontCheck, DontCheck>(),
                        "", 0, ""
                    )
                )
            );
        }
    }


    addStopSequenceExpectations();

    ::AbrStop(m_session, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;

    // Removing the directories that proxyPersistFullSegment has created
    #ifndef WIN32
    for (unsigned int i = 0; i < f_createdDirectories.size(); i++) {
        abr::porting::string dir = f_createdDirectories[i];
        size_t pos;
        if((pos = dir.find("(")) != abr::porting::string::npos) {
            dir.insert(pos, "\\");
        }
        if((pos = dir.find(")")) != abr::porting::string::npos) {
            dir.insert(pos, "\\");
        }
        abr::porting::string rmDirTemp = "rm -rf ";
        abr::porting::string rmDirCmd = rmDirTemp + dir;
        system(rmDirCmd.c_str());
    }
    f_createdDirectories.clear();
    #endif
}


/*
 * Test that four instances of ABR can be run simultaneously.
 */
TEST_P(ComponentTestsFourInstances, FourSimultaneousInstances) {

    porting::shared_ptr<DownloadRecorderCommon> recordedDownloads(new DownloadRecorderCommon);
    porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy(recordedDownloads)));
    m_objectDownloadCatcher.addProxy(downloadRecorder);
    porting::shared_ptr<CallbackProxy> downloadContentRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadContentRecorderProxy(recordedDownloads)));
    m_contentDownloadCatcher.addProxy(downloadContentRecorder);

    porting::string url1 = "http://hex.uk.nds.com/ABR/ABR_Test_Source/backtothefuture/backtothefuture.ptr";
    porting::string url2 = "file://TestSource/test.ptr";
    // fake content. Used so we can distinguish between segment urls.
    porting::string url3 = "file://TestSource/fake.mpd";
    porting::string url4 = "file://TestSource/fake.m3u8";

    ABR_SESSION session1 = ::AbrCreateSession(m_callbacks, GetParam().config);
    ABR_SESSION session2 = ::AbrCreateSession(m_callbacks, GetParam().config);
    ABR_SESSION session3 = ::AbrCreateSession(m_callbacks, GetParam().config);
    ABR_SESSION session4 = ::AbrCreateSession(m_callbacks, GetParam().config);

    ASSERT_NE(session1, static_cast<ABR_SESSION>(NULL));
    ASSERT_NE(session2, static_cast<ABR_SESSION>(NULL));
    ASSERT_NE(session3, static_cast<ABR_SESSION>(NULL));
    ASSERT_NE(session4, static_cast<ABR_SESSION>(NULL));

    EXPECT_EQ(::AbrSetSourceURI(session1, url1.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrSetSourceURI(session2, url2.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrSetSourceURI(session3, url3.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrSetSourceURI(session4, url4.c_str(), 0, ABR_POSITION_START_POINT),0);

    sleep(2); // should really be waiting for handle streaming ready, but all sessions have been given the same callback struct
              // and don't have time to re-write whole test.

    ::AbrStart(session1);
    ::AbrStart(session2);
    ::AbrStart(session3);
    ::AbrStart(session4);
    
    int sleepCounter = 0;
    int urlSuccessCount1, urlSuccessCount2, urlSuccessCount3, urlSuccessCount4;
    
    do {
        sleep(1);
        sleepCounter++;
        
        urlSuccessCount1 = recordedDownloads->getSuccessCount(url1.c_str());
        urlSuccessCount2 = recordedDownloads->getSuccessCount(url2.c_str());
        urlSuccessCount3 = recordedDownloads->getSuccessCount(url3.c_str());
        urlSuccessCount4 = recordedDownloads->getSuccessCount(url4.c_str());
        
    } while ( sleepCounter < 5 && ( (urlSuccessCount1 + urlSuccessCount2 + urlSuccessCount3 + urlSuccessCount4) < 4) );

    // We should have downloaded the pointer files exactly once for each session.
    EXPECT_EQ(1, urlSuccessCount1);
    EXPECT_EQ(1, urlSuccessCount2);
    EXPECT_EQ(1, urlSuccessCount3);
    EXPECT_EQ(1, urlSuccessCount4);
    
    int posLastSlash1 = url1.rfind('/');
    porting::string stem1 = url1.substr(0, posLastSlash1);

    int posLastSlash2 = url2.rfind('/');
    porting::string stem2 = url2.substr(0, posLastSlash2);

    int posLastSlash3 = url3.rfind('/');
    porting::string stem3 = url3.substr(0, posLastSlash3);

    int posLastSlash4 = url4.rfind('/');
    porting::string stem4 = url4.substr(0, posLastSlash4);
    
    int successCount1, successCount2, downloadCount3, downloadCount4;
    sleepCounter = 0;
    
    sleep(2);    
    
    // Check that downloads of the fourth segment happened in each session. 
    do {
        sleep(1);
        sleepCounter++;
        
        // Check how many times the segment was downloaded. We don't care which bandwidth was used.
        // If the download hasn't reached this segment yet this should give 0, otherwise it should be 1 if one of these has been downloaded, if it is more than 1 then it is broken?
        successCount1 = recordedDownloads->getSuccessCount(stem1 + "/128/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem1 + "/256/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem1 + "/512/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem1 + "/1000/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem1 + "/2000/00000003.ts");
                            
        successCount2 = recordedDownloads->getSuccessCount(stem2 + "/128/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem2 + "/256/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem2 + "/512/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem2 + "/1000/00000003.ts") + 
                        recordedDownloads->getSuccessCount(stem2 + "/2000/00000003.ts");                    

        // Segments for session 3 and 4 do not exist, so will not be successfully downloaded, but an attempt should have been made
        downloadCount3 = recordedDownloads->getDownloadCount(stem3 + "/128/fake_mpd_3.ts") + 
                         recordedDownloads->getDownloadCount(stem3 + "/256/fake_mpd_3.ts") + 
                         recordedDownloads->getDownloadCount(stem3 + "/512/fake_mpd_3.ts") + 
                         recordedDownloads->getDownloadCount(stem3 + "/1000/fake_mpd_3.ts") + 
                         recordedDownloads->getDownloadCount(stem3 + "/2000/fake_mpd_3.ts");

        downloadCount4 = recordedDownloads->getDownloadCount(stem4 + "/128/fake_m3u8_3.ts") + 
                         recordedDownloads->getDownloadCount(stem4 + "/256/fake_m3u8_3.ts") + 
                         recordedDownloads->getDownloadCount(stem4 + "/512/fake_m3u8_3.ts") + 
                         recordedDownloads->getDownloadCount(stem4 + "/1000/fake_m3u8_3.ts") + 
                         recordedDownloads->getDownloadCount(stem4 + "/2000/fake_m3u8_3.ts");        
    } while (sleepCounter < 15 && ((successCount1 + successCount2 + downloadCount3 + downloadCount4) < 4) );
        
    // Now let's check that we downloaded the fourth segment exactly once in each session.
    EXPECT_EQ(1, successCount1); 
    EXPECT_EQ(1, successCount2);
    EXPECT_EQ(1, downloadCount3);
    EXPECT_EQ(1, downloadCount4);

    ::AbrStop(session1, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    ::AbrStop(session2, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    ::AbrStop(session3, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);
    ::AbrStop(session4, ABR_STOP_FULLY | ABR_STOP_ASYNCHRONOUS);

    ::AbrDestroySession(session1);
    ::AbrDestroySession(session2);
    ::AbrDestroySession(session3);
    ::AbrDestroySession(session4);
}

/*
 * Test the Windows 8 Simple Demux feature by checking that
 * the HandleReady and HandleAllPES callbacks are received.
 */
TEST_P(ComponentTests, Windows8SimpleDemux) {

    // Enable demux deliverer
    m_callbacks._demux._handleTick = &proxyHandleTick;

    struct HandleAllPESCallbackProxy : public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> {
        bool m_CallbackIsCalled;
        HandleAllPESCallbackProxy() : m_CallbackIsCalled(false) {}

        void execute(ABR_SESSION session, const ABR_PES *const pes) {
            m_CallbackIsCalled = true;
        }
    };

    struct HandleReadyCallbackProxy : public CallbackProxy4<ABR_HANDLE_DEMUX_READY, ABR_SESSION, const ABR_H264_NAL *const, const unsigned long, const ABR_AUDIO_SPECIFIC_CONFIG *const> {
        bool m_CallbackIsCalled;
        HandleReadyCallbackProxy() : m_CallbackIsCalled(false) {}

        void execute(ABR_SESSION session, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) { 
            m_CallbackIsCalled = true;
        }
    };

    // Create Session
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));
    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    // Add Proxies
    porting::shared_ptr<CallbackProxy> handleReadyProxy(static_cast<CallbackProxy *>(new HandleReadyCallbackProxy()));
    m_handleReadyCatcher.addProxy(porting::shared_ptr<CallbackProxy>(handleReadyProxy));

    porting::shared_ptr<CallbackProxy> handleAllPESProxy(static_cast<CallbackProxy *>(new HandleAllPESCallbackProxy()));
    m_handleAllPESCatcher.addProxy(handleAllPESProxy);

    porting::shared_ptr<CallbackProxy> waitingCatcher(static_cast<CallbackProxy *>(new StartOfChunkWaitingFor()));
    m_startOfChunkCatcher.addProxy(waitingCatcher);

    // Start
    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    ::AbrStart(m_session);

    // wait a bit
    static_cast<StartOfChunkWaitingFor*>(waitingCatcher.get())->wait(90000,5);

    EXPECT_EQ(static_cast<HandleAllPESCallbackProxy*>(handleAllPESProxy.get())->m_CallbackIsCalled, expectAbleToPlay(GetParam().uri));
    EXPECT_EQ(static_cast<HandleReadyCallbackProxy*>(handleReadyProxy.get())->m_CallbackIsCalled, expectAbleToPlay(GetParam().uri));

    // Stop
    ::AbrStop(m_session, ABR_STOP_MOSTLY);
    ::AbrDestroySession(m_session);
    m_session = NULL;
}


/*
 * Test checks that if the client was at virtual live point, after disconnection
 * without stopping or restarting ABR and reconnection, it is at virtual live point
 * reporting the position from the end as 0.
 */
TEST_P(ComponentTestsLiveContent, RetuneToLive) {
    if (expectAbleToPlay(GetParam().uri)) {

        // check which segment ID is being requested in the downloadContent callback
        struct NoticeDownloadContentProxy : public DownloadProxy {
            NoticeDownloadContentProxy(bool *manifestReloadedAfterNetworkLoss = NULL) : 
                m_LastCaughtRequestedSegmentId(0),
                m_catchNextSuccessfulRequestAfterNetworkLoss(false),
                m_caughtSuccessfulRequest(false),
                m_manifestReloadedAfterNetworkLoss(manifestReloadedAfterNetworkLoss) {}

            enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
                                             const char* const objectURI,
                                             ABR_CIRCULAR_BUFFER_ENTRY *objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                             const abr_uint64_t* byteRangeOffset = NULL,
                                             const abr_uint64_t* byteRangeLength = NULL,
#endif
                                             enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
                if (m_catchNextSuccessfulRequestAfterNetworkLoss && (previousStatus == ABR_DOWNLOAD_IO_PENDING || previousStatus == ABR_DOWNLOAD_COMPLETE)) {
                    if (m_manifestReloadedAfterNetworkLoss == NULL || (*m_manifestReloadedAfterNetworkLoss)) {
                        porting::mutex::scoped_lock l(m_mutex);

                        // This will break if the test doesn't use PTR-file compatible filenames for segments.
                        // This might also not work with DASH-ISO or SSPK streams, but it doesn't matter at the moment.
                        char SegID[] = "00";
                        sprintf(SegID, "%c%c", objectURI[strlen(objectURI) - 5], objectURI[strlen(objectURI) - 4]);
                        std::sscanf(SegID, "%x", &m_LastCaughtRequestedSegmentId);
                        m_catchNextSuccessfulRequestAfterNetworkLoss = false;
                        m_caughtSuccessfulRequest = true;
                        m_condition.notify_all();
                    }
                }
                return previousStatus;
            }

            int m_LastCaughtRequestedSegmentId;
            bool m_catchNextSuccessfulRequestAfterNetworkLoss;
            bool m_caughtSuccessfulRequest;
            bool *m_manifestReloadedAfterNetworkLoss;
            porting::mutex m_mutex;
            porting::condition m_condition;

            bool waitUntilSuccessfulRequestCaught(int timeoutMs) {
                porting::mutex::scoped_lock l(m_mutex);
                if (!m_caughtSuccessfulRequest) {
                    m_condition.timed_wait(l, porting::milliseconds(timeoutMs));
                }
                return m_caughtSuccessfulRequest;
            }
        };

        bool manifestReloadedAfterNetworkLoss = false;

        NoticeDownloadContentProxy *myNoticeDownloadContentProxy = new NoticeDownloadContentProxy(&manifestReloadedAfterNetworkLoss); // we need access to this below
        porting::shared_ptr<CallbackProxy> myDownloadContentCatcher;
        myDownloadContentCatcher.reset(static_cast<CallbackProxy *>(myNoticeDownloadContentProxy));

        const time_t startTime = time(0);

        const static int networkLossStart = 20;
        const static int networkLossEnd = networkLossStart + 60; // from the start

        // set up content network loss
        m_contentDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadProxy(startTime, networkLossStart, networkLossEnd))));
        m_contentDownloadCatcher.addProxy(myDownloadContentCatcher);

        // set up manifest network loss
        porting::shared_ptr<CallbackProxy> networkLossObjectProxy = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadObjectProxy(startTime, networkLossStart, networkLossEnd, &manifestReloadedAfterNetworkLoss)));

        m_objectDownloadCatcher.addProxy(networkLossObjectProxy);

        // set up manifest vod-to-live conversion
        DownloadObjectProxy *VodToLiveManifestDownloadObjectProxy = getVodToLiveManifestDownloadObjectProxy(startTime, 10, GetParam().uri);
        porting::shared_ptr<CallbackProxy> VodToLiveManifestProxy;
        VodToLiveManifestProxy.reset(static_cast<CallbackProxy *>(VodToLiveManifestDownloadObjectProxy));

        m_objectDownloadCatcher.addProxy(VodToLiveManifestProxy);

        porting::shared_ptr<CallbackProxy> downloadRecorder = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new DownloadRecorderProxy));
        m_objectDownloadCatcher.addProxy(downloadRecorder);

        porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        // Start
        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

        myNoticeDownloadContentProxy->m_catchNextSuccessfulRequestAfterNetworkLoss = true;

        ::AbrStart(m_session);

        // Wait until network becomes unavailable (should take networkLossStart seconds), 
        // fail test if extra 15 seconds pass without change
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));
        EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkLossObjectProxy.get())->waitForNetworkUnavailable(networkLossStart + 15));

        porting::sleep(2000);
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        if (expectAbleToPlay(GetParam().uri)) {
            // Only download the main manifest once
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, 1);

            // Wait until network recovers -> should take (networkLossEnd - networkLossStart) seconds, 
            // fail test if extra 15 seconds pass without change)
            EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkLossObjectProxy.get())->waitForNetworkAvailable(networkLossEnd - networkLossStart + 15));
        } else {
            CHECK_DownloadExpectation(static_cast<DownloadRecorderProxy*>(downloadRecorder.get()), GetParam().uri, 0);
        }


        /* even if the current position is now at the start of the live window, it will still be reported as zero
         * relative to live because the position status 'atVirtualLivePoint' is set to true so the code assumes
         * we are at a relative position of zero from the endpoint without measuring it. */
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        EXPECT_TRUE(myNoticeDownloadContentProxy->waitUntilSuccessfulRequestCaught(30000)); // M3U8ReloadProxy::execute() method sometimes takes over 20 s to complete in VS. See CQ1851935.

        /* we curently have two different behaviours on what the next segment is that we request after a network outage
         * if the network outage has caused us to fall off the back of the live window our HLS code path will choose the start
         * of the window.  But the code path for ptr files chooses the virtual live point. 
         *
         * Further work is needed in the code to produce the correct behavour: 
         * The correct behaviour should be that if the asset is live it should return to (virtual) live otherwise it should pick up where
         * it left off or go to the beginning of the window if for some reason it has fallen off the back - (not a recognised usecase?)
         *
         * A separate CQ was raised for this: CQ1834854.
         */
        if(GetParam().hasSeparateSubchannelManifests) {
            EXPECT_EQ(myNoticeDownloadContentProxy->m_LastCaughtRequestedSegmentId, VodToLiveManifestDownloadObjectProxy->getStartSegmentId()) <<
            "The last requested segment ID is expected to be at the start of the current live window";
        } else {
            EXPECT_GT(myNoticeDownloadContentProxy->m_LastCaughtRequestedSegmentId, VodToLiveManifestDownloadObjectProxy->getStartSegmentId()) <<
            "The last requested segment ID was NOT expected to be at the start of the current live window";
        }

        // Stop
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));
        ::AbrStop(m_session, ABR_STOP_MOSTLY);
        ::AbrDestroySession(m_session);
        m_session = NULL; 
    }
}

#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING

/*
 * Test checks that during a transition the status notifications are received before 
 * the mode is changed.
 *
 */
TEST_P(ComponentTestsMSSSContent, CQ1830335_WaitForStatusNotificationBeforeChangeMode) {

    // Create proxies (start, pause, resume, stop)
    porting::shared_ptr<CallbackProxy> startStatusCatcher(new StatusCatcher(ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING));
    porting::shared_ptr<CallbackProxy> pauseStatusCatcher(new StatusCatcher(ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED));
    porting::shared_ptr<CallbackProxy> resumeStatusCatcher(new StatusCatcher(ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING));
    porting::shared_ptr<CallbackProxy> stopStatusCatcher(new StatusCatcher(ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED));
    // Add proxies
    m_statusCatcher.addProxy(startStatusCatcher);
    m_statusCatcher.addProxy(pauseStatusCatcher);
    m_statusCatcher.addProxy(resumeStatusCatcher);
    m_statusCatcher.addProxy(stopStatusCatcher);

    // Start
    doStandardMSSSStartup();
    if (HasFatalFailure() || HasNonfatalFailure()) {
        ::AbrDestroySession(m_session);
        m_session = NULL;
        return;
    }
    awaitExpectations();
    EXPECT_TRUE(static_cast<StatusCatcher*>(startStatusCatcher.get())->m_statusReceived);


    // Pause 
    addExpectation<ExactlyOne>(porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_STOP)), 2000);
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_PAUSED, 5000);
    ::AbrPause(m_session);
    awaitExpectations();
    EXPECT_TRUE(static_cast<StatusCatcher*>(pauseStatusCatcher.get())->m_statusReceived);


    // Resume
    addExpectation<ExactlyOne>(porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedRenderData(Param1Check<const ABR_RENDER_TYPE, CheckEqual>(), ABR_RENDER_TYPE_PLAY)), 2000);
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_PAUSED, ABR_DELIVERY_MODE_DELIVERING, 5000);
    ::AbrResume(m_session);
    awaitExpectations();
    EXPECT_TRUE(static_cast<StatusCatcher*>(resumeStatusCatcher.get())->m_statusReceived);


    // Stop
    doMSSSNormalStopAndDestroy();
    awaitExpectations();
    EXPECT_TRUE(static_cast<StatusCatcher*>(stopStatusCatcher.get())->m_statusReceived);
}
#endif

//
// Test for CQ1590590 - FilterSubchannelsWithoutReadingManifest
//
TEST_P(ComponentTestsNotExistingManifest, FilterSubchannelsWithoutReadingManifest) {

    doCreateAndSetSourceInvalidManifest();

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    // Start
    ::AbrStart(m_session);

    // Filter highest subchannel

    sleep(5);
    static_cast<filterChannelCallbackProxy*>(myFilterChannel.get())->changeFilterMode(filterChannelCallbackProxy::FILTER_HIGHEST_ONLY);
    ::AbrTriggerSubchannelRefresh(m_session);
    sleep(10);

    doNormalStopAndDestroy();

}

/*
 * Test for WP3041.2: check that we receive right subchannel names in the refreshSubchannels callback.
 */
TEST_P(ComponentTestsOnlyForHls, RefreshSubchannels_rightSubchannelNames) {
    if(expectAbleToPlay(GetParam().uri)) {
        struct CheckSubchannelNamesProxy: public RefreshSubchannelsProxy {
            int m_seenLowest;
            int m_seenMedium;
            int m_seenHighest;
            int m_seenRubbish;

            CheckSubchannelNamesProxy() : m_seenLowest(0), m_seenMedium(0), m_seenHighest(0), m_seenRubbish(0) {}

            void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs){
                for(int i = 0; i < noOfSubchans; ++i) {
                    if (subchannels[i]._name != NULL) {
                        // Let's check that we at least got "lowest" and "highest". No point to check them all.
                        if (strcmp(subchannels[i]._name, "lowest") == 0) {
                            m_seenLowest++;
                        } else if (strcmp(subchannels[i]._name, "medium") == 0) {
                            m_seenMedium++;
                        } else if (strcmp(subchannels[i]._name, "highest") == 0) {
                            m_seenHighest++;
                        } else {
                            m_seenRubbish++;
                        }
                    }
                }
            }
        };

        // Proxy for checking subchannel names
        CheckSubchannelNamesProxy* checkSubchannelNamesProxy = new CheckSubchannelNamesProxy();
        porting::shared_ptr<CallbackProxy> myCheckSubchannelNamesProxy(static_cast<RefreshSubchannelsProxy*>(checkSubchannelNamesProxy));
        m_refreshSubChannelsCatcher.addProxy(myCheckSubchannelNamesProxy);

        ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

        addDeliveryChangeCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

        ::AbrStart(m_session);

        awaitExpectations();

        EXPECT_EQ(1, checkSubchannelNamesProxy->m_seenLowest);
        EXPECT_EQ(1, checkSubchannelNamesProxy->m_seenMedium);
        EXPECT_EQ(1, checkSubchannelNamesProxy->m_seenHighest);

        EXPECT_EQ(0, checkSubchannelNamesProxy->m_seenRubbish);

        doNormalStopAndDestroy();
    }
}

class SubtitleCatcher : public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> {
    bool seenSubtitles;

    porting::mutex m_mutex;
    porting::condition m_condition;
public:
    SubtitleCatcher() : seenSubtitles(false), lastSeenSubtitlePts(ABR_PTS_90_KHZ_UNDEFINED) {}

    bool waitUntilSubtitlesSeen(porting::milliseconds timeoutMs) {
        porting::mutex::scoped_lock l(m_mutex);
        m_condition.timed_wait(l, timeoutMs);
        return seenSubtitles;
    }

    bool subtitlesHaveBeenSeen() {
        porting::mutex::scoped_lock l(m_mutex);
        return seenSubtitles;
    }

    void resetSubtitlesSeen() {
        seenSubtitles = false;
    }

    void execute (ABR_SESSION session, const ABR_PES *const data) {
        ASSERT_GT(data->_id, 0x1FFF);
        porting::mutex::scoped_lock l(m_mutex);
        if(!seenSubtitles) {
            if(data->_dataCount > 0) {
                if(data->_data[0]._dataLength > 6) {
                    if(strncmp("WEBVTT", reinterpret_cast<const char* const>(data->_data[0]._data), 6) == 0) {
                        seenSubtitles = true;
                        lastSeenSubtitlePts = data->_pts;
                        m_condition.notify_all();
                    } else {
                        if(data->_data[0]._dataLength > 9) {
                            if(strncmp("WEBVTT", reinterpret_cast<const char* const>(data->_data[0]._data + 3), 6) == 0) {
                                seenSubtitles = true;
                                lastSeenSubtitlePts = data->_pts;
                                m_condition.notify_all();
                            }
                        }
                    }
                }
            }
        }
    }

    ABR_PTS_90_KHZ lastSeenSubtitlePts;
};

struct WebVTTBlockProxy {
    void eraseCaptions(char **objectData, unsigned long *objectDataLength) {
        const char * blankLine = strstr(*objectData, "\n\n");
        const char * blankLineWin = strstr(*objectData, "\r\n\r\n");
        unsigned long newLength = (blankLine != NULL) ? (blankLine - *objectData + 2) : *objectDataLength;
        unsigned long newLengthWin = (blankLineWin != NULL) ? (blankLineWin - *objectData + 4) : *objectDataLength;
        *objectDataLength = porting::min(newLength, newLengthWin);
    }
};

struct WebVTTBlockingEveryOtherProxy : DownloadObjectProxy, WebVTTBlockProxy { /* Will be called when subtitle file needs to be downloaded. */
private:
    bool makeEmpty;
public:
    WebVTTBlockingEveryOtherProxy(bool firstIsEmpty)
        : makeEmpty(firstIsEmpty)
    {
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE)
    {
        if(strstr(objectURI, ".vtt") != NULL || strstr(objectURI, ".webvtt") != NULL) {
            if(makeEmpty) {
                eraseCaptions(objectData, objectDataLength);
            }
            makeEmpty = !makeEmpty;
        }
        return previousStatus;
    }
};

struct WebVTTBlockingSecondSubtitleDownloadProxy : DownloadObjectProxy, WebVTTBlockProxy { /* Will be called when subtitle file needs to be downloaded. */
private:
    porting::mutex m_mutex;
    porting::condition m_condition;
    int m_counter;
    bool m_subtitlesBlocked;
public:
    WebVTTBlockingSecondSubtitleDownloadProxy() : m_counter(0), m_subtitlesBlocked(false) {}

    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        if (strstr(objectURI, ".vtt") != NULL || strstr(objectURI, ".webvtt") != NULL) {
            ++m_counter;
            if (m_counter == 2) {
                eraseCaptions(objectData, objectDataLength);
                m_subtitlesBlocked = true;
                m_condition.notify_all();
            }
        }
        return previousStatus;
    }

    bool waitUntilSubtitlesBlocked(porting::milliseconds timeoutMs) {
        porting::mutex::scoped_lock l(m_mutex);
        if(!m_subtitlesBlocked) {
            m_condition.timed_wait(l, timeoutMs);
        }
        return m_subtitlesBlocked;
    }
};

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles) {

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));
    
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000));

    doNormalStopAndDestroy();

    EXPECT_TRUE(subtitleCatcher->subtitlesHaveBeenSeen());
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_HalfBlank1) {

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));

    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    porting::shared_ptr<CallbackProxy> blockHalfSubtitles(static_cast<DownloadObjectProxy*>(new WebVTTBlockingEveryOtherProxy(false)));
    m_objectDownloadCatcher.addProxy(blockHalfSubtitles);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000));
    // Now the second subtitle chunk will be blocked
    subtitleCatcher->resetSubtitlesSeen();
    subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(100 * 1000)); // Wait for another subtitle chunk

    doNormalStopAndDestroy();

    EXPECT_TRUE(subtitleCatcher->subtitlesHaveBeenSeen());
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
// Because the first WebVTT file has no PTS value, we disable syncing in chunk preprocessor
// probably needs to be handled better than this
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_HalfBlank2) {

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));
    
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    porting::shared_ptr<CallbackProxy> blockHalfSubtitles(static_cast<DownloadObjectProxy*>(new WebVTTBlockingEveryOtherProxy(true)));
    m_objectDownloadCatcher.addProxy(blockHalfSubtitles);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000));

    doNormalStopAndDestroy();

    EXPECT_TRUE(subtitleCatcher->subtitlesHaveBeenSeen());
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
// Because the first WebVTT file has no PTS value, we disable syncing in chunk preprocessor
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_EventHalfBlank) {

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));
    
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
    
    porting::shared_ptr<CallbackProxy> eventDownloadProxy(static_cast<DownloadObjectProxy*>(new M3U8VODToEventProxy(30000)));
    m_objectDownloadCatcher.addProxy(eventDownloadProxy);
    
    porting::shared_ptr<CallbackProxy> blockHalfSubtitles(static_cast<DownloadObjectProxy*>(new WebVTTBlockingEveryOtherProxy(true)));
    m_objectDownloadCatcher.addProxy(blockHalfSubtitles);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    // first subtitle is seen as empty, need to wait for downloads to reach second subtitle segment
    subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(40 * 1000));

    doNormalStopAndDestroy();

    EXPECT_TRUE(subtitleCatcher->subtitlesHaveBeenSeen());
}

// test that content with Subtitles results in a HandleAllPES callback with WEBVTT content
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_Event) {

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));
    
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
    
    porting::shared_ptr<CallbackProxy> eventDownloadProxy(static_cast<DownloadObjectProxy*>(new M3U8VODToEventProxy(30000)));
    m_objectDownloadCatcher.addProxy(eventDownloadProxy);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000));

    doNormalStopAndDestroy();

    EXPECT_TRUE(subtitleCatcher->subtitlesHaveBeenSeen());
}

// test that content with alternative audio but no HandleAllPES callback plays like content with no alternative audio
TEST_P(ComponentTestsVodESAudio,NoHandleAllPESCallbackTreatedLikeNormalContent) {


    m_callbacks._demux._handleAllPes = NULL;

    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    addSubtitlePESSetSourceCheckers();
    addSubtitlePESSetSourceExpectations(false);

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(session,ABR_POSITION_START_POINT),0);

    awaitExpectations();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
     ::AbrStart(m_session);

    awaitExpectations();

    //sleep(30); MikeA: Cant see why we need a sleep here, it passes for me 100% without it. Will remove if C.I. agrees

    doNormalStopAndDestroy();

}

/* tracking data for chunk start */
struct ChunkTrackData {
    ChunkTrackData(ABR_PTS_90_KHZ pts,bool isVideo,int streamID,DurationMs duration) :
        m_pts(pts) , m_isVideo(isVideo) , m_streamID(streamID), m_duration(duration) {}

    ABR_PTS_90_KHZ m_pts;
    bool m_isVideo;
    int m_streamID;
    DurationMs m_duration;
};

::testing::AssertionResult twoPtsValuesAreInSync(ABR_PTS_90_KHZ pts1, ABR_PTS_90_KHZ pts2, DurationMs rangeInMs) {
    iso13818_1::PCR pcr1(pts1, 0);
    iso13818_1::PCR pcr2(pts2, 0);
    
    if (pcr1.isValid() && pcr2.isValid()) {
        DurationMs ptsDiffInMS = rangeInMs; // If this is not changed, the result is false
        ptsDiffInMS = abs((pcr1 - pcr2).toMilliseconds());
        if(ptsDiffInMS < rangeInMs) {
            return ::testing::AssertionSuccess();
        } else {
            return ::testing::AssertionFailure() << ptsDiffInMS << "ms is >= " << rangeInMs << "ms";
        }
    } else {
        if(!pcr1.isValid()) {
            return ::testing::AssertionFailure() << "pts1 is invalid";
        } else {
            return ::testing::AssertionFailure() << "pts2 is invalid";
        }
    }
}

/**
 * @brief The StartOfChunkPtsTrack struct
 *
 *  Track the audio and video pts of chunks
 *
 */
struct StartOfChunkPtsTrack: public CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> {
    StartOfChunkPtsTrack() {
    }
    void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo) {
        if (chunkInfo != 0) {
            porting::mutex::scoped_lock l(m_mutex);
            if(chunkInfo->_pat != 0) {
                m_videoChunksSeen.push_back(ChunkTrackData(chunkInfo->_firstPTS,
                                true,
                                chunkInfo->_info.streamId, 
                                chunkInfo->_msFromStart));
            } else {
                m_audioChunksSeen.push_back(ChunkTrackData(chunkInfo->_firstPTS,
                                false,
                                chunkInfo->_info.streamId, 
                                chunkInfo->_msFromStart));
            }
            m_condition.notify_all();
        }
    }

    // check if non-video chunks seen. Assumption that if it is not video it must be audio
    bool audioSeen() {
        porting::mutex::scoped_lock l(m_mutex);
        return !m_audioChunksSeen.empty();
    }

    ABR_PTS_90_KHZ getVideoPts(unsigned int index = 0) {
        porting::mutex::scoped_lock l(m_mutex);
        return m_videoChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_videoChunksSeen[index].m_pts;
    }

    ABR_PTS_90_KHZ getLastVideoPts() {
        porting::mutex::scoped_lock l(m_mutex);
        return m_videoChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_videoChunksSeen.back().m_pts;
    }

    ABR_PTS_90_KHZ getAudioPts(unsigned int index = 0) {
        porting::mutex::scoped_lock l(m_mutex);
        return m_audioChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_audioChunksSeen[index].m_pts;
    }

    ABR_PTS_90_KHZ getLastAudioPts() {
        porting::mutex::scoped_lock l(m_mutex);
        return m_audioChunksSeen.empty() ? ABR_PTS_90_KHZ_UNDEFINED : m_audioChunksSeen.back().m_pts;
    }

    int getLastVideoSegmentId() {
        return m_videoChunksSeen.empty() ? -1 : m_videoChunksSeen.back().m_streamID;
    }

    int getLastAudioSegmentId() {
        return m_audioChunksSeen.empty() ? -1 : m_audioChunksSeen.back().m_streamID;
    }

    bool checkSubtitleAndVideoPtsAndOrder(int rangeInMs, ABR_PTS_90_KHZ subtitlePts) {
        porting::mutex::scoped_lock l(m_mutex);
        return twoPtsValuesAreInSync(m_videoChunksSeen.back().m_pts, subtitlePts, rangeInMs);
    }

    bool waitUntilAudioAndVideoSeen(unsigned long timeoutMs) {
        porting::mutex::scoped_lock l(m_mutex);
        unsigned long startTime = porting::getMillisecondCounter();
        while(!audioAndVideoChunkSeen()) {
            m_condition.timed_wait(l, porting::milliseconds(1000));

            if(porting::getMillisecondCounter() - startTime > timeoutMs) {
                break;
            }
        }
        return audioAndVideoChunkSeen();
    }

    bool waitUntilNAudiosSeen(unsigned long timeoutMs, size_t N_Audio) {
        porting::mutex::scoped_lock l(m_mutex);
        unsigned long startTime = porting::getMillisecondCounter();
        while(m_audioChunksSeen.size() < N_Audio) {
            m_condition.timed_wait(l, porting::milliseconds(1000));

            if(porting::getMillisecondCounter() - startTime > timeoutMs) {
                break;
            }
        }
        return m_audioChunksSeen.size() >= N_Audio;
    }

    bool waitUntilNVideosSeen(unsigned long timeoutMs, size_t N_Video) {
        porting::mutex::scoped_lock l(m_mutex);
        unsigned long startTime = porting::getMillisecondCounter();
        while(m_videoChunksSeen.size() < N_Video) {
            m_condition.timed_wait(l, porting::milliseconds(1000));

            if(porting::getMillisecondCounter() - startTime > timeoutMs) {
                break;
            }
        }
        return m_videoChunksSeen.size() >= N_Video;
    }

    bool waitUntilNVideoAndMAudioSeen(unsigned long timeoutMs, size_t N_Video, size_t M_Audio) {
        porting::mutex::scoped_lock l(m_mutex);
        unsigned long startTime = porting::getMillisecondCounter();
        while(m_videoChunksSeen.size() < N_Video || m_audioChunksSeen.size() < M_Audio) {
            m_condition.timed_wait(l, porting::milliseconds(1000));

            if(porting::getMillisecondCounter() - startTime > timeoutMs) {
                break;
            }
        }
        return m_videoChunksSeen.size() >= N_Video && m_audioChunksSeen.size() >= M_Audio;
    }

    void reset() {
        porting::mutex::scoped_lock l(m_mutex);
        m_videoChunksSeen.clear();
        m_audioChunksSeen.clear();
    }

    int numVideoChunksSeen() const { return m_videoChunksSeen.size(); }
    int numAudioChunksSeen() const { return m_audioChunksSeen.size(); }

private:
    porting::vector<ChunkTrackData> m_videoChunksSeen;
    porting::vector<ChunkTrackData> m_audioChunksSeen;

    size_t numChunksSeen() const { return m_videoChunksSeen.size() + m_audioChunksSeen.size(); }
    bool audioAndVideoChunkSeen() const { return !m_videoChunksSeen.empty() && !m_audioChunksSeen.empty(); }

    porting::mutex m_mutex;
    porting::condition m_condition;
};

/*
 * Test scenario for CQ1847011:
 * Start ABR. Download one playlist. Wait until network becomes unavailable, once network comes back delivery should continue.
 * If delivery clock continues during pause we can deliver the whole of the first chunk after recovery before the second chunk is downloaded
 * This will trigger a timeout on the second chunk download which is unnecessary.
 *
 * This test forces a "fresh burst" from the PacedDeliverer, no special handling is in place so delivery clock is stopped.
 * Once the chunk triggers a streamingReady callback it will start delivery clock.
 */
TEST_P(ComponentTestsLiveContent, MissingPlaylistUpdates) {

    if (expectAbleToPlay(GetParam().uri)) {
        const time_t startTime = time(0);

        const static int networkLossStart = 5;
        // Set this to a large enough number that the current segment will no longer be present in the new
        // manifest (for m3u8 manifest) when the library is started again to trigger resetting of the current
        // segment.
        const static int networkLossEnd = networkLossStart + 19;

        // set up content network loss
        m_contentDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadProxy(startTime, networkLossStart, networkLossEnd))));
        
        // set up manifest network loss
        porting::shared_ptr<CallbackProxy> networkProxy = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadObjectProxy(startTime, networkLossStart, networkLossEnd)));
        m_objectDownloadCatcher.addProxy(networkProxy);
        // set up manifest vod-to-live conversion
        m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 5, GetParam().uri));

        porting::shared_ptr<CallbackProxy>
            myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        // add handler to select streams during DEMUX
        porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
        m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
        
        StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
        porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
        m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

        // Add a handler for "decryption"
        m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;
        
        // Add a No Connection Status checker
        porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
        m_statusCatcher.addProxy(statusCatcher);

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

        ::AbrStart(m_session);

        // Wait until network becomes unavailable, then stop ABR
        // should take networkLossStart seconds, fail test if extra 10 seconds pass without change
        EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkProxy.get())->waitForNetworkUnavailable(networkLossStart + 10));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));
        EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkProxy.get())->waitForNetworkAvailable(networkLossEnd - networkLossStart + 10));
        
        const int numberOfChunks = 7;
        // Shouldn't have seen 7 chunks yet since we only saw the m3u8 for 5 seconds
        EXPECT_LT(ptsTrack->numVideoChunksSeen(), numberOfChunks);
        // wait for seven video chunks to be delivered
        // if delivery is blocked this will not succeed
        EXPECT_TRUE(ptsTrack->waitUntilNVideosSeen(60 * 1000, numberOfChunks));

        EXPECT_EQ(0, m_downloadCancelled);

        ::AbrStop(m_session, 0);
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

/*
 * Test scenario for CQ1847011:
 * Same as ComponentTestsLiveContent.MissingPlaylistUpdates
 * Once network is restored
 */
TEST_P(ComponentTestsLiveContent, MissingPlaylistUpdatesWithMissingChunkAfterNetworkRestore) {

    class FailDownloadAfterNetworkLoss : public DownloadProxy
    {
        Primitive<bool> m_lastDownloadNetworkUnavailable;
    public:
        enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
            const char* const objectURI,
            ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
            const abr_uint64_t* byteRangeOffset = NULL,
            const abr_uint64_t* byteRangeLength = NULL,
#endif
            enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) 
        {
            ABR_DOWNLOAD_STATUS result = previousStatus;
            if(previousStatus == ABR_DOWNLOAD_NETWORK_UNAVAILABLE) {
                m_lastDownloadNetworkUnavailable = true;
            } else {
                if(m_lastDownloadNetworkUnavailable) {
                    m_lastDownloadNetworkUnavailable = false;

                    if(previousStatus == ABR_DOWNLOAD_IO_PENDING) {
                        DoAbrCancelDownload(downloadHandle);
                    }
                    result = ABR_DOWNLOAD_MALFORMED_URI;
                }
            }
            return result;
        }
        void setNetworkUnavailable() {
            m_lastDownloadNetworkUnavailable = true;
        }
    };

    if (expectAbleToPlay(GetParam().uri)) {
        const time_t startTime = time(0);

        const static int networkLossStart = 5;
        // Set this to a large enough number that the current segment will no longer be present in the new
        // manifest (for m3u8 manifest) when the library is started again to trigger resetting of the current
        // segment.
        const static int networkLossEnd = networkLossStart + 19;

        // set up content network loss
        m_contentDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadProxy(startTime, networkLossStart, networkLossEnd))));
        
        porting::shared_ptr<CallbackProxy> failDownloadAfterNetworkLoss = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new FailDownloadAfterNetworkLoss()));
        m_contentDownloadCatcher.addProxy(failDownloadAfterNetworkLoss);

        // set up manifest network loss
        porting::shared_ptr<CallbackProxy> networkProxy = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new NetworkLossDownloadObjectProxy(startTime, networkLossStart, networkLossEnd)));
        m_objectDownloadCatcher.addProxy(networkProxy);
        // set up manifest vod-to-live conversion
        m_objectDownloadCatcher.addProxy(getVodToLiveManifestProxy(startTime, 5, GetParam().uri));

        porting::shared_ptr<CallbackProxy>
            myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        // add handler to select streams during DEMUX
        porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
        m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
        
        StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
        porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
        m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

        // Add a handler for "decryption"
        m_callbacks._network._preProcessAsync = &proxyPreProcessAsync;
        
        // Add a No Connection Status checker
        porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
        m_statusCatcher.addProxy(statusCatcher);

        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(0, ::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));

        ::AbrStart(m_session);

        // Wait until network becomes unavailable, then stop ABR
        // should take networkLossStart seconds, fail test if extra 10 seconds pass without change
        EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkProxy.get())->waitForNetworkUnavailable(networkLossStart + 10));

        // ensure we know the downloads are being blocked now - might not have tried downloading content when the network was disconnected
        static_cast<FailDownloadAfterNetworkLoss*>(failDownloadAfterNetworkLoss.get())->setNetworkUnavailable();

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));
        EXPECT_TRUE(static_cast<NetworkLossDownloadObjectProxy*>(networkProxy.get())->waitForNetworkAvailable(networkLossEnd - networkLossStart + 10));
        
        const int numberOfChunks = 7;
        // Shouldn't have seen 7 chunks yet since we only saw the m3u8 for 5 seconds
        EXPECT_LT(ptsTrack->numVideoChunksSeen(), numberOfChunks);
        // wait for seven video chunks to be delivered
        // if delivery is blocked this will not succeed
        EXPECT_TRUE(ptsTrack->waitUntilNVideosSeen(60 * 1000, numberOfChunks));

        EXPECT_EQ(0, m_downloadCancelled);

        ::AbrStop(m_session, 0);
        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_END_POINT));

        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}
// Proxy to record first PTS value of each different Elementary Stream
struct PesCatcher : public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> {

    // maps between id and the first PTS. Value is inserted to the map only if the data is not null
    // we can extend it to add some other values, like first bytes of data or anything else needed for analysis
    porting::map<abr_uint16_t,ABR_PTS_90_KHZ> m_idMap;
    
    void execute (ABR_SESSION session, const ABR_PES *const data) {
        porting::mutex::scoped_lock l(m_mutex);
        if(data->_dataCount > 0) {
            if(data->_data[0]._dataLength > 0) {
                porting::map<abr_uint16_t,ABR_PTS_90_KHZ>::iterator res = m_idMap.find(data->_id);
                if (res == m_idMap.end()) {
                    m_idMap.insert(porting::pair<int,ABR_PTS_90_KHZ>(data->_id,data->_pts));
                    m_condition.notify_all();
                }
            }   
        }
    }

    bool idSeen(abr_uint16_t id,ABR_PTS_90_KHZ &firstPts) {
        porting::mutex::scoped_lock l(m_mutex);
        bool found = false;
        porting::map<abr_uint16_t,ABR_PTS_90_KHZ>::iterator res = m_idMap.find(id);
        if (res != m_idMap.end()) {
            found = true;
            firstPts = res->second;
        }
        return found;
    }

    bool waitForId(abr_uint16_t id, unsigned long timeoutMs) {
        porting::mutex::scoped_lock l(m_mutex);
        unsigned long startTime = porting::getMillisecondCounter();
        while(m_idMap.find(id) == m_idMap.end()) {
            m_condition.timed_wait(l, porting::milliseconds(1000));

            if(porting::getMillisecondCounter() - startTime > timeoutMs) {
                break;
            }
        }
        return m_idMap.find(id) != m_idMap.end();
    }
private:
    porting::mutex m_mutex;
    porting::condition m_condition;
};

const DurationMs MAX_PTS_DIFF_MS = 1000;
// For the assets used in ComponentTestsVodSubtitlesAudio tests (http://hex.uk.nds.com/ABR/ABR_Test_Source/testSubtitlesAndAudio/index.m3u8) and ComponentTestsVodWebVTT tests (http://hex.uk.nds.com/ABR/ABR_Test_Source/testWebVTT/one_subtitle.m3u8)
// 2 seconds is a good margin. This was determined by inspecting PTS values in chunks in these particular assets. If another asset is used, this value might need to be changed.
const DurationMs MAX_PTS_DIFF_MS_FOR_SUBTITLES = 2000;

// test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
    ::AbrStart(m_session);

    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    EXPECT_TRUE(ptsTrack->audioSeen());
    // wait for some data callbacks made
    EXPECT_TRUE(audioCatcher->waitForId(streamCatcher->m_audioId, 10 * 1000));

    doNormalStopAndDestroy();

    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getVideoPts(), ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
    ABR_PTS_90_KHZ firstPts;
    EXPECT_TRUE(audioCatcher->idSeen(streamCatcher->m_audioId, firstPts));
}

// test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
TEST_P(ComponentTestsVodESAudio, GetSomeESAudioThenSeek) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
    ::AbrStart(m_session);

    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    EXPECT_TRUE(ptsTrack->audioSeen());
    // wait for some data callbacks made
    EXPECT_TRUE(audioCatcher->waitForId(streamCatcher->m_audioId, 10 * 1000));
           
    addExpectation<ExactlyOne>(//1
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
        new CallbackChecker::ReceivedHandleRefreshStreams(Param2Check<ABR_STREAM_DETAIL *, const int, DontCheck, CheckNotEqual>(),
        NULL, 0) // Add in the expected subchannels etc. later...
        ),
        3 * usualSegmentDurationMs  // use a less aggressive timeout
        );
    // ABR_STREAMING_READY
    addExpectation<ExactlyOne>(//3
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(false) /* not following flush? */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );

    ::AbrSeek(m_session, 10000, ABR_POSITION_START_POINT);
    ptsTrack->reset();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    
    EXPECT_TRUE(ptsTrack->audioSeen());

    doNormalStopAndDestroy();

    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getVideoPts(), ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
    ABR_PTS_90_KHZ firstPts;
    EXPECT_TRUE(audioCatcher->idSeen(streamCatcher->m_audioId, firstPts));
}


// test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio_Event) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
    
    porting::shared_ptr<CallbackProxy> eventDownloadProxy(static_cast<DownloadObjectProxy*>(new M3U8VODToEventProxy(30000)));
    m_objectDownloadCatcher.addProxy(eventDownloadProxy);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
    ::AbrStart(m_session);

    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000)); 
    
    // wait for some data callbacks made
    EXPECT_TRUE(audioCatcher->waitForId(streamCatcher->m_audioId, 10 * 1000));

    EXPECT_TRUE(ptsTrack->audioSeen());

    doNormalStopAndDestroy();

    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getVideoPts(), ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
    ABR_PTS_90_KHZ firstPts;
    EXPECT_TRUE(audioCatcher->idSeen(streamCatcher->m_audioId, firstPts));
}

struct BlockingEveryOtherAudioProxy : DownloadObjectProxy { /* Will be called when audio file needs to be downloaded. */
private:
    bool makeEmpty;
    porting::list<porting::string> m_blockedUris;
public:
    BlockingEveryOtherAudioProxy(bool firstIsEmpty)
        : makeEmpty(firstIsEmpty)
    {
    }
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE)
    {
        ABR_DOWNLOAD_STATUS result = previousStatus;
        porting::string uri = objectURI;
        bool blocked = false;
        for(porting::list<porting::string>::const_iterator blockedUri = m_blockedUris.begin(); blockedUri != m_blockedUris.end(); ++blockedUri) {
            if(*blockedUri == uri) {
                blocked = true;
                makeEmpty = false;
            }
        }
        
        if(!blocked) {
            if(strstr(objectURI, ".aac") != NULL || strstr(objectURI, ".ts") != NULL) {
                if(makeEmpty) {
                    result = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
                    m_blockedUris.insert(m_blockedUris.end(), uri);
                    blocked = true;
                }
                makeEmpty = !makeEmpty;
            }
        }

        if(blocked) {
            LOG_MESSAGE("BlockingEveryOtherAudioProxy: blocked " + uri);
        }
        return result;
    }
};

template<int N>
struct BlockingNthAudioProxy : DownloadObjectProxy { /* Will be called when audio file needs to be downloaded. */
private:
    /**
     * When N unique downloads have been made, this records the Nth download URI
     * The Nth download URI will then fail with a NOT_FOUND error forever more
     * Once we have blocked a single URI no other URIs are blocked
     */
    porting::string m_blockedUri;
    typedef porting::set<porting::string> UriTracker;
    /// records seen URIs so repeated downloads for same URI are not counted
    UriTracker m_uriTracker;
public:
    int execute(ABR_HTTP_HANDLE downloadHandle, const char *const objectURI, char **objectData, unsigned long *objectDataLength, 
        enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        ABR_DOWNLOAD_STATUS result = previousStatus;
        porting::string uri = objectURI;
        bool blocked = false;

        if(m_blockedUri == uri) {
            // blocked this uri before, block it again
            result = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
            blocked = true;
        } else {
            if(m_blockedUri.empty()) {
                // not blocked anything yet
                if(strstr(objectURI, ".aac") != NULL || strstr(objectURI, ".ts") != NULL) {
                    if(m_uriTracker.upper_bound(uri) == m_uriTracker.end()) {
                        m_uriTracker.insert(uri);
                        if (m_uriTracker.size() == N) { // block this one
                            result = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
                            blocked = true;
                            m_blockedUri = uri;
                            // now we have found the blocked URI we don't need the uri tracker any more
                            m_uriTracker.clear();
                        }
                    }
                }
            }
        }

        if(blocked) {
            LOG_MESSAGE("BlockingNthAudioProxy: blocked " + uri);
        }
        return result;
    }
};

// Test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
// Every second audio chunk starting with FIRST will be missing. Check that the SECOND audio and SECOND video are in sync.
// This triggers multiple downloads as the sync algorithm attempts to find matching audio and video chunks
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio_HalfAudioDropped_StartWithFirst) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Make every second audio chunk missing, starting with the first one
    porting::shared_ptr<CallbackProxy> blockHalfAudio(static_cast<DownloadObjectProxy*>(new BlockingEveryOtherAudioProxy(true)));
    m_objectDownloadCatcher.addProxy(blockHalfAudio);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    // resync after failed download will sometimes deliver a missing chunk, triggering streaming ready again.

    // ABR_STREAMING_READY
    addExpectation<Range<0,2> >(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, DontCheck, CheckEqual>(),
                                                              NULL, static_cast<int>(false) /* not following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), 3 * usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(50 * 1000));

    // wait for some data callbacks made
    EXPECT_TRUE(audioCatcher->waitForId(streamCatcher->m_audioId, 10 * 1000));

    doNormalStopAndDestroy();

    // check the first pair that we caught
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS)); 

    ABR_PTS_90_KHZ firstPts;
    EXPECT_TRUE(audioCatcher->idSeen(streamCatcher->m_audioId, firstPts));
}

// Test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
// Third audio chunk will be missing. Check that the FIRST audio and FIRST video are in sync.
// Does not drop any more audio chunks because that triggers resync of audio and video and outputs less chunks than we want (unpredictable)
// Making the second audio chunk missing causes some unpredictability as we don't know if the missing audio chunk will trigger audio 
// resyncing before or after we sync the first audio and video chunks, by the third audio chunk we expect to be synced and delivering and so
// the result is more predictable.
//
// This test has been disabled until the BufferReceiver-ChunkPreprocessor refactoring is completed as BufferReceiver
// currently downloads every audio chunk and then syncronization is checked. As a result if we've downloaded a lot of 
// chunks and video and audio are not synchronized we run out of buffer and BufferReceiver is blocked. 
// This behaviour causes intermittent failures.
TEST_P(ComponentTestsVodESAudio, DISABLED_GetSomeESAudio_ThirdAudioDropped) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Make third audio chunk missing
    porting::shared_ptr<CallbackProxy> blockHalfAudio(static_cast<DownloadObjectProxy*>(new BlockingNthAudioProxy<3>()));
    m_objectDownloadCatcher.addProxy(blockHalfAudio);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));
    
    // Download failure for third audio chunk will trigger resync

    // ABR_STREAMING_READY
    addExpectation<UptoOne>(//3
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(false) /* not following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs  // most tests need a bigger waiting time than the default one
    );

    // expected chunks are
    // Video, Audio
    // Video, Audio
    // Missing Chunk - Resync | Video?
    // Video, Audio
    EXPECT_TRUE(ptsTrack->waitUntilNVideoAndMAudioSeen(30 * 1000, 3, 3));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

    doNormalStopAndDestroy();

    ABR_PTS_90_KHZ firstPts;
    EXPECT_TRUE(audioCatcher->idSeen(streamCatcher->m_audioId, firstPts));
}

// test that content with Subtitles results in a HandleAllPES callback with audio content, synced with the video (roughly)
// Starting near the end of asset triggers handleEndOfAssetDownload before the audio is downloaded
TEST_P(ComponentTestsVodESAudio, StartNearEndOfVOD) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
    // start new session at end of asset, should get data for last chunk through
    {
        ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

        ABR_SESSION session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
        m_session = session;

        addSubtitlePESSetSourceCheckers();
        addSubtitlePESSetSourceExpectations();

        EXPECT_EQ(0, ::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_END_POINT));
        EXPECT_LE(::AbrGetCurrentPosition(session, ABR_POSITION_END_POINT), 0);

        awaitExpectations();
    }
    
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
    ::AbrStart(m_session);

    awaitExpectations();

    // wait until Start of Chunk callbacks made
    ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000);
    
    EXPECT_TRUE(ptsTrack->audioSeen());
    // wait for some data callbacks made
    EXPECT_TRUE(audioCatcher->waitForId(streamCatcher->m_audioId, 10 * 1000));

    // can stop now that start of chunk calls made and handleAllPes call made
    doNormalStopAndDestroy();

    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getVideoPts(), ptsTrack->getAudioPts(), MAX_PTS_DIFF_MS));
    ABR_PTS_90_KHZ firstPts;
    EXPECT_TRUE(audioCatcher->idSeen(streamCatcher->m_audioId, firstPts));
}

struct BlockingVideoProxy : DownloadProxy { /* Will be called when video file needs to be downloaded. */
private:
    int m_min;
    int m_max;
    int m_counter;

public:
    // accepted min starting from 1
    // accepted max starting from 1 or -1 to block all chunks after min
    BlockingVideoProxy(unsigned int min, unsigned int max) : m_min(min), m_max(max), m_counter(1) {}

    enum ABR_DOWNLOAD_STATUS execute(ABR_HTTP_HANDLE downloadHandle,
                                     const char* const objectURI,
                                     ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                     const abr_uint64_t* byteRangeOffset = NULL,
                                     const abr_uint64_t* byteRangeLength = NULL,
#endif
                                     enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {
        ABR_DOWNLOAD_STATUS result = previousStatus;

        // Block the given video chunks
        if (m_counter >= m_min && (m_counter <= m_max || m_max == -1)) {
            result = ABR_DOWNLOAD_OBJECT_NOT_FOUND;
            DoAbrCancelDownload(downloadHandle);
        }
        m_counter++;
        return result;
    }
};

// Test that content with Audio results in a HandleAllPES callback with audio content, synced with the video (roughly)
// First video chunk will be missing
TEST_P(ComponentTestsVodESAudio, GetSomeESAudio_FirstVideoChunkMissing) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>
                myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Make the first video chunk missing
    porting::shared_ptr<CallbackProxy> blockFirstVideo(static_cast<DownloadProxy*>(new BlockingVideoProxy(1, 1)));
    m_contentDownloadCatcher.addProxy(blockFirstVideo);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    // expected chunks are:
    // Missing Video, Video, Audio, Video, Audio
    EXPECT_TRUE(ptsTrack->waitUntilNVideoAndMAudioSeen(30 * 1000, 2, 2));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS)); // check the first pair that we caught
    
    // wait for some data callbacks made
    EXPECT_TRUE(audioCatcher->waitForId(streamCatcher->m_audioId, 10 * 1000));

    ABR_PTS_90_KHZ firstPts;
    EXPECT_TRUE(audioCatcher->idSeen(streamCatcher->m_audioId, firstPts));

    doNormalStopAndDestroy();
}

// Test for CQ1599963: preProcessAsync callback fails, but we still use the right metadata in handle startOfChunk callback.
TEST_P(ComponentTestsVodESAudio, preProcessFails_rightMetadataInHandleStartOfChunk) {
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsyncFailed;

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
    ::AbrStart(m_session);

    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    EXPECT_TRUE(ptsTrack->audioSeen());

    EXPECT_EQ(0, ptsTrack->getLastVideoSegmentId());
    EXPECT_EQ(16384, ptsTrack->getLastAudioSegmentId());

    doNormalStopAndDestroy();
}

// Check that if some subtitles are missing (or contain no captions for the current time),
// we still sync up OK when they recover.
TEST_P(ComponentTestsVodWebVTT, GetSomeSubtitles_SomeSubtitlesMissing) {

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
    
    // add handler to select streams during DEMUX
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(new selectFirstStreamCatcher()));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);
    
    // make the second subtitle file empty
    WebVTTBlockingSecondSubtitleDownloadProxy *subtitleBlocker =  new WebVTTBlockingSecondSubtitleDownloadProxy();
    porting::shared_ptr<CallbackProxy> blockSomeSubtitles(static_cast<DownloadObjectProxy*>(subtitleBlocker));
    m_objectDownloadCatcher.addProxy(blockSomeSubtitles);

    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());
    
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();
    EXPECT_TRUE(subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000)));
    EXPECT_TRUE(subtitleCatcher->subtitlesHaveBeenSeen());

    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES)); // comparing the last seen video and the last seen subtitle

    // move past the first video chunk
    EXPECT_TRUE(ptsTrack->waitUntilNVideosSeen(30 * 1000, 2));
    // Now let's block the next subtitle chunk
    EXPECT_TRUE(subtitleBlocker->waitUntilSubtitlesBlocked(porting::milliseconds(30 * 1000)));

    EXPECT_FALSE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));

    // Stop blocking
    subtitleCatcher->resetSubtitlesSeen();
    EXPECT_TRUE(subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(100 * 1000)));

    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));

    doNormalStopAndDestroy();
}

TEST_P(ComponentTestsLiveContent, RefreshStreamsIsCalled) {
    if(expectAbleToPlay(GetParam().uri)) {
        ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

        addDeliveryChangeCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

        ::AbrStart(m_session);

        awaitExpectations();

        m_refreshStreamsCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleRefreshStreams(this)));
        addExpectation<ExactlyOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshStreams(Param2Check<ABR_STREAM_DETAIL *, const int, DontCheck, DontCheck>(), NULL, 0)
            )
        );

        ::AbrTriggerStreamRefresh(m_session);
        awaitExpectations();

        doNormalStopAndDestroy();
    }
}

// Test that plays an asset that contains audio and subtitles
TEST_P(ComponentTestsVodSubtitlesAudio, GetSomeAudioAndSubtitles) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);
    awaitExpectations();

    subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastAudioPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES)); // We don't know if we have a video chunk yet, so let's compare subtitles to audio

    ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000);
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

    doNormalStopAndDestroy();
}

// Check that if some subtitle chunks are missing (or contain no captions for the current time),
// we still sync video, audio and subtitles OK when they recover and video and audio stay synced while subtitles are missing.
TEST_P(ComponentTestsVodSubtitlesAudio, GetSomeAudioAndSubtitles_SomeSubtitleChunksMissing) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);
    
    // make the second subtitle file empty
    WebVTTBlockingSecondSubtitleDownloadProxy *subtitleBlocker =  new WebVTTBlockingSecondSubtitleDownloadProxy();
    porting::shared_ptr<CallbackProxy> blockSomeSubtitles(static_cast<DownloadObjectProxy*>(subtitleBlocker));
    m_objectDownloadCatcher.addProxy(blockSomeSubtitles);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);
    awaitExpectations();

    EXPECT_TRUE(subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000)));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastAudioPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES)); // We don't know if we have a video chunk yet (CQ1837962), so let's compare subtitles to audio

    ptsTrack->waitUntilNVideoAndMAudioSeen(60 * 1000, 2, 2); // The first video start chunk sometimes is not delivered (CQ1837962), but by the time we get second audio we should definitely have at least one video!
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

    // Now let's block the next subtitle chunk
    EXPECT_TRUE(subtitleBlocker->waitUntilSubtitlesBlocked(porting::milliseconds(50 * 1000)));

    // Subtitles out of sync, the rest in sync
    EXPECT_FALSE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS)); // audio and video should still be in sync

    // Stop blocking subtitles
    subtitleCatcher->resetSubtitlesSeen();
    EXPECT_TRUE(subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(60 * 1000)));

    // All in sync again
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

    doNormalStopAndDestroy();
}

// Check that if the second audio chunk is missing (or contain no captions for the current time),
// we still sync video, audio and subtitles OK when audio recovers
TEST_P(ComponentTestsVodSubtitlesAudio, GetSomeAudioAndSubtitles_BlockSecondAudio) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));

    SubtitleCatcher *subtitleCatcher = new SubtitleCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(subtitleCatcher));

    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Block the second audio chunk
    porting::shared_ptr<CallbackProxy> blockSecondfAudio(static_cast<DownloadObjectProxy*>(new BlockingNthAudioProxy<2>()));
    m_objectDownloadCatcher.addProxy(blockSecondfAudio);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);

    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));

    // Audio and video are in sync
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));
    // Mising audio segment is not delivered, so expected sequence is
    // Video, Audio, Subtitle
    // Video
    // Audio, Video
    // Subtitle, Audio, Video
    // Wait for second video chunk to arrive before testing audio sync for 3rd video chunk
    EXPECT_TRUE(ptsTrack->waitUntilNVideosSeen(30 * 1000, 2));

    // Wait for subtitles and next audio and video and check everything again
    subtitleCatcher->resetSubtitlesSeen();
    ptsTrack->reset();
    EXPECT_TRUE(subtitleCatcher->waitUntilSubtitlesSeen(porting::milliseconds(30 * 1000)));
    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    EXPECT_TRUE(ptsTrack->waitUntilNVideoAndMAudioSeen(30 * 1000, 2, 2));

    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), subtitleCatcher->lastSeenSubtitlePts, MAX_PTS_DIFF_MS_FOR_SUBTITLES));
    EXPECT_TRUE(twoPtsValuesAreInSync(ptsTrack->getLastVideoPts(), ptsTrack->getLastAudioPts(), MAX_PTS_DIFF_MS));

    doNormalStopAndDestroy();
}


// Tests the API method AbrQuerySourceUri. 
// No chunks should be delivered and the refreshSubchannels callback should be raised normally.
TEST_P(ComponentTestsShortFileContent, CallAbrQuerySourceUri) {
    if(expectAbleToPlay(GetParam().uri)) {
        // Add refreshSubchannels proxy
        porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        // Add a No Connection Status checker
        porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
        m_statusCatcher.addProxy(statusCatcher);

        // Add StreamingReady expectation
        m_streamingReadyCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleStreamingReady(this)));

        addExpectation<None>(  // None streamingReady callback will be sent
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleStreamingReady(
                    Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                    NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
            ), usualSegmentDurationMs
        );

        // Add refreshSubchannels expectation
        m_refreshSubChannelsCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleRefreshSubchannels(this)));

        addExpectation<AtLeastOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshSubchannels(
                    Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                    NULL, 0, 0) // Add in the expected subchannels etc. later...
            )
        );
        
        // Add refreshStreams expectation
        m_refreshStreamsCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleRefreshStreams(this)));
        // Since this doesn't include EXT-X-MEDIA data this should be a NULL stream callback
        addExpectation<AtLeastOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshStreams(
                    Param2Check<ABR_STREAM_DETAIL *, const int, CheckEqual, CheckEqual>(), NULL, 0)
            )
        );

        // Create session
        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

        // Ask for asset info
        EXPECT_EQ(0, ::AbrQuerySourceUri(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));
        ASSERT_NE(static_cast<badFormatStatusCatcher*>(statusCatcher.get())->m_badFormatStatusReceived, expectAbleToPlay(GetParam().uri));

        addDeliveryChangeCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

        ::AbrStart(m_session);
        awaitExpectations();

        sleep(5);

        // Stop
        doNormalStopAndDestroy();
    }
}

// This test seeks out of bounds while in stop mode, with burst larger than a segment's length. 
// handleStreamingReady and endOfContent notifications should be sent. CQ2070111.
TEST_P(ComponentTestsLongBurst, JumpToOutOfBoundsWhileStopped_CorrectNotificationSent) {

    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
    ::AbrStart(m_session);
    awaitExpectations();

    sleep(10);

    addStopSequenceCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_DELIVERING, ABR_DELIVERY_MODE_NOT_DELIVERING);

    // Sending streaming ready after stopping
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(false) /* not following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs
    );

    ::AbrStop(m_session, 0);
    awaitExpectations();


    // Now let's seek out of bounds. We will publish an end of stream segment, and should raise streamingReady (so this segment can be delivered).
    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleStreamingReady(Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                                                              NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
        ), usualSegmentDurationMs
    );

    ::AbrSeek(m_session, 12000000, ABR_POSITION_REVIEW_BUFFER_START); // out of bounds
    awaitExpectations();

    // As we received streamingReady, let's start ABR. We should then be able to send endOfContent.

    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    m_endOfContentCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleEndOfContent(this)));

    addExpectation<ExactlyOne>(
        porting::shared_ptr<CallbackChecker::ReceivedCallback>(
            new CallbackChecker::ReceivedHandleEndOfContent()
        )
    );
    ::AbrStart(m_session);
    awaitExpectations();

    ::AbrDestroySession(m_session);
    m_session = NULL;
}

// Test scenario: we are downloading from a higher bitrate. We cannot find the next segment in the manifest after reloading, so buffer starts to underflow.
// When we cannot sustain the current rate anymore, so we should choose a lower bitrate (which might contain the segment we need).
// CQ1595564.
TEST_P(ComponentTestsOnlyForHls, BufferUnderflow_tryLowerBitrate) {

    if (expectAbleToPlay(GetParam().uri)) {
        // Vod to Live conversion. Use a proxy that will stop updating the manifest after a few reloads.
        porting::shared_ptr<CallbackProxy> stopAdvancingManifestProxy = porting::shared_ptr<CallbackProxy>(static_cast<CallbackProxy *>(new M3U8ReloadProxyStopAdvancingManifest(time(0), 3, 5, GetParam().uri.c_str())));
        m_objectDownloadCatcher.addProxy(stopAdvancingManifestProxy);

        // Create session
        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));
        EXPECT_EQ(::AbrSetSourceURI(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
        EXPECT_EQ(::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT),0);

        addDeliveryChangeCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);
        ::AbrStart(m_session);
        awaitExpectations();

        // When we won't be able to find the next segment anymore, the buffer content will drop. We should then reload the main manifest (and probably choose a lower bitrate).
        int sleepCount = 0;

        while (!static_cast<M3U8ReloadProxyStopAdvancingManifest*>(stopAdvancingManifestProxy.get())->sawBitrateDrop() && (sleepCount < 100)) {
            sleep(1);
            sleepCount++;
        }

        // Let's check that a lower bitrate has been used.
        EXPECT_TRUE(static_cast<M3U8ReloadProxyStopAdvancingManifest*>(stopAdvancingManifestProxy.get())->sawBitrateDrop());

        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

// This test simulates playback of a descypted content
TEST_P(ComponentTestsEncryptFakeContent, SideLoadedPlayback) {

    struct ModifyDownloadCyclicObject : public DownloadProxy {
        enum ABR_DOWNLOAD_STATUS execute (ABR_HTTP_HANDLE downloadHandle,
                                          const char* const objectURI,
                                          ABR_CIRCULAR_BUFFER_ENTRY* objectData,
#ifdef ABR_BYTE_RANGE_SUPPORTED
                                          const abr_uint64_t* byteRangeOffset = NULL,
                                          const abr_uint64_t* byteRangeLength = NULL,
#endif
                                          enum ABR_DOWNLOAD_STATUS previousStatus = ABR_DOWNLOAD_COMPLETE) {

            // overwrite p_buff in order NOT to have iso13818_1::SYNC_BYTE
            for (size_t i=0; i<objectData->buff_length; ++i) {
                objectData->p_buff[i] ^= 0x40;
            }
            return previousStatus;
        }
    };

    struct MyStartOfChunkDownload: public CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> {
        MyStartOfChunkDownload() {}
        void execute(ABR_SESSION session, const ABR_CHUNK_INFO* const chunkInfo) {
            // Check with the initialisation vector from m3u8 document
            const unsigned char iv[] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                        0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};

            EXPECT_EQ(16, chunkInfo->_info.initialisationVectorLength);
            EXPECT_EQ(0, memcmp((void*)&chunkInfo->_info.initialisationVector[0], (void*)&iv[0], 16));
            EXPECT_EQ(0x00, chunkInfo->_info.ecmPolarity);
        }
    };
    porting::shared_ptr<CallbackProxy> myStartOfChunkDownload(static_cast<CallbackProxy *>(new MyStartOfChunkDownload()));
    m_startOfChunkCatcher.addProxy(myStartOfChunkDownload);

    // Add preProcessAsync callback with PREPROCESSING_NOT_DONE result
    m_callbacks._network._preProcessAsync = &proxyPreProcessAsyncFailed;

    // Change the buffer to make the content not clear.
    m_contentDownloadCatcher.addProxy(porting::shared_ptr<CallbackProxy>(static_cast<DownloadProxy*>(new ModifyDownloadCyclicObject())));

    porting::shared_ptr<CallbackProxy> myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // Create session
    ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());

    // Start
    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

    ::AbrStart(m_session);
    awaitExpectations();

    sleep(20);

    // Stop
    doNormalStopAndDestroy();

}

// Struct to check if the ID3 headers are passed through the handleAllPes callback
struct ID3PesCatcher : public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> {
    ID3PesCatcher() : 
        hasID3Header(false),
        callbackIsCalled(false) {}

    void execute (ABR_SESSION session, const ABR_PES *const data) {
        const unsigned char ID3[] = {0x49, 0x44, 0x33}; // This is {'I','D','3'}
        if (0 == memcmp((void*)&data->_data->_data[0], (void*)&ID3[0], 3)) {
            hasID3Header = true;
        }
        callbackIsCalled = true;
        m_condition.notify_all();
    }

    bool waitForAllPesCallback(porting::milliseconds timeoutMs) {
        porting::mutex::scoped_lock l(m_mutex);
        m_condition.timed_wait(l, timeoutMs);
        return callbackIsCalled;
    }

    bool hasID3Header;
    bool callbackIsCalled;
    porting::mutex m_mutex;
    porting::condition m_condition;
};

// This test checks the transmission of the ID3 headers through the handleAllPes
// callback when the 2nd bit of sessionConfig._metadataParsingControl is not set.
TEST_P(ComponentTestsVodESAudio, CheckID3HeadersWithoutStrippedConfig) {

    ID3PesCatcher *audioCatcher = new ID3PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
    ::AbrStart(m_session);
    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    EXPECT_TRUE(audioCatcher->waitForAllPesCallback(porting::milliseconds(30 * 1000)));
    EXPECT_TRUE(ptsTrack->audioSeen());

    doNormalStopAndDestroy();

    EXPECT_TRUE(audioCatcher->hasID3Header);
}

// This test checks the transmission of the ID3 headers through the handleAllPes
// callback when the 2nd bit of sessionConfig._metadataParsingControl is set.
TEST_P(ComponentTestsVodESAudio, CheckID3HeadersWithStrippedConfig) {

    ID3PesCatcher *audioCatcher = new ID3PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Set the ID3HeaderStripped config option
    ABR_SESSION_CONFIG configCopy = GetParam().config;
    configCopy._metadataParsingControl |= ABR_METADATA_PARSE_ID3_HEADER_STRIPPED;

    // similar to subtitles handling
    ASSERT_EQ(m_session, static_cast<ABR_SESSION>(NULL));

    ABR_SESSION session = ::AbrCreateSession(m_callbacks, configCopy);
    ASSERT_NE(session, static_cast<ABR_SESSION>(NULL));
    m_session = session;

    addSubtitlePESSetSourceCheckers();
    addSubtitlePESSetSourceExpectations();

    EXPECT_EQ(::AbrSetSourceURI(session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT),0);
    EXPECT_EQ(::AbrGetCurrentPosition(session,ABR_POSITION_START_POINT),0);

    awaitExpectations();

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);
   
    ::AbrStart(m_session);
    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilAudioAndVideoSeen(30 * 1000));
    EXPECT_TRUE(audioCatcher->waitForAllPesCallback(porting::milliseconds(30 * 1000)));
    EXPECT_TRUE(ptsTrack->audioSeen());

    doNormalStopAndDestroy();

    EXPECT_FALSE(audioCatcher->hasID3Header);
}

// Audio segments should be discarded when their matching video segments are missing and
// if at least one not missing video segment has been delivered until then.
// If no not missing segments are delivered until then, the audio segments are going to be discarded
// when the next not missing segment will be delivered.
// The test checks that when only one video is delivered and the others are missing then only one audio is delivered.
TEST_P(ComponentTestsVodESAudio, DiscardAudioIfVideoMissingAndMaxBufferLevel) {

    PesCatcher *audioCatcher = new PesCatcher();
    m_handleAllPESCatcher.addProxy(porting::shared_ptr<CallbackProxy>(audioCatcher));
    
    // only select lowest subchannel
    porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
    m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

    // add handler to select streams during DEMUX
    selectFirstStreamCatcher *streamCatcher = new selectFirstStreamCatcher();
    porting::shared_ptr<CallbackProxy> myStreamsCatcher(static_cast<RefreshStreamsProxy*>(streamCatcher));
    m_refreshStreamsCatcher.addProxy(myStreamsCatcher);

    StartOfChunkPtsTrack *ptsTrack =  new StartOfChunkPtsTrack();
    porting::shared_ptr<CallbackProxy> startOfChunkPtsTrack(static_cast<StartOfChunkProxy*>(ptsTrack));
    m_startOfChunkCatcher.addProxy(startOfChunkPtsTrack);

    // Make all the video chunks missing starting from the second
    porting::shared_ptr<CallbackProxy> blockAllTheVideoChunks(static_cast<DownloadProxy*>(new BlockingVideoProxy(2, -1)));
    m_contentDownloadCatcher.addProxy(blockAllTheVideoChunks);

    // similar to subtitles handling
    ASSERT_NO_FATAL_FAILURE(doNormalPlusSubtitlePESCreateAndSetSource());

    addDeliveryChangeCheckers();
    addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING, usualSegmentDurationMs);

    ::AbrStart(m_session);
    awaitExpectations();

    EXPECT_TRUE(ptsTrack->waitUntilNVideoAndMAudioSeen(30 * 1000, 1, 1));
    
    // wait for some data callbacks made
    EXPECT_TRUE(audioCatcher->waitForId(streamCatcher->m_audioId, 10 * 1000));

    // We should get 1 video and 1 audio segments. 
    // All the audio segments after the first one are discarded
    // because all the video segments after the first are missing.
    EXPECT_EQ(1, ptsTrack->numAudioChunksSeen());
    EXPECT_EQ(1, ptsTrack->numVideoChunksSeen());

    doNormalStopAndDestroy();
}
    
// Tests the results of API method AbrQuerySourceUri. 
// No chunks should be delivered and the refreshSubchannels callback should be raised normally.
TEST_P(ComponentTestsVodSubtitlesAudio, CallAbrQuerySourceUri) {
    if(expectAbleToPlay(GetParam().uri)) {
        // Add refreshSubchannels proxy
        porting::shared_ptr<CallbackProxy>myFilterChannel(static_cast<RefreshSubchannelsProxy*>(new filterChannelCallbackProxy()));
        m_refreshSubChannelsCatcher.addProxy(myFilterChannel);

        // Add a No Connection Status checker
        porting::shared_ptr<CallbackProxy> statusCatcher(new badFormatStatusCatcher());
        m_statusCatcher.addProxy(statusCatcher);

        // Add StreamingReady expectation
        m_streamingReadyCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleStreamingReady(this)));

        addExpectation<None>(  // None streamingReady callback will be sent
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleStreamingReady(
                    Param3Check<const ABR_CHUNK_INFO * const, const int, const int, DontCheck, CheckEqual, CheckEqual>(),
                    NULL, static_cast<int>(true) /* following flush */, static_cast<int>(false) /* not following ecm/psi change */)
            ), usualSegmentDurationMs
        );

        // Add refreshSubchannels expectation
        m_refreshSubChannelsCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleRefreshSubchannels(this)));

        addExpectation<AtLeastOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshSubchannels(
                    Param3Check<ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long, DontCheck, CheckNotEqual, CheckNotEqual>(),
                    NULL, 0, 0) // Add in the expected subchannels etc. later...
            )
        );
        
        // Add refreshStreams expectation
        m_refreshStreamsCatcher.addProxy(porting::shared_ptr<CallbackProxy>(new handleRefreshStreams(this)));

        addExpectation<AtLeastOne>(
            porting::shared_ptr<CallbackChecker::ReceivedCallback>(
                new CallbackChecker::ReceivedHandleRefreshStreams(
                    Param2Check<ABR_STREAM_DETAIL *, const int, CheckNonZero, CheckNonZero>(), NULL, 0)
            )
        );

        // Create session
        m_session = ::AbrCreateSession(m_callbacks, GetParam().config);
        ASSERT_NE(m_session, static_cast<ABR_SESSION>(NULL));

        // Ask for asset info
        EXPECT_EQ(0, ::AbrQuerySourceUri(m_session, GetParam().uri.c_str(), 0, ABR_POSITION_START_POINT));

        EXPECT_EQ(0, ::AbrGetCurrentPosition(m_session,ABR_POSITION_START_POINT));
        ASSERT_NE(static_cast<badFormatStatusCatcher*>(statusCatcher.get())->m_badFormatStatusReceived, expectAbleToPlay(GetParam().uri));

        addDeliveryChangeCheckers();
        addDeliveryChangeExpectations(ABR_DELIVERY_MODE_NOT_DELIVERING, ABR_DELIVERY_MODE_DELIVERING);

        ::AbrStart(m_session);
        awaitExpectations();

        sleep(5);

        // Stop
        doNormalStopAndDestroy();
    }
}

TEST_P(ComponentTestsShortFileContent, WP3041_statisticsTest) {

    if (expectAbleToPlay(GetParam().uri)) {

        // Catcher to check statistics values
        porting::shared_ptr<CallbackProxy> statisticsCatcher(new StatisticsCatcher());
        m_statisticsCatcher.addProxy(statisticsCatcher);

        ASSERT_NO_FATAL_FAILURE(doNormalCreateAndSetSource());
        ::AbrStart(m_session);

        // wait for some bytes to be acquired, should take less than 2 seconds
        EXPECT_TRUE(static_cast<StatisticsCatcher *>(statisticsCatcher.get())->waitAcquiredBytesChange(20000));

        EXPECT_EQ(true, static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_bufferFullnessPercentageHasGrown); // Buffer fullness has changed from 0 to some positive number

        // check that the uri was set correctly in the stream statistics - we only care about m3u8 for now
        if (GetParam().uri == "file://TestSource/test.m3u8") {
            char const *statsUri = static_cast<StatisticsCatcher *>(statisticsCatcher.get())->m_uri.c_str();
            int posLastSlash = GetParam().uri.rfind('/');
            porting::string stem = GetParam().uri.substr(0, posLastSlash + 1);
            porting::vector<porting::string>::const_iterator mediaPlayList;
            bool uri_matches_statistics = false;
            for (mediaPlayList = GetParam().mediaPlaylists.begin(); mediaPlayList != GetParam().mediaPlaylists.end(); ++mediaPlayList) {
                porting::string uri = stem + *mediaPlayList;
                if (strcmp(uri.c_str(), statsUri) == 0) {
                    uri_matches_statistics = true;
                    break;
                }
            }
            EXPECT_TRUE(uri_matches_statistics);
        }

        ::AbrStop(m_session, ABR_STOP_MOSTLY);

        ::AbrDestroySession(m_session);
        m_session = NULL;
    }
}

INSTANTIATE_TEST_CASE_P(ComponentTests, ComponentTests, testing::ValuesIn(getConfigsAndUris()));
INSTANTIATE_TEST_CASE_P(ComponentTestsShortFileContent, ComponentTestsShortFileContent, testing::ValuesIn(getConfigsAndUris(SHORT_FILE_CONTENT)));
INSTANTIATE_TEST_CASE_P(ComponentTestsIsoBmffFileDelivery, ComponentTestsIsoBmffFileDelivery, testing::ValuesIn(getConfigsAndUris(DASH_ISOBMFF_VOD_CONTENT)));
INSTANTIATE_TEST_CASE_P(ComponentTestsOnlyForHls, ComponentTestsOnlyForHls, testing::ValuesIn(getConfigsAndUris(ONLY_FOR_HLS)));
INSTANTIATE_TEST_CASE_P(ComponentTestsLiveContent, ComponentTestsLiveContent, testing::ValuesIn(getConfigsAndUris(LIVE_CONTENT)));
INSTANTIATE_TEST_CASE_P(ComponentTestsLiveM3u8, ComponentTestsLiveM3u8, testing::ValuesIn(getConfigsAndUris(LIVE_M3U8)));
INSTANTIATE_TEST_CASE_P(ComponentTestsEncryptFakeContent, ComponentTestsEncryptFakeContent, testing::ValuesIn(getConfigsAndUris(ENCRYPT_FAKE_CONTENT)));
#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
// redirection tests need AbrGetResponseHeader function to be defined
INSTANTIATE_TEST_CASE_P(ComponentTestsLiveRedirectedM3u8, ComponentTestsLiveRedirectedM3u8, testing::ValuesIn(getConfigsAndUris(LIVE_M3U8_REDIRECTED)));
INSTANTIATE_TEST_CASE_P(ComponentTestsLiveRedirected, ComponentTestsLiveRedirected, testing::ValuesIn(getConfigsAndUris(LIVE_REDIRECTED)));
INSTANTIATE_TEST_CASE_P(ComponentTestsVodDashRedirected, ComponentTestsVodDashRedirected, testing::ValuesIn(getConfigsAndUris(VOD_DASH_REDIRECTED)));
#endif
INSTANTIATE_TEST_CASE_P(InstanceName, ComponentTestsScrambledContent, testing::ValuesIn(getConfigsAndUris(SCRAMBLED_CONTENT)));
INSTANTIATE_TEST_CASE_P(ComponentTestsDownload, ComponentTestsDownload, testing::ValuesIn(getConfigsAndUris(DOWNLOAD_CONTENT)));
INSTANTIATE_TEST_CASE_P(ComponentTestsNotExistingManifest, ComponentTestsNotExistingManifest, testing::ValuesIn(getConfigsAndUris(NOT_EXISTING_MANIFEST)));
#if defined (ABR_ENABLE_DASH_MPD_SUPPORT) && defined (ABR_ENABLE_HLS_M3U8_SUPPORT)
INSTANTIATE_TEST_CASE_P(ComponentTestsFourInstances, ComponentTestsFourInstances, testing::ValuesIn(getConfigsAndUris(FOUR_INSTANCES)));
#endif
#if defined (ABR_ENABLE_HLS_M3U8_SUPPORT)
// If we don't have HLS support, webvtt tests won't get very far
INSTANTIATE_TEST_CASE_P(ComponentTestsVodWebVTT, ComponentTestsVodWebVTT, testing::ValuesIn(getConfigsAndUris(VOD_WEBVTT)));
INSTANTIATE_TEST_CASE_P(ComponentTestsVodESAudio, ComponentTestsVodESAudio, testing::ValuesIn(getConfigsAndUris(VOD_MULTI_AUDIO)));
INSTANTIATE_TEST_CASE_P(ComponentTestsVodSubtitlesAudio, ComponentTestsVodSubtitlesAudio, testing::ValuesIn(getConfigsAndUris(VOD_SUBTITLES_MULTI_AUDIO)));
INSTANTIATE_TEST_CASE_P(ComponentTestsLongBurst, ComponentTestsLongBurst, testing::ValuesIn(getConfigsAndUris(LONG_BURST)));
#endif
#ifndef STUPID_WINDOWS_TYPES_ONLY_IM_AFRAID
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
INSTANTIATE_TEST_CASE_P(ComponentTestsMSSSContent, ComponentTestsMSSSContent, testing::ValuesIn(getConfigsAndUris(MS_SMOOTH_STREAMING_CONTENT)));
INSTANTIATE_TEST_CASE_P(ComponentTestsMSSSLiveContent, ComponentTestsMSSSLiveContent, testing::ValuesIn(getConfigsAndUris(MS_SMOOTH_STREAMING_LIVE_CONTENT)));
#endif
#endif

}

