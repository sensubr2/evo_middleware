/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef ASYNCEVENTTESTFRAMEWORK_H
#define ASYNCEVENTTESTFRAMEWORK_H

#include "AbrCommon.h"
#include "SystemCounter.h"

#include <string>
#include <map>

namespace abr {
    namespace test {
        enum DownloadAttemptReturn {Good        // to return when the DL is to be successful
                                    , Bad       // Generic unsuccessful response.  All negative responses that dont have their own option are covered by this
                                    , notFound  // Object not found. Used to mimic 404s.
        };
        /**
         * Interface for checking if a download is allowed
         */
        struct ICheckDownloadUrl
        {
            virtual ~ICheckDownloadUrl() {}
            /**
            * @param url URL of a download request
            * @param start byte-range start point
            * @param size byte-range size
            * @returns the desired response for the callback. see above for options
            */
            virtual DownloadAttemptReturn expectedDownload(const std::string& url, const abr_uint64_t& start, const abr_uint64_t& size) = 0;
        };
        /**
         * Interface reporting chunks arriving at deliverer to test framework
         */
        struct IDelivererTestCallbacks
        {
            virtual ~IDelivererTestCallbacks() {}
            /**
             * @param now Time when chunk was received
             * @param segmentId Id of chunk
             * @param pts result of chunk->getFirstPts().getBase()
             * @todo add parameters to distinguish audio, video and subtitle chunks
             */
            virtual void chunkReceived(const AbsoluteTimeValue now, ABR_STREAM_TYPE type, const abr_uint64_t segmentId, ABR_PTS_90_KHZ pts) = 0;
            /**
             * @param now Time when chunk was received
             * @param segmentId Id of chunk
             */
            virtual void missingChunkReceived(const AbsoluteTimeValue now, ABR_STREAM_TYPE type, const abr_uint64_t segmentId) = 0;
        };

        // Forward declaration for test event
        struct EventExecutor;
        /**
         * Interface for events that can be executed in the test framework
         * Each event is executed once the trigger time has been reached
         */
        struct Event
        {
            const AbsoluteTimeValue triggerTime;

            Event(AbsoluteTimeValue eventTime) : triggerTime(eventTime) {}
            virtual ~Event() {}

            /**
             * Call to allow event to capture the event executor and the time the event is being processed
             */
            virtual void setExecutorAndTime(EventExecutor* ee, const AbsoluteTimeValue now) {}

            /**
             * Called when the event is executed
             */
            virtual void operator()() = 0;

            typedef porting::shared_ptr<Event> Ptr;
        };
        /**
         * Interface for activities that can be executed on a background thread
         */
        struct BackgroundActivity
        {
            BackgroundActivity() {}
            virtual ~BackgroundActivity() {}

            /**
             * Called when the activity is executed
             */
            virtual void operator()() = 0;

            typedef porting::shared_ptr<BackgroundActivity> Ptr;
        };

        /**
         * Event Loop framework
         * Tracks the simulated passage of time and executes events once they become due
         */
        struct EventExecutor : public BaseSystemCounter
        {
        protected:
            typedef std::multimap< AbsoluteTimeValue, Event::Ptr > EventList;
            
            porting::vector<EventList> m_eventLists;
            Primitive<int> m_activeClient;

            AbsoluteTimeValue m_clock;
        public:

            EventExecutor()
                : m_clock(0)
            {
                setActiveClient(0);
            }
            /**
             * Support multiple client sessions
             * @param id Number of the current client session 0-N
             * Events will only be added or executed for the currently active client when addEvent or executeEvents is called
             */
            void setActiveClient(size_t id);

            /// @see {BaseSystemCounter::get}
            virtual AbsoluteTimeValue get(const bool requestSystemClock = false) {
                return m_clock;
            }

            /**
             * Moves the simulation on by 1ms
             */
            virtual void step() {
                ++m_clock;
            }

            /**
             * This function will add events to execute in the future. Attempting to add an event 
             * in the past or less than 10ms in the future will result in the event being scheduled 
             * 10ms in the future. It simulates events being delayed by OS scheduler and also 
             * allows us to insert events in-between state transitions and other multi-step processing.
             */
            void addEvent(Event::Ptr e);

            void executeEvents();
            void executeNextCallEvent();

            /**
             * Queues an operation to perform on the background thread
             * @param ba Activity to perform in the background
             */
            virtual void addBackgroundActivity(BackgroundActivity::Ptr ba) = 0;

            /**
             * Discards any queued events
             * @returns true if there were some events to discard
             */
            bool flushEvents();
        };

    } // namespace test
} // namespace abr

#endif // ASYNCEVENTTESTFRAMEWORK_H
