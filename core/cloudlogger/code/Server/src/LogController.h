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

// standard headers
#include <chrono>
#include <functional>
#include <memory>
#include <random>
#include <signal.h>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>
#include <vector>

#include <asio.hpp>

// Aws
#include <aws/core/client/ClientConfiguration.h>
#include <aws/core/http/HttpClientFactory.h>

// boost
#include <boost/algorithm/string.hpp>

// private
#include "AESEncryptor.h"
#include "Command.h"
#include "CommandFifoReader.h"
#include "Context.h"
#include "ControlConfig.h"
#include "CsdsClient.h"
#include "FsUtils.h"
#include "JournalCtl.h"
#include "NetworkStatusFetcher.h"
#include "ResponseFifoWriter.h"
#include "S3Logger.h"
#include "cloud_logger_common.h"
#include "logger.h"

#define LOG_CONTROLLER_BOOTUP_TIMER_SEC 20
#define MAX_ALLOWED_CONSEQUITIVE_CRASH  2

struct LogControllerParams {
    Aws::Client::ClientConfiguration awsClient;
};

struct TriggerData {
    std::chrono::steady_clock::time_point time_point;
    int count;

    TriggerData()
        : time_point(std::chrono::steady_clock::now())
        , count(1)
    {
    }

    // record a crash trigger
    // args
    //   push       => true, if crash log push will be triggered
    //                 false, if crash push is skipped due to auto failure detection
    //   time_limit => auto failure detect duration as count
    void record(bool push, long time_limit)
    {
        if ((push && count > MAX_ALLOWED_CONSEQUITIVE_CRASH)
            || elapsed<std::chrono::milliseconds>(time_point).count() > time_limit) {
            count = 0;
        }
        time_point = std::chrono::steady_clock::now();
        count++;
    }

    bool exceedThreshold() const
    {
        return count >= MAX_ALLOWED_CONSEQUITIVE_CRASH;
    }
};

class LogController final : public ConfigListener {
    Context& ctx;
    asio::steady_timer m_logRotationTimer;
    asio::steady_timer m_s3RandomizationTimer;
    asio::steady_timer m_bootupTimer;
    asio::steady_timer m_periodicTimer;

    std::unique_ptr<ControlConfig> m_control;
    std::unique_ptr<NetworkStatusFetcher> m_networkStatusFetcher;
    std::unique_ptr<JournalCtl> m_journalCtl;
    std::string m_currRawLogFileName;
    int m_currJournalPid;
    std::string m_deviceId;

    S3Logger m_s3logger;
    CommandFifoReader m_cmdFifo;
    char** m_argv;

    // hold timestamp of crash reporting triggers
    std::map<std::string, TriggerData> m_triggers;

public:
    LogController(Context& ctx)
        : ctx(ctx)
        , m_logRotationTimer(ctx.io)
        , m_s3RandomizationTimer(ctx.io)
        , m_bootupTimer(ctx.io)
        , m_periodicTimer(ctx.io)
        , m_control(make_unique<ControlConfig>(ctx))
        , m_networkStatusFetcher(make_unique<NetworkStatusFetcher>(ctx))
        , m_journalCtl(nullptr)
        , m_currJournalPid(0)
        , m_s3logger(ctx, *m_control)
        , m_cmdFifo(ctx, COMMAND_FIFO_PATH, std::bind(&LogController::commandCallback, this, std::placeholders::_1))
        , m_argv(journalArgs())
    {
        startLogRotationTimer();
    }

    ~LogController()
    {
        // wait for all pool tasks to complete
        ctx.pool.join();

        for (int idx = 0; m_argv[idx] != nullptr; idx++) {
            free(m_argv[idx]);
        }
        delete[] m_argv;
        m_argv = nullptr;

        m_control->detachConfigListener(this);
    }

    char** journalArgs() const
    {
        CL_LOG_ENTRY;
        std::vector<std::string> args = { "journalctl", "-f", "-o", "short-monotonic" };

        // append journal services only if not empty
        if (!ctx.config.journalServices().empty()) {
            std::istringstream iss { ctx.config.journalServices() };
            std::string service;

            // JournalServices are csv formatted
            while (std::getline(iss, service, ',')) {

                boost::trim(service);

                if (service.empty()) {
                    continue;
                }

                args.push_back("-u");
                args.push_back(service);
            }
        }

        // args vector to null-terminated char* array i,e argv
        char** argv = new char*[args.size() + 1];
#ifdef ENABLE_DEBUGS
        std::stringstream sstream; // for debug only
#endif

        for (int idx = 0; idx < args.size(); idx++) {
            argv[idx] = strdup(args[idx].c_str());
#ifdef ENABLE_DEBUGS
            sstream << args[idx] << " ";
#endif
        }

        // append null
        argv[args.size()] = nullptr;

        CL_LOG_INFO("/bin/journalctl {}", sstream.str());

        CL_LOG_EXIT;
        return argv;
    }

    // boot up tasks
    void run()
    {
        // 1. when cloudlogger (re)starts, delete stale log file if any
        if (FsUtils::is_directory_stale(ctx.config.journalLogsFolder())) {
            // removing folder is ok as it will be recreated, during createDirectories step
            FsUtils::remove_all(ctx.config.journalLogsFolder());
        }

        // 2. create all required directory structure
        createDirectories();

        // 3. start bootup timer to fetch NW connState
        // this timer will be stopped if NW state is received from MW
        startBootupTimer();

        // if csds is already persisted, update it with s3 logger client
        if (m_control->csds_cl) {
            const auto& csds_cl = *m_control->csds_cl;

            if (m_deviceId.empty()) {
                m_deviceId = csds_cl.m_deviceId;
            }

            if (!csds_cl.awsCognitoIdentityProviderId.empty()) {
                m_s3logger.csdsUpdated(m_control->csds_cl);
            }
        }

        m_control->init();

        if (m_control->periodicLogPushEnabled()) {
            startPeriodicTimer();
        }

        // enable logs if logging is enabled
        if (m_control->loggingEnabled()) {
            loggingEnabledChanged(true);
        }

        m_control->attachConfigListener(this);
    }

    inline void startLogRotationTimer()
    {
        CL_LOG_ENTRY;
        m_logRotationTimer.expires_after(asio::chrono::seconds(ctx.config.logRotationIntervalSec));
        m_logRotationTimer.async_wait(std::bind(&LogController::logRotationTimerHandler, this, std::placeholders::_1));
        CL_LOG_EXIT;
    }

    inline void stopLogRotationTimer()
    {
        CL_LOG_ENTRY;
        m_logRotationTimer.cancel();
        CL_LOG_EXIT;
    }

    inline void startBootupTimer()
    {
        m_bootupTimer.expires_after(asio::chrono::seconds(LOG_CONTROLLER_BOOTUP_TIMER_SEC));
        m_bootupTimer.async_wait(std::bind(&LogController::bootupTimerHandler, this, std::placeholders::_1));
    }

    inline void stopBootupTimer()
    {
        m_bootupTimer.cancel();
    }

    // push old logs
    // old logs could either be in flash (/mnt/flash/cloudlogger/logs/1695745539591_287347725370_dCTAP_CRASH)
    // or in ram (/tmp/logs/upload/1695745539591_287347725370_dCTAP_CRASH)
    void backedupLogPush()
    {
        CL_LOG_ENTRY;

        if (!m_control->isNetworkConnected) {
            CL_LOG_INFO("nw disconnected, await connection");
            return;
        }

        fs::path logDirectory = FsUtils::get_directory<TimeDescending>(ctx.config.uploadFolder());

        if (logDirectory.empty()) {
            CL_LOG_INFO("No backedup logs to push @ {}", ctx.config.uploadFolder());
            logDirectory = FsUtils::get_directory<TimeDescending>(ctx.config.persistFolder());
        }

        if (logDirectory.empty()) {
            CL_LOG_INFO("No persisted logs to push @ {}", ctx.config.persistFolder());
        } else {
            auto cmd = Command::fromPath(logDirectory);

            if (!cmd) {
                CL_LOG_INFO("No logs to push from {}", logDirectory.string());
                return;
            }
            asio::post(ctx.pool, [this, cmd]() mutable {
                uploadBackedupLogs(cmd);
            });
        }
        CL_LOG_EXIT;
    }

    bool commandCallback(const std::string& cmd)
    {
        CL_LOG_ENTRY;

        syslog(LOG_INFO, "recv cmd %s", cmd.data());

        asio::post(ctx.pool, [this, cmd]() {
            execCommand(cmd);
        });

        CL_LOG_EXIT;

        return true;
    }

    void execCommand(const std::string& data)
    {
        CL_LOG_ENTRY;

        auto cmd = CommandParser::parse(data);

        execCommand(cmd);

        CL_LOG_EXIT;
    }

    void execCommand(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        if (!cmd) {
            syslog(LOG_ERR, "Invalid command");
            return;
        }

        if (Never == m_control->canAttempt(cmd)) {
            CL_LOG_DEBUG("This action is disabled by configuration");
            return;
        }

        if (cmd->isCrashReporting()) {
            std::string process = cmd->process();

            if (m_triggers.find(process) != m_triggers.end()) {
                // a similar reporting was found
                auto& triggerData = m_triggers[process];
                auto time_elapsed = elapsed<std::chrono::milliseconds>(triggerData.time_point).count();
                auto time_limit   = m_control->autoFailureDetectionIntervalMs().count();

                if (triggerData.exceedThreshold() && time_elapsed < time_limit) {
                    CL_LOG_INFO("autoFailureDetection elapsed {}.{:03}s, limit interval {}.{:03}s", time_elapsed / 1000, time_elapsed % 1000, time_limit / 1000, time_limit % 1000);
                    triggerData.record(false, time_limit); // push = false

                    CL_LOG_INFO("Crash trigger is within Autodetect Failure interval, skipping count {:03}", triggerData.count);
                    return;
                }

                triggerData.record(true, time_limit); // push = true
            } else {
                m_triggers.insert({ process, TriggerData {} });
            }
            CL_LOG_INFO("Crash trigger count {:03}", m_triggers[process].count);
        }

        switch (cmd->actionType()) {
        case UploadLogs:
            createLogDirectory(cmd);
            execUploadLogs(cmd);
            break;
        case BackupLogs:
            createLogDirectory(cmd);
            execPersistLogs(cmd);
            break;
        case CsdsCLUpdate:
            execCsdsCLUpdate(cmd);
            break;
        case CsdsSGUpdate:
            execCsdsSGUpdate(cmd);
            break;
        case EmmUpdate:
            execEmmUpdate(cmd);
            break;
        case EmmSendLog:
            createLogDirectory(cmd);
            execEmmSendLogs(cmd);
            break;
        case NetworkStateChanged:
            execNetworkStateChanged(cmd);
            break;
        case DeviceId:
            execDeviceIdUpdate(cmd);
            break;
        default:
            CL_LOG_ERROR("Invalid action type");
            break;
        }
        CL_LOG_EXIT;
    }

    void execCsdsCLUpdate(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        auto csds_cl = cmd->csdsCLData();

        if (!csds_cl) {
            CL_LOG_CRITICAL("Invalid csds CL object");
            return;
        }
        /* store deviceId along with csds data so that its gets persisted into flash */
        if (csds_cl && !m_deviceId.empty()) {
            CL_LOG_INFO("Storing deviceId {} along with csds data", m_deviceId);
            csds_cl->m_deviceId = m_deviceId;
        }

        if (!m_control->setCsdsCL(csds_cl)) {
            CL_LOG_INFO("Csds CL data is same, won't process new data");
            return;
        }

        if (m_control->isValidCsdsCL()) {
            m_s3logger.csdsUpdated(m_control->csds_cl);
        }

        CL_LOG_EXIT;
    }

    void execCsdsSGUpdate(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        auto csds_sg = cmd->csdsSGData();

        if (!csds_sg) {
            CL_LOG_CRITICAL("Invalid csds SG object");
            return;
        }

        if (!m_control->setCsdsSG(csds_sg)) {
            CL_LOG_INFO("Csds SG data is same, won't process new data");
            return;
        }

        if (m_control->isValidCsdsCL()) {
            m_s3logger.csdsUpdated(m_control->csds_cl);
        }

        CL_LOG_EXIT;
    }

    void execEmmUpdate(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        auto emm = cmd->emmLogControlData();

        if (!emm) {
            CL_LOG_CRITICAL("Invalid emm (log control) object");
            return;
        }

        // always process new emm
        m_control->setEmm(emm);

        if (m_control->periodicLogPushEnabled()) {
            startPeriodicTimer();
        } else {
            stopPeriodicTimer();
        }

        CL_LOG_EXIT;
    }

    static int randomIntervalMs(int max)
    {
        std::random_device rd;
        std::mt19937 generator(rd());

        // Create a uniform distribution for the range
        std::uniform_int_distribution<int> distribution(0, max);

        // Generate a random number within the specified distribution range
        return distribution(generator);
    }

    void execEmmSendLogs(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;
        auto emm = cmd->emmSendLogData();

        if (!emm) {
            CL_LOG_CRITICAL("Invalid emm (send log) object");
            return;
        }

        if (emm->secondsToSendLog > 0) {
            auto& timer  = cmd->timer(ctx.io);
            int interval = randomIntervalMs(emm->secondsToSendLog * 1000);

            timer.expires_after(std::chrono::milliseconds(interval));

            CL_LOG_INFO("Wait for {}ms before sending logs", interval);

            timer.async_wait([this, cmd, interval](const asio::error_code& err) mutable {
                if (err) {
                    CL_LOG_ERROR("Timer Err: {}", err.message());
                    return;
                }
                CL_LOG_INFO("{}ms elapsed, emm send logs now", interval);
                execUploadLogs(cmd);
            });
        } else {
            // send logs immediately
            execUploadLogs(cmd);
        }

        CL_LOG_EXIT;
    }

    void execNetworkStateChanged(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        stopBootupTimer();

        auto connectedPtr = cmd->networkState();
        if (connectedPtr) {
            CL_LOG_DEBUG("Network state changed, connected = {}", *connectedPtr);
            m_control->setNetworkConnected(*connectedPtr);
        }

        int interval = randomIntervalMs(1000 * m_control->pendingLogPushRandomizationValue());
        performNetworkStateChanged(interval);

        CL_LOG_EXIT;
    }

    void performNetworkStateChanged(int interval = 0)
    {
        CL_LOG_ENTRY;

        if (m_control->isNetworkConnected && m_control->logPushToS3Enabled()) {
            CL_LOG_INFO("nw connected, scheduling push (if any) after {}ms", interval);

            m_s3RandomizationTimer.expires_after(std::chrono::milliseconds(interval));
            m_s3RandomizationTimer.async_wait([this, interval](const std::error_code& err) {
                if (err) {
                    CL_LOG_ERROR("Timer Err: {}", err.message());
                    return;
                }
                CL_LOG_INFO("{}ms elapsed", interval);
                backedupLogPush();
            });
        } else {
            CL_LOG_INFO("nw connected = {}, logPushToS3 enabled = {}", m_control->isNetworkConnected, m_control->logPushToS3Enabled());
        }
        CL_LOG_EXIT;
    }

    void execDeviceIdUpdate(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        auto deviceId = cmd->deviceId();
        if (!deviceId.empty()) {
            CL_LOG_DEBUG("Device Id updated {}", deviceId);
            /*During bootup, deviceId comes as first data from MW & later along with csds
              data it gets persisted into flash.
              when cloudlogger process restarts, MW won't send deviceId again but
              from flash its retrived and used.
             */
            m_deviceId = deviceId;
        }

        CL_LOG_EXIT;
    }

    void uploadBackedupLogs(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;
        m_s3logger.s3pushAsync(cmd, [this, cmd](bool success) mutable {
            if (success) {
                CL_LOG_INFO("s3 push success");
                deleteLogs(cmd);
                // check if there are any more persisted logs to be pushed
                backedupLogPush();
            } else {
                int interval = m_control->logPushToS3RetryIntervalSec();
                CL_LOG_ERROR("s3 push failed, retry after {}s", interval);

                rescheduleUploadLogs(cmd);
            }
        });
        CL_LOG_EXIT;
    }

    void uploadLogs(std::shared_ptr<Command>& cmd)
    {
        m_s3logger.s3pushAsync(cmd, [this, cmd](bool success) mutable {
            CL_LOG_TRACE(">> s3pushAsync::callback"); // lambda entry log
            if (!success) {
                CL_LOG_ERROR("S3 push failed");
                persistLogs(cmd);
            } else {
                CL_LOG_INFO("S3 push success");
                deleteLogs(cmd);
            }
            CL_LOG_TRACE("<< s3pushAsync::callback"); // lambda exit log
        });
    }

    void rescheduleUploadLogs(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        // re-check if we can still push logs
        AttemptOutcome outcome = m_control->canAttempt(cmd);

        switch (outcome) {
        case Now:
            CL_LOG_INFO("Attempt now");
            scheduleS3Push(cmd, m_control->logPushToS3RetryIntervalSec());
            break;
        case Later:
            // mostly in disconnected mode
            // do nothing
            CL_LOG_INFO("Attempt later, box in disconnected mode ?");

            break;
        case Never:
            // config is changed
            CL_LOG_INFO("Attempt never, disabled by config (now) ? proceed with log push");

            // config is changed, still then push the logs
            // when command was received as per config log push was enabled
            // although it's disabled now we still push it
            scheduleS3Push(cmd, m_control->logPushToS3RetryIntervalSec());
        }

        CL_LOG_EXIT;
    }

    void execUploadLogs(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;
        if (Later == m_control->canAttempt(cmd)) {
            CL_LOG_INFO("persisting logs");
            syslog(LOG_INFO, "attempt later, perisist logs");
            persistLogs(cmd);
        } else {
            auto& randomizationTimer = cmd->timer(ctx.io);
            auto interval            = randomIntervalMs(m_control->logPushToS3RandomizationValue() * 1000);

            CL_LOG_INFO("execUploadLog: schedule s3 push retry after {}s", interval);

            randomizationTimer.expires_after(asio::chrono::milliseconds(interval));
            randomizationTimer.async_wait([this, cmd, interval](const asio::error_code& err) mutable {
                if (err) {
                    logError("uploadLogs randomizationTimer", err);
                    return;
                }
                CL_LOG_INFO("execUploadLog: randomizationTimer {}s elapsed", interval);
                uploadLogs(cmd);
            });
        }
        CL_LOG_EXIT;
    }

    void scheduleS3Push(std::shared_ptr<Command>& cmd, int interval)
    {
        CL_LOG_ENTRY;
        CL_LOG_INFO("schedule s3 push retry after {}s", interval);

        auto& timer = cmd->timer(ctx.io);

        timer.expires_after(std::chrono::seconds(interval));

        timer.async_wait([this, cmd, interval](const std::error_code& err) mutable {
            if (err) {
                CL_LOG_ERROR("Timer Err: {}", err.message());
                return;
            }
            CL_LOG_INFO("{}s elapsed", interval);
            uploadBackedupLogs(cmd);
        });
        CL_LOG_EXIT;
    }

    void execPersistLogs(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        if (m_control->isBackupLogsAllowed()) {
            bool res = persistLogs(cmd);

            CL_LOG_INFO("persistLogs success: {}", res);
        }

        ResponseFifoWriter respFifo(ctx, RESPONSE_FIFO_PATH);

        respFifo.write(BACKUP_RESPONSE);

        CL_LOG_EXIT;
    }

    static inline int64_t now()
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    }

    bool isPersisted(std::shared_ptr<Command>& cmd) const
    {
        std::string logPath         = cmd->logFolder();
        std::string persistancePath = ctx.config.persistFolder();

        return logPath.compare(0, persistancePath.size(), persistancePath) == 0;
    }

    // persist logs on
    // 1. S3 push failure
    // 2. BACKUP command from MW (i,e MW crash)
    bool persistLogs(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;

        if (!m_control->persistenceEnabled()) {
            syslog(LOG_INFO, "persist cfg is disabled");

            // re-attempt pushing from ram
            rescheduleUploadLogs(cmd);

            // fail silently as we will continue to attempt pushing from RAM
            return true;
        }

        // check if already persisted
        if (isPersisted(cmd)) {
            CL_LOG_DEBUG("{} is already persisted", cmd->logFolder());
            return true;
        }

        std::string src  = cmd->logFolder();
        std::string dest = ctx.config.persistFolder() + "/" + std::to_string(now()) + "_" + m_deviceId + "_" + cmd->process() + "_" + cmd->reason();
        CL_LOG_INFO("before copyiing src: {} => dest: {}", src, dest);

        if (!FsUtils::copy_recursive(src, dest)) {
            CL_LOG_ERROR("persistLogs failed in copy_recursive");
            return false;
        }

        CL_LOG_INFO("Success copyiing src: {} => dest: {}", src, dest);
        // delete the compressed log files in ram, as its moved to flash
        deleteLogs(cmd);

        // update log folder in command
        cmd->setLogFolder(dest);

        asio::post(ctx.pool, [this]() {
            auto flashDir = ctx.config.persistFolder();

            while (checkDirSizeExceedThreshold(flashDir, ctx.config.flashRootSizeLimit)) {
                fs::path dir = FsUtils::get_directory<TimeAscending>(flashDir);
                CL_LOG_INFO("clean up {} dir, remove {}", flashDir, dir.string());
                FsUtils::remove_all(dir.string());
            }
        });

        CL_LOG_EXIT;
        return true;
    }

    // delete logs after successfull push
    static bool deleteLogs(std::shared_ptr<Command>& cmd)
    {
        CL_LOG_ENTRY;
        return FsUtils::remove_all(cmd->logFolder());
    }

private:
    void logRotationTimerHandler(const std::error_code& err)
    {
        CL_LOG_ENTRY;
        if (err) {
            logError("LogRotation Timer", err);
            return;
        }
        CL_LOG_INFO("rotateLogs timer expired");
        rotateLogs();
        startLogRotationTimer();
        CL_LOG_EXIT;
    }

    void connectionStateHandler(const std::shared_ptr<ConnectionState>& connState)
    {
        if (!connState) {
            // if connState is retrieve failed
            startBootupTimer();
            return;
        }

        m_control->setNetworkConnected(connState->isConnected());
        performNetworkStateChanged();
    }

    static void logError(const std::string& msg, const std::error_code& err)
    {
        if (err != asio::error::operation_aborted) {
            CL_LOG_ERROR("{}: {}", msg, err.message());
            syslog(LOG_ERR, "%s: %s", msg.c_str(), err.message().c_str());
            return;
        }
        CL_LOG_INFO("{}: {}", msg, err.message());
    }

    void bootupTimerHandler(const std::error_code& err)
    {
        CL_LOG_ENTRY;
        if (err) {
            logError("Bootup Timer", err);
            return;
        }

        CL_LOG_INFO("Bootup timer expired");

        m_networkStatusFetcher->fetchConnectionStateAsync(std::bind(&LogController::connectionStateHandler, this, std::placeholders::_1));
        CL_LOG_EXIT;
    }

    inline void startPeriodicTimer()
    {
        CL_LOG_ENTRY;
        CL_LOG_INFO("periodic log push interval {}s", m_control->periodicLogPushIntervalSec());
        m_periodicTimer.expires_after(asio::chrono::seconds(m_control->periodicLogPushIntervalSec()));
        m_periodicTimer.async_wait(std::bind(&LogController::periodicTimerHandler, this, std::placeholders::_1));
        CL_LOG_EXIT;
    }

    inline void stopPeriodicTimer()
    {
        CL_LOG_ENTRY;
        m_periodicTimer.cancel();
        CL_LOG_EXIT;
    }

    void periodicTimerHandler(const std::error_code& err)
    {
        CL_LOG_ENTRY;
        if (err) {
            logError("Periodic Timer", err);
            return;
        }

        CL_LOG_INFO("Periodic timer expired, push = {}", m_control->periodicLogPushEnabled());

        if (m_control->periodicLogPushEnabled()) {
            auto cmd = CommandFactory::createCommand(PeriodicLogPush {});
            asio::post(ctx.pool, [this, cmd]() mutable {
                execCommand(cmd);
            });
            startPeriodicTimer();
        }
        CL_LOG_EXIT;
    }

    void createDirectories() const
    {
        int apiStatus = -1;
        apiStatus |= mkdir((char*)(ctx.config.logRoot).c_str(), (S_IRWXU | S_IRWXG));
        apiStatus |= mkdir((char*)(ctx.config.flashRoot).c_str(), (S_IRWXU | S_IRWXG));
        apiStatus |= mkdir((char*)(ctx.config.persistFolder()).c_str(), (S_IRWXU | S_IRWXG));
        apiStatus |= mkdir((char*)(ctx.config.journalLogsFolder()).c_str(), (S_IRWXU | S_IRWXG));
        apiStatus |= mkdir((char*)(ctx.config.uploadFolder()).c_str(), (S_IRWXU | S_IRWXG));
        apiStatus |= mkdir((char*)(ctx.config.compressedLogsFolder()).c_str(), (S_IRWXU | S_IRWXG));

        if ((apiStatus == -1) && (errno != EEXIST)) {
            CL_LOG_ERROR("cloudlogger directory creation failed Ret: {}, errno:{} not expected\n", apiStatus, errno);
        }
    }

    // Log Start can happen in any of the following use cases,
    // 1. On Bootup if loggingEnabled is true
    // 2. On receiving EMM / Csds signalling loggingEnabled as true
    void startJournal()
    {
        CL_LOG_ENTRY;
        if (!m_journalCtl) {
            m_journalCtl = make_unique<JournalCtl>(m_argv, ctx.config.logRoot, m_control->logRotationWaitMs());
        }

        if (m_journalCtl->start()) {
            CL_LOG_INFO("Sucess starting journal with pid {} @{}", m_journalCtl->pid(), m_journalCtl->filepath());
            startLogRotationTimer();
        }

        CL_LOG_EXIT;
    }

    // Log Stop can happen in any of the following use cases,
    // 1. On receiving EMM / Csds signalling loggingEnabled as true
    // 2. On receiving EMM expiry
    void stopJournal()
    {
        CL_LOG_ENTRY;

        if (!m_journalCtl) {
            // journalctl not running
            CL_LOG_ERROR("journal is not started yet ?");
            return;
        }

        stopLogRotationTimer();

        auto ok = m_journalCtl->stop();

        CL_LOG_INFO("journal stop status: {}, logfile: {}", ok, m_journalCtl->filepath());

        // delete all raw logfiles
        FsUtils::remove_all(ctx.config.journalLogsFolder());

        // need to recreate /tmp/cloudlogger/raw after removing
        mkdir(ctx.config.journalLogsFolder().c_str(), (S_IRWXU | S_IRWXG));

        // delete all compressed logfiles
        FsUtils::remove_all(ctx.config.compressedLogsFolder());

        // need to recreate /tmp/cloudlogger/zip after removing
        mkdir(ctx.config.compressedLogsFolder().c_str(), (S_IRWXU | S_IRWXG));

        CL_LOG_EXIT;
    }

    // Log Rotation can happen in any of the following use cases,
    // 1. Log Rotation timer expired and current Log file size crossed the limit.
    // 2. On receiving cmd triggers like UploadLogs, BackupLogs, EmmSendLog
    void rotateJournal()
    {
        CL_LOG_ENTRY;

        if (!m_journalCtl) {
            // journalctl not running
            CL_LOG_ERROR("journal is not started yet ?");
            return;
        }

        auto filepathOld = m_journalCtl->filepath();
        auto filenameOld = m_journalCtl->filename();

        // rotate logs
        m_journalCtl->rotate();

        // compress the log file
        FsUtils::compressFile(filenameOld, ctx.config.journalLogsFolder(), ctx.config.compressedLogsFolder());

        // delete old raw log file
        FsUtils::remove_all(filepathOld);

        CL_LOG_EXIT;
    }

    void rotateLogs()
    {
        CL_LOG_ENTRY;
        if (!m_journalCtl) {
            // journalctl not running
            return;
        }

        auto rawLogFile = m_journalCtl->filepath();

        uint64_t fileSize = FsUtils::file_size(rawLogFile);

        CL_LOG_INFO("rotateLogs Got the size of file: {} as {}", rawLogFile, fileSize);

        // if log size if within threshold, do nothing
        // else
        // start new journalctl process
        // stop old journalctl process
        // zip logs
        // delete logfile
        // on reaching configured percentage of log limit, need to compress log file
        if (fileSize > static_cast<uint64_t>(ctx.config.logRootSizeLimit * ctx.config.thresholdToCompressLog)) {
            CL_LOG_INFO("crossed log file size threshold, stop current journal log with pid {} @{}", m_journalCtl->pid(), m_journalCtl->filepath());
            rotateJournal();
            CL_LOG_INFO("journal rotated new pid {} @{}", m_journalCtl->pid(), m_journalCtl->filepath());
        }

        /*
        During Log rotation, if the compressed log files directory exceeds the configured limit,
        then the oldest zip file needs to be removed to free up space for new logs file.
        */
        while (checkDirSizeExceedThreshold(ctx.config.logRoot, (ctx.config.logRootSizeLimit * ctx.config.thresholdToCleanupLogs))) {
            CL_LOG_INFO("crossed compressed log file size threshold, remove oldest file");
            FsUtils::remove_oldest_file(ctx.config.logRoot, { ".enc", ".gz" });
        }
        CL_LOG_EXIT;
    }

    static bool checkDirSizeExceedThreshold(const std::string& path, uint64_t threshold)
    {
        CL_LOG_ENTRY;
        uint64_t fileSize = FsUtils::file_size(path, { ".enc", ".gz" });

        CL_LOG_INFO("path: {}, size: {}, threshold {}, {}", path, fileSize, threshold, fileSize > threshold);

        CL_LOG_EXIT;
        return fileSize > threshold;
    }

    // used to handle log upload trigger cmds like Upload Logs on process crash, EMM trigger
    void createLogDirectory(std::shared_ptr<Command>& cmd)
    {
        std::string srcDirectory = ctx.config.compressedLogsFolder();
        CL_LOG_ENTRY;
        // Cancel the log rotation timer, do log rotate and then start the timer again
        stopLogRotationTimer();
        rotateJournal();
        startLogRotationTimer();
        std::string destDirectory = ctx.config.uploadFolder() + "/" + std::to_string(now()) + "_" + m_deviceId + "_" + cmd->process() + "_" + cmd->reason();

        CL_LOG_INFO("execCommand UploadLogs going to rename src {} dest {}", srcDirectory, destDirectory);

        /* Move from "/tmp/cloudlogger/zip" to  "/tmp/cloudlogger/timeStamp_deviceId_DCTAP"
           In s3 all zip files will be inside the folder timeStamp_deviceId_DCTAP
        */
        if (FsUtils::rename(srcDirectory, destDirectory)) {
            cmd->setLogFolder(destDirectory);

            // need to recreate /tmp/cloudlogger/zip after renaming
            mkdir(srcDirectory.c_str(), (S_IRWXU | S_IRWXG));
        }

        for (fs::directory_entry& logFile : fs::directory_iterator(destDirectory)) {
            auto start = std::chrono::steady_clock::now();
            AESEncryptor encryptor;
            auto src = logFile.path().string();
            if (encryptor.encrypt(src, src + ".enc")) {
                FsUtils::remove_all(src);
            }
            auto duration = elapsed<std::chrono::microseconds>(start).count();
            syslog(LOG_INFO, "enc %s took %ldms & %ldμs", src.c_str(), duration / 1000, duration % 1000);
        }

        CL_LOG_EXIT;
    }

    void loggingEnabledChanged(const bool loggingEnabled) override
    {
        CL_LOG_ENTRY;

        if (loggingEnabled && !m_journalCtl) {
            startJournal();
        } else {
            // stop journalctl if running
            stopJournal();
            // delete journalctl
            m_journalCtl.reset();
        }

        CL_LOG_EXIT;
    }

    void quit()
    {
        ctx.io.stop();
    }
};
