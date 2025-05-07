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
#include <chrono>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>

#include <boost/any.hpp>
#include <boost/optional.hpp>

#include <aws/core/utils/json/JsonSerializer.h>

#include "Context.h"
#include "CsdsClient.h"
#include "FsUtils.h"
#include "cloud_logger_common.h"
#include "logger.h"

using CommandMap = std::unordered_map<std::string, boost::any>;

// all actions are received over command fifo
enum ActionType {
    Invalid,
    BackupLogs, // backup logs (MW crashed)
    UploadLogs, // on demand log push
    UploadCrashLogs, // crash scenario log push
    CsdsCLUpdate, // recv CSDS CloudLogger data
    CsdsSGUpdate, // recv CSDS SessionGuard data
    EmmUpdate, // recv EMM control data
    EmmSendLog, // recv EMM data to push logs
    DeviceId, // recv device id (unique key to be appended with log file)
    NetworkStateChanged, // recv network state (connected / disconnected)
};

class EmmSendLogData {

public:
    int secondsToSendLog;

    EmmSendLogData(int secondsToSendLog_)
        : secondsToSendLog(secondsToSendLog_)
    {
    }

    static std::shared_ptr<EmmSendLogData> fromJson(const Aws::Utils::Json::JsonView& json)
    {
        CL_LOG_ENTRY;
        CL_LOG_TRACE("{}", json.WriteReadable());

        // check mandatory params
        bool ok = json.KeyExists(KEY_CL_EMM_SECS_TO_SEND_LOG);

        if (ok) {
            return std::make_shared<EmmSendLogData>(json.GetInteger(KEY_CL_EMM_SECS_TO_SEND_LOG));
        }

        CL_LOG_EXIT;
        return nullptr;
    }

    // disable copy
    EmmSendLogData(const EmmSendLogData&) = delete;
};

#define MIN_TTL_SEC                    (3600U) // 1hr
#define MIN_PERIODIC_LOG_PUSH_INTERVAL (900U) // 15 mins

class EmmLogControlData {
    // static constexpr uint32_t MIN_TTL_SEC                    = 3600; // 1hr
    // static constexpr uint32_t MIN_PERIODIC_LOG_PUSH_INTERVAL = 15 * 60; // 15 mins

public:
    int64_t m_expiry;
    uint32_t m_ttlSec;
    bool m_loggingEnabled;
    boost::optional<bool> m_periodicLogPushEnabled;
    boost::optional<uint32_t> m_periodicLogPushIntervalSec;
    boost::optional<uint32_t> m_scenarioFlags;
    boost::optional<uint32_t> m_autoFailureDetectionIntervalSec; // after discusson, concluded not to be protected for min / max value

    boost::optional<bool> m_persistanceEnabled;
    boost::optional<bool> m_crashReportEnabled;
    boost::optional<bool> m_hangReportEnabled;
    boost::optional<bool> m_scenarioReportEnabled;

    EmmLogControlData() { }

    EmmLogControlData(const Aws::Utils::Json::JsonView& json)
        : m_expiry(0)
        , m_ttlSec(json.GetInt64(KEY_CL_EMM_TIME_TO_LIVE))
        , m_loggingEnabled(json.GetBool(KEY_CL_EMM_LOGGING_ENABLED))
    {
        if (json.KeyExists(KEY_CL_EMM_PERIODIC_LOG_PUSH_ENABLED)) {
            m_periodicLogPushEnabled = json.GetBool(KEY_CL_EMM_PERIODIC_LOG_PUSH_ENABLED);
        }

        if (json.KeyExists(KEY_CL_EMM_PERIODIC_LOG_PUSH_INTERVAL)) {
            m_periodicLogPushIntervalSec = std::max(MIN_PERIODIC_LOG_PUSH_INTERVAL, static_cast<uint32_t>(json.GetInt64(KEY_CL_EMM_PERIODIC_LOG_PUSH_INTERVAL)));
        }

        if (json.KeyExists(KEY_CL_EMM_SCENARIO_FLAGS)) {
            m_scenarioFlags = json.GetInteger(KEY_CL_EMM_SCENARIO_FLAGS);
        }
        if (json.KeyExists(KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL)) {
            m_autoFailureDetectionIntervalSec = json.GetInteger(KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL);
        }
        if (json.KeyExists(KEY_CL_EMM_PERSISTENCE_ENABLED)) {
            m_persistanceEnabled = json.GetBool(KEY_CL_EMM_PERSISTENCE_ENABLED);
        }
        if (json.KeyExists(KEY_CL_EMM_CRASH_REPORT_ENABLED)) {
            m_crashReportEnabled = json.GetBool(KEY_CL_EMM_CRASH_REPORT_ENABLED);
        }
        if (json.KeyExists(KEY_CL_EMM_HANG_REPORT_ENABLED)) {
            m_hangReportEnabled = json.GetBool(KEY_CL_EMM_HANG_REPORT_ENABLED);
        }
        if (json.KeyExists(KEY_CL_EMM_SCENARIO_REPORT_ENABLED)) {
            m_scenarioReportEnabled = json.GetBool(KEY_CL_EMM_SCENARIO_REPORT_ENABLED);
        }

        m_ttlSec = std::max(m_ttlSec, MIN_TTL_SEC);

        if (json.KeyExists(KEY_CL_EMM_EXPIRY)) {
            m_expiry = json.GetInt64(KEY_CL_EMM_EXPIRY);
        } else {
            auto now = std::chrono::system_clock::now().time_since_epoch();
            m_expiry = std::chrono::duration_cast<std::chrono::seconds>(now).count() + m_ttlSec;
        }
    }

    std::chrono::system_clock::time_point expiry() const
    {
        return std::chrono::system_clock::time_point(std::chrono::seconds(m_expiry));
    }

    static std::shared_ptr<EmmLogControlData> fromJson(const Aws::Utils::Json::JsonView& json)
    {
        CL_LOG_ENTRY;
        CL_LOG_TRACE("{}", json.WriteReadable());

        // check mandatory params
        bool ok = json.KeyExists(KEY_CL_EMM_TIME_TO_LIVE)
            && json.KeyExists(KEY_CL_EMM_LOGGING_ENABLED);

        if (!ok) {
            CL_LOG_ERROR("Mandatory params missing");
            return nullptr;
        }

        CL_LOG_EXIT;
        return std::make_shared<EmmLogControlData>(json);
    }

    std::string toJson() const
    {
        auto json = Aws::Utils::Json::JsonValue()
                        .WithInt64(KEY_CL_EMM_TIME_TO_LIVE, m_ttlSec)
                        .WithInt64(KEY_CL_EMM_EXPIRY, m_expiry)
                        .WithBool(KEY_CL_EMM_LOGGING_ENABLED, m_loggingEnabled);

        if (m_periodicLogPushEnabled.has_value()) {
            json.WithBool(KEY_CL_EMM_PERIODIC_LOG_PUSH_ENABLED, m_periodicLogPushEnabled.value());
        }

        if (m_scenarioFlags.has_value()) {
            json.WithInt64(KEY_CL_EMM_SCENARIO_FLAGS, m_scenarioFlags.value());
        }

        if (m_autoFailureDetectionIntervalSec.has_value()) {
            json.WithInt64(KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL, m_autoFailureDetectionIntervalSec.value());
        }

        if (m_persistanceEnabled.has_value()) {
            json.WithBool(KEY_CL_EMM_PERSISTENCE_ENABLED, m_persistanceEnabled.value());
        }

        if (m_crashReportEnabled.has_value()) {
            json.WithBool(KEY_CL_EMM_CRASH_REPORT_ENABLED, m_crashReportEnabled.value());
        }

        if (m_hangReportEnabled.has_value()) {
            json.WithBool(KEY_CL_EMM_HANG_REPORT_ENABLED, m_hangReportEnabled.value());
        }

        if (m_scenarioReportEnabled.has_value()) {
            json.WithBool(KEY_CL_EMM_SCENARIO_REPORT_ENABLED, m_scenarioReportEnabled.value());
        }

        if (m_periodicLogPushIntervalSec.has_value()) {
            json.WithInt64(KEY_CL_EMM_PERIODIC_LOG_PUSH_INTERVAL, m_periodicLogPushIntervalSec.value());
        }

        return json.View().WriteReadable();
    }

    bool isExpired() const
    {
        auto now = std::chrono::system_clock::now().time_since_epoch();

        return std::chrono::duration_cast<std::chrono::seconds>(now).count() > m_expiry;
    }

    inline uint32_t ttlSec() const
    {
        return m_ttlSec;
    }

    inline bool loggingEnabled() const
    {
        return m_loggingEnabled;
    }

    inline const boost::optional<bool>& periodicLogPushEnabled() const
    {
        return m_periodicLogPushEnabled;
    }

    inline const boost::optional<bool>& persistanceEnabled() const
    {
        return m_persistanceEnabled;
    }

    inline const boost::optional<bool>& crashReportEnabled() const
    {
        return m_crashReportEnabled;
    }

    inline const boost::optional<bool>& hangReportEnabled() const
    {
        return m_hangReportEnabled;
    }

    inline const boost::optional<bool>& scenarioReportEnabled() const
    {
        return m_scenarioReportEnabled;
    }

    inline const boost::optional<uint32_t>& autoFailureDetectionInterval() const
    {
        return m_autoFailureDetectionIntervalSec;
    }

    inline const boost::optional<uint32_t>& periodicLogPushIntervalSec() const
    {
        return m_periodicLogPushIntervalSec;
    }

    inline const boost::optional<uint32_t>& scenarioFlags() const
    {
        return m_scenarioFlags;
    }

    bool operator==(const EmmLogControlData& rhs) const
    {
        return m_expiry == rhs.m_expiry
            && m_ttlSec == rhs.m_ttlSec
            && m_loggingEnabled == rhs.m_loggingEnabled
            && m_periodicLogPushEnabled == rhs.m_periodicLogPushEnabled
            && m_periodicLogPushIntervalSec == rhs.m_periodicLogPushIntervalSec
            && m_scenarioFlags == rhs.m_scenarioFlags
            && m_autoFailureDetectionIntervalSec == rhs.m_autoFailureDetectionIntervalSec
            && m_persistanceEnabled == rhs.m_persistanceEnabled
            && m_crashReportEnabled == rhs.m_crashReportEnabled
            && m_hangReportEnabled == rhs.m_hangReportEnabled
            && m_scenarioReportEnabled == rhs.m_scenarioReportEnabled;
    }

    // disable copy
    EmmLogControlData(const EmmLogControlData&) = delete;
};

class Command : public CommandMap {
    ActionType m_actionType;

public:
    Command(ActionType actionType = Invalid)
        : m_actionType(actionType)
    {
    }

    ActionType actionType()
    {
        return m_actionType;
    }

    inline bool isCrashReporting() const
    {
        return (m_actionType == UploadLogs || m_actionType == UploadCrashLogs)
            && reason() == TRIGGER_REASON_CRASH;
    }

    bool parse()
    {
        CL_LOG_ENTRY;
        bool status = true;

        m_actionType = parseActionType(GetString(KEY_CL_ACTION));

        switch (m_actionType) {
        case EmmSendLog:
            status = parseEmmSendLog(*this);
            break;
        case EmmUpdate:
            status = parseEmmLogControl(*this);
            break;
        case CsdsCLUpdate:
            status = parseCsdsCL(*this);
            break;
        case CsdsSGUpdate:
            status = parseCsdsSG(*this);
            break;
        case NetworkStateChanged:
            status = parseNetworkStatus(*this);
            break;
        case DeviceId:
            status = parseDeviceId(*this);
            break;
        default:
            break;
        }

        if (!status) {
            m_actionType = Invalid;
        }

        CL_LOG_EXIT;
        return m_actionType != Invalid;
    }

    inline boost::any Get(const std::string& key) const
    {
        auto it = find(key);
        if (it != end()) {
            return it->second;
        }
        return boost::any {};
    }

    void Set(const std::string& key, const boost::any& value)
    {
        if (find(key) != end()) {
            // update
            CommandMap::at(key) = value;
        } else {
            // insert new
            CommandMap::insert(std::make_pair(key, value));
        }
    }

    inline void Erase(const std::string& key)
    {
        erase(key);
    }

    std::string GetString(const std::string& key) const
    {
        auto value = Get(key);

        if (!value.empty() && value.type() == typeid(std::string)) {
            return boost::any_cast<std::string>(value);
        }

        return std::string {};
    }

    std::string process() const
    {
        return GetString(KEY_CL_PROCESS);
    }

    std::string reason() const
    {
        return GetString(KEY_CL_REASON);
    }

    inline bool isPeriodicPush() const
    {
        return reason() == TRIGGER_REASON_PERIODIC;
    }

    std::shared_ptr<EmmSendLogData> emmSendLogData() const
    {
        auto value = Get(ACTION_VALUE_EMM_SENDLOG);
        if (!value.empty() && value.type() == typeid(std::shared_ptr<EmmSendLogData>)) {
            return boost::any_cast<std::shared_ptr<EmmSendLogData>>(value);
        }
        CL_LOG_ERROR("Invalid data for ACTION_VALUE_EMM_SENDLOG");
        return nullptr;
    }

    std::shared_ptr<EmmLogControlData> emmLogControlData() const
    {
        auto value = Get(ACTION_VALUE_EMM_LOG_CTRL);
        if (!value.empty() && value.type() == typeid(std::shared_ptr<EmmLogControlData>)) {
            return boost::any_cast<std::shared_ptr<EmmLogControlData>>(value);
        }

        CL_LOG_ERROR("Invalid data for ACTION_VALUE_EMM_LOG_CTRL");
        return nullptr;
    }

    std::shared_ptr<bool> networkState() const
    {
        auto value = Get(ACTION_VALUE_NWM_STATUS);
        if (!value.empty() && value.type() == typeid(std::shared_ptr<bool>)) {
            return boost::any_cast<std::shared_ptr<bool>>(value);
        }
        CL_LOG_ERROR("Invalid data for ACTION_VALUE_NWM_STATUS");
        return nullptr;
    }

    std::string deviceId() const
    {
        return GetString(ACTION_VALUE_DEVICE_ID);
    }

    std::shared_ptr<CsdsCL> csdsCLData() const
    {
        auto value = Get(ACTION_VALUE_CSDS_CLOUDLOGGING);
        if (!value.empty() && value.type() == typeid(std::shared_ptr<CsdsCL>)) {
            return boost::any_cast<std::shared_ptr<CsdsCL>>(value);
        }
        CL_LOG_ERROR("Invalid data for ACTION_VALUE_CSDS_CLOUDLOGGING");
        return nullptr;
    }

    std::shared_ptr<CsdsSG> csdsSGData() const
    {
        auto value = Get(ACTION_VALUE_CSDS_SESSIONGUARD);
        if (!value.empty() && value.type() == typeid(std::shared_ptr<CsdsSG>)) {
            return boost::any_cast<std::shared_ptr<CsdsSG>>(value);
        }
        CL_LOG_ERROR("Invalid data for ACTION_VALUE_CSDS_SESSIONGUARD");
        return nullptr;
    }

    /*----------------------- TRANSIENT DATA IN COMMAND --------------------------*/
    void setLogFolder(const std::string& logFolder)
    {
        Set(KEY_CL_LOG_FOLDER, logFolder);
    }

    std::string logFolder() const
    {
        return GetString(KEY_CL_LOG_FOLDER);
    }

    // creates a new timer it is not already created
    // Command holds the ownership or the timer, returns only ref to it
    asio::steady_timer& timer(asio::io_context& ctx, const std::string& key = "DefaultTimer")
    {
        auto value = Get(key);

        if (!value.empty() && value.type() == typeid(std::shared_ptr<asio::steady_timer>)) {
            // timer already instantiated
            std::shared_ptr<asio::steady_timer> timer = boost::any_cast<std::shared_ptr<asio::steady_timer>>(value);
            return *timer;
        }

        // create new timer
        auto timer = std::make_shared<asio::steady_timer>(ctx);

        asio::steady_timer& timerRef = *timer;
        Set(key, std::move(timer));

        return timerRef;
    }
    /*--------------------END OF TRANSIENT DATA IN COMMAND ------------------------*/

    static std::shared_ptr<Command> fromPath(const fs::path& path)
    {
        std::shared_ptr<Command> cmd = nullptr;

        CL_LOG_TRACE(">> {}, path = {}", __PRETTY_FUNCTION__, path.string());

        do {
            if (!fs::is_directory(path)) {
                break;
            }
            cmd             = std::make_shared<Command>();
            Command& cmdRef = *cmd;

            std::string token;

            CL_LOG_INFO("{}", path.filename().string().c_str());
            std::stringstream ss(path.filename().string());

            // persistance folder name format
            // 1695742796635_287347725370_dCTAP_CRASH
            // pos 0 => timestamp
            // pos 1 => deviceId
            // pos 2 => process
            // pos 3 => reason
            int pos = 0;
            while (std::getline(ss, token, '_')) {
                switch (pos) {
                case 2:
                    CL_LOG_INFO("process {}", token);
                    cmdRef.Set(KEY_CL_PROCESS, token);
                    break;
                case 3:
                    CL_LOG_INFO("reason {}", token);
                    cmdRef.Set(KEY_CL_REASON, token);
                    break;
                default:
                    break;
                }
                pos++;
            }

            cmdRef.Set(KEY_CL_ACTION, std::string { ACTION_VALUE_UPLOAD_LOG });
            cmdRef.Set(KEY_CL_LOG_FOLDER, path.string());

            if (!cmd->parse()) {
                CL_LOG_ERROR("Command parse failed");
                // release memory
                cmd.reset();
                break;
            }

        } while (false);

        CL_LOG_EXIT;
        return cmd;
    }

private:
    static ActionType parseActionType(const std::string& action)
    {
        ActionType actionType = Invalid;

        CL_LOG_TRACE(">> {} action = {}", __PRETTY_FUNCTION__, action);

        if (action == ACTION_VALUE_BACKUP_LOG) {
            actionType = BackupLogs;
        } else if (action == ACTION_VALUE_UPLOAD_CRASH_LOG) {
            actionType = UploadCrashLogs;
        } else if (action == ACTION_VALUE_UPLOAD_LOG) {
            actionType = UploadLogs;
        } else if (action == ACTION_VALUE_CSDS_CLOUDLOGGING) {
            actionType = CsdsCLUpdate;
        } else if (action == ACTION_VALUE_CSDS_SESSIONGUARD) {
            actionType = CsdsSGUpdate;
        } else if (action == ACTION_VALUE_EMM_LOG_CTRL) {
            actionType = EmmUpdate;
        } else if (action == ACTION_VALUE_EMM_SENDLOG) {
            actionType = EmmSendLog;
        } else if (action == ACTION_VALUE_DEVICE_ID) {
            actionType = DeviceId;
        } else if (action == ACTION_VALUE_NWM_STATUS) {
            actionType = NetworkStateChanged;
        } else {
            CL_LOG_ERROR("Unknown ACTION {}, invalid command", action);
            actionType = Invalid;
        }

        CL_LOG_EXIT;
        return actionType;
    }

    static bool parseCsdsCL(Command& cmd)
    {
        bool status      = false;
        std::string data = cmd.GetString(KEY_CL_DATA);

        do {

            if (data.empty()) {
                CL_LOG_ERROR("empty data");
                break;
            }

            Aws::Utils::Json::JsonValue value(data);
            if (!value.WasParseSuccessful()) {
                CL_LOG_ERROR("Json parse failed");
                break;
            }

            auto csds_cl = CsdsCL::fromJson(value.View());

            if (!csds_cl) {
                CL_LOG_ERROR("CSDS CL obj creation failed");
                break;
            }

            cmd.Set(ACTION_VALUE_CSDS_CLOUDLOGGING, std::move(csds_cl));

            status = true;

        } while (false);

        return status;
    }

    static bool parseCsdsSG(Command& cmd)
    {
        bool status = false;

        std::string data = cmd.GetString(KEY_CL_DATA);

        do {

            if (data.empty()) {
                CL_LOG_ERROR("empty data");
                break;
            }

            Aws::Utils::Json::JsonValue value(data);
            if (!value.WasParseSuccessful()) {
                CL_LOG_ERROR("Json parse failed");
                break;
            }

            auto csds_sg = CsdsSG::fromJson(value.View());

            if (!csds_sg) {
                CL_LOG_ERROR("CSDS SG obj creation failed");
                break;
            }

            cmd.Set(ACTION_VALUE_CSDS_SESSIONGUARD, std::move(csds_sg));

            status = true;

        } while (false);

        return status;
    }

    static bool parseNetworkStatus(Command& cmd)
    {
        bool status = false;

        std::string data = cmd.GetString(KEY_CL_DATA);

        do {

            if (data.empty()) {
                CL_LOG_ERROR("empty data");
                break;
            }

            // Convert the string to an integer
            bool connected = false;
            try {
                connected = std::stoi(data) == ACTION_VALUE_NWM_CONNECTED;
            } catch (const std::exception& e) {
                CL_LOG_CRITICAL("Invalid data {}, expected bool (1/0)", data);
                break;
            }

            cmd.Set(ACTION_VALUE_NWM_STATUS, std::make_shared<bool>(connected));

            status = true;

        } while (false);

        return status;
    }

    static bool parseDeviceId(Command& cmd)
    {
        bool status = false;

        std::string data = cmd.GetString(KEY_CL_DATA);

        do {

            if (data.empty()) {
                CL_LOG_ERROR("empty data");
                break;
            }

            cmd.Set(ACTION_VALUE_DEVICE_ID, data);

            status = true;

        } while (false);

        return status;
    }

    static bool parseEmmSendLog(Command& cmd)
    {
        bool status = false;

        std::string data = cmd.GetString(KEY_CL_DATA);

        do {

            if (data.empty()) {
                CL_LOG_ERROR("empty data");
                break;
            }

            Aws::Utils::Json::JsonValue json(data);
            if (!json.WasParseSuccessful()) {
                CL_LOG_ERROR("Json parse failed");
                break;
            }

            auto emm = EmmSendLogData::fromJson(json.View());

            if (!emm) {
                CL_LOG_ERROR("EmmSendLogData obj creation failed");
                break;
            }

            cmd.Set(ACTION_VALUE_EMM_SENDLOG, emm);
            cmd.Set(KEY_CL_REASON, std::string(TRIGGER_REASON_EMM));
            status = true;

        } while (false);

        return status;
    }

    static bool parseEmmLogControl(Command& cmd)
    {
        CL_LOG_ENTRY;
        bool status = false;

        std::string data = cmd.GetString(KEY_CL_DATA);

        do {

            if (data.empty()) {
                CL_LOG_ERROR("empty data");
                break;
            }

            Aws::Utils::Json::JsonValue json(data);
            if (!json.WasParseSuccessful()) {
                CL_LOG_ERROR("Json parse failed, {}: {}", json.GetErrorMessage(), data);
                break;
            }

            auto emm = EmmLogControlData::fromJson(json.View());

            if (!emm) {
                CL_LOG_ERROR("EmmLogControlData obj creation failed");
                break;
            }

            cmd.Set(ACTION_VALUE_EMM_LOG_CTRL, emm);

            status = true;

        } while (false);

        CL_LOG_EXIT;
        return status;
    }
};

class CommandParser {
public:
    static std::shared_ptr<Command> parse(const std::string& data)
    {
        CL_LOG_ENTRY;

        if (data.empty()) {
            CL_LOG_ERROR("empty command");
            return nullptr;
        }

        // Format `ACTION=UPLOAD_CRASH_LOG;PROCESS=epgapp;REASON=CRASH \n`
        auto command = std::make_shared<Command>();
        std::istringstream iss(data);
        std::string pair;
        while (std::getline(iss, pair, KEY_VALUE_PAIR_DELIMITTER)) {
            size_t delimiterPos = pair.find(KEY_VALUE_DELIMITTER);
            if (delimiterPos != std::string::npos) {
                std::string key   = pair.substr(0, delimiterPos);
                std::string value = pair.substr(delimiterPos + 1);
                CL_LOG_INFO("{}: {}", key, value);
                command->insert(std::make_pair(key, value));
            }
        }

        if (!command->parse()) {
            return nullptr;
        }

        CL_LOG_EXIT;
        return command;
    }
};

struct PeriodicLogPush { };

// create command for given scenario / usecase
class CommandFactory {
public:
    static std::shared_ptr<Command> createCommand(const PeriodicLogPush& /*unused*/)
    {
        auto cmd = std::make_shared<Command>(ActionType::UploadLogs);
        cmd->Set(KEY_CL_ACTION, std::string { ACTION_VALUE_UPLOAD_LOG });
        cmd->Set(KEY_CL_REASON, std::string { TRIGGER_REASON_PERIODIC });
        // KEY_CL_PROCESS will be empty
        return std::move(cmd);
    }
};
