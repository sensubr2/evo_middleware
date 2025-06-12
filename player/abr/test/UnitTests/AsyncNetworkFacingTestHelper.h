/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNCNETWORKFACINGTESTHELPER_H
#define ASYNCNETWORKFACINGTESTHELPER_H

#include "AsyncEventTestFramework.h"
#include "AsyncNetworkFacingInterface.h"
#include "FakeWebServer.h"
#include "FakeWebContent.h"
#include "FakeDynamicWebContent.h"
#include "OnDiskWebContent.h"
#include "TrickModeConfiguration.h"

namespace abr {
    namespace test {

        /**
         * Helper for setting the time an event should take place
         * TestExpectation << At(time) << Action();
         */
        class At
        {
            const AbsoluteTimeValue m_eventTime;
        public:
            At(AbsoluteTimeValue eventTime)
                : m_eventTime(eventTime)
            {}

            At(const At& o) : m_eventTime(o.m_eventTime)
            {}

            AbsoluteTimeValue getEventTime() const { return m_eventTime; }
        };

        // trigger by a call rather than by a time
        enum { TRIGGER_BY_CALL = (AbsoluteTimeValue)(-1) };

        class EventGenerator
        {
            EventExecutor& m_executor;
            AbsoluteTimeValue m_eventTime;
            mutable porting::shared_ptr<Event> m_event;
        public:
            EventGenerator(EventExecutor& executor, AbsoluteTimeValue eventTime) : m_executor(executor), m_eventTime(eventTime) {}
            EventGenerator(const EventGenerator& other) : m_executor(other.m_executor), m_eventTime(other.m_eventTime), m_event(other.m_event) {}

            ~EventGenerator() {
                if(m_event) {
                    m_executor.addEvent(m_event);
                }
            }

            AbsoluteTimeValue getEventTime() const {
                return m_eventTime;
            }
            void setEvent(const porting::shared_ptr<Event> &e) const {
                ASSERT_FALSE(m_event) << "EventGenerator only supports setting a single event!";
                m_event = e;
            }
        };
        
        struct EventMaker
        {
            virtual ~EventMaker() {}
            virtual void makeEvent(const EventGenerator& generator) const = 0;
        };
        
        /**
         * Performs a Tune event at the event time
         */
        class TuneTo : public EventMaker
        {
            const porting::string m_url;
        public:
            TuneTo(const abr::porting::string& masterUrl) : m_url(masterUrl)
            {}

            void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Performs a Seek event at the event time
         */
        class SeekTo : public EventMaker
        {
            const DurationMs m_position;
            const ABR_POSITION_TYPE m_mode;
            const trick_mode::TrickModeConfiguration m_trickMode;
        public:
            SeekTo(DurationMs position, ABR_POSITION_TYPE mode)
                : m_position(position)
                , m_mode(mode)
            {}
            SeekTo(DurationMs position, ABR_POSITION_TYPE mode, int trickModeSpeedDirection)
                : m_position(position)
                , m_mode(mode)
                , m_trickMode(trickModeSpeedDirection, ABR_TRICK_MODE_TYPE_IFRAME)
            {}

            void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Performs a Seek to Date event at the event time
         */
        class SeekToDate : public EventMaker
        {
            const abr_uint64_t m_msSinceEpoch;
            const trick_mode::TrickModeConfiguration m_trickMode;
            const bool m_seekToDate;
        public:
            SeekToDate(abr_uint64_t msSinceEpoch)
                : m_msSinceEpoch(msSinceEpoch) // use the supplied position
                , m_trickMode(trick_mode::TrickModeConfiguration()) // always do normal speed
                , m_seekToDate(true) // always do a seek to date
            {}

            void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Sets the delivery mode to paused at the event time
         */
        class Pause : public EventMaker
        {
        public:
            Pause()
            {}

            void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Sets the delivery mode to delivering at the event time
         */
        class Resume : public EventMaker
        {
        public:
            Resume()
            {}

            void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Equivalent to AbrStop(STOP_MOSTLY) at the event time
         */
        class StopAndFlush : public EventMaker
        {
            DelivererCallback &m_callback;
            const bool m_stopCompletely;
        public:
            StopAndFlush(DelivererCallback &callback, bool stopCompletely = false)
                : m_callback(callback)
                , m_stopCompletely(stopCompletely)
            {}

            void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Performs a PositionQuery event at the event time
         */
        class QueryPosition : public EventMaker
        {
            const ABR_POSITION_TYPE m_mode;
            const DurationMs m_expectedPosition;
            const DurationMs m_tolerance;
        public:
            QueryPosition(ABR_POSITION_TYPE mode, DurationMs expectedPosition, DurationMs tolerance)
                : m_mode(mode)
                , m_expectedPosition(expectedPosition)
                , m_tolerance(tolerance)
            {}

            void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Sets the starting network bandwidth from the web server
         */
        struct DownloadRate
        {
        private:
            BitsPerSecond m_bitrate;
        public:
            DownloadRate(BitsPerSecond bitrate) : m_bitrate(bitrate)
            {
            }

            BitsPerSecond getBitrate() const { return m_bitrate; }
            void setBitrate(BitsPerSecond bitrate) { m_bitrate = bitrate; }
        };
        
        /**
         * Changes the network bandwidth at the event time
         */
        struct ChangeDownloadRateTo : public EventMaker
        {
            BitsPerSecond m_newRate;
            WebServerBase& m_server;

            ChangeDownloadRateTo(BitsPerSecond rate, WebServerBase& server) : m_newRate(rate), m_server(server) {}
    
            virtual void makeEvent(const EventGenerator& generator) const;
        };
        
        /**
         * Changes the network bandwidth at a given rate, ramp up or ramp down
         */
        struct ChangeDownloadRateOver : public EventMaker
        {
            const BitsPerSecond m_finalRate;
            const DurationMs m_timeToChange;
            WebServerBase& m_server;

            ChangeDownloadRateOver(DurationMs timeToChange, BitsPerSecond finalRate, WebServerBase& server)
                : m_finalRate(finalRate)
                , m_timeToChange(timeToChange)
                , m_server(server)
            {}
    
            virtual void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Returns error code for all requests
         */
        struct DisableDownloads : public EventMaker
        {
            const int m_statusCode;
            WebServerBase& m_server;

            DisableDownloads(int statusCode, WebServerBase& server)
                : m_statusCode(statusCode)
                , m_server(server)
            {}

            virtual void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Reverses effects of DisableDownloads
         */
        struct EnableDownloads : public EventMaker
        {
            WebServerBase& m_server;

            EnableDownloads(WebServerBase& server)
                : m_server(server)
            {}

            virtual void makeEvent(const EventGenerator& generator) const;
        };

        /**
        * Changes the network bandwidth at a given rate, ramp up or ramp down
        */
        struct SetStreamSelection : public EventMaker
        {
            const ABR_STREAM_TYPE m_type;
            const std::string m_language;
            const bool m_triggerStreamRefresh;

            SetStreamSelection(ABR_STREAM_TYPE type, const std::string& language, bool triggerRefresh = true)
                : m_type(type)
                , m_language(language)
                , m_triggerStreamRefresh(triggerRefresh)
            {}

            virtual void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Sets the starting network latency for the web server
         */
        struct Latency
        {
        private:
            DurationMs m_latency;
        public:
            Latency(DurationMs latency) : m_latency(latency) {}

            DurationMs getLatency() const { return m_latency; }
            void setLatency(DurationMs latency) { m_latency = latency; }
        };

        /**
         * Changes the network latency at the event time
         */
        struct ChangeNetworkLatencyTo : public EventMaker
        {
            DurationMs m_newLatency;
            WebServerBase& m_server;

            ChangeNetworkLatencyTo(DurationMs latency, WebServerBase& server) : m_newLatency(latency), m_server(server) {}

            virtual void makeEvent(const EventGenerator& generator) const;
        };

        struct WebServerUri
        {
            WebServerBase& m_webServer;
            Uri m_uri;

            WebServerUri(WebServerBase& webServer, const Uri& url)
                : m_webServer(webServer)
                , m_uri(url)
            {}

            WebServerUri(const WebServerUri& o)
                : m_webServer(o.m_webServer)
                , m_uri(o.m_uri)
            {}

        };

        struct StaticContent
        {
            IContentProvider::Ptr m_contentProvider;

            StaticContent(const porting::string& content)
                : m_contentProvider(new StaticContentProvider(content))
            {}
        };

        struct TsContent
        {
            IContentProvider::Ptr m_contentProvider;

            TsContent(const DurationAndBitrate& segment, ABR_PTS_90_KHZ segmentPts)
                : m_contentProvider(new TsContentProvider(segment, ABR_STREAM_VIDEO, segmentPts))
            {}
            TsContent(const DurationAndLength& segment, ABR_PTS_90_KHZ segmentPts)
                : m_contentProvider(new TsContentProvider(segment, ABR_STREAM_VIDEO, segmentPts))
            {}
        };

        struct AacContent
        {
            IContentProvider::Ptr m_contentProvider;

            AacContent(const DurationAndBitrate& segment, ABR_PTS_90_KHZ segmentPts)
                : m_contentProvider(new TsContentProvider(segment, ABR_STREAM_AUDIO, segmentPts))
            {}
            AacContent(const DurationAndLength& segment, ABR_PTS_90_KHZ segmentPts)
                : m_contentProvider(new TsContentProvider(segment, ABR_STREAM_AUDIO, segmentPts))
            {}
        };

        struct WebVTTContent
        {
            IContentProvider::Ptr m_contentProvider;

            WebVTTContent(DurationMs segmentDuration, ABR_PTS_90_KHZ firstPts, DurationMs segmentTimestamp)
                : m_contentProvider(new WebVTTContentProvider(segmentDuration, firstPts, segmentTimestamp))
            {}
        };

        struct DynamicContent
        {
            IContentProvider::Ptr m_contentProvider;

            DynamicContent(IDynamicContentBlob* blob)
                : m_contentProvider(new DynamicContentProvider(porting::shared_ptr<IDynamicContentBlob>(blob)))
            {}
        };

        struct OnDiskContent
        {
            IContentProvider::Ptr m_contentProvider;

            OnDiskContent(const porting::string& baseUrl, const porting::string& directoryName)
                : m_contentProvider(new OnDiskContentProvider(baseUrl, directoryName))
            {}
        };

        struct IsoBmffInitContent
        {
            IContentProvider::Ptr m_contentProvider;

            IsoBmffInitContent(ABR_STREAM_TYPE streamType)
                : m_contentProvider(new IsoBmffInitContentProvider(streamType))
            {}
        };

        struct IsoBmffSegContent
        {
            IContentProvider::Ptr m_contentProvider;

            IsoBmffSegContent(const DurationAndBitrate& segment, ABR_PTS_90_KHZ segmentPts, ABR_STREAM_TYPE streamType)
                : m_contentProvider(new IsoBmffSegContentProvider(segment, streamType, segmentPts))
            {}
        };

        class RedirectTo
        {
            const porting::string m_baseUrl;
        public:
            RedirectTo(const porting::string& baseUrl)
                : m_baseUrl(baseUrl)
            {}

            IContentProvider::Ptr getRedirectionProvider(const porting::string& source) const;
        };

        EventGenerator operator<<(EventExecutor& runner, const At& at);
        void operator<<(const EventGenerator& generator, const EventMaker& maker);

        WebServerBase& operator<<(WebServerBase& webServer, const DownloadRate& rate);
        WebServerBase& operator<<(WebServerBase& webServer, const Latency& rate);
        WebServerUri operator<<(WebServerBase& webServer, const Uri& url);
        WebServerUri operator<<(WebServerBase& webServer, const UriPair& urlPair);

        void operator<<(const WebServerUri& webServerUri, const StaticContent& content);
        void operator<<(const WebServerUri& webServerUri, const TsContent& content);
        void operator<<(const WebServerUri& webServerUri, const AacContent& content);
        void operator<<(const WebServerUri& webServerUri, const WebVTTContent& content);

        void operator<<(const WebServerUri& webServerUri, const DynamicContent& content);

        void operator<<(const WebServerUri& webServerUri, const OnDiskContent& content);

        void operator<<(const WebServerUri& webServerUri, const IsoBmffInitContent& content);
        void operator<<(const WebServerUri& webServerUri, const IsoBmffSegContent& content);

        void operator<<(const WebServerUri& webServerUri, const RedirectTo& redirector);

    } // namespace test
} // namespace abr

#endif // ASYNCNETWORKFACINGTESTHELPER_H
