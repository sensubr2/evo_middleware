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

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <memory>

// Aws
#include <aws/core/http/Scheme.h>
#include <aws/core/http/URI.h>
#include <aws/core/utils/json/JsonSerializer.h>

#include "cloud_logger_common.h"

#include "Context.h"

#include "logger.h"

using AwsHttp = std::shared_ptr<Aws::Http::HttpClient>;

// csds cloud logger config
struct CsdsCL {
    std::string awsRegion;
    std::string awsS3bucket;
    std::string awsCognitoIdentityPoolId;
    std::string awsCognitoIdentityProviderId;
    std::string m_deviceId;
    std::string m_csdsProjOverride;

    // interval in sec
    int m_logPushToS3RetryInterval;
    uint32_t m_logPushToS3RandomizationValue;
    uint32_t m_logRotationWaitMs;
    uint32_t m_scenarioFlags;
    uint32_t m_autoFailureDetectionIntervalSec;
    uint32_t m_periodicLogPushIntervalSec;

    bool m_logPushToS3Enabled;
    bool m_loggingEnabled;
    bool m_persistanceEnabled;
    bool m_crashReportEnabled;
    bool m_hangReportEnabled;
    bool m_scenarioReportEnabled;

    static const int DEFAULT_LOG_PUSH_TO_S3_RETRY_INTERVAL = 60;
    static constexpr uint32_t MAX_LOG_ROTATION_WAIT_MS     = 5000; // max 5s
    static constexpr uint32_t MIN_LOG_ROTATION_WAIT_MS     = 1000; // min 1s

    CsdsCL(const Aws::Utils::Json::JsonView& json, bool fromPersistance = false)
        : m_logPushToS3RetryInterval(DEFAULT_LOG_PUSH_TO_S3_RETRY_INTERVAL)
        , m_logPushToS3RandomizationValue(0)
        , m_logRotationWaitMs(MIN_LOG_ROTATION_WAIT_MS)
    {
        initDefaults();

        parseCsds(json, fromPersistance);

        if (!m_csdsProjOverride.empty() && json.KeyExists(m_csdsProjOverride)) {
            CL_LOG_INFO("Found CSDS proj override {}", m_csdsProjOverride);
            auto projCsds = json.GetObject(m_csdsProjOverride);
            parseCsds(projCsds);
        }
    }

    void parseCsds(const Aws::Utils::Json::JsonView& json, bool fromPersistance = false)
    {
        CL_LOG_ENTRY;

        if (json.KeyExists(KEY_CL_CSDS_AWS_REGION)) {
            awsRegion = json.GetString(KEY_CL_CSDS_AWS_REGION);
        }

        if (json.KeyExists(KEY_CL_CSDS_AWS_S3_BUCKET)) {
            awsS3bucket = json.GetString(KEY_CL_CSDS_AWS_S3_BUCKET);
        }

        if (json.KeyExists(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_POOL_ID)) {
            awsCognitoIdentityPoolId = json.GetString(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_POOL_ID);
        }

        if (json.KeyExists(KEY_CL_CSDS_LOG_PUSH_TO_S3_RETRY_INTERVAL)
            && json.GetInteger(KEY_CL_CSDS_LOG_PUSH_TO_S3_RETRY_INTERVAL) > m_logPushToS3RetryInterval) {
            m_logPushToS3RetryInterval = json.GetInteger(KEY_CL_CSDS_LOG_PUSH_TO_S3_RETRY_INTERVAL);
        }

        if (json.KeyExists(KEY_CL_CSDS_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE)) {
            m_logPushToS3RandomizationValue = json.GetInteger(KEY_CL_CSDS_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE);
        }

        if (json.KeyExists(KEY_CL_CSDS_LOG_ROTATION_WAIT_TIME)) {
            m_logRotationWaitMs = json.GetInteger(KEY_CL_CSDS_LOG_ROTATION_WAIT_TIME);

            m_logRotationWaitMs = std::max(MIN_LOG_ROTATION_WAIT_MS, std::min(m_logRotationWaitMs, MAX_LOG_ROTATION_WAIT_MS));
        }

        if (json.KeyExists(KEY_CL_LOG_PUSH_TO_S3_ENABLED)) {
            m_logPushToS3Enabled = json.GetBool(KEY_CL_LOG_PUSH_TO_S3_ENABLED);
        }

        // if json is from persistance, only then read awsCognitoIdentityProviderId
        if (fromPersistance && json.KeyExists(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_PROVIDER_ID)) {
            awsCognitoIdentityProviderId = json.GetString(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_PROVIDER_ID);
        }

        if (fromPersistance && json.KeyExists(KEY_CL_CSDS_LOG_DEVICE_ID)) {
            m_deviceId = json.GetString(KEY_CL_CSDS_LOG_DEVICE_ID);
            CL_LOG_TRACE("Updating deviceId {} using csds json data", m_deviceId);
        }

        if (json.KeyExists(KEY_CL_CSDS_LOG_CONTROL_CONFIG)) {
            std::string controlConfig = json.GetString(KEY_CL_CSDS_LOG_CONTROL_CONFIG);

            int tmp_loggingEnabled                  = 0;
            uint32_t tmp_periodicLogPushIntervalSec = 0;
            int tmp_persistanceEnabled              = 0;
            int tmp_crashReportEnabled              = 0;
            int tmp_hangReportEnabled               = 0;
            int tmp_scenarioReportEnabled           = 0;

            int res = std::sscanf(controlConfig.c_str(), "%d,%d,%d,%d,%d,%d,%d,%d",
                &tmp_loggingEnabled,
                &tmp_periodicLogPushIntervalSec,
                &tmp_persistanceEnabled,
                &tmp_crashReportEnabled,
                &tmp_hangReportEnabled,
                &tmp_scenarioReportEnabled,
                &m_scenarioFlags,
                &m_autoFailureDetectionIntervalSec);

            // no error handling for this
            if (res != KEY_CL_CSDS_LOG_CONTROL_DATA_SZ) {
                CL_LOG_CRITICAL("CSDS ControlConfig parse failed {}, falling back to project defaults", res);
            } else {
                m_loggingEnabled             = tmp_loggingEnabled > 0;
                m_periodicLogPushIntervalSec = std::max(m_periodicLogPushIntervalSec, tmp_periodicLogPushIntervalSec);
                m_persistanceEnabled         = tmp_persistanceEnabled > 0;
                m_crashReportEnabled         = tmp_crashReportEnabled > 0;
                m_hangReportEnabled          = tmp_hangReportEnabled > 0;
                m_scenarioReportEnabled      = tmp_scenarioReportEnabled > 0;
            }
        } else {
            // persistance usecase
            if (json.KeyExists(KEY_CL_CSDS_LOGGING_ENABLED)) {
                m_loggingEnabled = json.GetBool(KEY_CL_CSDS_LOGGING_ENABLED);
            }

            if (json.KeyExists(KEY_CL_CSDS_PERIODIC_LOG_PUSH_INTERVAL)) {
                m_periodicLogPushIntervalSec = json.GetInt64(KEY_CL_CSDS_PERIODIC_LOG_PUSH_INTERVAL);
            }

            if (json.KeyExists(KEY_CL_CSDS_PERSISTENCE_ENABLED)) {
                m_persistanceEnabled = json.GetBool(KEY_CL_CSDS_PERSISTENCE_ENABLED);
            }

            if (json.KeyExists(KEY_CL_CSDS_CRASH_REPORT_ENABLED)) {
                m_crashReportEnabled = json.GetBool(KEY_CL_CSDS_CRASH_REPORT_ENABLED);
            }

            if (json.KeyExists(KEY_CL_CSDS_HANG_REPORT_ENABLED)) {
                m_hangReportEnabled = json.GetBool(KEY_CL_CSDS_HANG_REPORT_ENABLED);
            }

            if (json.KeyExists(KEY_CL_CSDS_SCENARIO_REPORT_ENABLED)) {
                m_scenarioReportEnabled = json.GetBool(KEY_CL_CSDS_SCENARIO_REPORT_ENABLED);
            }

            if (json.KeyExists(KEY_CL_CSDS_SCENARIO_FLAGS)) {
                m_scenarioFlags = json.GetInt64(KEY_CL_CSDS_SCENARIO_FLAGS);
            }

            if (json.KeyExists(KEY_CL_CSDS_AUTO_FAIL_DETECT_INTERVAL)) {
                m_autoFailureDetectionIntervalSec = json.GetInt64(KEY_CL_CSDS_AUTO_FAIL_DETECT_INTERVAL);
            }
        }
        CL_LOG_EXIT;
    }

    void initDefaults()
    {
        // if reading config fails, cloudlogger process would fail to boot
        auto config                       = Config::fromJsonPath("/NDS/config/cloudlogger.json");
        m_persistanceEnabled              = config.persistenceEnabled;
        m_crashReportEnabled              = config.crashReportEnabled;
        m_hangReportEnabled               = config.hangReportEnabled;
        m_scenarioReportEnabled           = config.scenarioReportEnabled;
        m_scenarioFlags                   = config.scenarioFlags;
        m_autoFailureDetectionIntervalSec = config.autoFailureDetectionIntervalSec;
        m_periodicLogPushIntervalSec      = config.periodicLogPushIntervalSec;
        m_loggingEnabled                  = config.loggingEnabled;
        m_logPushToS3RandomizationValue   = config.logPushToS3RandomizationValue;
        m_logPushToS3RetryInterval        = config.logPushToS3RetryInterval;
        m_logRotationWaitMs               = config.logRotationWaitMs;
        m_logPushToS3Enabled              = config.logPushToS3Enabled;
        m_csdsProjOverride                = config.csdsProjOverride;
    }

    static std::shared_ptr<CsdsCL> fromJson(const Aws::Utils::Json::JsonView& json, bool fromPersistance = false)
    {
        CL_LOG_ENTRY;
        CL_LOG_TRACE("{}", json.WriteReadable());

        // check mandatory params
        bool ok = json.KeyExists(KEY_CL_CSDS_AWS_REGION)
            && json.KeyExists(KEY_CL_CSDS_AWS_S3_BUCKET)
            && json.KeyExists(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_POOL_ID);

        if (!ok) {
            CL_LOG_CRITICAL("Mandatory params are missing");
            return nullptr;
        }

        auto awsRegion                = json.GetString(KEY_CL_CSDS_AWS_REGION);
        auto awsS3Bucket              = json.GetString(KEY_CL_CSDS_AWS_S3_BUCKET);
        auto awsCognitoIdentityPoolId = json.GetString(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_POOL_ID);

        if (awsRegion.empty()
            || awsS3Bucket.empty()
            || awsCognitoIdentityPoolId.empty()) {
            CL_LOG_CRITICAL("Invalid params\n\t awsRegion: {}\n\t awsS3Bucket: {}\n\t awsCognitoIdentityPoolId: {}",
                awsRegion, awsS3Bucket, awsCognitoIdentityPoolId);
            return nullptr;
        }

        CL_LOG_EXIT;
        return std::make_shared<CsdsCL>(json, fromPersistance);
    }

    std::string toJson() const
    {
        return Aws::Utils::Json::JsonValue()
            .WithString(KEY_CL_CSDS_AWS_REGION, awsRegion)
            .WithString(KEY_CL_CSDS_AWS_S3_BUCKET, awsS3bucket)
            .WithString(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_POOL_ID, awsCognitoIdentityPoolId)
            .WithString(KEY_CL_CSDS_AWS_COGNITO_IDENTITY_PROVIDER_ID, awsCognitoIdentityProviderId)
            .WithString(KEY_CL_CSDS_LOG_DEVICE_ID, m_deviceId)
            .WithInteger(KEY_CL_CSDS_LOG_PUSH_TO_S3_RETRY_INTERVAL, m_logPushToS3RetryInterval)
            .WithInt64(KEY_CL_CSDS_LOG_PUSH_TO_S3_RANDOMIZATION_VALUE, m_logPushToS3RandomizationValue)
            .WithInt64(KEY_CL_CSDS_LOG_ROTATION_WAIT_TIME, m_logRotationWaitMs)
            .WithBool(KEY_CL_CSDS_LOG_PUSH_TO_S3_ENABLED, m_logPushToS3Enabled)
            .WithBool(KEY_CL_CSDS_LOGGING_ENABLED, m_loggingEnabled)
            .WithBool(KEY_CL_CSDS_PERSISTENCE_ENABLED, m_persistanceEnabled)
            .WithBool(KEY_CL_CSDS_CRASH_REPORT_ENABLED, m_crashReportEnabled)
            .WithBool(KEY_CL_CSDS_HANG_REPORT_ENABLED, m_hangReportEnabled)
            .WithBool(KEY_CL_CSDS_SCENARIO_REPORT_ENABLED, m_scenarioReportEnabled)
            .WithInt64(KEY_CL_CSDS_SCENARIO_FLAGS, m_scenarioFlags)
            .WithInt64(KEY_CL_CSDS_AUTO_FAIL_DETECT_INTERVAL, m_autoFailureDetectionIntervalSec)
            .WithInt64(KEY_CL_CSDS_PERIODIC_LOG_PUSH_INTERVAL, m_periodicLogPushIntervalSec)
            .View()
            .WriteReadable();
    }

    inline bool logPushToS3Enabled() const
    {
        return m_logPushToS3Enabled;
    }

    inline bool loggingEnabled() const
    {
        return m_loggingEnabled;
    }

    inline bool persistanceEnabled() const
    {
        return m_persistanceEnabled;
    }

    inline bool crashReportEnabled() const
    {
        return m_crashReportEnabled;
    }

    inline bool hangReportEnabled() const
    {
        return m_hangReportEnabled;
    }

    inline bool scenarioReportEnabled() const
    {
        return m_scenarioReportEnabled;
    }

    inline int logPushToS3RetryInterval() const
    {
        return m_logPushToS3RetryInterval;
    }

    inline uint32_t logPushToS3RandomizationValue() const
    {
        return m_logPushToS3RandomizationValue;
    }

    inline uint32_t logRotationWaitMs() const
    {
        return m_logRotationWaitMs;
    }

    inline uint32_t scenarioFlags() const
    {
        return m_scenarioFlags;
    }

    inline uint32_t autoFailureDetectionIntervalSec() const
    {
        return m_autoFailureDetectionIntervalSec;
    }

    inline uint32_t periodicLogPushIntervalSec() const
    {
        return m_periodicLogPushIntervalSec;
    }

    // comparator
    bool operator==(const CsdsCL& rhs) const
    {
        return (awsRegion == rhs.awsRegion
            && awsS3bucket == rhs.awsS3bucket
            && awsCognitoIdentityPoolId == rhs.awsCognitoIdentityPoolId
            && m_deviceId == rhs.m_deviceId
            && m_logPushToS3RetryInterval == rhs.m_logPushToS3RetryInterval
            && m_logPushToS3RandomizationValue == rhs.m_logPushToS3RandomizationValue
            && m_logRotationWaitMs == rhs.m_logRotationWaitMs
            && m_scenarioFlags == rhs.m_scenarioFlags
            && m_autoFailureDetectionIntervalSec == rhs.m_autoFailureDetectionIntervalSec
            && m_logPushToS3Enabled == rhs.m_logPushToS3Enabled
            && m_loggingEnabled == rhs.m_loggingEnabled
            && m_periodicLogPushIntervalSec == rhs.m_periodicLogPushIntervalSec
            && m_persistanceEnabled == rhs.m_persistanceEnabled
            && m_crashReportEnabled == rhs.m_crashReportEnabled
            && m_hangReportEnabled == rhs.m_hangReportEnabled
            && m_scenarioReportEnabled == rhs.m_scenarioReportEnabled);
    }
};

// csds session guard config
struct CsdsSG {
    std::string awsCognitoIdentityProviderId;

    static constexpr const char* OAUTH_SUFFIX = "/oauth2";

    CsdsSG(const std::string& providerId)
        : awsCognitoIdentityProviderId(providerId)
    {
    }

    bool operator==(const CsdsSG& rhs) const
    {
        return (awsCognitoIdentityProviderId == rhs.awsCognitoIdentityProviderId);
    }

    static std::shared_ptr<CsdsSG> fromJson(const Aws::Utils::Json::JsonView& json)
    {
        std::shared_ptr<CsdsSG> csds_sg = nullptr;
        CL_LOG_ENTRY;

        do {
            if (!json.KeyExists(KEY_CL_CSDS_ENDPOINTS)) {
                CL_LOG_ERROR("SessionGuard does not contain endpoint node");
                break;
            }

            auto endpointsObj = json.GetObject(KEY_CL_CSDS_ENDPOINTS).GetObject(KEY_CL_CSDS_ENDPOINTS_ARRAY);

            if (!endpointsObj.IsListType()) {
                CL_LOG_ERROR("SessionGuard expected endpoints \"5\" to be an array");
                break;
            }

            auto endpoints = endpointsObj.AsArray();

            if (endpoints.GetLength() == 0) {
                CL_LOG_ERROR("SessionGuard endpoints \"5\" array is empty");
                break;
            }

            std::string endpoint = endpoints.GetItem(0).AsString();

            if (endpoint.empty()) {
                CL_LOG_ERROR("SessionGuard endpoint node is empty");
                break;
            }

            Aws::Http::URI uri(endpoint);

            const auto& hostName = uri.GetAuthority();

            CL_LOG_INFO("Uri {}, scheme: {}, hostName: {}, port: {}", endpoint, Aws::Http::SchemeMapper::ToString(uri.GetScheme()), hostName, uri.GetPort());

            if (hostName.empty()) {
                CL_LOG_ERROR("invalid hostName {}", endpoint);
                break;
            }

            csds_sg = std::make_shared<CsdsSG>(hostName + OAUTH_SUFFIX);

        } while (false);

        if (!csds_sg) {
            CL_LOG_CRITICAL("SessionGuard obj is invalid {}", json.WriteCompact());
        }

        CL_LOG_EXIT;
        return csds_sg;
    }
};

#ifdef ENABLE_TESTING

// Aws
#include <aws/core/http/HttpClient.h>
#include <aws/core/http/HttpClientFactory.h>
#include <aws/core/http/HttpResponse.h>
#include <aws/core/http/URI.h>
#include <aws/core/utils/stream/ResponseStream.h>

using namespace Aws::Http;
using CsdsCallback_t = std::function<void(std::shared_ptr<CsdsCL> csds)>;

class CsdsClient {
    Context& ctx;
    std::string m_uri;
    CsdsCallback_t m_cb;
    asio::steady_timer m_retryTimer;

    // static constexpr const char* const CSDS_URI = "https://csds-server-vpcnarmada.l3.vsscloud.in";

#define CSDS_URI                "https://csds-server-vpcnarmada.l3.vsscloud.in"
#define CSDS_RETRY_INTERVAL_SEC 10

public:
    CsdsClient(Context& ctx)
        : ctx(ctx)
        , m_uri(CSDS_URI)
        , m_retryTimer(ctx.io)
    {
        CL_LOG_ENTRY;
        CL_LOG_EXIT;
    }

    void fetchCsdsAsync(CsdsCallback_t cb)
    {
        CL_LOG_ENTRY;
        m_cb = cb;
        asio::post(ctx.pool, std::bind(&CsdsClient::fetchCsds, this));
        CL_LOG_EXIT;
    }

    std::shared_ptr<CsdsCL> fetchCsdsSync()
    {
        CL_LOG_ENTRY;
        auto req = CreateHttpRequest(URI(m_uri), HttpMethod::HTTP_GET, Aws::Utils::Stream::DefaultResponseStreamFactoryMethod);

        req->SetAccept("application/json; charset=utf-8");

        auto resp = ctx.httpClient->MakeRequest(req);

        if (resp->GetResponseCode() != HttpResponseCode::OK) {
            CL_LOG_ERROR("HTTP GET:\n\t {}\tStatusCode {}\tErrMsg: {}",
                CSDS_URI,
                int(resp->GetResponseCode()),
                resp->GetClientErrorMessage());
            return nullptr;
        }

        const auto json = Aws::Utils::Json::JsonValue(resp->GetResponseBody());

        CL_LOG_EXIT;
        return CsdsCL::fromJson(json);
    }

private:
    // run in caller context
    void fetchCsds()
    {
        CL_LOG_ENTRY;
        auto csds = fetchCsdsSync();

        // null csds, implies invalid
        if (!csds) {
            CL_LOG_ERROR("Invalid CSDS, schedule retry after {}s", CSDS_RETRY_INTERVAL_SEC);
            m_retryTimer.expires_after(std::chrono::seconds(CSDS_RETRY_INTERVAL_SEC));
            m_retryTimer.async_wait([this](const std::error_code& ec) {
                fetchCsds();
            });
            return;
        }

        m_cb(std::move(csds));
        CL_LOG_EXIT;
    }
};

#endif // ENABLE_TESTING
