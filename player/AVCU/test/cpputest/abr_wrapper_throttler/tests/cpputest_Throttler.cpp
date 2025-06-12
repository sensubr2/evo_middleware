#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

#include "systemutil_api.fff.h"

#include "abr_wrapper_throttler.hpp"

using namespace AbrWrapper;

class TimespecCopier : public MockNamedValueCopier
{
    public:
        virtual void copy(void* out, const void* in)
        {
            *(SYSTEMUTIL_SYNC_timespec*) out = *(const SYSTEMUTIL_SYNC_timespec*)in;
        }
};

class TimespecComparator : public MockNamedValueComparator
{
    public:
        virtual bool isEqual(const void* object1, const void* object2)
        {
            SYSTEMUTIL_SYNC_timespec *ts1 = (SYSTEMUTIL_SYNC_timespec *)object1;
            SYSTEMUTIL_SYNC_timespec *ts2 = (SYSTEMUTIL_SYNC_timespec *)object2;
            return (ts1->tv_sec == ts2->tv_sec) && (ts1->tv_nsec == ts2->tv_nsec);
        }

        virtual SimpleString valueToString(const void* object)
        {
            SYSTEMUTIL_SYNC_timespec *ts = (SYSTEMUTIL_SYNC_timespec *)object;
            std::stringstream ss;
            ss << (ts->tv_sec) << " seconds " << (ts->tv_nsec) << " nanoseconds";
            return StringFrom(ss.str());
        }
};

TEST_GROUP(EnabledThrottler)
{
    TimespecCopier timespecCopier;
    TimespecComparator timespecComparator;

    Throttler *m_throttler;

    void setup()
    {
        mock().installCopier("SYSTEMUTIL_SYNC_timespec", timespecCopier);
        mock().installComparator("SYSTEMUTIL_SYNC_timespec", timespecComparator);

        mock().expectOneCall("AVCU_CONFIG_UseThrottler").andReturnValue(true);
        mock().expectOneCall("AVCU_CONFIG_ThrottlerGetLimit").andReturnValue(5120);

        m_throttler = ThrottlerFactory::createThrottlerInstance(1024, ABR_STREAM_VIDEO);
    }

    void teardown()
    {
        delete m_throttler;

        mock().checkExpectations();
        mock().removeAllComparatorsAndCopiers();
        mock().clear();
    }
};

TEST(EnabledThrottler, DelayFlushingToDisk)
{
    SYSTEMUTIL_SYNC_timespec curr_time1  = {4, 100000000};
    SYSTEMUTIL_SYNC_timespec curr_time2  = {4, 200000000};
    SYSTEMUTIL_SYNC_timespec curr_time3  = {4, 300000000};
    SYSTEMUTIL_SYNC_timespec abs_timeout = {4, 400000000};

    /* Signal flushing complete this will store current time. */
    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &curr_time1);

    m_throttler->signalFlushToDiskCompleted();

    /* New flush request - expect flushing to be dalayed. */
    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &curr_time2);

    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &curr_time3);

    mock().expectOneCall("SYSTEMUTIL_SYNC_CondTimedWait")
          .withParameterOfType("SYSTEMUTIL_SYNC_timespec", "abs_timeout", &abs_timeout);

    m_throttler->delayFlushToDiskIfRequired();
}

TEST(EnabledThrottler, DoNotDelayFlushRequestIfEnoughTimeElapsed)
{
    SYSTEMUTIL_SYNC_timespec last_flush_time  = {4, 100000000};
    SYSTEMUTIL_SYNC_timespec curr_time  = {6, 100000000};

    /* Signal flushing complete this will set last flush time. */
    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &last_flush_time);

    m_throttler->signalFlushToDiskCompleted();

    /* Flush requested after 2 seconds - no delay expected.*/
    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &curr_time);

    mock().expectNoCall("SYSTEMUTIL_SYNC_CondTimedWait");

    m_throttler->delayFlushToDiskIfRequired();
}

TEST(EnabledThrottler, DoNotDelayFirstFlushRequest)
{
    SYSTEMUTIL_SYNC_timespec curr_time  = {6, 100000000};

    /* First flush request. Last flush time will be 0 - no delay expected. */
    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &curr_time);

    mock().expectNoCall("SYSTEMUTIL_SYNC_CondTimedWait");

    m_throttler->delayFlushToDiskIfRequired();
}

TEST(EnabledThrottler, NoDelayIfClockJumpsBack)
{
    SYSTEMUTIL_SYNC_timespec last_flush_time  = {6, 100000000};
    SYSTEMUTIL_SYNC_timespec curr_time  = {2, 100000000};

    /* Signal flushing complete this will set last flush time. */
    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &last_flush_time);
    
    m_throttler->signalFlushToDiskCompleted();

    /* Flush requested. Clock jumped back - no delay expected. */
    mock().expectOneCall("SYSTEMUTIL_SYNC_GetTime")
          .withOutputParameterOfTypeReturning("SYSTEMUTIL_SYNC_timespec", "ts", &curr_time);

    mock().expectNoCall("SYSTEMUTIL_SYNC_CondTimedWait");

    m_throttler->delayFlushToDiskIfRequired();
}


TEST_GROUP(DisabledThrottler)
{
    Throttler *m_throttler;

    void setup()
    {
        mock().expectOneCall("AVCU_CONFIG_UseThrottler").andReturnValue(false);
        mock().expectNoCall("AVCU_CONFIG_ThrottlerGetLimit");

        m_throttler = ThrottlerFactory::createThrottlerInstance(400, ABR_STREAM_VIDEO);
    }

    void teardown()
    {
        delete m_throttler;

        mock().checkExpectations();
        mock().clear();
    }
};

TEST(DisabledThrottler, NoActions)
{
    mock().expectNoCall("SYSTEMUTIL_SYNC_GetTime");
    mock().expectNoCall("SYSTEMUTIL_SYNC_CondTimedWait");

    m_throttler->delayFlushToDiskIfRequired();
    m_throttler->signalFlushToDiskCompleted();
}
