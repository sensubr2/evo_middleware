/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "AsyncNetworkFacingTestHelper.h"
#include "ContentEvents.h"

namespace abr {
    namespace test {
        
        EventGenerator operator<<(EventExecutor& runner, const At& at) {
            return EventGenerator(runner, at.getEventTime());
        }

        void operator<<(const EventGenerator& generator, const EventMaker& maker) {
            maker.makeEvent(generator);
        }

        WebServerBase& operator<<(WebServerBase& webServer, const DownloadRate& rate) {
            webServer.setDownloadRate(rate.getBitrate());
            return webServer;
        }

        WebServerBase& operator<<(WebServerBase& webServer, const Latency& rate) {
            webServer.setNetworkLatency(rate.getLatency());
            return webServer;
        }

        WebServerUri operator<<(WebServerBase& webServer, const Uri& url) {
            return WebServerUri(webServer, url);
        }

        WebServerUri operator<<(WebServerBase& webServer, const UriPair& urlPair) {
            return WebServerUri(webServer, urlPair.absoluteUri);
        }

        void operator<<(const WebServerUri& webServerUri, const StaticContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }

        void operator<<(const WebServerUri& webServerUri, const TsContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }

        void operator<<(const WebServerUri& webServerUri, const AacContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }

        void operator<<(const WebServerUri& webServerUri, const WebVTTContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }
        
        void operator<<(const WebServerUri& webServerUri, const DynamicContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }

        void operator<<(const WebServerUri& webServerUri, const OnDiskContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }

        void operator<<(const WebServerUri& webServerUri, const IsoBmffInitContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }

        void operator<<(const WebServerUri& webServerUri, const IsoBmffSegContent& content) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, content.m_contentProvider);
        }


        struct RedirectionProvider : public IContentProvider {
            porting::string m_uriStem;
            porting::string m_uriTarget;

            porting::string m_newLocation;

            RedirectionProvider(const porting::string& target, const porting::string& stem = std::string())
                : m_uriStem(stem)
                , m_uriTarget(target)
            {
            }

            void setMatchStem(const porting::string& stem) {
                m_uriStem = stem;
            }

            virtual Ptr clone() {
                return Ptr(new RedirectionProvider(m_uriTarget, m_uriStem));
            }

            /**
            * Notification that a new request is starting, used for dynamic content that is not finalised until the request is made
            * @param now Current timestamp
            * @param url Url being requested
            */
            virtual void startingDownloadRequest(AbsoluteTimeValue now, const porting::string& url) {
                if (!m_uriStem.empty()) {
                    if (url.find(m_uriStem) == 0) {
                        m_newLocation = m_uriTarget + url.substr(m_uriStem.size());
                    }
                }
            }

            virtual void setExtraHeaders(IHttpHeaderSetter& headerSetter) {
                headerSetter.setHeader("Location", m_newLocation);
            }

            virtual bool noLatency() { return true; }

            virtual int getResponseStatusCode() {
                return 302;
            }
            virtual abr_uint64_t getContentLength() {
                return 0;
            };
            virtual ABR_ASYNC_RESULT getTransferResult() {
                return ABR_ASYNC_RESULT_COMPLETE;
            }

            virtual ABR_HTTP_TRANSFER_PIECE getNextPiece(bool allocateData, const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return ABR_HTTP_TRANSFER_PIECE();
            }
            virtual size_t getNextPieceSize(const abr_uint64_t startPosition, const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return 0;
            }
            virtual bool gotAllData(const abr_uint64_t requestSize, const abr_uint64_t alreadyProvided) {
                return true;
            }
        };

        IContentProvider::Ptr RedirectTo::getRedirectionProvider(const porting::string& source) const {
            return IContentProvider::Ptr(new RedirectionProvider(m_baseUrl, source));
        }

        void operator<<(const WebServerUri& webServerUri, const RedirectTo& redirector) {
            webServerUri.m_webServer.addDownload(webServerUri.m_uri, redirector.getRedirectionProvider(webServerUri.m_uri));
        }
        
        void TuneTo::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<AsyncEvent> e(new AsyncEvent(abr::porting::shared_ptr<abr::ExSetUrl>(
                new abr::ExSetUrl(m_url, abr::ExSetUrl::FULL_TUNE)),
                generator.getEventTime()
                )
                );
            generator.setEvent(e);
        }

        void SeekTo::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<AsyncEvent> e(new AsyncEvent(abr::porting::shared_ptr<abr::ExSeekRequest>(
                new abr::ExSeekRequest(m_position, m_mode, m_trickMode)),
                generator.getEventTime()
                )
                );
            generator.setEvent(e);
        }

        void SeekToDate::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<AsyncEvent> e(new AsyncEvent(abr::porting::shared_ptr<abr::ExSeekRequest>(
                new abr::ExSeekRequest(m_msSinceEpoch, m_trickMode, m_seekToDate)),
                generator.getEventTime()
                )
                );
            generator.setEvent(e);
        }
        
        struct ChangeDelivererMode : public Event
        {
            ABR_DELIVERY_MODE m_mode;

            ChangeDelivererMode(ABR_DELIVERY_MODE mode, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_mode(mode)
            {}

            virtual void operator()() {
                IAsyncTestSingleton* asyncTestSingleton = GetAsyncTestSingleton();
                if (asyncTestSingleton != NULL) {
                    asyncTestSingleton->setDeliveryMode(m_mode);

                    abr::ExDeliveryModeChange receiverEvent(m_mode);
                    asyncTestSingleton->handleEvent(receiverEvent);
                }
            }
        };

        void Pause::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<ChangeDelivererMode> e(new ChangeDelivererMode(ABR_DELIVERY_MODE_PAUSED, generator.getEventTime()));
            generator.setEvent(e);
        }

        void Resume::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<ChangeDelivererMode> e(new ChangeDelivererMode(ABR_DELIVERY_MODE_DELIVERING, generator.getEventTime()));
            generator.setEvent(e);
        }

        void StopAndFlush::makeEvent(const EventGenerator& generator) const {
            // state machine will switch to cancelling state and update this promise when it is complete
            porting::shared_ptr<AsyncEvent> e(new AsyncEvent(ExGracefulStop::makeStopRequest(m_callback,
                                                                                             true, // flush deliverer
                                                                                             m_stopCompletely,  // end up in idle state (true) or seekable idle state (false)
                                                                                             SyncContext()), // ask deliverer to notify host
                generator.getEventTime()
            )
            );
            generator.setEvent(e);
        }

        /**
         * Activity that waits for the result of a ExQueryCurrentPosition event
         * resulting position is compared to expected position
         */
        class PositionCheck : public BackgroundActivity
        {
            porting::unique_future<abr::PositionResponse> m_response;
            DurationMs m_expectedPosition;
            DurationMs m_tolerance;
        public:
            PositionCheck(porting::unique_future<abr::PositionResponse> response, DurationMs expectedPosition, DurationMs tolerance)
                : m_expectedPosition(expectedPosition)
                , m_tolerance(tolerance)
            {
                m_response.swap(response);
            }
            ~PositionCheck() {
            }

            virtual void operator()() {
                EXPECT_TRUE(m_response.timed_wait(porting::milliseconds(10000))) << "No response to position check within 10 seconds";
                if (m_response.has_value()) {
                    abr::PositionResponse response = m_response.get();
                    LOG_MILESTONE("Current position is " + porting::lexical_cast<porting::string>(response.getPosition())
                                  + "ms using mode " + porting::lexical_cast<porting::string>(response.getMode())
                                  + " | Expected position was " + porting::lexical_cast<porting::string>(m_expectedPosition) 
                                  + " with tolerance " + porting::lexical_cast<porting::string>(m_tolerance));
                    EXPECT_GE(response.getPosition(), m_expectedPosition - m_tolerance);
                    EXPECT_LE(response.getPosition(), m_expectedPosition + m_tolerance);
                }
            }
        };

        /**
         * Event that triggers a ExQueryCurrentPosition event and queues a background PositionCheck
         */
        class PositionQuery : public AsyncEvent
        {
            const DurationMs m_expectedPosition;
            const DurationMs m_tolerance;
            EventExecutor *m_executor;
        public:
            PositionQuery(ABR_POSITION_TYPE mode, DurationMs expectedPosition, DurationMs tolerance, AbsoluteTimeValue eventTime)
                : AsyncEvent(porting::shared_ptr<abr::ExQueryCurrentPosition>(new abr::ExQueryCurrentPosition(mode)), eventTime)
                , m_expectedPosition(expectedPosition)
                , m_tolerance(tolerance)
                , m_executor(NULL)
            {
            }

            virtual void setExecutorAndTime(EventExecutor* ee, const AbsoluteTimeValue now) {
                m_executor = ee;
            }

            virtual void doWork() {
                if (m_executor != NULL && m_event) {
                    // prepare to get response
                    BackgroundActivity::Ptr ba(new PositionCheck(
                        reinterpret_cast<abr::ExQueryCurrentPosition*>(m_event.get())->requestPosition.getResponse(),
                        m_expectedPosition, m_tolerance));
                    // call parent doWork to send ExQueryCurrentPosition event
                    AsyncEvent::doWork();
                    // get response in background
                    m_executor->addBackgroundActivity(ba);
                }
            }
        };

        void QueryPosition::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<AsyncEvent> e(new PositionQuery(m_mode, m_expectedPosition, m_tolerance, generator.getEventTime()));
            generator.setEvent(e);
        }

        /**
         * Event that alters the available download bandwidth from the webserver
         */
        struct ChangeDownloadRate : public Event
        {
            const BitsPerSecond m_newRate;
            WebServerBase& m_server;

            ChangeDownloadRate(BitsPerSecond rate, WebServerBase& server, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_newRate(rate)
                , m_server(server)
            {}

            virtual void operator()() {
                m_server.setDownloadRate(m_newRate);
            }
        };

        void ChangeDownloadRateTo::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<ChangeDownloadRate> e(new ChangeDownloadRate(m_newRate, m_server, generator.getEventTime()));
            generator.setEvent(e);
        }

        /**
         * Event that generates a ramp up/down to a target network rate
         */
        struct ChangingDownloadRate : public Event
        {
            const BitsPerSecond m_finalRate;
            const DurationMs m_timeToChange;
            EventExecutor *m_executor;
            AbsoluteTimeValue m_executionTime;
            WebServerBase& m_server;

            ChangingDownloadRate(DurationMs timeToChange, BitsPerSecond finalRate, WebServerBase& server, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_finalRate(finalRate)
                , m_timeToChange(timeToChange)
                , m_executor(NULL)
                , m_server(server)
            {}
            
            virtual void setExecutorAndTime(EventExecutor* ee, const AbsoluteTimeValue now) {
                m_executor = ee;
                m_executionTime = now;
            }

            virtual void operator()() {
                if(m_executor != NULL) {
                    const BitsPerSecond initialRate = m_server.getDownloadRate();
                    const BitsPerSecond rateChange = m_finalRate - initialRate;
                    BitsPerSecond currentRate = initialRate;
                    for(DurationMs elapsed = 0; elapsed < m_timeToChange; elapsed += 100) {
                        const BitsPerSecond nextRate = initialRate + (rateChange * elapsed) / m_timeToChange;
                        if(nextRate != currentRate) {
                            porting::shared_ptr<ChangeDownloadRate> e(new ChangeDownloadRate(nextRate, m_server, m_executionTime + elapsed));
                            m_executor->addEvent(e);
                            currentRate = nextRate;
                        }
                    }
                    if(currentRate != m_finalRate) {
                        porting::shared_ptr<ChangeDownloadRate> e(new ChangeDownloadRate(m_finalRate, m_server, m_executionTime + m_timeToChange));
                        m_executor->addEvent(e);
                    }
                }
            }
        };

        void ChangeDownloadRateOver::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<ChangingDownloadRate> e(new ChangingDownloadRate(m_timeToChange, m_finalRate, m_server, generator.getEventTime()));
            generator.setEvent(e);
        }

        /**
         * Event that sets the webserver override option
         */
        struct ChangeDownloadState : public Event
        {
            const int m_overrideDownloadStatus;
            WebServerBase& m_server;

            ChangeDownloadState(int overrideDownloadStatus, WebServerBase& server, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_overrideDownloadStatus(overrideDownloadStatus)
                , m_server(server)
            {}

            virtual void operator()() {
                m_server.setServerOverrideStatus(m_overrideDownloadStatus);
            }
        };

        void DisableDownloads::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<ChangeDownloadState> e(new ChangeDownloadState(m_statusCode, m_server, generator.getEventTime()));
            generator.setEvent(e);
        }

        void EnableDownloads::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<ChangeDownloadState> e(new ChangeDownloadState(0, m_server, generator.getEventTime()));
            generator.setEvent(e);
        }

        struct SetStreamSelectionEvent : public Event
        {
            const ABR_STREAM_TYPE m_type;
            const std::string m_language;
            const bool m_triggerRefresh;

            SetStreamSelectionEvent(const ABR_STREAM_TYPE type, const std::string& language, bool triggerRefresh, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_type(type)
                , m_language(language)
                , m_triggerRefresh(triggerRefresh)
            {}

            virtual void operator()() {
                IAsyncTestSingleton* asyncTestSingleton = GetAsyncTestSingleton();
                if (asyncTestSingleton != NULL) {
                    asyncTestSingleton->setStreamSelection(m_type, m_language);
                    if (m_triggerRefresh) {
                        LOG_MILESTONE("Triggering Stream Refresh");

                        abr::ExRefreshStreams receiverEvent;
                        asyncTestSingleton->handleEvent(receiverEvent);
                    }
                }
            }
        };

        void SetStreamSelection::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<SetStreamSelectionEvent> e(new SetStreamSelectionEvent(m_type, m_language, m_triggerStreamRefresh, generator.getEventTime()));
            generator.setEvent(e);
        }

        /**
         * Event that alters the network latency talking to the webserver
         */
        struct ChangeNetworkLatency : public Event
        {
            const DurationMs m_newLatency;
            WebServerBase& m_server;

            ChangeNetworkLatency(DurationMs latency, WebServerBase& server, AbsoluteTimeValue eventTime)
                : Event(eventTime)
                , m_newLatency(latency)
                , m_server(server) {}

            virtual void operator()() {
                m_server.setNetworkLatency(m_newLatency);
            }
        };

        void ChangeNetworkLatencyTo::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<ChangeNetworkLatency> e(new ChangeNetworkLatency(m_newLatency, m_server, generator.getEventTime()));
            generator.setEvent(e);
        }
    } // namespace test
} // namespace abr
