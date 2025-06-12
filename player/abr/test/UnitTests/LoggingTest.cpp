#include "LoggingTest.h"
#include "ABR.h"
#include "gtest/gtest.h"

#include <iostream>
#include <typeinfo>

// Define it here as it's not defined by default
#define ABR_LOG_PRIORITY_PRODUCTION_FLAG 0x01000000

namespace abr {

void testLevelAndPriority(const int logLevel, const int expectedLevel, const int expectedPriority) {

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    EXPECT_EQ(expectedLevel, level);
    EXPECT_EQ(expectedPriority, priority);
}

TEST_F(LoggingTest, testLogLevelAndPriority) {

    // these will have default priority 0
    testLevelAndPriority(ABR_LOG_ERROR, ABR_LOG_ERROR, 0);
    testLevelAndPriority(ABR_LOG_WARNING, ABR_LOG_WARNING, 0);
    testLevelAndPriority(ABR_LOG_MILESTONE, ABR_LOG_MILESTONE, 0);
    testLevelAndPriority(ABR_LOG_MESSAGE, ABR_LOG_MESSAGE, 0);
    testLevelAndPriority(ABR_LOG_TRACE, ABR_LOG_TRACE, 0);

    // these will have production priority 1
    testLevelAndPriority(ABR_LOG_ERROR | ABR_LOG_PRIORITY_PRODUCTION_FLAG, ABR_LOG_ERROR, 1);
    testLevelAndPriority(ABR_LOG_WARNING | ABR_LOG_PRIORITY_PRODUCTION_FLAG, ABR_LOG_WARNING, 1);
    testLevelAndPriority(ABR_LOG_MILESTONE | ABR_LOG_PRIORITY_PRODUCTION_FLAG, ABR_LOG_MILESTONE, 1);
    testLevelAndPriority(ABR_LOG_MESSAGE | ABR_LOG_PRIORITY_PRODUCTION_FLAG, ABR_LOG_MESSAGE, 1);
    testLevelAndPriority(ABR_LOG_TRACE | ABR_LOG_PRIORITY_PRODUCTION_FLAG, ABR_LOG_TRACE, 1);
}

}
