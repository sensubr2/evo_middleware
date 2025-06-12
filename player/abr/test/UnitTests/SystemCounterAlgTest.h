// Copyright (c) 2019 Synamedia. All rights reserved.
#ifndef SYSTEMCOUNTERALGTEST_H
#define SYSTEMCOUNTERALGTEST_H

#include "gtest/gtest.h"
#include "SystemCounterAlgorithm.h"

namespace abr {
        
    void logState(AbsoluteTimeValue t, const SystemCounterState& state);

    class SystemCounterAlgTest : public SystemCounterCallback, public ::testing::Test {
    protected:
        Primitive<ABR_PTS_90_KHZ, ABR_PTS_90_KHZ_UNDEFINED> m_lastDisplayPts;
        Primitive<bool, false> m_lastDisplayPtsEnabled;
    public:
        SystemCounterAlgTest();

        // Inherited via SystemCounterCallback
        virtual bool getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts);

        void enableDisplayPts();
        void disableDisplayPts();
        void setNextDisplayPts(ABR_PTS_90_KHZ pts);
    };

} // namespace abr

#endif // SYSTEMCOUNTERALGTEST_H
