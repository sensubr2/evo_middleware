#include <gtest/gtest.h>

#include "Command.h"
#include "aws/core/Aws.h"
#include "aws/core/client/ClientConfiguration.h"
#include <aws/core/http/HttpClientFactory.h>

#include "LogController.h"

#include "TestUtils.h"

TEST(DISABLED_S3, PushFailure)
{
    cltest::CloudLogger cloudLogger;

    auto logController = cloudLogger.logController();
    logController->run();
    logController->execCommand("ACTION=UPLOAD_LOG;PROCESS=epgapp;REASON=CRASH");

    cloudLogger.run();
}

TEST(DISABLED_LogController, persistLogs)
{
    cltest::CloudLogger cloudLogger;

    auto logController = cloudLogger.logController();

    auto cmd = CommandParser::parse("ACTION=UPLOAD_LOG;PROCESS=MW;REASON=CRASH");

    cmd->setLogFolder("/tmp/log");

    ASSERT_EQ(logController->persistLogs(cmd), true);

    ASSERT_TRUE(logController->isPersisted(cmd));
}
