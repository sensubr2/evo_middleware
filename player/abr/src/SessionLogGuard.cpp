/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "SessionLogGuard.h"
#include "AbrLoggingManager.h"

extern ABR_LOGGER abrLogger;

namespace abr {
    const ABR_SESSION LoggerInvalidSession = NULL;
    const ABR_SESSION LoggerSessionDead = reinterpret_cast<ABR_SESSION>(1);

#ifdef ABR_ENABLE_LOGGING
    /// Single global logging manager
    static AbrLoggingManager globalLoggingManager;
#endif

    /// Main logging function - used by logging macros
    void logFunc(const char *file, const int line, const int logLevel, const char *logEntry);

    ThreadInfo::ThreadInfo() : session(LoggerInvalidSession), name() {
    }
    ThreadInfo::ThreadInfo(ABR_SESSION s, const porting::string& threadName) : session(s), name(threadName) {
    }

    void logFunc(const char *file, const int line, const int logLevel, const char *logEntry) {
#ifdef ABR_ENABLE_LOGGING
        globalLoggingManager.log(file, line, logLevel, logEntry);
#endif
    }

    void setupLoggingManager(ABR_LOGGER_EX logger) {
#ifdef ABR_ENABLE_LOGGING
        globalLoggingManager.setLoggingFunc(logger);
#endif
        if (logger != NULL) {
            // link logging macros to the new logging function
            abrLogger = &logFunc;
        } else {
            // clearing existing logging
            abrLogger = NULL;
        }
    }

#ifdef ABR_ENABLE_LOGGING
    SessionLogGuard::SessionLogGuard(ABR_SESSION session)
        : enabled(globalLoggingManager.getLoggingFunc() != NULL)
        , savedInfo(enabled ? globalLoggingManager.setSessionForCurrentThread(session) : ThreadInfo())
    {
    }
#else
    SessionLogGuard::SessionLogGuard(ABR_SESSION session)
        : enabled(false)
        , savedInfo(ThreadInfo())
    {
    }
#endif

#ifdef ABR_ENABLE_LOGGING
    SessionLogGuard::SessionLogGuard(ABR_SESSION session, const porting::string& name)
        : enabled(globalLoggingManager.getLoggingFunc() != NULL)
        , savedInfo(enabled ? globalLoggingManager.setSessionAndNameForCurrentThread(session, name) : ThreadInfo())
    {
    }
#else
    SessionLogGuard::SessionLogGuard(ABR_SESSION session, const porting::string& name)
        : enabled(false)
        , savedInfo(ThreadInfo())
    {
    }
#endif

    SessionLogGuard::~SessionLogGuard() {
#ifdef ABR_ENABLE_LOGGING
        if (enabled) {
            globalLoggingManager.resetInfoForCurrentThread(savedInfo);
        }
#endif
    }

    void SessionLogGuard::setNewSession(ABR_SESSION session) {
#ifdef ABR_ENABLE_LOGGING
        if (enabled) {
            globalLoggingManager.setSessionForCurrentThread(session);
        }
#endif
    }

} // namespace
