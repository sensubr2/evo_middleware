/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "EnableLogging.h"

#ifdef ABR_ENABLE_LOGGING

#include "AbrLoggingManager.h"
#include "SessionLogGuard.h"

namespace abr {
    void AbrLoggingManager::setLoggingFunc(ABR_LOGGER_EX logger) {
        porting::mutex::scoped_lock lock(logMutex);
        loggingFunc = logger;
    }
    ABR_LOGGER_EX AbrLoggingManager::getLoggingFunc() {
        porting::mutex::scoped_lock lock(logMutex);
        return loggingFunc;
    }

    ThreadInfo AbrLoggingManager::setSessionForCurrentThread(ABR_SESSION session) {
        const ThreadInfo info = getInfoForCurrentThread();
        setInfoForCurrentThread(ThreadInfo(session, info.name));
        return info;
    }

    ThreadInfo AbrLoggingManager::setSessionAndNameForCurrentThread(ABR_SESSION session, const porting::string& name) {
        const ThreadInfo info = getInfoForCurrentThread();
        setInfoForCurrentThread(ThreadInfo(session, name));
        return info;
    }

    void AbrLoggingManager::resetInfoForCurrentThread(const ThreadInfo& info) {
        setInfoForCurrentThread(info);
    }

    void AbrLoggingManager::log(const char *file, const int line, const int logLevel, const char *logEntry) {
        const ThreadInfo info = getInfoForCurrentThread();
        logEx(info.session, info.name.c_str(), file, line, logLevel, logEntry);
    }
    void AbrLoggingManager::logEx(ABR_SESSION session, const char *threadName, const char *file, const int line, const int logLevel, const char *logEntry) {
        ABR_LOGGER_EX logger = getLoggingFunc();
        if (logger != NULL) {
            (logger)(session, threadName, file, line, logLevel, logEntry);
        }
    }

    AbrLoggingManager::AbrLoggingManager() : loggingFunc(NULL) {}


#if defined(ABR_THREAD_LOCAL_SUPPORTED) && defined(__GNUC__)
    __thread AbrLoggingManager::ThreadInfoTLS  AbrLoggingManager::threadInfo;
#elif defined(ABR_THREAD_LOCAL_SUPPORTED) && defined(_MSC_VER)
    __declspec(thread) AbrLoggingManager::ThreadInfoTLS  AbrLoggingManager::threadInfo;
#else
#endif

    ThreadInfo AbrLoggingManager::getInfoForCurrentThread() {
        ThreadInfo info;
#if defined(ABR_THREAD_LOCAL_SUPPORTED)
        info.session = threadInfo.session;
        info.name.assign(threadInfo.name);
#else
        porting::mutex::scoped_lock lock(threadMutex);
        ThreadToSessionMap::iterator it = threadMap.find(abr::porting::this_thread::get_id());
        if (it != threadMap.end()) {
            info = it->second;
        }
#endif
        return info;
    }
    void AbrLoggingManager::setInfoForCurrentThread(const ThreadInfo& info) {
#if defined(ABR_THREAD_LOCAL_SUPPORTED)
        threadInfo.session = info.session;
        if (info.name.size() < ThreadNameLengthTLS) {
            strncpy(threadInfo.name, info.name.c_str(), info.name.size());
        } else {
            strncpy(threadInfo.name, info.name.c_str(), ThreadNameLengthTLS-1);
            threadInfo.name[ThreadNameLengthTLS-1] = '\0';
        }
#else
        porting::mutex::scoped_lock lock(threadMutex);
        const porting::thread::id thisThread = abr::porting::this_thread::get_id();
        if (info.session == LoggerSessionDead) {
            // magic marker that this is after destroy session
            if (threadMap.count(thisThread) > 1) {
                ThreadToSessionMap::iterator it = threadMap.find(abr::porting::this_thread::get_id());
                ThreadInfo errorInfo;
                if (it != threadMap.end()) {
                    errorInfo = it->second;
                }
                logEx(errorInfo.session, errorInfo.name.c_str(), __FILE__, __LINE__, ABR_LOG_ERROR, "Session is dead but multiple threads active");
            }
            threadMap.erase(thisThread);
        } else if (info.session == LoggerInvalidSession && info.name.empty()) {
            threadMap.erase(thisThread);
        }  else {
            threadMap[thisThread] = info;
        }
#endif
    }
} // namespace
#endif
