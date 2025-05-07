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

#include <chrono>
#include <fstream>
#include <memory>
#include <set>
#include <string>

#include <asio.hpp>

#include "Command.h"
#include "Context.h"
#include "CsdsClient.h"
#include "FsUtils.h"
#include "Serializer.h"
#include "cloud_logger_common.h"

enum AttemptOutcome {
    Now, // action can be executed right away
    Later, // action is allowed but not presently, retry after some time. Ex NW disconnected
    Never // action is not allowed to be executed, as it's disabled by configuration / illegal
};

#define EMM_TIMER_TICK_SEC 60

class ConfigListener {
public:
    virtual void loggingEnabledChanged(bool loggingEnabled) = 0;
    virtual ~ConfigListener() { }
};

class ControlConfig {
private:
    Context& ctx;
    asio::steady_timer m_emmTimer;

    const uint32_t m_scenarioFlags;
    const uint32_t m_autoFailureDetectionInterval;
    const uint32_t m_periodicLogPushIntervalSec;
    const uint32_t m_logPushToS3RandomizationValue;
    const uint32_t m_pendingLogPushRandomizationValue;
    const uint32_t m_logRotationWaitMs;
    const std::chrono::milliseconds m_emmTickMs;

    const bool m_logPushToS3Enabled;
    const bool m_loggingEnabled;
    const bool m_periodicLogPushEnabled;
    const bool m_persistenceEnabled;
    const bool m_crashReportEnabled;
    const bool m_hangReportEnabled;
    const bool m_scenarioReportEnabled;

    std::set<ConfigListener*> listeners;

    inline std::string csdsPath() const { return ctx.config.flashRoot + "/csds.json"; }

    inline std::string emmPath() const { return ctx.config.flashRoot + "/emm.json"; }

    inline std::string controlConfigPath() const { return ctx.config.logRoot + "/config/control.json"; }

    class ControlConfigPriv : public JsonFsSerializer<ControlConfigPriv> {
        bool m_loggingEnabled;

    public:
        ControlConfigPriv(const ControlConfig& control)
            : m_loggingEnabled(control.loggingEnabled())
        {
        }

        // json based constructor
        ControlConfigPriv(const Aws::Utils::Json::JsonView& json)
            : m_loggingEnabled(json.GetBool(KEY_CL_CSDS_LOGGING_ENABLED))
        {
        }

        inline bool operator==(const ControlConfigPriv& rhs) const
        {
            return m_loggingEnabled == rhs.m_loggingEnabled;
        }

        inline bool operator!=(const ControlConfigPriv& rhs) const
        {
            return !(*this == (rhs));
        }

        inline bool loggingEnabled() const
        {
            return m_loggingEnabled;
        }

        // to json string
        virtual std::string toJson() const override
        {
            return Aws::Utils::Json::JsonValue()
                .WithBool(KEY_CL_EMM_LOGGING_ENABLED, m_loggingEnabled)
                .View()
                .WriteReadable();
        }

        // string as json string
        virtual std::string toString() const override { return toJson(); }

        static bool validateJson(const Aws::Utils::Json::JsonView& json)
        {
            // check for mandatory params
            bool ok = json.KeyExists(KEY_CL_CSDS_LOGGING_ENABLED);

            if (!ok) {
                CL_LOG_CRITICAL("missing mandatory params in\n{}", json.WriteReadable());
            }
            return ok;
        }
    };

public:
    int logPushToS3RetryInterval;
    bool isNetworkConnected;

    std::shared_ptr<CsdsCL> csds_cl;
    std::shared_ptr<CsdsSG> csds_sg;
    std::shared_ptr<EmmLogControlData> emm;

    ControlConfig(Context& ctx)
        : ctx(ctx)
        , m_emmTimer(ctx.io)
        , m_scenarioFlags(ctx.config.scenarioFlags)
        , m_autoFailureDetectionInterval(ctx.config.autoFailureDetectionIntervalSec)
        , m_periodicLogPushIntervalSec(ctx.config.periodicLogPushIntervalSec)
        , m_logPushToS3RandomizationValue(ctx.config.logPushToS3RandomizationValue)
        , m_pendingLogPushRandomizationValue(ctx.config.pendingLogPushRandomizationValue)
        , m_logRotationWaitMs(ctx.config.logRotationWaitMs)
        , m_emmTickMs(EMM_TIMER_TICK_SEC * 1000)
        , m_logPushToS3Enabled(ctx.config.logPushToS3Enabled)
        , m_loggingEnabled(ctx.config.loggingEnabled)
        , m_periodicLogPushEnabled(ctx.config.periodicLogPushEnabled)
        , m_persistenceEnabled(ctx.config.persistenceEnabled)
        , m_crashReportEnabled(ctx.config.crashReportEnabled)
        , m_hangReportEnabled(ctx.config.hangReportEnabled)
        , m_scenarioReportEnabled(ctx.config.scenarioReportEnabled)
        , logPushToS3RetryInterval(ctx.config.logPushToS3RetryInterval)
        , isNetworkConnected(false)
    {
        // read from perisistance
        csds_cl = readCsds(csdsPath());
        emm     = readEmm(emmPath());

        if (csds_cl && !(csds_cl->awsCognitoIdentityProviderId.empty())) {
            csds_sg = std::make_shared<CsdsSG>(csds_cl->awsCognitoIdentityProviderId);
        }
        syncControlConfig(controlConfigPath());
    }

    // Ideally this can be made part of constructor
    // in unit tests we will need finer control, so
    // providing a explicit init routine
    void init()
    {
        if (emm) {
            // for the very first time timer will expire immediately
            // as in box reboot scenario, we would want to check emm
            // expiry asap
            startEmmTimer(std::chrono::seconds(0));
        }
    }

    bool setCsdsCL(std::shared_ptr<CsdsCL>& csds_cl)
    {
        CL_LOG_ENTRY;

        CL_LOG_INFO("Csds old\n{}", this->csds_cl ? this->csds_cl->toJson() : "null");
        CL_LOG_INFO("Csds new\n{}", csds_cl ? csds_cl->toJson() : "null");

        // process new csds cloudlogger data only if it's not same as old
        if (!is_shared_equal(this->csds_cl, csds_cl)) {
            CL_LOG_INFO("New Csds CL");
            this->csds_cl = csds_cl;

            // if csds sg was received before csds cl
            if (csds_sg) {
                this->csds_cl->awsCognitoIdentityProviderId = csds_sg->awsCognitoIdentityProviderId;
            }

            if (isValidCsdsCL()) {
                persistCsds(csdsPath(), this->csds_cl);
                syncControlConfig(controlConfigPath());
            }
            return true;
        }
        CL_LOG_DEBUG("Csds update, value is same as old");
        CL_LOG_EXIT;
        return false;
    }

    bool setCsdsSG(std::shared_ptr<CsdsSG>& csds_sg)
    {
        CL_LOG_ENTRY;

        // process new csds sg data only if it's not same as old
        if (!is_shared_equal(this->csds_sg, csds_sg)) {
            CL_LOG_INFO("New Csds SG");
            this->csds_sg = csds_sg;

            // if csds cl was received before csds sg
            if (csds_cl) {
                csds_cl->awsCognitoIdentityProviderId = csds_sg->awsCognitoIdentityProviderId;
            }

            if (isValidCsdsCL()) {
                persistCsds(csdsPath(), csds_cl);
                syncControlConfig(controlConfigPath());
            }
            return true;
        }

        CL_LOG_DEBUG("SG update, uri is same as old {}", csds_sg->awsCognitoIdentityProviderId);
        CL_LOG_EXIT;
        return false;
    }

    bool setEmm(std::shared_ptr<EmmLogControlData>& emm)
    {
        // always process new emm data
        this->emm = emm;
        persistEmm(emmPath(), emm);
        syncControlConfig(controlConfigPath());
        startEmmTimer(m_emmTickMs);
        return true;
    }

    uint32_t logPushToS3RandomizationValue()
    {
        CL_LOG_ENTRY;
        uint32_t s3RandomizationValue = m_logPushToS3RandomizationValue;

        // override default with csds cc
        if (csds_cl) {
            s3RandomizationValue = csds_cl->logPushToS3RandomizationValue();
        }
        CL_LOG_EXIT;
        return s3RandomizationValue;
    }

    inline uint32_t pendingLogPushRandomizationValue() const
    {
        return m_pendingLogPushRandomizationValue;
    }

    uint32_t logRotationWaitMs()
    {
        CL_LOG_ENTRY;
        uint32_t waitMs = m_logRotationWaitMs;

        if (csds_cl && csds_cl->logRotationWaitMs() > 0) {
            waitMs = csds_cl->logRotationWaitMs();
        }

        CL_LOG_EXIT;
        return waitMs;
    }

    bool logPushToS3Enabled() const
    {
        CL_LOG_ENTRY;
        bool enabled = m_logPushToS3Enabled;

        // override default with csds cc
        if (csds_cl) {
            enabled = csds_cl->logPushToS3Enabled();
        }

        CL_LOG_EXIT;
        return enabled;
    }

    bool loggingEnabled() const
    {
        bool enabled = m_loggingEnabled;
        CL_LOG_ENTRY;

        // override default with csds
        if (csds_cl) {
            enabled = csds_cl->loggingEnabled();
        }

        // override csds with emm
        if (emm) {
            enabled = emm->loggingEnabled();
        }
        CL_LOG_EXIT;
        return enabled;
    }

    bool periodicLogPushEnabled() const
    {
        bool enabled = m_periodicLogPushEnabled;
        CL_LOG_ENTRY;

        // override csds with emm
        if (emm) {
            enabled = emm->periodicLogPushEnabled().value_or(enabled);
        }

        CL_LOG_EXIT;
        return enabled && loggingEnabled();
    }

    bool persistenceEnabled() const
    {
        CL_LOG_ENTRY;
        bool enabled = m_persistenceEnabled;

        // override default with csds cc
        if (csds_cl) {
            enabled = csds_cl->persistanceEnabled();
        }

        // override csds with emm cc
        if (emm) {
            enabled = emm->persistanceEnabled().value_or(enabled);
        }

        return enabled;
    }

    bool crashReportEnabled() const
    {
        bool enabled = m_crashReportEnabled;

        // override default with csds cc
        if (csds_cl) {
            enabled = csds_cl->crashReportEnabled();
        }

        // override csds with emm cc
        if (emm) {
            enabled = emm->crashReportEnabled().value_or(enabled);
        }

        CL_LOG_EXIT;
        return enabled;
    }

    bool hangReportEnabled()
    {
        CL_LOG_ENTRY;
        bool enabled = m_hangReportEnabled;

        // override default with csds cc
        if (csds_cl) {
            enabled = csds_cl->hangReportEnabled();
        }

        // override csds with emm cc
        if (emm) {
            enabled = emm->hangReportEnabled().value_or(enabled);
        }

        CL_LOG_EXIT;
        return enabled;
    }

    bool scenarioReportEnabled()
    {
        CL_LOG_ENTRY;
        bool enabled = m_scenarioReportEnabled;

        // override default with csds cc
        if (csds_cl) {
            enabled = csds_cl->scenarioReportEnabled();
        }

        // override csds with emm cc
        if (emm) {
            enabled = emm->scenarioReportEnabled().value_or(enabled);
        }

        CL_LOG_EXIT;
        return enabled;
    }

    uint32_t autoFailureDetectionIntervalSec()
    {
        CL_LOG_ENTRY;
        uint32_t interval = m_autoFailureDetectionInterval;

        // override default with csds cc
        if (csds_cl) {
            interval = csds_cl->m_autoFailureDetectionIntervalSec;
        }

        // override csds with emm cc
        if (emm) {
            interval = emm->autoFailureDetectionInterval().value_or(interval);
        }

        CL_LOG_EXIT;
        return interval;
    }

    inline std::chrono::milliseconds autoFailureDetectionIntervalMs()
    {
        return std::chrono::milliseconds(autoFailureDetectionIntervalSec() * 1000);
    }

    uint32_t periodicLogPushIntervalSec()
    {
        CL_LOG_ENTRY;
        uint32_t interval = m_periodicLogPushIntervalSec;

        // override default with csds cc
        if (csds_cl) {
            interval = csds_cl->periodicLogPushIntervalSec();
        }

        // override csds with emm cc
        if (emm) {
            interval = emm->periodicLogPushIntervalSec().value_or(interval);
        }

        CL_LOG_EXIT;
        return interval;
    }

    int logPushToS3RetryIntervalSec() const
    {
        int interval = logPushToS3RetryInterval;

        // override default with csds cc
        if (csds_cl) {
            interval = csds_cl->logPushToS3RetryInterval();
        }
        return interval;
    }

    // network state change update
    inline void setNetworkConnected(bool connected)
    {
        isNetworkConnected = connected;
    }

    bool isBackupLogsAllowed() const
    {
        return loggingEnabled() && crashReportEnabled() && persistenceEnabled();
    }

    // action is allowed to be performed or not
    bool isActionAllowed(ActionType action, const std::string& reason)
    {
        CL_LOG_ENTRY;
        bool allow = false;
        switch (action) {
        /* action BackupLogs is received only in case of MW crash */
        /* always allow processing of BackupLogs, as MW will pend on response fifo */
        case BackupLogs:
            allow = true;
            break;
        case EmmSendLog:
            /* always allow emm reporting, irrespective of the reason*/
            allow = loggingEnabled();
            break;
        case UploadLogs:
        case UploadCrashLogs:
            allow = loggingEnabled()
                && ((reason == TRIGGER_REASON_CRASH && crashReportEnabled())
                    || (reason == TRIGGER_REASON_HANG && hangReportEnabled())
                    || (reason == TRIGGER_REASON_ERROR_DETECTION && scenarioReportEnabled())
                    || (reason == TRIGGER_REASON_PERIODIC && periodicLogPushEnabled()));
            break;
        case CsdsCLUpdate:
        case CsdsSGUpdate:
        case DeviceId:
        case EmmUpdate:
        case NetworkStateChanged:
            allow = true;
            break;
        case Invalid:
        default:
            allow = false;
            break;
        }
        CL_LOG_DEBUG("allowAction = {}, ActionType = {}, reason = {}", allow, action, reason);
        CL_LOG_EXIT;
        return allow;
    }

    // precheck, can I attempt this action
    AttemptOutcome canAttempt(ActionType action, const std::string& reason)
    {
        CL_LOG_ENTRY;
        if (!isActionAllowed(action, reason)) {
            return Never;
        }
        if (action == UploadLogs || action == UploadCrashLogs || action == EmmSendLog) {
            CL_LOG_INFO("isNetworkConnected {}", isNetworkConnected);
            return isNetworkConnected ? Now : Later;
        }
        CL_LOG_ENTRY;
        return Now;
    }

    // overload helper
    AttemptOutcome canAttempt(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;
        std::string reason;
        auto action = cmd->actionType();

        if (action == UploadCrashLogs || action == UploadLogs) {
            reason = cmd->reason();
        }
        return canAttempt(action, reason);
    }

    bool isValidCsdsCL() const
    {
        return csds_cl && !csds_cl->awsCognitoIdentityProviderId.empty();
    }

    bool attachConfigListener(ConfigListener* obj)
    {
        bool status = false;
        CL_LOG_ENTRY;

        if (obj != nullptr) {
            auto res = listeners.insert(obj);
            status   = res.second;
        }

        CL_LOG_INFO("config listener attach status = {}", status);

        CL_LOG_EXIT;
        return status;
    }

    bool detachConfigListener(ConfigListener* obj)
    {
        bool status = false;
        CL_LOG_ENTRY;

        if (obj != nullptr) {
            status = listeners.erase(obj) > 0;
        }

        CL_LOG_INFO("config listener detach status = {}", status);

        CL_LOG_EXIT;
        return status;
    }

private:
    template <typename R, typename P>
    inline void startEmmTimer(const std::chrono::duration<R, P>& duration)
    {
        m_emmTimer.expires_after(duration);
        m_emmTimer.async_wait(std::bind(&ControlConfig::emmTimerHandler, this, std::placeholders::_1));
    }

    inline void stopEmmTimer()
    {
        m_emmTimer.cancel();
    }

    void resetEmm()
    {
        CL_LOG_ENTRY;

        if (emm) {
            // delete obj
            emm.reset();
            // delete from persistance
            deleteEmm(emmPath());
            // update control config file
            syncControlConfig(controlConfigPath());
        }

        CL_LOG_EXIT;
    }

    void emmTimerHandler(const std::error_code& err)
    {
        CL_LOG_ENTRY;
        if (err) {
            if (err != asio::error::operation_aborted) {
                CL_LOG_ERROR("EMM Timer: {}", err.message());
                syslog(LOG_ERR, "EMM Timer: %s", err.message().c_str());
                return;
            }
            CL_LOG_INFO("EMM Timer: {}", err.message());
            return;
        }

        if (!emm) {
            CL_LOG_CRITICAL("FATAL emm obj already deleted ??");
            return;
        }

        auto time_to_expiry = time_diff<std::chrono::milliseconds>(emm->expiry(), std::chrono::system_clock::now());

        auto time_remaining = std::min(time_to_expiry, m_emmTickMs);

        CL_LOG_INFO("emm time to expiry: {} next tick: {}", duration_string(time_to_expiry), duration_string(time_remaining));

        if (time_to_expiry.count() <= 0) {
            // expired
            CL_LOG_INFO("emm is expired");
            resetEmm();
        } else {
            CL_LOG_INFO("reschedule emm timer {}", duration_string(time_remaining));
            startEmmTimer(time_remaining);
        }

        CL_LOG_EXIT;
    }

    void onLoggingEnabledChanged(bool loggingEnabled)
    {
        for (auto* listener : listeners) {
            listener->loggingEnabledChanged(loggingEnabled);
        }
    }

    static void persistCsds(const std::string& filePath, const std::shared_ptr<CsdsCL>& csds)
    {
        std::ofstream file(filePath);

        if (!file.is_open()) {
            CL_LOG_ERROR("Unable to open file to write {}", filePath);
            return;
        }
        CL_LOG_TRACE("persistCsds into file {}", filePath);

        file << csds->toJson();
    }

    static void persistEmm(const std::string& filePath, const std::shared_ptr<EmmLogControlData>& emm)
    {
        std::ofstream file(filePath);

        if (!file.is_open()) {
            CL_LOG_ERROR("Unable to open file to write {}", filePath);
            return;
        }

        file << emm->toJson();
    }

    void syncControlConfig(const std::string& filePath)
    {
        CL_LOG_ENTRY;
        fs::create_directories(fs::path(filePath).parent_path());

        auto ccPrivOld = ControlConfigPriv::fromJson(filePath);
        auto ccPrivNew = ControlConfigPriv(*this);

        CL_LOG_INFO("Old cc\n{}", ccPrivOld ? ccPrivOld->toJson() : "null");
        CL_LOG_INFO("New cc\n{}", ccPrivNew.toJson());

        // old is invalid or old not same as new
        if (!ccPrivOld || *ccPrivOld != ccPrivNew) {
            CL_LOG_INFO("ControlConfigPriv is updated");
            ccPrivNew.writeJson(filePath);

            // presently logging enabled is the only config that can change at runtime
            onLoggingEnabledChanged(ccPrivNew.loggingEnabled());
        }
        CL_LOG_EXIT;
    }

    // read csds persisted to file
    static std::shared_ptr<CsdsCL> readCsds(const std::string& filePath)
    {
        CL_LOG_ENTRY;
        std::ifstream file(filePath);
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        auto json = Aws::Utils::Json::JsonValue(content);

        if (!json.WasParseSuccessful()) {
            return nullptr;
        }

        return CsdsCL::fromJson(json.View(), true);
    }

    // read log control emm persisted to file
    static std::shared_ptr<EmmLogControlData> readEmm(const std::string& filePath)
    {
        CL_LOG_ENTRY;
        std::ifstream file(filePath);
        std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

        auto json = Aws::Utils::Json::JsonValue(content);

        if (!json.WasParseSuccessful()) {
            return nullptr;
        }

        return EmmLogControlData::fromJson(json.View());
    }

    static void deleteEmm(const std::string& filePath)
    {
        CL_LOG_ENTRY;

        FsUtils::remove_all(filePath);

        CL_LOG_EXIT;
    }
};
