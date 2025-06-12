/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNCNETWORKFACINGTESTS_H
#define ASYNCNETWORKFACINGTESTS_H


#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "MockCallbacks.h"

#include "FakeWebServer.h"
#include "FakeWebContent.h"
#include "BandwidthPolicy.h"
#include "FakeDeliveryQueue.h"
#include "CustomTestLogger.h"
#include "DeliveryClock.h"
#include "AsyncNetworkFacingInterface.h"
#include "Segmenter.h"
#include "TsSegment.h"
#include "AccessUnitSegment.h"
#include "ChunkTsDemux.h"
#include "ContentDirector.h"
#include "HlsTestHelper.h"
#include "DashTestHelper.h"
#include "ISessionData.h"

namespace abr {
    namespace test {


        /**
         * Mockable functions needed for the test but not part of the main ABR-Client code
         */
        struct MockTestCallbacks : public ICheckDownloadUrl, public IDelivererTestCallbacks
        {
            MOCK_METHOD3(expectedDownload, DownloadAttemptReturn(const std::string& url, const abr_uint64_t& start, const abr_uint64_t& size));
            MOCK_METHOD4(chunkReceived, void(const AbsoluteTimeValue now, ABR_STREAM_TYPE type, const abr_uint64_t segmentId, ABR_PTS_90_KHZ pts));
            MOCK_METHOD3(missingChunkReceived, void(const AbsoluteTimeValue now, ABR_STREAM_TYPE type, const abr_uint64_t segmentId));
        };

        class PreprocessPtsProvider {
            porting::map<porting::uint16_t, ABR_STREAM_TYPE> m_streamTypeMap;
            porting::map<ABR_STREAM_TYPE, ABR_PTS_90_KHZ> m_streamLastPts;

            /// Controls how long each async preprocess call will take, larger values help simulate slow decryption of large chunks since the download blocks are fixed size
            Primitive<DurationMs, 5> m_preprocessDelay;
        public:
            void addStreamMapping(porting::uint16_t id, ABR_STREAM_TYPE type);
            void setStreamPts(ABR_STREAM_TYPE type, ABR_PTS_90_KHZ pts = ABR_PTS_90_KHZ_UNDEFINED);

            ABR_PTS_90_KHZ getStreamPts(porting::uint16_t id) const;
            DurationMs getDelay() const;
        };

        /**
         * Core client simulation code
         * Provides wrapper around ContentDirector, replaces ContentReceiver/AsyncBridge
         * Integrates with mock functions to simulate full client with fake deliverer
         */
        class AsyncNetworkFacingBase
            : public ::testing::Test
            , public IAsyncTestSingleton
            , public ChunkSegmenterProvider
        {
        public:
            typedef void(*OnTickFunc)(AbsoluteTimeValue now);
        private:
            ABR_SESSION m_session;
            ::testing::NiceMock<MockAbrCallbacks> m_abrCallbacks;

            AsyncCallbackBridge m_callbackBridge;
            EventExecutor& m_executor;

            ::abr::deliverer::DeliveryClock m_deliveryClock;
            BandwidthPolicy m_bandwidthPolicy;
            FakeDeliveryQueue m_deliveryQueue;
            ::abr::deliverer::unpaced::TsSegment::GENERATOR m_chunkSegmenter;
            ::abr::deliverer::demux::AccessUnitSegment::GENERATOR m_auSegmenter;
            ChunkSegmenter* m_activeSegmenter;
            ::abr::ContentDirector m_director;
            Primitive<ABR_DELIVERY_MODE, ABR_DELIVERY_MODE_DELIVERING> m_deliveryMode;

            // Background thread can be used to run activities while the main sim is progressing
            // Only use so far is to receive results of position queries - can't do this on 
            // main thread as we may need to wait while playlists are downloaded
            ::abr::WorkThreadTypes<BackgroundActivity>::OrderedWork m_backgroundThread;
            
            PreprocessPtsProvider m_ptsProvider;

            Primitive<bool> m_testComplete;
            Primitive<AbsoluteTimeValue, 1200000> m_testTimeoutTime;

            StreamTypeMap<std::string> m_streamSelectionLanguage;

            OnTickFunc m_onTick;
        protected:
            AsyncNetworkFacingBase(ISessionData& sessionData, EventExecutor& eventExecutor);

            void SetUp(HttpAsyncDownloadClient& client);
            void TearDown(EventExecutor& eventExecutor);
            void beforeRun();
            void afterRun();
            bool isComplete() { return m_testComplete; }
            bool isTimeoutReached(const AbsoluteTimeValue now) { return now > m_testTimeoutTime; }
            void step(const AbsoluteTimeValue now, MockTestCallbacks& mockTestCallbacks);
        public:
            virtual ~AsyncNetworkFacingBase();

            /**
             * Sets the time to stop the test and to consider the test as failed
             * @param timeout Maximum time the test can run for
             */
            void SetTestTimeout(AbsoluteTimeValue timeout) { m_testTimeoutTime = timeout; }
            /**
             * Sets a function that will be called every second, instead of the default logging of time passing
             * @param func Function to call every second
             */
            void SetOnTickFunc(OnTickFunc func) { m_onTick = func; }

            /**
             * Mandatory function!
             * Sets the active segmenter that will be returned from getSplitter.
             * HLS and DASH use different segmentation logic and need different segmenters
             * We need to know the right type before the test starts.
             * @param type Asset type - HLS or DASH
             */
            void SetTestAssetType(AssetType type);

            void SetDeliveryQueueFirstChunkValidation(bool enabled);
            
            /**
             * Queues an operation to perform on the background thread
             * @param ba Activity to perform in the background
             */
            virtual void addBackgroundActivity(BackgroundActivity::Ptr ba) { m_backgroundThread.post(ba); }

            /**
             * Call to start the test run, will not return until the test timeout is reached or the test is marked as complete
             */
            virtual void runTest() = 0;
            /**
             * Call to mark the test as complete, ending the test successfully
             */
            void markTestComplete();

            /**
             * call to trigger the next event in the list marked as TRIGGER_BY_CALL
             */
            void doTriggerEvent();

            /*
             * Check if we saw an end of stream notification
             */
            bool reachedEndOfStream();

            virtual void step() = 0;

            // Accessors for configuring test
            
            /// @returns mock ABR-Client callbacks, allowing expectations to be set
            MockAbrCallbacks& MockCallback();            
            // IAsyncTestSingleton

            virtual void setStreamPts(ABR_STREAM_TYPE type, ABR_PTS_90_KHZ pts = ABR_PTS_90_KHZ_UNDEFINED);
            virtual void handleEvent(::abr::Event& e);
            virtual void setDeliveryMode(ABR_DELIVERY_MODE mode);

            virtual void setStreamSelection(ABR_STREAM_TYPE type, const std::string& language);

            // ChunkSegmenterProvider

            virtual ChunkSegmenter &getSplitter();

            /**
             * Calls BandwidthPolicy::restoreSessionStatus with the given bitrate in the session data
             * @param bitrate Bitrate to restore the session status with
             */
            void restoreSession(BitsPerSecond bitrate);
            
            void refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs);
            void refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams);
            int preProcessAsync(const ABR_PREPROCESS_INFO *const preProcessInfo,
                                const unsigned char *const sourceData,
                                unsigned char *const intermediateBuffer,
                                unsigned char *const destinationBuffer,
                                const unsigned long dataLength,
                                ABR_PREPROCESS_RESULT *const result);
        };

        /**
         * Extend EventExecutor with the CustomeLogger class
         */
        class LoggingEventExecutor : public EventExecutor
        {
            CustomLogger m_logger;
        public:
            LoggingEventExecutor()
                : m_logger(*this)
            {}
        };

        /**
         * Main code for single session tests and simulations
         * Provides runTest() function to step the simulation repeatedly
         */
        template<typename configType>
        class AsyncNetworkFacingTemplate
            : public configType
            , public LoggingEventExecutor
            , public AsyncNetworkFacingBase
        {
            MockTestCallbacks m_testCallbacks;
            AsyncWebServer m_webServer;
        public:
            AsyncNetworkFacingTemplate(const int startBehaviour = 0)
                : configType(startBehaviour)
                , LoggingEventExecutor()
                , AsyncNetworkFacingBase(*this, *this)
                , m_webServer(this, &m_testCallbacks)
            {
                SetAsyncTestSingleton(this);
                using namespace ::testing;
                // We are going to get lots of chunkReceived calls (hopefully)
                EXPECT_CALL(m_testCallbacks, chunkReceived(_, _, _, _)).Times(AnyNumber());
                // Ensure there is a default implementation if test forgets to provide one
                ON_CALL(m_testCallbacks, expectedDownload(_, _, _)).WillByDefault(Return(Bad));
            }
            ~AsyncNetworkFacingTemplate() {
                SetAsyncTestSingleton(NULL);
            }

            virtual void SetUp() { AsyncNetworkFacingBase::SetUp(m_webServer); }
            virtual void TearDown() { AsyncNetworkFacingBase::TearDown(*this); }

            virtual void runTest() {
                AsyncNetworkFacingBase::beforeRun();
                while (!AsyncNetworkFacingBase::isComplete()) {
                    ASSERT_NO_FATAL_FAILURE(EventExecutor::executeEvents());

                    step();

                    if (AsyncNetworkFacingBase::isTimeoutReached(EventExecutor::get())) {
                        LOG_MILESTONE("Test timeout reached");
                        break;
                    }
                }
                AsyncNetworkFacingBase::afterRun();
                ::testing::Mock::VerifyAndClearExpectations(&m_testCallbacks);
            }
            virtual void step() {
                EventExecutor::step();
                m_webServer.step();
                const AbsoluteTimeValue now = EventExecutor::get();
                AsyncNetworkFacingBase::step(now, m_testCallbacks);
            }

            virtual void addBackgroundActivity(BackgroundActivity::Ptr ba) { AsyncNetworkFacingBase::addBackgroundActivity(ba); }

            /// @returns reference to fake WebSever, allowing urls to be added
            WebServerBase& WebServer() { return m_webServer; }
            /// @returns mock test callbacks, allowing expectations to be set
            MockTestCallbacks& MockTest() { return m_testCallbacks; }
            /// @returns reference to event queue, allowing events to be queued
            EventExecutor& Expectation() { return *this; }
        };

        template<typename configType>
        class AsyncNetworkFacingTemplate_startFromFirst : public AsyncNetworkFacingTemplate<configType> {
        public:
            AsyncNetworkFacingTemplate_startFromFirst():
                AsyncNetworkFacingTemplate<configType>(ABR_CHOOSE_FIRST_BITRATE){
            }
        };


        /**
         * Helper function that configures a webserver for a HLS VOD asset
         */
        void setupWebServerForHlsVOD(WebServerBase& webServer,
                                  const HlsPlaylistGenerator& generator,
                                  const HlsPlaylistGenerator::AssetEncryptionState encryptionState,
                                  const porting::vector<BitsPerSecond>& bitrateProfiles,
                                  const BitsPerSecond audioStreamBitrate,
                                  const porting::vector<porting::string>& audioLanguages,
                                  const bool firstAudioLanguageinVideoStream,
                                  const porting::vector<porting::string>& subtitleLanguages,
                                  const unsigned int firstSegmentId,
                                  const unsigned int numberOfSegments,
                                  const porting::vector<DurationMs>& segmentDuration,
                                  const porting::vector<DurationMs>& audioSegmentDuration,
                                  const porting::vector<DurationMs>& subtitleSegmentDuration,
                                  const bool useSameTargetDurationForAllStreams,
                                  const iso13818_1::PCR firstPtsValue,
                                  const iso13818_1::PCR firstAudioPtsValue = iso13818_1::PCR(),
                                  const iso13818_1::PCR firstSubtitlePtsValue = iso13818_1::PCR());

        /**
         * Helper function that configures a webserver for a DASH VOD asset
         */
        void setupWebServerForDashVOD(WebServerBase& webServer,
                                  const DashPlaylistGenerator& generator,
                                  const porting::vector<BitsPerSecond>& bitrateProfiles,
                                  const BitsPerSecond audioStreamBitrate,
                                  const porting::vector<porting::string>& audioLanguages,
                                  const porting::vector<porting::string>& subtitleLanguages,
                                  const unsigned int firstSegmentId,
                                  const unsigned int numberOfSegments,
                                  const porting::vector<DurationMs>& segmentDuration,
                                  const iso13818_1::PCR firstPtsValue,
                                  const iso13818_1::PCR firstAudioPtsValue = iso13818_1::PCR(),
                                  const iso13818_1::PCR firstSubtitlePtsValue = iso13818_1::PCR());

        /**
         * Helper function that configures a webserver for a Growing VOD asset
         */
        void setupWebServerForHlsGrowingVod(WebServerBase& webServer,
                                            const HlsPlaylistGenerator& generator,
                                            const porting::vector<BitsPerSecond>& bitrateProfiles,
                                            const BitsPerSecond audioStreamBitrate,
                                            const porting::vector<porting::string>& audioLanguages,
                                            const bool firstAudioLanguageinVideoStream,
                                            const porting::vector<porting::string>& subtitleLanguages,
                                            const unsigned int firstSegmentId,
                                            const unsigned int numberOfSegments,
                                            const porting::vector<DurationMs>& segmentDuration,
                                            const porting::vector<DurationMs>& audioSegmentDuration,
                                            const porting::vector<DurationMs>& subtitleSegmentDuration,
                                            const bool useSameTargetDurationForAllStreams,
                                            const iso13818_1::PCR firstPtsValue,
                                            const iso13818_1::PCR firstAudioPtsValue,
                                            const iso13818_1::PCR firstSubtitlePtsValue,
                                            const DurationMs updatePlaylistDuration);

        /**
         * Helper function that configures a webserver for a Live asset
         */
        void setupWebServerForHlsLive(WebServerBase& webServer,
                                  const HlsPlaylistGenerator& generator,
                                  const porting::vector<BitsPerSecond>& bitrateProfiles,
                                  const BitsPerSecond audioStreamBitrate,
                                  const porting::vector<porting::string>& audioLanguages,
                                  const bool firstAudioLanguageinVideoStream,
                                  const porting::vector<porting::string>& subtitleLanguages,
                                  const unsigned int firstSegmentId,
                                  const unsigned int numberOfSegments,
                                  const porting::vector<DurationMs>& segmentDuration,
                                  const porting::vector<DurationMs>& audioSegmentDuration,
                                  const porting::vector<DurationMs>& subtitleSegmentDuration,
                                  const bool useSameTargetDurationForAllStreams,
                                  const iso13818_1::PCR firstPtsValue,
                                  const iso13818_1::PCR firstAudioPtsValue = iso13818_1::PCR(),
                                  const iso13818_1::PCR firstSubtitlePtsValue = iso13818_1::PCR(),
                                  const DurationMs updatePlaylistDuration = 0,
                                  const AbsoluteTimeValue playlistStartDateTime = (AbsoluteTimeValue)(-1));

        void setupWebServerForDashLive(WebServerBase& webServer,
                                  const DashPlaylistGenerator& generator,
                                  const porting::vector<BitsPerSecond>& bitrateProfiles,
                                  const BitsPerSecond audioStreamBitrate,
                                  const porting::vector<porting::string>& audioLanguages,
                                  const porting::vector<porting::string>& subtitleLanguages,
                                  const unsigned int firstSegmentId,
                                  const unsigned int numberOfSegments,
                                  const porting::vector<DurationMs>& segmentDuration,
                                  const iso13818_1::PCR firstPtsValue,
                                  const iso13818_1::PCR firstAudioPtsValue = iso13818_1::PCR(),
                                  const iso13818_1::PCR firstSubtitlePtsValue = iso13818_1::PCR());
    } // namespace test
} // namespace abr


#endif // ASYNCNETWORKFACINGTESTS_H
