/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef COMPONENTTESTS_H
#define COMPONENTTESTS_H

#include "ABR.h"
#include "DeliveryClock.h"
#include "SystemCounter.h"
#include "ClockProvider.h"
#include "Configs.h"
#include "Frameworks/CallbackProxy.h"
#include "Frameworks/CallbackProxySingleton.h"
#include "Frameworks/CallbackMonitor.h"
#include "ThreadObject.h"
#include "gtest/gtest.h"
#include "ComponentTestProxies.h"
#include "M3u8Tag.h"
#include "ID3TagParser.h"

static const int usualSegmentDurationMs = 5000;
typedef unsigned char byte; // put in global namespace to avoid ambiguity with other byte typedefs

// Key for the encrypted test content
static std::vector<byte> testDecryptionKey = abr::porting::list_of<unsigned char>(0x72)(0x30)(0x37)(0xFA)(0x32)(0x85)(0x8F)(0x50)(0xC7)(0x9D)(0x1D)(0x2A)(0xF8)(0xB6)(0x10)(0x74);

/**
 * @returns the name of the current test, only valid if called within a test function
 */
std::string GetCurrentTestName();

/**
 * A few of our tests work with a sync http client but have features that have not been implemented for the async http client
 * These may be missing features in the ABR Client or in the test framework
 * By default these tests return early if an async http client is enabled, appearing to pass the test.
 * Defining the macro below changes this to fail the test so the missing features can be easily recognised
 */
//#define DISABLED_ASYNC_TESTS_ARE_FAILURES

#ifdef DISABLED_ASYNC_TESTS_ARE_FAILURES
#define FAIL_DISABLED_TEST() FAIL() << "Test disabled " << GetCurrentTestName()
#else
#define FAIL_DISABLED_TEST() SUCCEED() << "Ignoring test " << GetCurrentTestName()
#endif

namespace abr {

    void proxyFlushChunkTokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY* tokens, int tokenCount);
    void proxyHandleTick(ABR_SESSION session, const ABR_PTS_90_KHZ tick);

    extern ClockProvider *clockProvider;


struct PositionNotify {
    PositionNotify()
        : m_position(0)
        , m_session(NULL)
    {}

    int m_position;
    ABR_SESSION m_session;
    abr::porting::mutex m_lock;
    abr::porting::condition m_cond;
};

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

    template<typename T1, typename T2, typename T3>
    static void makeCall(T1 p1, T2 p2, T3 p3) {
        doMakeCall(new T(p1, p2, p3));
    }

    template<typename T1, typename T2, typename T3, typename T4>
    static void makeCall(T1 p1, T2 p2, T3 p3, T4 p4) {
        doMakeCall(new T(p1, p2, p3, p4));
    }

    void operator()() {
        this->exec();
        this->suicideButNicely();
    }

private:
    static void doMakeCall(T *p) {
        p->takeOwnership();
    }

    void takeOwnership() {
        abr::ThreadObject<AsynchronousCall<T> >::start(*this);
        abr::ThreadObject<AsynchronousCall<T> >::detach();
        porting::mutex::scoped_lock l(m_callIsMoribund);
        m_moribund = true;
        m_condMoribund.notify_one();
    }

    virtual void exec() = 0;

    void suicideButNicely() {
        {
            porting::mutex::scoped_lock l(m_callIsMoribund);
            m_condMoribund.wait(l, porting::make_until_true(m_moribund));
        }
        delete this;
    }

    porting::mutex m_callIsMoribund;
    porting::condition m_condMoribund;
    Primitive<bool, false> m_moribund;
};

class AsyncGetPosition : public AsynchronousCall<AsyncGetPosition> {
public:
    AsyncGetPosition(porting::shared_ptr<PositionNotify> positionNotify, enum ABR_POSITION_TYPE positionMode, long milliSecondsDelay)
        : m_positionNotify(positionNotify)
        , m_positionMode(positionMode)
        , m_milliSecondsDelay(milliSecondsDelay)
    {}
private :
    virtual void exec() {
        ASSERT_NE(m_positionNotify->m_session, static_cast<ABR_SESSION>(NULL));
        abr::porting::sleep(m_milliSecondsDelay);
        abr::porting::mutex::scoped_lock l(m_positionNotify->m_lock);
        m_positionNotify->m_position = ::AbrGetCurrentPosition(m_positionNotify->m_session, m_positionMode);
        m_positionNotify->m_cond.notify_all();
    }

    porting::shared_ptr<PositionNotify> m_positionNotify;
    enum ABR_POSITION_TYPE m_positionMode;
    long m_milliSecondsDelay;
};

int proxyPreProcessAsync(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result);

int fakeProxyPreProcessAsync(ABR_SESSION session,
                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                          const unsigned char *const sourceData,
                          unsigned char *const intermediateBuffer,
                          unsigned char *const destinationBuffer,
                          const unsigned long dataLength,
                          ABR_PREPROCESS_RESULT *const result);


// Select first A/V indexes from list of streams
struct selectFirstStreamCatcher: public RefreshStreamsProxy {

    void execute (ABR_SESSION session, ABR_STREAM_DETAIL* streams, const int noOfStreams) {
        int videoSeq = 0, audioSeq = 0, subsSeq = 0;

        for (int i = 0; i < noOfStreams; i++){
            streams[i]._isSelected = IGNORE_STREAM;

            switch (streams[i]._type) {
                case ABR_STREAM_VIDEO:
                    if(videoSeq == m_requiredVideoSeq) {
                        streams[i]._isSelected = USE_STREAM;
                        m_videoId = streams[i]._id;
                    }
                    videoSeq++;
                    break;
                case ABR_STREAM_AUDIO:
                    if(audioSeq == m_requiredAudioSeq) {
                        streams[i]._isSelected = USE_STREAM;
                        m_audioId = streams[i]._id;
                    }
                    audioSeq++;
                    break;
                case ABR_STREAM_SUBTITLE:
                    if(subsSeq == m_requiredSubsSeq) {
                        streams[i]._isSelected = USE_STREAM;
                        m_subsId = streams[i]._id;
                    }
                    subsSeq++;
                    break;
                default:
                    // default case ignored, comment required by Klocwork/MISRA
                    break;
            }
        }
    }

    int getVideoId() {
        porting::mutex::scoped_lock l(m_mutex);
        return m_videoId;
    }
    int getAudioId() {
        porting::mutex::scoped_lock l(m_mutex);
        return m_audioId;
    }
    int getSubsId() {
        porting::mutex::scoped_lock l(m_mutex);
        return m_subsId;
    }
    void setRequiredVideoSeq(int requiredVideoSeq) {
        porting::mutex::scoped_lock l(m_mutex);
        m_requiredVideoSeq = requiredVideoSeq;
    }
    void setRequiredAudioSeq(int requiredAudioSeq) {
        porting::mutex::scoped_lock l(m_mutex);
        m_requiredAudioSeq = requiredAudioSeq;
    }
    void setRequiredSubsSeq(int requiredSubsSeq) {
        porting::mutex::scoped_lock l(m_mutex);
        m_requiredSubsSeq = requiredSubsSeq;
    }

private:
    porting::mutex m_mutex;

    Primitive<abr_uint16_t,0> m_videoId;
    Primitive<abr_uint16_t,0> m_audioId;
    Primitive<abr_uint16_t,0> m_subsId;

    Primitive<abr_uint16_t,0> m_requiredVideoSeq;
    Primitive<abr_uint16_t,0> m_requiredAudioSeq;
    Primitive<abr_uint16_t,0> m_requiredSubsSeq;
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

        LOG_MESSAGE("From " + porting::lexical_cast<porting::string>(noOfStreams) +
            " streams selected : video stream " + ((video_index > -1) ? porting::lexical_cast<porting::string>(video_index) : "NONE") +
            " : audio stream " + ((audio_index > -1) ? porting::lexical_cast<porting::string>(audio_index) : "NONE") +
            " : text stream " + ((text_index > -1) ? porting::lexical_cast<porting::string>(text_index) : "NONE"));
    }
};

::testing::AssertionResult twoPtsValuesAreInSync(ABR_PTS_90_KHZ pts1, ABR_PTS_90_KHZ pts2, DurationMs rangeInMs);



class SessionInfo {
public:
    SessionInfo(ABR_SERIALISE_SESSION_TYPE sessionType, abr_uint32_t state, BitsPerSecond bps):
        m_len(sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t) + sizeof(BitsPerSecond)), m_sessionType(sessionType), m_state(state), m_bps(bps) {
        memcpy(m_buff, &m_sessionType, sizeof(ABR_SERIALISE_SESSION_TYPE));
        memcpy(m_buff + sizeof(ABR_SERIALISE_SESSION_TYPE), &m_state, sizeof(abr_uint32_t));
        memcpy(m_buff + sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t), &m_bps, sizeof(BitsPerSecond));
    }
    void setState(abr_uint32_t state) {
        m_state = state;
        memcpy(m_buff + sizeof(ABR_SERIALISE_SESSION_TYPE), &m_state, sizeof(abr_uint32_t));
    }
    void setBps(BitsPerSecond bps) {
        m_bps = bps;
        memcpy(m_buff + sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t), &m_bps, sizeof(BitsPerSecond));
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

    const BitsPerSecond& bps() const {
        return m_bps;
    }
private:
    size_t m_len;
    ABR_SERIALISE_SESSION_TYPE m_sessionType;
    abr_uint32_t m_state;
    BitsPerSecond m_bps;
    char m_buff[sizeof(ABR_SERIALISE_SESSION_TYPE) + sizeof(abr_uint32_t) + sizeof(BitsPerSecond)];
};


class ComponentTests : public ::testing::TestWithParam<ConfigAndUri> {
public:
    ComponentTests();
    ~ComponentTests();

    void SetDefaultCallbacks();

 /*   void addSetSourceCheckers();
    void addSetSourceExpectations();
    void addSetSourceExpectationsForNDSDownload();
    void addSetSourceExpectationsForSSDownload();
    void addPESSetSourceCheckers();
    void addPESSetSourceExpectations();
    void addSubtitlePESSetSourceCheckers();
    void addSubtitlePESSetSourceExpectations(bool pesDataIsSelected=true);
    void addDeliveryChangeCheckers();
    void addDeliveryChangeExpectations(const ABR_DELIVERY_MODE from, const ABR_DELIVERY_MODE to, int timeoutMs = 1000);
    void addStopSequenceCheckers();
    void addStopSequenceExpectations();
    void addDownloadCheckers();*/

    bool expectAbleToPlay(porting::string uriStr);

   // void doCreateAndSetSourceInvalidManifest();

  //  void doPESDeliveryCreateAndSetSource();
    void doNormalStopAndDestroy();

    void waitForDeliveryModeChange(const ABR_DELIVERY_MODE from, const ABR_DELIVERY_MODE to, int timeoutMs = 1000);
    void doNormalMediaStreamerCreateAndSetSource();
    void basicStreamingTest(bool bTestPosition = false);
    void useSystemClockDrivenPts();
/*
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

    struct WaitableStatusCatcher : public StatusCatcher {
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
            return m_condition.timed_wait(lock, timeout, porting::make_until_true(m_statusReceived));
        }
    private:
        porting::mutex m_mutex;
        porting::condition m_condition;
    };

    struct FailTestStatusCatcher : public StatusCatcher {
        FailTestStatusCatcher(const ABR_STATUS& expectedStatus) : StatusCatcher(expectedStatus) {}

        void execute (ABR_SESSION session, const ABR_STATUS status) {
            StatusCatcher::execute(session, status);
            if ((status == m_expectedStatus) && m_shouldFail) {
                FAIL() << "Received status " << m_expectedStatus << " when not allowed in test.";
            }
        }

        void setFailure(bool shouldFail) {
            m_shouldFail = shouldFail;
            m_statusReceivedCount = 0;
        }

    private:
        Primitive<bool, true> m_shouldFail;
    };
*/
    struct ComponentTestsInstancePtr {
        ComponentTestsInstancePtr(ComponentTests * parent) : m_parent(parent) {}
        ComponentTests * m_parent;
    };
    /**
    * A callback made when an asset content download is about to start.  This
    * callback provides details about the asset, such as the asset type and duration.
    * @param session The associated ABR session.
    * @param assetInfo ABR_ASSET_INFO structure containing details of this asset.
    */
    struct StartOfAssetDownloadCatcher : public CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO *>, public ComponentTestsInstancePtr {
        StartOfAssetDownloadCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
            CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO *>::execute(session, assetInfo);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_START_OF_ASSET_DOWNLOAD);
        }
    };

    /**
    * A callback made when an asset download has completed.
    * @param session The associated ABR session.
    */
    struct EndOfAssetDownloadCatcher : public CallbackProxy1<ABR_END_OF_ASSET_DOWNLOAD, ABR_SESSION>, public ComponentTestsInstancePtr {
        EndOfAssetDownloadCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session) {
            CallbackProxy1<ABR_END_OF_ASSET_DOWNLOAD, ABR_SESSION>::execute(session);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_END_OF_ASSET_DOWNLOAD);
        }
    };

    /**
    * A callback indicating that content is ready to be delivered to the client.
    * @param session The associated ABR session.
    */
    struct StartOfContentCatcher : public CallbackProxy1<ABR_START_OF_CONTENT, ABR_SESSION>, public ComponentTestsInstancePtr {
        StartOfContentCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session) {
            CallbackProxy1<ABR_START_OF_CONTENT, ABR_SESSION>::execute(session);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_START_OF_CONTENT);
        }
    };

    /**
    * A callback indicating that content has completed delivery to the client.
    * @param session The associated ABR session.
    */
    struct EndOfContentCatcher : public CallbackProxy1<ABR_END_OF_CONTENT, ABR_SESSION>, public ComponentTestsInstancePtr {
        EndOfContentCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session) {
            CallbackProxy1<ABR_END_OF_CONTENT, ABR_SESSION>::execute(session);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_END_OF_CONTENT);
        }
    };

    /**
    * A callback indicating the start of a chunk. The chunk content delivery will
    * typically follow this callback.
    * @param session The associated ABR session.
    * @param chunkInfo Information about the chunk that will be delivered next.
    */
    struct StartOfChunkCatcher : public CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const>, public ComponentTestsInstancePtr {
        Primitive<int> m_startCounter;
        Primitive<int> m_missingChunkCount;
        porting::list<porting::string> m_seenIvs;
        StartOfChunkCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_CHUNK_INFO *const chunkInfo) {
            CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const>::execute(session, chunkInfo);
            ++m_startCounter;
#ifdef ABR_INTERNAL_DRM_HANDLING
            if (chunkInfo != NULL && chunkInfo->_info.initialisationVector != NULL) {
                porting::string s(reinterpret_cast<const char *>(chunkInfo->_info.initialisationVector));
                s = s.substr(0, chunkInfo->_info.initialisationVectorLength);
#else
            if (chunkInfo != NULL && chunkInfo->_info.initialisationVectorOverride != NULL) {
                porting::string s(reinterpret_cast<const char *>(chunkInfo->_info.initialisationVectorOverride));
                s = s.substr(0, chunkInfo->_info.initialisationVectorOverrideLength);
#endif
                m_seenIvs.push_back(s);
                m_seenIvs.unique();
            }
            if (chunkInfo == NULL) {
                LOG_MESSAGE("Got Missing chunk");
                ++m_missingChunkCount;
            }
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_START_OF_CHUNK);
        }
    };

    /**
    * A callback indicating the end of a chunk has completed delivery.
    * @param session The associated ABR session.
    */
    struct EndOfChunkCatcher : public CallbackProxy1<ABR_END_OF_CHUNK, ABR_SESSION>, public ComponentTestsInstancePtr {
        EndOfChunkCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session) {
            CallbackProxy1<ABR_END_OF_CHUNK, ABR_SESSION>::execute(session);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_END_OF_CHUNK);
        }
    };

#ifdef ABR_USE_STREAM_FLAGS
    /**
    * A callback delivering the chunk data.
    * @param session The associated ABR session.
    * @param data A buffer containing the data being delivered.
    * @param dataLength The number of bytes in the buffer 'data'.
    * @param streamFlags A bitmask providing information about this chunk within the stream.
    */
    struct HandleDataCatcher : public CallbackProxy4<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long, const unsigned int>, public ComponentTestsInstancePtr {
        Primitive<int> m_discontinuityCounter;
        Primitive<int> m_internalDiscontinuityCounter;
        HandleDataCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags) {
            if ((streamFlags & ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY) == ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY) {
                ++m_discontinuityCounter;
            }
            if ((streamFlags & ABR_STREAM_INFO_INTERNAL_DISCONTINUITY) == ABR_STREAM_INFO_INTERNAL_DISCONTINUITY) {
                ++m_internalDiscontinuityCounter;
            }
            CallbackProxy4<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long, const unsigned int>::execute(session, data, dataLength, streamFlags);
            //m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_DATA);
        }
    };
#else
    /**
    * A callback delivering the chunk data.
    * @param session The associated ABR session.
    * @param data A buffer containing the data being delivered.
    * @param dataLength The number of bytes in the buffer 'data'.
    */
    struct HandleDataCatcher : public CallbackProxy3<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long>, public ComponentTestsInstancePtr {
        HandleDataCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
            CallbackProxy3<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long>::execute(session, data, dataLength);
            //m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_DATA);
        }
    };
#endif

    /**
    * Provide a callback to control data rendering.
    *
    * This callback will be made in trick mode playback and will be used to
    * indicate to the client when the decoder should be stepped in order to
    * display the next I-frame for the selected trick mode speed.
    * - The client will step the decoder once in response to the ABR_RENDER_DATA callback.
    * - The callback shall return once the frame has been rendered.
    *
    * @param[in] session The session for which the decoder should be stepped.
    */
    struct RenderDataCatcher : public CallbackProxy2<ABR_RENDER_DATA, ABR_SESSION, const enum ABR_RENDER_TYPE>, public ComponentTestsInstancePtr {
        RenderDataCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const enum ABR_RENDER_TYPE renderType) {
            CallbackProxy2<ABR_RENDER_DATA, ABR_SESSION, const enum ABR_RENDER_TYPE>::execute(session, renderType);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_RENDER_DATA);
        }
    };

    /**
    * A callback indicating an ABR session has changed state.
    * @param session The associated ABR session.
    * @param statusCode The status code being raised (one of ABR_STATUS_* macros).
    */
    struct StatusCatcher : public CallbackProxy2<ABR_STATUS_CATCHER, ABR_SESSION, const enum ABR_STATUS>, public ComponentTestsInstancePtr {
        StatusCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const enum ABR_STATUS statusCode) {
            CallbackProxy2<ABR_STATUS_CATCHER, ABR_SESSION, const enum ABR_STATUS>::execute(session, statusCode);
            m_parent->m_callbackMonitor.signalStatus(statusCode);
        }
    };

    /**
    * An application may implement this function to be informed of the current ABR
    * statistics.  When implemented, the callback will be made periodically per
    * session.
    * @param session The associated ABR session.
    * @param feedback contains all stream statistics - URI strings must be copied before returning from this callback
    */
    struct ExposeStatsCatcher : public CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL *const>, public ComponentTestsInstancePtr {
        ExposeStatsCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_FEEDBACK_DETAIL *const feedback) {
            CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL *const>::execute(session, feedback);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_EXPOSE_STATS);
        }
    };

    /**
    * Signals that data is ready.
    * @param session The associated ABR session.
    * @param chunkInfo Information about the first chunk in the stream being delivered.
    * @param followingFlush Flag to indicate if the streaming ready follows a flush (channel change/seek).
    */
    struct StreamingReadyCatcher : public CallbackProxy4<ABR_STREAMING_READY, ABR_SESSION, const ABR_CHUNK_INFO * const, const int, const int>, public ComponentTestsInstancePtr {
        StreamingReadyCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
            CallbackProxy4<ABR_STREAMING_READY, ABR_SESSION, const ABR_CHUNK_INFO * const, const int, const int>::execute(session, chunkInfo, followingFlush, followingEcmPsiChange);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_STREAMING_READY);
        }
    };

    /**
    * Signals an upcoming ECM change.
    * @param session The associated ABR session.
    * @param chunkInfo Information about the first chunk in the stream being delivered.
    * @param followingFlush Indicates if the streaming ready follows a flush (channel change/seek).
    */
    struct DelayStartCatcher : public CallbackProxy2<ABR_DELAY_START, ABR_SESSION, const ABR_CHUNK_INFO * const>, public ComponentTestsInstancePtr {
        DelayStartCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_CHUNK_INFO * const chunkInfo) {
            CallbackProxy2<ABR_DELAY_START, ABR_SESSION, const ABR_CHUNK_INFO * const>::execute(session, chunkInfo);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_DELAY_START);
        }
    };

    /**
    * Signals that the playback point is approaching the expiration point in the
    * review buffer.
    * @param session The associated ABR session.
    * @param expiringInMs The number of milliseconds left in the review buffer.
    */
    struct ReviewBufferExpiringCatcher : public CallbackProxy2<ABR_REVIEW_BUFFER_EXPIRING, ABR_SESSION, const unsigned long>, public ComponentTestsInstancePtr {
        ReviewBufferExpiringCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const unsigned long expiringInMs) {
            CallbackProxy2<ABR_REVIEW_BUFFER_EXPIRING, ABR_SESSION, const unsigned long>::execute(session, expiringInMs);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_REVIEW_BUFFER_EXPIRING);
        }
    };

    /**
    * Signals that streaming ready notification has not yet been raised because
    * chunk loss has occurred at the beginning of a tune or immediately after a
    * seek.
    * @param session The associated ABR session.
    */
    struct InitialContentUnavailableCatcher : public CallbackProxy1<ABR_INITIAL_CONTENT_UNAVAILABLE, ABR_SESSION>, public ComponentTestsInstancePtr {
        InitialContentUnavailableCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session) {
            CallbackProxy1<ABR_INITIAL_CONTENT_UNAVAILABLE, ABR_SESSION>::execute(session);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_INITIAL_CONTENT_UNAVAILABLE);
        }
    };

    /**
    * Signals to the application that a request to change the delivery mode has
    * taken effect.
    * @param session The associated ABR session.
    * @param oldDeliveryMode The previous delivery mode.
    * @param newDeliveryMode The new delivery mode.
    */
    struct DeliveryModeChangeCompleteCatcher : public CallbackProxy3<ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, ABR_SESSION, const enum ABR_DELIVERY_MODE, const enum ABR_DELIVERY_MODE>, public ComponentTestsInstancePtr {
        DeliveryModeChangeCompleteCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent),
                                                                     m_currentDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING),
                                                                     m_previousDeliveryMode(ABR_DELIVERY_MODE_NOT_DELIVERING) {}

        void execute(ABR_SESSION session, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode) {
            m_currentDeliveryMode = newDeliveryMode;
            m_previousDeliveryMode = oldDeliveryMode;
            CallbackProxy3<ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, ABR_SESSION, const enum ABR_DELIVERY_MODE, const enum ABR_DELIVERY_MODE>::execute(session, oldDeliveryMode, newDeliveryMode);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION);
        }

        enum ABR_DELIVERY_MODE m_currentDeliveryMode;
        enum ABR_DELIVERY_MODE m_previousDeliveryMode;
    };

    /**
    * Signals to the application that a flush op has completed
    * @param session The associated ABR session.
    */
    struct FlushCompleteCatcher : public CallbackProxy1<ABR_FLUSH_COMPLETE_NOTIFICATION, ABR_SESSION>, public ComponentTestsInstancePtr {
        FlushCompleteCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session) {
            CallbackProxy1<ABR_FLUSH_COMPLETE_NOTIFICATION, ABR_SESSION>::execute(session);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_FLUSH_COMPLETE_NOTIFICATION);
        }
    };

    struct AsyncPreProcessCatcher : public CallbackProxy7<ABR_ASYNC_PREPROCESS_CHUNK, ABR_SESSION, const ABR_PREPROCESS_INFO *const ,
                            const unsigned char *const,
                            unsigned char *const,
                            unsigned char *const,
                            const unsigned long,
                            ABR_PREPROCESS_RESULT *const>, public ComponentTestsInstancePtr {
        porting::list<porting::string> seenIvs;
        AsyncPreProcessCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session,
                            const ABR_PREPROCESS_INFO *const preProcessInfo,
                            const unsigned char *const sourceData,
                            unsigned char *const intermediateBuffer,
                            unsigned char *const destinationBuffer,
                            const unsigned long dataLength,
                            ABR_PREPROCESS_RESULT *const result) {

#ifdef ABR_INTERNAL_DRM_HANDLING
                                if (preProcessInfo->initialisationVector != NULL) {
                                    porting::string s(reinterpret_cast<const char *>(preProcessInfo->initialisationVector));
                                    s = s.substr(0, preProcessInfo->initialisationVectorLength);
#else
                                if (preProcessInfo->initialisationVectorOverride != NULL) {
                                    porting::string s(reinterpret_cast<const char *>(preProcessInfo->initialisationVectorOverride));
                                    s = s.substr(0, preProcessInfo->initialisationVectorOverrideLength);
#endif

                                    seenIvs.push_back(s);
                                    seenIvs.unique();
                                }

        }
    };

    /**
    * the callback to filter the subchannels. Filtering criteria is held in the host app.
    * @param session The associated ABR session.
    * @param subchannels An array of  subchannel detail structures.
    * @param noOfSubchans The number of subchannel detail structures in the array.
    * @param chunkDurationMs The approximate duration of a chunk.
    */
    struct RefreshSubchannelsCatcher : public CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>, public ComponentTestsInstancePtr {
        RefreshSubchannelsCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
            m_parent->m_chunkDuration = chunkDurationMs;
            CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long>::execute(session, subchannels, noOfSubchans, chunkDurationMs);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_REFRESH_SUBCHANNELS);
        }
    };

    struct SeekCompleteCatcher : public CallbackProxy3<ABR_SEEK_COMPLETE, ABR_SESSION, const ABR_SEEK_BOUNDARY_CLIPPING, const DurationMs>, public ComponentTestsInstancePtr {
        SeekCompleteCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_SEEK_BOUNDARY_CLIPPING clipping, const DurationMs attainedSeekPosition) {
            CallbackProxy3<ABR_SEEK_COMPLETE, ABR_SESSION, const ABR_SEEK_BOUNDARY_CLIPPING, const DurationMs>::execute(session, clipping, attainedSeekPosition);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_SEEK_COMPLETE);
        }
    };

    /**
    * If the indexing information assocated with a chunk download has a decryption key change associated with it,
    * then ABR will raise a callback to notify the application that it must retrieve the URI before
    * decrypting the next decryption operation.
    *
    * @param uri The URI of the decryption key.
    */
    struct KeyUriChangeCatcher : public CallbackProxy2<ABR_HANDLE_KEY_URI_CHANGE, ABR_SESSION, const char *const>, public ComponentTestsInstancePtr {
        KeyUriChangeCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const char *const uri) {
            CallbackProxy2<ABR_HANDLE_KEY_URI_CHANGE, ABR_SESSION, const char *const>::execute(session, uri);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_KEY_URI_CHANGE);
        }
    };


    /**
    * Callback to notify the client of the streams available in the session.
    * The client will perform filtering of the available streams in @p streams to
    * indicate the selected streams - within this callback and on return the ABRLib will use
    * the selections within @p streams to determine which streams are to be delivered.
    *
    * @param session The associated ABR session.
    * @param streams An array of stream detail structures. Can be NULL.
    * @param noOfStreams The number of stream detail structures in the array.
    */
    struct RefreshStreamsCatcher : public CallbackProxy3<ABR_REFRESH_STREAMS, ABR_SESSION, ABR_STREAM_DETAIL *, const int>, public ComponentTestsInstancePtr {
        RefreshStreamsCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
            CallbackProxy3<ABR_REFRESH_STREAMS, ABR_SESSION, ABR_STREAM_DETAIL *, const int>::execute(session, streams, noOfStreams);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_REFRESH_STREAMS);
        }
    };

    /**
    * Provide a callback on every complete PES encapsulated access unit.
    */
#ifdef ABR_USE_STREAM_FLAGS
    struct HandlePesCatcher : public CallbackProxy3<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const, const unsigned int>, public ComponentTestsInstancePtr {
        HandlePesCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {
            CallbackProxy3<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const, const unsigned int>::execute(session, pes, streamFlags);
            //m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_PES);
        }
    };
#else
    struct HandlePesCatcher : public CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const>, public ComponentTestsInstancePtr {
        HandlePesCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_PES *const pes) {
            CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const>::execute(session, pes);
            //m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_PES);
        }
    };
#endif

    /** @{ Demultiplexing options */

    /**
    * Provide a callback to handle a tick from the ABR library.
    */
    struct HandleDemuxTickCatcher : public CallbackProxy2<ABR_HANDLE_DEMUX_TICK, ABR_SESSION, const ABR_PTS_90_KHZ>, public ComponentTestsInstancePtr {
        HandleDemuxTickCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_PTS_90_KHZ tick) {
            CallbackProxy2<ABR_HANDLE_DEMUX_TICK, ABR_SESSION, const ABR_PTS_90_KHZ>::execute(session, tick);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_DEMUX_TICK);
        }
    };

    /**
    * Provide a callback on every video frame as an array of NALs.
    */
    struct HandleH264PictureCatcher : public CallbackProxy4<ABR_HANDLE_H264_PICTURE, ABR_SESSION, const ABR_PES *const, const ABR_H264_NAL *const, const unsigned long>, public ComponentTestsInstancePtr {
        HandleH264PictureCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
            CallbackProxy4<ABR_HANDLE_H264_PICTURE, ABR_SESSION, const ABR_PES *const, const ABR_H264_NAL *const, const unsigned long>::execute(session, pes, nals, nalCount);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_H264_PICTURE);
        }
    };

    /**
    * Signal that data is ready.
    * This is the equivalent of ABR_STREAMING_READY when using the software demultiplexer.
    * For H264, the parameter set NALs are specified as arguments.
    * NAL-7 is sequence parameter set.
    * NAL-8 is picture parameter set.
    * For audio, the audio specific configuration is specified.
    */
    struct HandleDemuxReadyCatcher : public CallbackProxy4<ABR_HANDLE_DEMUX_READY, ABR_SESSION, const ABR_H264_NAL *const, const unsigned long, const ABR_AUDIO_SPECIFIC_CONFIG *const>, public ComponentTestsInstancePtr {
        HandleDemuxReadyCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
            CallbackProxy4<ABR_HANDLE_DEMUX_READY, ABR_SESSION, const ABR_H264_NAL *const, const unsigned long, const ABR_AUDIO_SPECIFIC_CONFIG *const>::execute(session, nals, nalCount, audioSpecificConfig);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_HANDLE_DEMUX_READY);
        }
    };

    struct PersistManifestCatcher : public CallbackProxy4<ABR_PERSIST_FULL_MANIFEST, ABR_SESSION, const char *, const int, const char *>, public ComponentTestsInstancePtr {
        PersistManifestCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute (ABR_SESSION session, const char *data, const int dataLength, const char *manifestUrl) {
            CallbackProxy4<ABR_PERSIST_FULL_MANIFEST, ABR_SESSION, const char *, const int, const char *>::execute(session, data, dataLength, manifestUrl);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_PERSIST_FULL_MANIFEST);
        }
    };

    struct PersistFullSegmentCatcher : public CallbackProxy6<ABR_PERSIST_FULL_SEGMENT, ABR_SESSION, const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, ABR_DOWNLOAD_PROGRESS *>, public ComponentTestsInstancePtr {
        PersistFullSegmentCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute (ABR_SESSION session, const unsigned char *data, const unsigned long dataLength, const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress) {
            CallbackProxy6<ABR_PERSIST_FULL_SEGMENT, ABR_SESSION, const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, ABR_DOWNLOAD_PROGRESS *>::execute(session, data, dataLength, chunkInfo, segmentInfo, downloadProgress);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_PERSIST_FULL_SEGMENT);
        }
    };

    struct FlushChunkCatcher : public CallbackProxy3<ABR_FLUSH_CHUNK_TOKENS, ABR_SESSION, ABR_CHUNK_TOKEN_ENTRY*, int>, public ComponentTestsInstancePtr {
        FlushChunkCatcher(ComponentTests * parent) : ComponentTestsInstancePtr(parent) {}

        void execute(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY* tokens, int tokenCount) {
            CallbackProxy3<ABR_FLUSH_CHUNK_TOKENS, ABR_SESSION, ABR_CHUNK_TOKEN_ENTRY*, int>::execute(session, tokens, tokenCount);
            m_parent->m_callbackMonitor.signalEvent(CallbackMonitor::ABR_FLUSH_CHUNK_TOKENS);
        }
    };


    ABR_CALLBACKS m_callbacks;

    CallbackMonitor m_callbackMonitor;

    StartOfContentCatcher m_startOfContentCatcher;
    EndOfContentCatcher m_endOfContentCatcher;
    FlushCompleteCatcher m_flushCompleteCatcher;

    ExposeStatsCatcher m_statisticsCatcher;
    StatusCatcher m_statusCatcher;
    StartOfAssetDownloadCatcher m_startOfAssetCatcher;
    StartOfChunkCatcher m_startOfChunkCatcher;
    EndOfChunkCatcher m_endOfChunkCatcher;
    HandlePesCatcher m_handlePesCatcher;

    DeliveryModeChangeCompleteCatcher m_deliveryModeChangeCatcher;
    HandleDataCatcher m_handleDataCatcher;
    RefreshStreamsCatcher m_refreshStreamsCatcher;

    RefreshSubchannelsCatcher m_refreshSubChannelsCatcher;
    StreamingReadyCatcher m_streamingReadyCatcher;
    DownloadResponseHeaderProxy m_responseHeaderCatcher;

    SeekCompleteCatcher m_seekCompleteCatcher;

    // Async Issue Http Request proxies
    AsyncIssueHttpRequestProxy m_asyncIssueHttpRequestCatcher;

    // Smooth Streaming proxies
    RenderDataCatcher m_renderDataCatcher;

    // Review Buffer Expiring proxies
    ReviewBufferExpiringCatcher m_reviewBufferExpiringCatcher;

    // HandleReady proxy
    HandleDemuxReadyCatcher m_handleReadyCatcher;

    // All PES proxy
    HandlePesCatcher m_handleAllPESCatcher;

    FlushChunkCatcher m_flushChunkCatcher;
    AsyncPreProcessCatcher m_asyncPreprocessCatcher;

    Primitive<int> m_downloadCancelled;

    Primitive<unsigned long> m_chunkDuration;

    Primitive<bool, false> m_failIfTransferCancelled;

/*
    porting::shared_ptr<CallbackProxy> m_noConnectionStatusCatcher;
*/

protected:
    virtual void SetUp(); // Will be called at every test initialisation
    virtual void TearDown(); // Cleans up tests

    ABR_SESSION m_session;
    int m_setDefaultCallbacksCounter;

    bool m_bailout;

};

class ComponentTestsGeneral : public ComponentTests {
};

class ComponentTestsIsoBmffH264DemuxDelivery : public ComponentTests {
};

class ComponentTestsIsoBmffH265DemuxDelivery : public ComponentTests {
};

class ComponentTestsIsoBmffH264DemuxDownload : public ComponentTests {
};

class ComponentTestsIsoBmffVod : public ComponentTests {
};

class ComponentTestsNotExistingManifest : public ComponentTests {
};

class ComponentTestsLongBurst : public ComponentTests {
};

class ComponentTestsIFrame : public ComponentTests {
protected:
    virtual void SetUp();

    porting::shared_ptr<statusCheckRenderDataCatcher> m_statusCheckRenderDataCatcher;
};

class ComponentTestsIFrameRealContent : public ComponentTests {
protected:
    virtual void SetUp();

    porting::shared_ptr<statusCheckRenderDataCatcher> m_statusCheckRenderDataCatcher;
};

class ComponentTestsAsyncUnpaced : public ComponentTests {
protected:
    virtual void SetUp();
};

class ComponentTestsAsyncUnpacedIFrame : public ComponentTestsAsyncUnpaced {
protected:
    virtual void SetUp();

    porting::shared_ptr<statusCheckRenderDataCatcher> m_statusCheckRenderDataCatcher;
};

class ComponentTestsAsyncUnpacedIFrameRealContent : public ComponentTestsAsyncUnpaced {
protected:
    virtual void SetUp();

    porting::shared_ptr<statusCheckRenderDataCatcher> m_statusCheckRenderDataCatcher;
};


class ComponentTestsEncrypted : public ComponentTests {
protected:
    virtual void SetUp();

    porting::shared_ptr<statusCheckRenderDataCatcher> m_statusCheckRenderDataCatcher;

    porting::shared_ptr<CallbackProxy> m_downloadRecorder;
};

class ComponentTestsSyncHttpApi : public ComponentTests {
};

class ComponentTestsBadFileExt : public ComponentTests {
};

class ComponentTestsChangeMasterPlaylist : public ComponentTests {
    virtual void SetUp();
};

// Global pointer to the active component test instance, for callbacks to use
extern ComponentTests * f_pComponentTests;

} // namespace abr

#endif

