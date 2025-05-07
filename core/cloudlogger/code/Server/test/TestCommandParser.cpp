#include <asio.hpp>
#include <asio/io_context.hpp>
#include <boost/filesystem.hpp>
#include <chrono>
#include <gtest/gtest.h>
#include <vector>

#include "CloudLogger.h"
#include "Command.h"
#include "LogController.h"

TEST(Command, parse)
{
    ASSERT_EQ(CommandParser::parse("ACTION=Some Blah.."), nullptr);
    ASSERT_EQ(CommandParser::parse("ACTION=UPLOAD_LOG")->actionType(), UploadLogs);
}

TEST(Command, logFolder)
{
    auto cmd = CommandParser::parse("ACTION=UPLOAD_LOG");

    // insert
    cmd->setLogFolder("/tmp/log");
    ASSERT_EQ(cmd->logFolder(), "/tmp/log");

    // update
    cmd->setLogFolder("/mnt/flash/cloudlogger/logs");
    ASSERT_EQ(cmd->logFolder(), "/mnt/flash/cloudlogger/logs");
}

TEST(Command, EmmSendLog)
{
    // valid
    {
        auto cmd = CommandParser::parse("ACTION=EMM_SENDLOG;DATA={\"SecondsToSendLog\":12345}");
        ASSERT_TRUE(cmd);
        auto emm = cmd->emmSendLogData();
        ASSERT_EQ(emm->secondsToSendLog, 12345);
    }

    // invalid(s)
    std::vector<std::string> inputs = {
        "ACTION=EMM_SENDLOG;DATA={}",
        "ACTION=EMM_SENDLOG;DATA={\"invalid\":0}",
        "ACTION=EMM_SENDLOG;DATA={\"secondsToSendLog\":-1}",
        "ACTION=EMM_SENDLOG;DATA={\"secondsToSendLog\":\"AA\"}",
    };

    for (const auto& in : inputs) {
        auto cmd = CommandParser::parse(in);
        ASSERT_FALSE(cmd);
    }
}

TEST(Command, EmmLogControl)
{
    // valid
    {
        auto cmd = CommandParser::parse("ACTION=EMM_LOG_CONTROL;DATA={\"TimeToLive\":7200,\"LoggingEnabled\":true,\"ScenarioFlags\":34,\"AutoFailureDetectionInterval\":200,\"PersistenceEnabled\":true,\"CrashReportEnabled\":true,\"HangReportEnabled\":false,\"ScenarioReportEnabled\":false}");
        ASSERT_TRUE(cmd);
        auto emm = cmd->emmLogControlData();

        ASSERT_EQ(emm->ttlSec(), 7200);
        ASSERT_EQ(emm->loggingEnabled(), true);
        ASSERT_FALSE(emm->periodicLogPushEnabled().has_value());
        ASSERT_EQ(emm->scenarioFlags().value(), 0x22);
        ASSERT_EQ(emm->autoFailureDetectionInterval().value(), 200);
        ASSERT_EQ(emm->persistanceEnabled().value(), true);
        ASSERT_EQ(emm->crashReportEnabled().value(), true);
        ASSERT_EQ(emm->hangReportEnabled().value(), false);
        ASSERT_EQ(emm->scenarioReportEnabled().value(), false);
    }

    // invalid(s)
    std::vector<std::string> inputs = {
        // empty
        "ACTION=EMM_LOG_CONTROL;DATA={}",
        // missing ttl
        "ACTION=EMM_LOG_CONTROL;DATA={\"TimeToLive__\":true,\"ScenarioFlags\":34,\"AutoFailureDetectionInterval\":200,\"PersistenceEnabled\":true,\"CrashReportEnabled\":true,\"HangReportEnabled\":false,\"ScenarioFailureReport\":false}",
        // malformed json
        "ACTION=EMM_LOG_CONTROL;DATA=\"TimeToLive\":true,\"ScenarioFlags\":34,\"AutoFailureDetectionInterval\":200,\"PersistenceEnabled\":true,\"CrashReportEnabled\":true,\"HangReportEnabled\":false,\"ScenarioFailureReport\":false}",
        // invalid ttl
        // "ACTION=EMM_LOG_CONTROL;DATA={\"TimeToLive\":\"AA\",\"ScenarioFlags\":34,\"AutoFailureDetectionInterval\":200,\"PersistenceEnabled\":true,\"CrashReportEnabled\":true,\"HangReportEnabled\":false,\"ScenarioFailureReport\":false}",
    };
    for (const auto& in : inputs) {
        auto cmd = CommandParser::parse(in);

        if (cmd) {
            std::cout << "ttl " << cmd->emmLogControlData()->ttlSec() << std::endl;
        }
        ASSERT_FALSE(cmd);
    }
}

TEST(Command, csds)
{
    // valid
    {
        auto cmd = CommandParser::parse("ACTION=CSDS_CLOUDLOGGING;DATA={\"LogControlConfig\":\"1,1,1,0,255,599\",\"LogPushToS3Enabled\":1,\"AwsCognitoIdentityPoolId\":\"ap-south-1:56a51c43-2434-4f44-bc12-de3b484783f8\",\"AwsCognitoIdentityProviderId\":\"sg.narmada.ivpdth.in/oauth2\",\"endpoints\":{\"5\":[\"\"]},\"AwsRegion\":\"ap-south-1\",\"LogPushToS3RetryInterval\":600,\"AwsS3Bucket\":\"beinstblogs\",\"LogPushToS3RandomizationValue\":0}");
        ASSERT_TRUE(cmd);
        auto csds_cl = cmd->csdsCLData();

        ASSERT_TRUE(csds_cl);

        ASSERT_EQ(csds_cl->awsRegion, "ap-south-1");
        ASSERT_EQ(csds_cl->awsS3bucket, "beinstblogs");
        ASSERT_EQ(csds_cl->awsCognitoIdentityPoolId, "ap-south-1:56a51c43-2434-4f44-bc12-de3b484783f8");
        // even though command contains awsCognitoIdentityProviderId it is not parsed
        ASSERT_EQ(csds_cl->awsCognitoIdentityProviderId, "");
        ASSERT_EQ(csds_cl->logPushToS3Enabled(), true);
        ASSERT_EQ(csds_cl->persistanceEnabled(), true);
        ASSERT_EQ(csds_cl->crashReportEnabled(), true);
        ASSERT_EQ(csds_cl->hangReportEnabled(), true);
        ASSERT_EQ(csds_cl->scenarioReportEnabled(), false);
        ASSERT_EQ(csds_cl->scenarioFlags(), 0xFF);
        ASSERT_EQ(csds_cl->autoFailureDetectionIntervalSec(), 599);
        ASSERT_EQ(csds_cl->logPushToS3RandomizationValue(), 0);
        ASSERT_EQ(csds_cl->logPushToS3RetryInterval(), 600);
    }
}

TEST(Command, csdsEq)
{
    auto csds_cl1 = CommandParser::parse("ACTION=CSDS_CLOUDLOGGING;DATA={\"LogControlConfig\":\"1,1,1,0,255,599\",\"LogPushToS3Enabled\":1,\"AwsCognitoIdentityPoolId\":\"ap-south-1:56a51c43-2434-4f44-bc12-de3b484783f8\",\"AwsCognitoIdentityProviderId\":\"sg.narmada.ivpdth.in/oauth2\",\"endpoints\":{\"5\":[\"\"]},\"AwsRegion\":\"ap-south-1\",\"LogPushToS3RetryInterval\":600,\"AwsS3Bucket\":\"beinstblogs\",\"LogPushToS3RandomizationValue\":0}")->csdsCLData();
    auto csds_cl2 = csds_cl1;
    auto csds_cl3 = CommandParser::parse("ACTION=CSDS_CLOUDLOGGING;DATA={\"LogControlConfig\":\"1,1,1,0,255,600\",\"LogPushToS3Enabled\":1,\"AwsCognitoIdentityPoolId\":\"ap-south-1:56a51c43-2434-4f44-bc12-de3b484783f8\",\"AwsCognitoIdentityProviderId\":\"sg.narmada.ivpdth.in/oauth2\",\"endpoints\":{\"5\":[\"\"]},\"AwsRegion\":\"ap-south-1\",\"LogPushToS3RetryInterval\":600,\"AwsS3Bucket\":\"beinstblogs\",\"LogPushToS3RandomizationValue\":0}")->csdsCLData();

    ASSERT_TRUE(is_shared_equal(csds_cl1, csds_cl2));
    ASSERT_TRUE(is_shared_equal(csds_cl2, csds_cl1));

    ASSERT_TRUE(!is_shared_equal(csds_cl1, csds_cl3));
    ASSERT_TRUE(!is_shared_equal(csds_cl3, csds_cl1));

    csds_cl1.reset();
    ASSERT_TRUE(!is_shared_equal(csds_cl1, csds_cl2));
    ASSERT_TRUE(!is_shared_equal(csds_cl2, csds_cl1));

    csds_cl3.reset();
    ASSERT_TRUE(is_shared_equal(csds_cl1, csds_cl3));
    ASSERT_TRUE(is_shared_equal(csds_cl3, csds_cl1));
}

TEST(Command, csds_sg)
{
    // invalid csds sg
    std::vector<std::string> inputs = {
        "{}",
        "{\"endpoints\":{}}",
        "{\"endpoints\":{\"5\":{\"obj\":\"should have been array\"}}}",
        "{\"endpoints\":{\"5\":[]}}",
        "{\"endpoints\":{\"5\":[\"\"]}}",
        // "{\"endpoints\":{\"5\":[\"invalid\"]}}",
    };

    for (const auto& in : inputs) {
        Aws::Utils::Json::JsonValue json { in };
        ASSERT_TRUE(json.WasParseSuccessful());
        ASSERT_FALSE(CsdsSG::fromJson(json.View()));
    }

    // valid csds sg
    std::string data = "{\"holddownTime\":12000,\"owmTimeout\":12000,\"owmRetryTimeout\":8000,\"maximumHeadendConnectionDelay\":1200,\"endpoints\":{\"5\":[\"https://sg.narmada.ivpdth.in:9443\", \"\"]},\"offlineMaxBackoffTime\":20000,\"requestTimeout\":1000}";

    Aws::Utils::Json::JsonValue json { data };
    auto csds_sg = CsdsSG::fromJson(json.View());
    ASSERT_TRUE(csds_sg);

    ASSERT_EQ("sg.narmada.ivpdth.in/oauth2", csds_sg->awsCognitoIdentityProviderId);
}

TEST(Command, timer)
{
    auto cmd = CommandParser::parse("ACTION=EMM_SENDLOG;DATA={\"SecondsToSendLog\":1}");

    asio::io_context ctx;

    // ref
    auto& timer1 = cmd->timer(ctx);
    auto& timer2 = cmd->timer(ctx);

    // ptr
    ASSERT_TRUE(&timer1 == &timer2);

    auto emm            = cmd->emmSendLogData();
    bool timerTriggered = false;

    timer1.expires_after(std::chrono::milliseconds(emm->secondsToSendLog));
    timer1.async_wait([&timerTriggered](const asio::error_code& ec) {
        timerTriggered = true;
    });

    ctx.run_for(std::chrono::milliseconds(50));
    ASSERT_TRUE(timerTriggered);
}

TEST(Command, recreate_cmd_crash)
{
    init_logger();

    std::string dir = "/mnt/flash/cloudlogger/logs/1695742796635_287347725370_dCTAP_CRASH";
    fs::create_directory(dir);
    auto cmd = Command::fromPath(dir);

    ASSERT_TRUE(cmd);

    ASSERT_EQ(ActionType::UploadLogs, cmd->actionType());
    ASSERT_EQ("dCTAP", cmd->process());
    ASSERT_EQ("CRASH", cmd->reason());

    fs::remove_all(dir);
}

TEST(Command, recreate_cmd_emm)
{
    init_logger();

    std::string dir = "/mnt/flash/cloudlogger/logs/1695742796635_287347725370__EMM";
    fs::create_directory(dir);
    auto cmd = Command::fromPath(dir);

    ASSERT_TRUE(cmd);

    ASSERT_EQ(ActionType::UploadLogs, cmd->actionType());
    ASSERT_EQ("", cmd->process());
    ASSERT_EQ("EMM", cmd->reason());

    fs::remove_all(dir);
}
