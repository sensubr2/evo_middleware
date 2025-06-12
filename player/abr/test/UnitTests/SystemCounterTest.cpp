
#include "SystemCounterTest.h"
#include "SystemCounter.h"
#include "ABR.h"
#include "gtest/gtest.h"

#include <iostream>
#include <typeinfo>

static abr::porting::mutex mutex;

void stdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(mutex);

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    static abr::SystemCounter sc(0);
    static unsigned long startTime = sc.get(true);
    static abr::porting::map<int, std::string> logLevelLabels = 
        abr::porting::map_list_of<int, std::string>
            (ABR_LOG_ERROR,   "Error")
            (ABR_LOG_WARNING, "Warning")
            (ABR_LOG_MILESTONE, "Milestone")
            (ABR_LOG_MESSAGE, "Message")
            (ABR_LOG_TRACE, "Trace");
    std::cout << "[" << (sc.get(true) - startTime) << "] " << file << ":" << line << " " << logLevelLabels[level] << (ABR_LOG_PRIORITY_PRODUCTION == priority ? "-PROD" : "")  << ":" << logEntry;
}


int main(int argc, char **argv) {
    AbrSetLogger(stdOutLogger);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}


#ifdef ABR_USE_DECODER_CLOCK
namespace abr {

class PtsSupplier : private porting::noncopyable, public SystemCounterCallback {
public:
    static PtsSupplier &getInstance() {
        return m_instance;
    }

    void seed(porting::list<ABR_PTS_90_KHZ> clockTimes) {
        m_requestWithoutClockTime = false;
        m_clockTimes.swap(clockTimes);
    }

    bool consumedAll() const {
        return m_clockTimes.empty() && !m_requestWithoutClockTime;
    }

    virtual bool getLastDisplayPts(ABR_PTS_90_KHZ& lastDisplayPts) {
        if (m_clockTimes.empty()) {
            m_requestWithoutClockTime = true;
            lastDisplayPts = 0;
        } else {
            lastDisplayPts = m_clockTimes.front();
            m_clockTimes.pop_front();
        }
        return true;
    }

    static unsigned long getSystemTime() {
#ifndef __GNUC__
        unsigned long t = ::timeGetTime();
#else
        timeval tv;
        unsigned long t = gettimeofday(&tv, 0) == 0 ? tv.tv_sec * 1000 + tv.tv_usec / 1000 : 0;
#endif
        return t;
    }
private:
    PtsSupplier() : m_requestWithoutClockTime(true) {}

    porting::list<ABR_PTS_90_KHZ> m_clockTimes;

    bool m_requestWithoutClockTime;
    static PtsSupplier m_instance;
};

class Sleeper {
public:
    Sleeper() : m_lastTime(PtsSupplier::getSystemTime()) {
    }

    void sleep(const int ms) {
        int targetTime = m_lastTime + ms;
        int currTime = PtsSupplier::getSystemTime();

        int sleepTime = targetTime - currTime;

        if (sleepTime > 0) {
            porting::sleep(targetTime - currTime);
        }
        m_lastTime = targetTime;
    }

private:
    int m_lastTime;

};

PtsSupplier PtsSupplier::m_instance;

TEST_F(SystemCounterTest, testNoDecoderClock) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);
    systemCounter.enableCallbacks();
    m_clockTimes.push_back(0); // 0ms
    m_clockTimes.push_back(0); // 120ms
    ptsSupplier.seed(m_clockTimes);
    unsigned long startTime = 0;
    Sleeper sleeper;

    for (int count = 0; count < 4; ++count) {
        SCOPED_TRACE(testing::Message() << "count = " << count);
        EXPECT_TRUE(isWithinTolerance(startTime + count * 40, &systemCounter));
        if (count != 3) {
            sleeper.sleep(40);
        }
    }

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}

TEST_F(SystemCounterTest, testUsingDecoderClock) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);
    systemCounter.enableCallbacks();
    m_clockTimes.push_back(~static_cast<ABR_PTS_90_KHZ>(0)); // Invalid value
    m_clockTimes.push_back(90000); // 120ms
    m_clockTimes.push_back(90000 + 90000 / 4); // 200ms -- Advance 250ms
    m_clockTimes.push_back(90000 + 90000 / 2); // 320ms -- Advance 250ms
    PtsSupplier::getInstance().seed(m_clockTimes);

    porting::list<int> expectedTimes;
    expectedTimes.push_back(0); // Invalid value read first
    expectedTimes.push_back(40); // Seed PTS clock.
    expectedTimes.push_back(80);
    expectedTimes.push_back(120);
    expectedTimes.push_back(40 + 250); // 200ms -- First PTS read.
    expectedTimes.push_back(80 + 250); // 240ms
    expectedTimes.push_back(120 + 250); // 280ms
    expectedTimes.push_back(40 + 500); // 320ms -- Second PTS read.
    expectedTimes.push_back(80 + 500); // 360ms

    const unsigned long startTime = 0;

    Sleeper sleeper;

    while (!expectedTimes.empty()) {
        EXPECT_TRUE(isWithinTolerance(expectedTimes.front() + startTime, &systemCounter));
        expectedTimes.pop_front();
        if (!expectedTimes.empty()) {
            sleeper.sleep(40);
        }
    }

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}

TEST_F(SystemCounterTest, testJumpBackDiscontinuity) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);
    systemCounter.enableCallbacks();
    m_clockTimes.push_back(90000); // 0ms
    m_clockTimes.push_back(99000); // 120ms -- increment 100ms
    m_clockTimes.push_back(90000); // 240ms -- jump back.

    PtsSupplier::getInstance().seed(m_clockTimes);
    unsigned long startTime = 0;
    Sleeper sleeper;

    EXPECT_TRUE(isWithinTolerance(startTime, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 100, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 220, &systemCounter));

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}

TEST_F(SystemCounterTest, testJumpForwardDiscontinuity) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);
    systemCounter.enableCallbacks();
    m_clockTimes.push_back(90000); // 0ms
    m_clockTimes.push_back(99000); // 120ms -- increment 100ms
    m_clockTimes.push_back(234000); // 240ms -- jump forward 1500ms.

    PtsSupplier::getInstance().seed(m_clockTimes);
    unsigned long startTime = 0;
    Sleeper sleeper;

    EXPECT_TRUE(isWithinTolerance(startTime, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 100, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 220, &systemCounter));

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}

TEST_F(SystemCounterTest, testStuckPts) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);
    systemCounter.enableCallbacks();
    m_clockTimes.push_back(8384513888LL); // 0ms
    m_clockTimes.push_back(8384521088LL); // 80 ms
    m_clockTimes.push_back(8384531888LL); // 120 ms
    m_clockTimes.push_back(0x1f3c28480LL); // 720 ms
    m_clockTimes.push_back(0x1f3c28480LL); // Clock stuck so expect freewheel
    m_clockTimes.push_back(0x1f3c28480LL);
    m_clockTimes.push_back(0x1f3c28480LL);
    m_clockTimes.push_back(0x1f3c28480LL);
    m_clockTimes.push_back(0x1f3c28480LL);

    PtsSupplier::getInstance().seed(m_clockTimes);
    unsigned long startTime = 0;
    Sleeper sleeper;

    EXPECT_TRUE(isWithinTolerance(startTime, &systemCounter));
    sleeper.sleep(110);
    EXPECT_TRUE(isWithinTolerance(startTime + 110, &systemCounter));
    sleeper.sleep(110);
    EXPECT_TRUE(isWithinTolerance(startTime + 220, &systemCounter));
    // Clock now jumps ~700ms in the future and will stay there
    sleeper.sleep(110);
    EXPECT_TRUE(isWithinTolerance(startTime + 720, &systemCounter));
    sleeper.sleep(40);
    EXPECT_TRUE(isWithinTolerance(startTime + 760, &systemCounter));
    sleeper.sleep(70);
    // Expect another clock read here, where we discover the PTS is stuck and
    // start to freewheel the clock
    EXPECT_TRUE(isWithinTolerance(startTime + 810, &systemCounter));
    sleeper.sleep(110);
    EXPECT_TRUE(isWithinTolerance(startTime + 920, &systemCounter));
    sleeper.sleep(110);
    EXPECT_TRUE(isWithinTolerance(startTime + 1030, &systemCounter));
    sleeper.sleep(110);
    EXPECT_TRUE(isWithinTolerance(startTime + 1140, &systemCounter));
    sleeper.sleep(110);
    EXPECT_TRUE(isWithinTolerance(startTime + 1250, &systemCounter));

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}

TEST_F(SystemCounterTest, testDecoderClockDisableReenable) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);
    systemCounter.enableCallbacks();
    m_clockTimes.push_back(90000); // 0ms
    m_clockTimes.push_back(0); // 120ms -- decoder disabled.
    m_clockTimes.push_back(99000); // 240ms -- reseed PTS clock.

    PtsSupplier::getInstance().seed(m_clockTimes);
    unsigned long startTime = 0;
    Sleeper sleeper;

    EXPECT_TRUE(isWithinTolerance(startTime, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 120, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 240, &systemCounter));

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}

TEST_F(SystemCounterTest, DISABLED_testDecoderClockDisableReenableDiscontinuous) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);
    systemCounter.enableCallbacks();
    m_clockTimes.push_back(9000); // 480ms -- reseed PTS clock.
    m_clockTimes.push_back(18000); // 480ms -- reseed PTS clock.
    m_clockTimes.push_back(27000); // 480ms -- reseed PTS clock.
    m_clockTimes.push_back(0x18FFFFFFFULL); // 0ms
    m_clockTimes.push_back(0x18FFFFFFFULL + 9000ULL); // 120ms
    m_clockTimes.push_back(0x18FFFFFFFULL + 18000ULL); // 240ms

    PtsSupplier::getInstance().seed(m_clockTimes);
    unsigned long startTime = 0;
    Sleeper sleeper;

    EXPECT_TRUE(isWithinTolerance(startTime, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 100, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 200, &systemCounter));
    sleeper.sleep(120);
    systemCounter.disableCallbacks();
    EXPECT_TRUE(isWithinTolerance(startTime + 300, &systemCounter));
    sleeper.sleep(100);
    systemCounter.enableCallbacks();
    EXPECT_TRUE(isWithinTolerance(startTime + 400, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 500, &systemCounter));

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}

TEST_F(SystemCounterTest, testDecoderClockDisabled) {
    PtsSupplier &ptsSupplier = PtsSupplier::getInstance();
    SystemCounter systemCounter(&ptsSupplier);

    PtsSupplier::getInstance().seed(m_clockTimes);
    unsigned long startTime = 0;
    Sleeper sleeper;

    EXPECT_TRUE(isWithinTolerance(startTime, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 120, &systemCounter));
    sleeper.sleep(120);
    EXPECT_TRUE(isWithinTolerance(startTime + 240, &systemCounter));

    EXPECT_TRUE(PtsSupplier::getInstance().consumedAll());

}


::testing::AssertionResult SystemCounterTest::isWithinTolerance(ABR_PTS_90_KHZ testTime, SystemCounter *systemCounter) {
    const int toleranceMs = 50;
    const unsigned long currTime = systemCounter->get();

    if (currTime <= testTime + toleranceMs && currTime + toleranceMs >= testTime) {
        return ::testing::AssertionSuccess() <<
            " current time " << currTime <<
            " expected time " << testTime <<
            " tolerance " << toleranceMs;
    } else {
        return ::testing::AssertionFailure() <<
            " current time " << currTime <<
            " expected time " << testTime <<
            " tolerance " << toleranceMs;
    }
}

};

#endif // ABR_USE_DECODER_CLOCK

