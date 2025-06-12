/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "CustomTestLogger.h"
#include <iostream>

extern void stdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry);

static abr::porting::mutex loggingMutex;
abr::CustomLogger *activeLoggerObject = NULL;

void customLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(loggingMutex);

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    if(activeLoggerObject != NULL) {
        activeLoggerObject->log(file, line, level, priority, logEntry);
    }
}

void setLoggingObject(abr::CustomLogger *obj) {
    abr::porting::mutex::scoped_lock lock(loggingMutex);
    activeLoggerObject = obj;
    if(activeLoggerObject != NULL) {
        lock.unlock();
        ::AbrSetLogger(customLogger);
        LOG_MILESTONE("Set new custom logger: " + abr::porting::lexical_cast<abr::porting::string>(obj));
    } else {
        ::AbrSetLogger(stdOutLogger);
        LOG_MILESTONE("Restored default logger");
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

void abr::CustomLogger::log(const char *file, const int line, const int logLevel, const int priority, const char *logEntry) {
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    std::cout << "[" << m_timer.elapsed() << "]* " << file << ":" << line << " " << logLevelLabels[logLevel] << (ABR_LOG_PRIORITY_PRODUCTION == priority ? "-PROD" : "")  << ":" << logEntry;
}
