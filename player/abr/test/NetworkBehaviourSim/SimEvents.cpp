/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "AsyncNetworkFacingBase.h"
#include "SimEvents.h"

namespace abr {
    namespace test {

        /**
         * Calls BandwidthPolicy::restoreSessionStatus when the event is triggered
         */
        struct RestoreSessionEvent : public abr::test::Event
        {
            AsyncNetworkFacingBase* const m_f;
            const BitsPerSecond m_restoredBitrate;

            RestoreSessionEvent(AsyncNetworkFacingBase* const f, BitsPerSecond restoredBitrate, AbsoluteTimeValue eventTime)
                : abr::test::Event(eventTime)
                , m_f(f)
                , m_restoredBitrate(restoredBitrate)
            {}

            virtual void operator()() {
                m_f->restoreSession(m_restoredBitrate);
            }
        };

        void RestoreSession::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<RestoreSessionEvent> e(new RestoreSessionEvent(m_f, m_restoredBitrate, generator.getEventTime()));
            generator.setEvent(e);
        }

        /**
         * Marks the test as complete when the event is triggered, ending the simulation
         */
        struct EndTestEvent : public abr::test::Event
        {
            AsyncNetworkFacingBase* const m_f;

            EndTestEvent(abr::test::AsyncNetworkFacingBase* const f, AbsoluteTimeValue eventTime) : abr::test::Event(eventTime), m_f(f) {}

            virtual void operator()() {
                LOG_MILESTONE("Ending test");
                m_f->markTestComplete();
            }
        };

        void EndTest::makeEvent(const EventGenerator& generator) const {
            porting::shared_ptr<EndTestEvent> e(new EndTestEvent(m_f, generator.getEventTime()));
            generator.setEvent(e);
        }
    } // namespace test
} // namespace abr
