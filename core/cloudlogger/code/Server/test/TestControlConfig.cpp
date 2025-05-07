#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/utils/json/JsonSerializer.h>
#include <gtest/gtest.h>

#include <boost/filesystem.hpp>
#include <string>

#include "Command.h"
#include "Context.h"
#include "ControlConfig.h"

#include "TestUtils.h"

// csds_sg
const char* CSDS_SG = "{\"holddownTime\":12000,\"owmTimeout\":12000,\"owmRetryTimeout\":8000,\"maximumHeadendConnectionDelay\":1200,\"endpoints\":{\"5\":[\"https://sg.narmada.ivpdth.in:9443\", \"\"]},\"offlineMaxBackoffTime\":20000,\"requestTimeout\":1000}";

// csds_cl with all control config enabled
const char* CSDS_CC_ENABLED  = "{\"AwsS3Bucket\":\"beinstblogs\",\"LogControlConfig\":\"1,1,1,1,255,600\",\"LogPushToS3Enabled\":1,\"LogPushToS3RetryInterval\":600,\"AwsCognitoIdentityPoolId\":\"ap-south-1:56a51c43-2434-4f44-bc12-de3b484783f8\",\"endpoints\":{\"5\":[\"\"]},\"AwsRegion\":\"ap-south-1\",\"LogPushToS3RandomizationValue\":0}";
const char* CSDS_CC_DISABLED = "{\"AwsS3Bucket\":\"beinstblogs\",\"LogControlConfig\":\"0,0,0,0,0,0\",\"LogPushToS3Enabled\":1,\"LogPushToS3RetryInterval\":600,\"AwsCognitoIdentityPoolId\":\"ap-south-1:56a51c43-2434-4f44-bc12-de3b484783f8\",\"endpoints\":{\"5\":[\"\"]},\"AwsRegion\":\"ap-south-1\",\"LogPushToS3RandomizationValue\":0}";

const char* EMM_CC_ENABLED  = "{\"TimeToLive\":7200,\"LoggingEnabled\":true,\"ScenarioFlags\":255,\"AutoFailureDetectionInterval\":0,\"PersistenceEnabled\":true,\"CrashReportEnabled\":true,\"HangReportEnabled\":true,\"ScenarioReportEnabled\":true}";
const char* EMM_CC_DISABLED = "{\"TimeToLive\":0,\"LoggingEnabled\":false,\"ScenarioFlags\":0,\"AutoFailureDetectionInterval\":0,\"PersistenceEnabled\":false,\"CrashReportEnabled\":false,\"HangReportEnabled\":false,\"ScenarioReportEnabled\":false}";

const char* CONFIG_CRASH_REPORTING_ON  = "{\"LogRoot\": \"/tmp/log\",\"LogRotationIntervalSec\": 600,\"maxLogFolderSizeInRam\": 2097152,\"maxLogFolderSizeInFlash\": 2097152,\"FlashRoot\": \"/mnt/flash/cloudlogger\",\"scenarioReportEnabled\": false,\"CrashReportEnabled\": true}";
const char* CONFIG_CRASH_REPORTING_OFF = "{\"LogRoot\": \"/tmp/log\",\"LogRotationIntervalSec\": 600,\"maxLogFolderSizeInRam\": 2097152,\"maxLogFolderSizeInFlash\": 2097152,\"FlashRoot\": \"/mnt/flash/cloudlogger\",\"scenarioReportEnabled\": false,\"CrashReportEnabled\": false}";

class ControlConfigTest : public ::testing::Test {
public:
protected:
    virtual void SetUp()
    {
        // Create a temporary dir
        char tmp[] = { "/tmp/cloudlogger_XXXXXX" };
        logDir     = mkdtemp(tmp);

        // Check if the dir was created successfully.
        ASSERT_FALSE(logDir.empty());
    }

    virtual void TearDown()
    {
        boost::filesystem::remove("/mnt/flash/cloudlogger/csds_cl.json");
        boost::filesystem::remove("/mnt/flash/cloudlogger/emm.json");
        // boost::filesystem::remove_all(logDir);
        logDir.clear();
    }

    Config buildConfig(const std::string& str)
    {
        Aws::Utils::Json::JsonValue json { str };
        json.WithString("FlashRoot", logDir);
        return Config { json.View() };
    }

    std::string logDir;
};

// this is no more a valid test as config cannot be initiated from invalid path
#if 0
TEST_F(ControlConfigTest, init_invalid)
{
    auto cfg = Config::fromJson("");

    // crash reporting is enabled by default
    ASSERT_TRUE(cfg.crashReportEnabled);

    // scenario reporting is disabled by default
    ASSERT_FALSE(cfg.scenarioReportEnabled);

    auto control = make_unique<ControlConfig>(cfg);

    ASSERT_FALSE(control->csds_cl);
    ASSERT_FALSE(control->emm);
}
#endif

TEST_F(ControlConfigTest, init_valid)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);
    ASSERT_FALSE(cfg.crashReportEnabled);

    cltest::CloudLogger cloudlogger(cfg);
    auto control = make_unique<ControlConfig>(cloudlogger.context());

    ASSERT_FALSE(control->csds_cl);
    ASSERT_FALSE(control->emm);
}

TEST_F(ControlConfigTest, csds_cl)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    ASSERT_FALSE(cfg.crashReportEnabled);

    cltest::CloudLogger cloudlogger(cfg);
    auto control = make_unique<ControlConfig>(cloudlogger.context());

    ASSERT_FALSE(control->csds_cl);
    ASSERT_FALSE(control->emm);

    ASSERT_FALSE(control->crashReportEnabled());

    // csds_cl update
    {
        auto json = Aws::Utils::Json::JsonValue(CSDS_CC_ENABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto csds_cl = CsdsCL::fromJson(json.View());

        control->setCsdsCL(csds_cl);
        ASSERT_TRUE(control->csds_cl);
        ASSERT_TRUE(control->crashReportEnabled());
    }

    {
        // csds_cl update again, with all control configs disabled
        auto json = Aws::Utils::Json::JsonValue(CSDS_CC_DISABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto csds_cl = CsdsCL::fromJson(json.View());

        control->setCsdsCL(csds_cl);
        ASSERT_TRUE(control->csds_cl);
        ASSERT_FALSE(control->crashReportEnabled());
    }
}

TEST_F(ControlConfigTest, emm)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    ASSERT_FALSE(cfg.crashReportEnabled);
    ASSERT_FALSE(cfg.scenarioReportEnabled);

    cltest::CloudLogger cloudlogger(cfg);
    auto control = make_unique<ControlConfig>(cloudlogger.context());

    ASSERT_FALSE(control->csds_cl);
    ASSERT_FALSE(control->emm);

    ASSERT_FALSE(control->crashReportEnabled());

    // emm update
    {
        auto json = Aws::Utils::Json::JsonValue(EMM_CC_ENABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto emm = EmmLogControlData::fromJson(json.View());

        control->setEmm(emm);
        ASSERT_TRUE(control->emm);
        ASSERT_TRUE(control->crashReportEnabled());
    }

    {
        // emm update again, with all control configs disabled
        auto json = Aws::Utils::Json::JsonValue(EMM_CC_DISABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto emm = EmmLogControlData::fromJson(json.View());

        control->setEmm(emm);
        ASSERT_TRUE(control->emm);
        ASSERT_FALSE(control->crashReportEnabled());
    }
}

TEST_F(ControlConfigTest, csds_and_emm)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    ASSERT_FALSE(cfg.crashReportEnabled);
    ASSERT_FALSE(cfg.scenarioReportEnabled);

    cltest::CloudLogger cloudlogger(cfg);
    auto control = make_unique<ControlConfig>(cloudlogger.context());

    ASSERT_FALSE(control->csds_cl);
    ASSERT_FALSE(control->emm);

    ASSERT_FALSE(control->crashReportEnabled());

    // csds_cl update
    {
        auto json = Aws::Utils::Json::JsonValue(CSDS_CC_ENABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto csds_cl = CsdsCL::fromJson(json.View());

        control->setCsdsCL(csds_cl);
        ASSERT_TRUE(control->csds_cl);
    }

    // emm update, with all control configs disabled
    {
        auto json = Aws::Utils::Json::JsonValue(EMM_CC_DISABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto emm = EmmLogControlData::fromJson(json.View());

        control->setEmm(emm);
        ASSERT_TRUE(control->emm);
    }

    // emm has heiher priority over csds_cl
    // verify all CC are disabled
    ASSERT_FALSE(control->crashReportEnabled());
}

TEST_F(ControlConfigTest, emm_and_csds)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    ASSERT_FALSE(cfg.crashReportEnabled);
    ASSERT_FALSE(cfg.scenarioReportEnabled);

    cltest::CloudLogger cloudlogger(cfg);
    auto control = make_unique<ControlConfig>(cloudlogger.context());

    ASSERT_FALSE(control->csds_cl);
    ASSERT_FALSE(control->emm);

    ASSERT_FALSE(control->crashReportEnabled());

    // emm update, with all control configs enabled
    {
        auto json = Aws::Utils::Json::JsonValue(EMM_CC_ENABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto emm = EmmLogControlData::fromJson(json.View());

        control->setEmm(emm);
        ASSERT_TRUE(control->emm);
    }

    // csds_cl update, with all configs disabled
    {
        auto json = Aws::Utils::Json::JsonValue(CSDS_CC_DISABLED);
        ASSERT_TRUE(json.WasParseSuccessful());
        auto csds_cl = CsdsCL::fromJson(json.View());

        control->setCsdsCL(csds_cl);
        ASSERT_TRUE(control->csds_cl);
    }

    // emm has heiher priority over csds_cl
    // verify all CC are enabled
    ASSERT_TRUE(control->crashReportEnabled());
}

TEST_F(ControlConfigTest, checkActionConfigDisabled)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    ASSERT_FALSE(cfg.scenarioReportEnabled);

    cltest::CloudLogger cloudlogger(cfg);
    auto control = make_unique<ControlConfig>(cloudlogger.context());

    struct TestParams {
        // test expected result
        AttemptOutcome res;

        // test inputs
        ActionType actionType;
        std::string reason;
        bool connected;
    };

    std::vector<TestParams> testParams = {
        /* 00 */ { Never, Invalid, "NA", true },
        /* 01 */ { Now, CsdsCLUpdate, "NA", true },
        /* 02 */ { Now, CsdsCLUpdate, "NA", false },
        /* 03 */ { Now, CsdsSGUpdate, "NA", true },
        /* 04 */ { Now, CsdsSGUpdate, "NA", false },
        /* 05 */ { Now, EmmUpdate, "NA", true },
        /* 06 */ { Now, EmmUpdate, "NA", false },
        /* 07 */ { Now, DeviceId, "NA", true },
        /* 08 */ { Now, DeviceId, "NA", false },
        /* 09 */ { Now, NetworkStateChanged, "NA", true },
        /* 10 */ { Now, NetworkStateChanged, "NA", false },
        /* 11 */ { Never, BackupLogs, "NA", true }, // crash reporting is disabled
        /* 12 */ { Never, BackupLogs, "NA", false },

        // emm trigger
        /* 13 */ { Now, EmmSendLog, "NA", true },
        /* 14 */ { Later, EmmSendLog, "NA", false },

        // crash reporting is disabled in test scenario (see /NDS/config/cloudlogger.json)
        /* 15 */ { Never, UploadLogs, "CRASH", true },
        /* 16 */ { Never, UploadLogs, "CRASH", false },
        /* 17 */ { Never, UploadCrashLogs, "CRASH", true },
        /* 18 */ { Never, UploadCrashLogs, "CRASH", false },

        // hang reporting, disabled by default
        /* 19 */ { Never, UploadLogs, "HANG", true },
        /* 20 */ { Never, UploadLogs, "HANG", false },
        /* 21 */ { Never, UploadCrashLogs, "HANG", true },
        /* 22 */ { Never, UploadCrashLogs, "HANG", false },

        // scenarion reporting, disabled by default
        /* 23 */ { Never, UploadLogs, "ERROR_DETECTION", true },
        /* 24 */ { Never, UploadLogs, "ERROR_DETECTION", false },
        /* 25 */ { Never, UploadCrashLogs, "ERROR_DETECTION", true },
        /* 26 */ { Never, UploadCrashLogs, "ERROR_DETECTION", false },

        /* is this valid usecase ? */
        // { Now, UploadLogs, "EMM_TRIGGER", true },
        // { Later, UploadLogs, "EMM_TRIGGER", false },
    };

    int idx = 0;
    for (auto& params : testParams) {
        control->setNetworkConnected(params.connected);
        EXPECT_EQ(control->canAttempt(params.actionType, params.reason), params.res) << "idx " << idx;
        idx++;
    }
}

#if 0
TEST_F(ControlConfigTest, emm_persistance)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    cltest::CloudLogger cloudlogger1(cfg);
    auto control1 = make_unique<ControlConfig>(cloudlogger1.context());

    ASSERT_FALSE(control1->csds_cl);
    ASSERT_FALSE(control1->emm);

    ASSERT_FALSE(control1->crashReportEnabled());

    // emm update
    auto json = Aws::Utils::Json::JsonValue(EMM_CC_ENABLED);
    ASSERT_TRUE(json.WasParseSuccessful());
    auto emm = EmmLogControlData::fromJson(json.View());

    control1->setEmm(emm);
    ASSERT_TRUE(control1->emm);
    ASSERT_TRUE(control1->crashReportEnabled());

    // recreate control config
    cltest::CloudLogger cloudlogger2(cfg);
    auto control2 = make_unique<ControlConfig>(cloudlogger2.context());
    // because emm was already persisted
    // because emm was already persisted, it should be same as old emm
    ASSERT_TRUE(control2->emm);
    ASSERT_TRUE(is_shared_equal(emm, control2->emm));
}

// csds updates only sg (i,e missing cl)
TEST_F(ControlConfigTest, csds_updates_sg)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    cltest::CloudLogger cloudlogger(cfg);
    auto control1 = make_unique<ControlConfig>(cloudlogger.context());

    // over bootup we won't have both emm, csds_cl, csds_sg
    ASSERT_FALSE(control1->csds_cl);
    ASSERT_FALSE(control1->csds_sg);

    // csds_sg update
    auto json = Aws::Utils::Json::JsonValue(CSDS_SG);
    ASSERT_TRUE(json.WasParseSuccessful());
    auto csds_sg = CsdsSG::fromJson(json.View());

    // verify after csds_sg update control configs get updated
    control1->setCsdsSG(csds_sg);
    ASSERT_FALSE(control1->csds_cl);
    ASSERT_TRUE(control1->csds_sg);
    ASSERT_EQ(control1->csds_sg->awsCognitoIdentityProviderId, "sg.narmada.ivpdth.in/oauth2");
}

// csds updates only cl (i,e missing sg)
TEST_F(ControlConfigTest, csds_updates_cl)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    auto control1 = make_unique<ControlConfig>(cfg);

    // over bootup we won't have both emm & csds_cl
    ASSERT_FALSE(control1->csds_cl);
    ASSERT_FALSE(control1->csds_sg);

    ASSERT_FALSE(control1->crashReportEnabled());

    // csds_cl update
    auto json = Aws::Utils::Json::JsonValue(CSDS_CC_ENABLED);
    ASSERT_TRUE(json.WasParseSuccessful());
    auto csds_cl = CsdsCL::fromJson(json.View());

    // verify after csds_cl update control configs get updated
    control1->setCsdsCL(csds_cl);
    ASSERT_TRUE(control1->csds_cl);
    ASSERT_TRUE(control1->crashReportEnabled());

    // recreate control config
    auto control2 = make_unique<ControlConfig>(cfg);
    // verify csds_cl is not persisted, as there was no sg updates
    ASSERT_FALSE(control2->csds_cl);
    ASSERT_FALSE(control2->csds_sg);
}

// csds updates order: sg and then cl
TEST_F(ControlConfigTest, csds_persistance_sg_cl)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    auto control1 = make_unique<ControlConfig>(cfg);

    // over bootup we won't have both emm & csds_cl
    ASSERT_FALSE(control1->csds_cl);
    ASSERT_FALSE(control1->emm);
    ASSERT_FALSE(control1->crashReportEnabled());

    // csds_sg update
    auto json_sg = Aws::Utils::Json::JsonValue(CSDS_SG);
    ASSERT_TRUE(json_sg.WasParseSuccessful());
    auto csds_sg = CsdsSG::fromJson(json_sg.View());

    // verify after csds_sg update control configs get updated
    control1->setCsdsSG(csds_sg);
    ASSERT_FALSE(control1->csds_cl);
    ASSERT_TRUE(control1->csds_sg);
    ASSERT_EQ(control1->csds_sg->awsCognitoIdentityProviderId, "sg.narmada.ivpdth.in/oauth2");

    // csds_cl update
    auto json_cl = Aws::Utils::Json::JsonValue(CSDS_CC_ENABLED);
    ASSERT_TRUE(json_cl.WasParseSuccessful());
    auto csds_cl = CsdsCL::fromJson(json_cl.View());

    // verify after csds_cl update control configs get updated
    control1->setCsdsCL(csds_cl);
    ASSERT_TRUE(control1->csds_cl);
    ASSERT_TRUE(control1->csds_sg);
    ASSERT_TRUE(control1->crashReportEnabled());

    // recreate control config
    auto control2 = make_unique<ControlConfig>(cfg);
    // because csds_cl was already persisted, it should be same as old csds_cl
    ASSERT_TRUE(control2->csds_cl);
    ASSERT_TRUE(is_shared_equal(csds_cl, control2->csds_cl));
    ASSERT_TRUE(control2->csds_sg);
    ASSERT_EQ(control2->csds_sg->awsCognitoIdentityProviderId, "sg.narmada.ivpdth.in/oauth2");
}

// csds updates order: cl and then sg
TEST_F(ControlConfigTest, csds_persistance_cl_sg)
{
    auto cfg = buildConfig(CONFIG_CRASH_REPORTING_OFF);

    auto control1 = make_unique<ControlConfig>(cfg);

    // over bootup we won't have both emm & csds_cl
    ASSERT_FALSE(control1->csds_cl);
    ASSERT_FALSE(control1->emm);
    ASSERT_FALSE(control1->crashReportEnabled());

    // csds_cl update
    auto json_cl = Aws::Utils::Json::JsonValue(CSDS_CC_ENABLED);
    ASSERT_TRUE(json_cl.WasParseSuccessful());
    auto csds_cl = CsdsCL::fromJson(json_cl.View());

    // verify after csds_cl update control configs get updated
    control1->setCsdsCL(csds_cl);
    ASSERT_TRUE(control1->csds_cl);
    ASSERT_FALSE(control1->csds_sg);
    ASSERT_TRUE(control1->crashReportEnabled());

    // csds_sg update
    auto json_sg = Aws::Utils::Json::JsonValue(CSDS_SG);
    ASSERT_TRUE(json_sg.WasParseSuccessful());
    auto csds_sg = CsdsSG::fromJson(json_sg.View());

    // verify after csds_sg update control configs get updated
    control1->setCsdsSG(csds_sg);
    ASSERT_TRUE(control1->csds_cl);
    ASSERT_TRUE(control1->csds_sg);
    ASSERT_EQ(control1->csds_sg->awsCognitoIdentityProviderId, "sg.narmada.ivpdth.in/oauth2");

    // recreate control config
    auto control2 = make_unique<ControlConfig>(cfg);
    // because csds_cl was already persisted, it should be same as old csds_cl
    ASSERT_TRUE(control2->csds_cl);
    ASSERT_TRUE(is_shared_equal(csds_cl, control2->csds_cl));
    ASSERT_TRUE(control2->csds_sg);
    ASSERT_EQ(control2->csds_sg->awsCognitoIdentityProviderId, "sg.narmada.ivpdth.in/oauth2");
}
#endif
