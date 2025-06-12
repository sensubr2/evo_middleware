/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "AsyncNetworkFacingTestHelper.h"

#ifndef SIMEVENTS_H
#define SIMEVENTS_H

namespace abr {
    namespace test {
        class AsyncNetworkFacingBase;
        /**
         * Creates a RestoreSessionEvent for the test
         */
        struct RestoreSession : public EventMaker
        {
            AsyncNetworkFacingBase* const m_f;
            const BitsPerSecond m_restoredBitrate;

            RestoreSession(AsyncNetworkFacingBase* const f, BitsPerSecond restoredBitrate)
                : m_f(f)
                , m_restoredBitrate(restoredBitrate)
            {}

            virtual void makeEvent(const EventGenerator& generator) const;
        };

        /**
         * Creates a EndTestEvent for the test
         */
        struct EndTest : public EventMaker
        {
            AsyncNetworkFacingBase* const m_f;

            EndTest(AsyncNetworkFacingBase*  const f) : m_f(f) {}

            virtual void makeEvent(const EventGenerator& generator) const;
        };
    } // namespace test
} // namespace abr

#endif // SIMEVENTS_H
