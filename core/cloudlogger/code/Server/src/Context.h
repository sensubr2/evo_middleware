/******************************************************************************
 * Copyright (c) Synamedia Limited 2023
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *****************************************************************************/
#pragma once

#include <asio.hpp>
#include <boost/filesystem.hpp>
#include <fstream>
#include <string>

#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/http/HttpClient.h>
#include <aws/core/http/HttpClientFactory.h>
#include <aws/core/utils/json/JsonSerializer.h>
#include <sys/syslog.h>

#include "cloud_logger_common.h"
#include "logger.h"

using AwsHttp = std::shared_ptr<Aws::Http::HttpClient>;

// config for cloud logger service
class Config {
public:
    std::string logRoot; // root folder for logs (tmpfs)
    std::string flashRoot; // root folder to persist csds/emm/logs (upon s3 push failure & mw crash)
    std::string services; // journal services in csv format, example (epgapp,dctap,middleware,...)
    std::string csdsProjOverride; // custom csds object name (if project needs to overried tenant csds config)
    int logRotationIntervalSec; // poll interval for log size check, if exceed threshold kill journalctl, zip raw logs, and start new log capture using journalctl
    int logPushToS3RetryInterval; // min time to wait on failure to push logs to S3
    int logRotationWaitMs; // Wait delay during switching from current journalctl log process to another process

    uint32_t scenarioFlags;
    uint32_t autoFailureDetectionIntervalSec; // min interval between crash reporting
    uint32_t periodicLogPushIntervalSec; // if periodic log push is enabled, it's time gap between successive push
    uint32_t logPushToS3RandomizationValue; // max randomization cap to wait for any immediate log push (not applicable for send log emm)
    uint32_t pendingLogPushRandomizationValue; // max randomization cap to wait after nw state change for pending logs to be pushed

    bool logPushToS3Enabled; // master flag to control log push to S3
    bool loggingEnabled; // is logging allowed by services & should journal capture be started (to raw file) ?
    bool periodicLogPushEnabled; // is perdiodic log push allowed ?
    bool persistenceEnabled; // on s3 push failure or mw crash, is persisting logs allowed ?
    bool crashReportEnabled; // is crash reporting alowed ?
    bool hangReportEnabled; // is hang reporting allowed ?
    bool scenarioReportEnabled; // is scenario failure reporting allowed ?
    uint64_t logRootSizeLimit; // size (in bytes) of log folder having compressed logs files and one raw log growing (logRoot folder size)
    uint64_t flashRootSizeLimit; // max size (in bytes) of flash folder (flashRoot size)
    double thresholdToCompressLog; // threshold to compress log as a percentage of logRootSizeLimit
    double thresholdToCleanupLogs; // threshold to remove oldest compressed log as a percentage of logRootSizeLimit

    static constexpr int DEFAULT_LOG_ROTATION_INTERVAL_SEC            = 60; // 1 min
    static constexpr int DEFAULT_LOG_PUSH_TO_S3_RETRY_INTERVAL        = 180; // 3 mins
    static constexpr int DEFAULT_AUTO_FAILURE_DETECTION_INTERVAL      = 100; // 90 sec is systemd timeout for service start
    static constexpr int DEFAULT_PERIODIC_LOG_PUSH_INTERVAL           = 12 * 60 * 60; // 12 Hrs
    static constexpr int DEFAULT_LOG_PUSH_TO_S3_RANDOMIZATION         = 0U; // 0s
    static constexpr int DEFAULT_PENDING_LOG_PUSH_TO_S3_RANDOMIZATION = 30 * 60U; // 30 mins
    static constexpr int DEFAULT_LOG_ROTATION_WAIT_MS                 = 1000; // 1s
    static constexpr const char* DEFAULT_LOG_ROOT                     = "/tmp/cloudlogger";
    static constexpr const char* DEFAULT_FLASH_ROOT                   = "/mnt/flash/cloudlogger";

    // default constructor
    Config()
        : logRoot(DEFAULT_LOG_ROOT)
        , flashRoot(DEFAULT_FLASH_ROOT)
        , logRotationIntervalSec(DEFAULT_LOG_ROTATION_INTERVAL_SEC)
        , periodicLogPushIntervalSec(DEFAULT_PERIODIC_LOG_PUSH_INTERVAL)
        , logPushToS3RetryInterval(DEFAULT_LOG_PUSH_TO_S3_RETRY_INTERVAL)
        , logRotationWaitMs(DEFAULT_LOG_ROTATION_WAIT_MS)
        , scenarioFlags(0)
        , autoFailureDetectionIntervalSec(DEFAULT_AUTO_FAILURE_DETECTION_INTERVAL)
        , logPushToS3RandomizationValue(DEFAULT_LOG_PUSH_TO_S3_RANDOMIZATION)
        , pendingLogPushRandomizationValue(DEFAULT_PENDING_LOG_PUSH_TO_S3_RANDOMIZATION)
        , logPushToS3Enabled(true)
        , loggingEnabled(false)
        , periodicLogPushEnabled(false)
        , persistenceEnabled(false)
        , crashReportEnabled(false)
        , hangReportEnabled(false)
        , scenarioReportEnabled(false)
        , logRootSizeLimit(2 * 1024 * 1024) // 2MB as default log limit
        , flashRootSizeLimit(1.8 * 1024 * 1024) // 1.8MB as default log limit
        , thresholdToCompressLog(0.20) // default 1/5th (20 %) of logRootSizeLimit
        , thresholdToCleanupLogs(0.75) // default 75 % of logRootSizeLimit
    {
    }

    Config(const Aws::Utils::Json::JsonView& json)
        : Config()
    {
        CL_LOG_ENTRY;
        CL_LOG_TRACE("{}", json.WriteReadable());

        if (json.KeyExists(KEY_CL_LOG_ROOT)) {
            logRoot = json.GetString(KEY_CL_LOG_ROOT);
        }

        if (json.KeyExists(KEY_CL_FLASH_ROOT)) {
            flashRoot = json.GetString(KEY_CL_FLASH_ROOT);
        }

        if (json.KeyExists(KEY_CL_JOURNAL_SERVICES)) {
            services = json.GetString(KEY_CL_JOURNAL_SERVICES);
        }

        if (json.KeyExists(KEY_CL_LOG_ROTATION_INTERVAL)) {
            auto logRotationIntervalSec = json.GetInteger(KEY_CL_LOG_ROTATION_INTERVAL);

            // min clamp to default
            if (logRotationIntervalSec > DEFAULT_LOG_ROTATION_INTERVAL_SEC) {
                this->logRotationIntervalSec = logRotationIntervalSec;
            }
        }

        if (json.KeyExists(KEY_CL_LOG_ROTATION_WAIT_TIME)) {
            logRotationWaitMs = json.GetInteger(KEY_CL_LOG_ROTATION_WAIT_TIME);
        }

        if (json.KeyExists(KEY_CL_MAX_LOG_SZ_IN_RAM)) {
            logRootSizeLimit = json.GetInteger(KEY_CL_MAX_LOG_SZ_IN_RAM);
        }

        if (json.KeyExists(KEY_CL_MAX_LOG_SZ_IN_FLASH)) {
            flashRootSizeLimit = json.GetInteger(KEY_CL_MAX_LOG_SZ_IN_FLASH);
        }

        if (json.KeyExists(KEY_CL_THRESCHOLD_TO_COMPRESS_LOG)) {
            thresholdToCompressLog = json.GetDouble(KEY_CL_THRESCHOLD_TO_COMPRESS_LOG);
        }

        if (json.KeyExists(KEY_CL_THRESCHOLD_TO_CLEANUP_LOG)) {
            thresholdToCleanupLogs = json.GetDouble(KEY_CL_THRESCHOLD_TO_CLEANUP_LOG);
        }

        if (json.KeyExists(KEY_CL_LOG_PUSH_TO_S3_ENABLED)) {
            logPushToS3Enabled = json.GetBool(KEY_CL_LOG_PUSH_TO_S3_ENABLED);
        }

        if (json.KeyExists(KEY_CL_EMM_LOGGING_ENABLED)) {
            loggingEnabled = json.GetBool(KEY_CL_EMM_LOGGING_ENABLED);
        }

        if (json.KeyExists(KEY_CL_EMM_PERSISTENCE_ENABLED)) {
            persistenceEnabled = json.GetBool(KEY_CL_EMM_PERSISTENCE_ENABLED);
        }

        if (json.KeyExists(KEY_CL_EMM_CRASH_REPORT_ENABLED)) {
            crashReportEnabled = json.GetBool(KEY_CL_EMM_CRASH_REPORT_ENABLED);
        }

        if (json.KeyExists(KEY_CL_EMM_HANG_REPORT_ENABLED)) {
            hangReportEnabled = json.GetBool(KEY_CL_EMM_HANG_REPORT_ENABLED);
        }

        if (json.KeyExists(KEY_CL_EMM_SCENARIO_REPORT_ENABLED)) {
            scenarioReportEnabled = json.GetBool(KEY_CL_EMM_SCENARIO_REPORT_ENABLED);
        }

        if (json.KeyExists(KEY_CL_EMM_SCENARIO_FLAGS)) {
            scenarioFlags = json.GetInt64(KEY_CL_EMM_SCENARIO_FLAGS);
        }

        if (json.KeyExists(KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL)) {
            autoFailureDetectionIntervalSec = json.GetInt64(KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL);
        }

        if (json.KeyExists(KEY_CL_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE)) {
            logPushToS3RandomizationValue = json.GetInt64(KEY_CL_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE);
        }

        if (json.KeyExists(KEY_CL_PENDING_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE)) {
            pendingLogPushRandomizationValue = json.GetInt64(KEY_CL_PENDING_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE);
        }

        if (json.KeyExists(KEY_CL_LOG_PUSH_TO_S3_RETRY_INTERVAL)) {
            logPushToS3RetryInterval = json.GetInteger(KEY_CL_LOG_PUSH_TO_S3_RETRY_INTERVAL);
        }

        if (json.KeyExists(KEY_CL_CSDS_PERIODIC_LOG_PUSH_ENABLED)) {
            periodicLogPushEnabled = json.GetBool(KEY_CL_CSDS_PERIODIC_LOG_PUSH_ENABLED);
        }

        if (json.KeyExists(KEY_CL_CSDS_PERIODIC_LOG_PUSH_INTERVAL)) {
            periodicLogPushIntervalSec = json.GetInt64(KEY_CL_CSDS_PERIODIC_LOG_PUSH_INTERVAL);
        }

        if (json.KeyExists(KEY_CL_CSDS_PROJ_OVERRIDE)) {
            csdsProjOverride = json.GetString(KEY_CL_CSDS_PROJ_OVERRIDE);
        }

        CL_LOG_EXIT;
    }

    static Config fromJson(const Aws::Utils::Json::JsonView& json)
    {
        CL_LOG_ENTRY;
        // check if mandatory params are part of json
        bool mandatory = json.KeyExists(KEY_CL_LOG_ROOT)
            && json.KeyExists(KEY_CL_FLASH_ROOT)
            && json.KeyExists(KEY_CL_LOG_ROTATION_INTERVAL);

        if (mandatory) {
            return Config(json);
        }
        CL_LOG_EXIT;
        // return default config
        return Config();
    }

    static Config fromJson(const std::string& str)
    {
        return fromJson(Aws::Utils::Json::JsonValue(str));
    }

    static Config fromJson(const Aws::Utils::Json::JsonValue& jsonValue)
    {
        CL_LOG_ENTRY;
        // if json parse is success & all mandatory params exists
        if (jsonValue.WasParseSuccessful()) {
            return Config(jsonValue.View());
        }
        // fallback to defaults in case of error
        CL_LOG_CRITICAL("json parse failed, Err: {}", jsonValue.GetErrorMessage());

        CL_LOG_EXIT;
        return Config();
    }

    static Config fromJsonPath(const boost::filesystem::path& filePath)
    {
        CL_LOG_ENTRY;

        if (!boost::filesystem::exists(filePath) || !boost::filesystem::is_regular_file(filePath)) {
            syslog(LOG_CRIT, "Invalid config file @ %s", filePath.string().c_str());
            // graceful exit as we don't expect systemd to restart cloudlogger if config is invalid
            exit(0);
        }

        std::ifstream file(filePath.string());
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        CL_LOG_EXIT;
        return fromJson(content);
    }

    std::string persistFolder() const { return flashRoot + "/logs"; }
    std::string journalLogsFolder() const { return logRoot + "/raw"; }
    std::string compressedLogsFolder() const { return logRoot + "/zip"; }
    std::string uploadFolder() const { return logRoot + "/upload"; }
    std::string journalServices() const { return services; }
};

#define CONFIG_MAX_WORKER_THREADS 1

// This is the golbal context
// It's meant to be instantiated only once
// All resources are shared, lock free, pass by reference
struct Context {
    // threading premitives
    asio::io_context io; // Thread context for io (i,e fifo, timers)
    asio::thread_pool pool; // Thread context for workers (i,e rotate logs, push logs to S3)

    // aws
    Aws::Client::ClientConfiguration awsConfig;
    AwsHttp httpClient;
    Config config;

    Context(Aws::Client::ClientConfiguration& awsConfig)
        : io()
        , pool(CONFIG_MAX_WORKER_THREADS)
        , awsConfig(awsConfig)
        , httpClient(Aws::Http::CreateHttpClient(awsConfig))
        , config(Config::fromJsonPath("/NDS/config/cloudlogger.json"))
    {
    }

    Context(const Aws::Client::ClientConfiguration& awsConfig, const Config& config_)
        : io()
        , pool(CONFIG_MAX_WORKER_THREADS)
        , awsConfig(awsConfig)
        , httpClient(Aws::Http::CreateHttpClient(awsConfig))
        , config(config_)
    {
    }

    // delete copy constructor
    Context(const Context&) = delete;
};
