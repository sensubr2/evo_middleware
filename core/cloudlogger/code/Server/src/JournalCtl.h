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
#include <csignal>
#include <fcntl.h>
#include <iostream>
#include <pthread.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include <boost/filesystem.hpp>

#include "logger.h"

#define INVALID_FD  (-1)
#define INVALID_PID (-1)

/**
 * @class JournalCtl
 * @brief Manages the lifecycle of the journalctl process.
 */
class JournalCtl {
    char** args; // ownership of args is will
    const std::string m_logdir;
    const std::string m_zipdir;

    int m_sleepms;
    pid_t m_journalPid;

    std::string m_logfile;

public:
    JournalCtl(char** args, const std::string& logroot, int sleepms)
        : args(args)
        , m_logdir(logroot + "/raw")
        , m_zipdir(logroot + "/zip")
        , m_sleepms(sleepms)
        , m_journalPid(-1)
    {
        CL_LOG_ENTRY;
        CL_LOG_ENTRY;
    }

    ~JournalCtl()
    {
        CL_LOG_ENTRY;
        if (is_running()) {
            stop();
        }
        CL_LOG_EXIT;
    }

    /**
     * @brief Starts the journal.
     * @return true if started successfully, false otherwise.
     */
    bool start()
    {
        auto logfile = this->logfile();
        CL_LOG_ENTRY;

        if (is_running()) {
            CL_LOG_CRITICAL("journal is already running pid:{} @ {}", m_journalPid, m_logfile);
            return false;
        }

        m_journalPid = startJournal(args, logfile);

        if (!is_running()) {
            return false;
        }

        m_logfile = logfile;

        CL_LOG_EXIT;
        return true;
    }

    /**
     * @brief Stops the journal.
     * @return true if stopped successfully, false otherwise.
     */
    bool stop()
    {
        if (stopJournal(m_journalPid)) {
            m_journalPid = -1;
            return true;
        }
        return false;
    }

    /**
     * @brief Rotates the journal by stopping and starting it again.
     * @return true if rotation is successful, false otherwise.
     */
    bool rotate()
    {
        bool ok        = false;
        auto logfile   = this->logfile();
        pid_t temp_pid = startJournal(args, logfile);

        if (temp_pid != INVALID_PID) {
            std::this_thread::sleep_for(std::chrono::milliseconds(m_sleepms));

            ok = stopJournal(m_journalPid);

            if (!ok) {
                CL_LOG_CRITICAL("failed to stop journal {} @ {}", m_journalPid, m_logfile);
            }

            m_journalPid = temp_pid;
            m_logfile    = logfile;
        }

        return ok;
    }

    /**
     * @brief Checks if the journal is running.
     * @return true if running, false otherwise.
     */
    inline bool is_running() const
    {
        return m_journalPid != INVALID_PID;
    }

    /**
     * @brief Gets the filepath of the current log file.
     * @return The filepath of the log file (directory + filename).
     */
    inline std::string filepath() const
    {
        return m_logfile;
    }

    /**
     * @brief Gets the filename of the current log file.
     * @return The filename of the log file.
     */
    inline std::string filename() const
    {
        return boost::filesystem::path(m_logfile).filename().string();
    }

    /**
     * @brief Gets the process ID of the journal.
     * @return The process ID of the journal.
     */
    inline pid_t pid() const
    {
        return m_journalPid;
    }

private:
    /**
     * @brief Generates a unique logfile name based on current timestamp.
     * @return The generated logfile name.
     */
    std::string logfile()
    {
        int64_t epochSec    = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        std::string logfile = m_logdir + "/log_" + std::to_string(epochSec) + ".txt";
        return logfile;
    }

    /**
     * @brief Starts logging STDOUT and STDERR to a file.
     * @param filepath The path of the file to log to.
     * @return True if logging started successfully, False otherwise.
     */
    static bool startLoggingToFile(const std::string& filepath)
    {
        int fd = -1;
        CL_LOG_ENTRY;

        fd = open(filepath.c_str(), (O_RDWR | O_CREAT), (S_IRWXU | S_IRWXG));

        if (fd == -1) {
            perror("open");
            return false;
        }

        // redirect STDOUT & STDERR to newly created file
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);

        close(fd);

        CL_LOG_EXIT;
        return (fd != INVALID_FD);
    }

    /**
     * @brief Starts the journalctl process.
     * @param args Command line arguments for journalctl.
     * @param filepath The path of the log file.
     * @return The process ID of the journalctl process.
     */
    static pid_t startJournal(char** args, const std::string& filepath)
    {
        CL_LOG_ENTRY;
        pid_t cpid = fork();

        if (cpid == 0) {
            // child process
            bool ok = startLoggingToFile(filepath);

            if (!ok) {
                CL_LOG_CRITICAL("failed open logfile @{}", filepath);
            }

            execve("/bin/journalctl", const_cast<char* const*>(args), NULL);
        }
        CL_LOG_EXIT;
        return cpid;
    }

    /**
     * @brief Stops the journalctl process.
     * @param cpid The process ID of the journalctl process.
     * @return True if stopped successfully, false otherwise.
     */
    static bool stopJournal(pid_t cpid)
    {
        int status = 0;
        CL_LOG_ENTRY;

        fflush(stdout);
        fflush(stderr);

        kill(cpid, SIGTERM);
        bool ok = waitpid(cpid, &status, 0) == cpid;

        CL_LOG_INFO("stopJournal status {}", ok);

        CL_LOG_EXIT;
        return ok;
    }
};
