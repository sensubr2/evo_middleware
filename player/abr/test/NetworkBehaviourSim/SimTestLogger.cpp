/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "CustomTestLogger.h"
#include <iostream>
#include <fstream>

#include "SimOptions.h"

extern abr::porting::mutex& getLoggingMutex();

abr::CustomLogger *activeLoggerObject = NULL;

void customLoggerEx(ABR_SESSION s, const char *thread, const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(getLoggingMutex());

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    if (activeLoggerObject != NULL) {
        activeLoggerObject->log(s, thread, file, line, level, priority, logEntry);
    }
}

void setLoggingObject(abr::CustomLogger *obj) {
    abr::porting::mutex::scoped_lock lock(getLoggingMutex());
    activeLoggerObject = obj;
    if(activeLoggerObject != NULL) {
        lock.unlock();
        ::AbrSetLoggerEx(customLoggerEx, -1);
    } else {
        ::AbrSetLoggerEx(NULL, -1);
    }
}

abr::CustomLogger::CustomLogger(abr::BaseSystemCounter& counter)
    : m_timer(counter)
{
    setLoggingObject(this);
}
abr::CustomLogger::~CustomLogger() {
    setLoggingObject(NULL);
}

void abr::CustomLogger::log(const char *filename, const int line, const int logLevel, const int priority, const char *logEntry) {
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    ConfigOptions::get().getLogger() << "[" << m_timer.elapsed() << "]* []  {0} " << filename << ":" << line << " " << logLevelLabels[logLevel] << (ABR_LOG_PRIORITY_PRODUCTION == priority ? "-PROD" : "")  << ":" << logEntry;
}

void abr::CustomLogger::log(ABR_SESSION s, const char *thread, const char *filename, const int line, const int logLevel, const int priority, const char *logEntry) {
    static abr::porting::vector<const char*> logLevelLabels =
        abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    ConfigOptions::get().getLogger() << "[" << m_timer.elapsed() << "]* [" << s << "] {";
    if (thread != NULL && thread[0] != '\0') {
        ConfigOptions::get().getLogger() << thread << ":0";
    } else {
        ConfigOptions::get().getLogger() << "0";
    }
    ConfigOptions::get().getLogger() << "} " << filename << ":" << line << " " << logLevelLabels[logLevel] << (ABR_LOG_PRIORITY_PRODUCTION == priority ? "-PROD" : "")  << ":" << logEntry;
}

void BufferUnderflow(ABR_STATUS /*status*/) {
    std::stringstream ss;
    static int counter = 0;
    ss << "Buffer Underflow: " << ++counter << "\n";
    customLoggerEx(NULL, "", __FILE__, __LINE__, ABR_LOG_MILESTONE, ss.str().c_str());
    {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        std::cout << ss.str();
    }
}

void StartOfAssetDownload(ABR_ASSET_INFO assetInfo) {
    std::stringstream ss;
    ss << "Start of Asset download: " << assetInfo._assetType << ", " << assetInfo._assetDurationMs << "ms, " << assetInfo._trickModeAvailable << "\n";
    customLoggerEx(NULL, "", __FILE__, __LINE__, ABR_LOG_MILESTONE, ss.str().c_str());
    {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        std::cout << ss.str();
    }
}

void EndOfAssetDownload() {
    customLoggerEx(NULL, "", __FILE__, __LINE__, ABR_LOG_MILESTONE, "End of Asset download\n");
    {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        std::cout << "End of Asset download\n";
    }
}

void ReviewBufferExpiry(DurationMs duration) {
    std::stringstream ss;
    if (duration > 0) {
        ss << "Review Buffer expiring in: " << duration << "ms" << "\n";
    } else {
        ss << "Review Buffer expired" << "\n";
    }
    customLoggerEx(NULL, "", __FILE__, __LINE__, ABR_LOG_MILESTONE, ss.str().c_str());
    {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        std::cout << ss.str();
    }
}

// get access to test clock for logging elapsed time during the simulation
namespace testing {
    namespace internal {
        extern TimeInMillis GetTimeInMillis();
    }
}

void consoleClockTick(AbsoluteTimeValue now) {
    if((now > 0) && ((now % 60000) == 0)) {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        AbsoluteTimeValue milliseconds = now;
        int hours = static_cast<int>(milliseconds / (1000 * 60 * 60));
        milliseconds = milliseconds - (hours * 60 * 60 * 1000);
        int minutes = static_cast<int>(milliseconds / (1000 * 60));
        milliseconds = milliseconds - (minutes * 60 * 1000);
        int seconds = static_cast<int>(milliseconds / (1000));
        milliseconds = milliseconds - (seconds * 1000);
        
        char timestamp[30];
        sprintf(timestamp, "%02d:%02d:%02d", hours, minutes, seconds);

        std::cout << "Clock reached: " << timestamp << " elapsed: " << (::testing::internal::GetTimeInMillis() - ::testing::UnitTest::GetInstance()->start_timestamp()) << "ms" << "\n";

    }
}
