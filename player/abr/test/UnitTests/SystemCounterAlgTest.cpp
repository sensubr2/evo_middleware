
#include "SystemCounter.h"
#include "SystemCounterAlgTest.h"
#include "PCR.h"

namespace abr{

    SystemCounterAlgTest::SystemCounterAlgTest() {
        enableDisplayPts();
        setNextDisplayPts(90000);
    }

    bool SystemCounterAlgTest::getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts) {
        if (m_lastDisplayPtsEnabled) {
            lastDisplayPts = m_lastDisplayPts;
        }
        return m_lastDisplayPtsEnabled;
    }

    void SystemCounterAlgTest::enableDisplayPts() {
        m_lastDisplayPtsEnabled = true;
    }
    void SystemCounterAlgTest::disableDisplayPts() {
        m_lastDisplayPtsEnabled = false;
    }
    void SystemCounterAlgTest::setNextDisplayPts(ABR_PTS_90_KHZ pts) {
        m_lastDisplayPts = pts;
    }

    void logState(AbsoluteTimeValue t, const SystemCounterState& state) {
        LOG_MESSAGE("System clock debug data: m_firstPtsTime = " + porting::lexical_cast<porting::string>(state.m_firstPtsTime) +
            ", m_mostRecentPts = " + porting::lexical_cast<porting::string>(state.m_mostRecentPts) +
            ", m_firstPts = " + porting::lexical_cast<porting::string>(state.m_firstPts) +
            ", m_mostRecentPtsTime = " + porting::lexical_cast<porting::string>(state.m_mostRecentPtsTime) +
            ", t = " + porting::lexical_cast<porting::string>(t) +
            ", m_lastSystemCounterTime = " + porting::lexical_cast<porting::string>(state.m_lastSystemCounterTime));

    }

TEST_F(SystemCounterAlgTest, testGetTime) {
    AbsoluteTimeValue t = 10000;
    bool seeded = false;
    SystemCounterState state;
    DurationMs step = 20;
    for (AbsoluteTimeValue d = 0; d < 10000; d += step) {
        SystemCounterAlgorithm alg(t + d, state);
        bool seedFinished = alg.seedDecoderClocks(true, this);
        if (seedFinished && !seeded) {
            seeded = true;
        } else {
            EXPECT_EQ(seedFinished, seeded);
        }
        AbsoluteTimeValue t_adjusted = alg.getTimeMonotonic();
        EXPECT_EQ(t_adjusted, d);
        setNextDisplayPts(m_lastDisplayPts + step * 90);
    }
}

TEST_F(SystemCounterAlgTest, testGetTimeSlowPtsIncrease) {
    AbsoluteTimeValue t = 10000;
    bool seeded = false;
    SystemCounterState state;
    DurationMs step = 40;
    AbsoluteTimeValue prevValue = 0;
    for (AbsoluteTimeValue d = 0; d < 1000; d += step) {
        SystemCounterAlgorithm alg(t + d, state);
        bool seedFinished = alg.seedDecoderClocks(true, this);
        if (!seeded && seedFinished) {
            seeded = true;
        }
        AbsoluteTimeValue t_adjusted = alg.getTimeMonotonic();

        if (seeded) {
            EXPECT_GE(t_adjusted, prevValue);
        }

        prevValue = t_adjusted;
        setNextDisplayPts(m_lastDisplayPts + step * 67);
    }
}

/**
 * Enforce monotonically increasing times even if system clock goes backwards
 * Before SECDEV-31498 this could leave the SystemCounter with a stuck large value if t goes negative
 */
TEST_F(SystemCounterAlgTest, testGetTimeGettingStuck) {
    SystemCounterState state;
    AbsoluteTimeValue t = 7538;
    AbsoluteTimeValue prevValue = 0;
    DurationMs step = 120;
    {
        setNextDisplayPts(18000);
        AbsoluteTimeValue currentTime = t;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        EXPECT_EQ(newValue, prevValue);
        prevValue = newValue;
    }
    {
        setNextDisplayPts(28800);
        AbsoluteTimeValue currentTime = t + step;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        EXPECT_GT(newValue, prevValue);
        prevValue = newValue;
    }
    {
        setNextDisplayPts(36000);
        AbsoluteTimeValue currentTime = t + 2 * step;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        EXPECT_GT(newValue, prevValue);
        prevValue = newValue;
    }
    // PTS repeats
    {
        setNextDisplayPts(36000);
        AbsoluteTimeValue currentTime = t + 3 * step;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        EXPECT_GT(newValue, prevValue);
        prevValue = newValue;
    }
    {
        setNextDisplayPts(36000);
        AbsoluteTimeValue currentTime = t + 3 * step;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        // time value stands still
        EXPECT_EQ(newValue, prevValue);
        prevValue = newValue;
    }
    // time goes backwards!
    {
        setNextDisplayPts(36000);
        AbsoluteTimeValue currentTime = t + 3 * step - 40000;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        // time value stands still
        EXPECT_EQ(newValue, prevValue);
        prevValue = newValue;
    }
    // back to normal
    {
        setNextDisplayPts(36000);
        AbsoluteTimeValue currentTime = t + 3 * step;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        // time value stands still
        EXPECT_EQ(newValue, prevValue);
        prevValue = newValue;
    }
    {
        setNextDisplayPts(79200);
        AbsoluteTimeValue currentTime = t + 4 * step;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        EXPECT_GT(newValue, prevValue);
        prevValue = newValue;
    }
    {
        setNextDisplayPts(90000);
        AbsoluteTimeValue currentTime = t + 5 * step;
        SystemCounterAlgorithm alg(currentTime, state);
        alg.seedDecoderClocks(true, this);
        AbsoluteTimeValue newValue = alg.getTimeMonotonic();
        EXPECT_GT(newValue, prevValue);
        prevValue = newValue;
    }
}

}

