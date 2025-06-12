/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "EnableLogging.h"

#ifdef ABR_ENABLE_LOGGING

#ifndef ABRLOGGINGMANAGER_H
#define ABRLOGGINGMANAGER_H

#include "AbrCommon.h"
#include "SessionLogGuard.h"

namespace abr {
    /**
     * Main structure for managing per-thread state and inserting session and thread names into logging
     * Optional (experimental) use of thread-local storage with ABR_THREAD_LOCAL_SUPPORTED
     */
    struct AbrLoggingManager : porting::noncopyable, NotAllocatable
    {
        /**
         * Constructor
         */
        AbrLoggingManager();
        /**
         * Destructor
         */
        ~AbrLoggingManager() {}

        /**
         * Initialises which function is called when logging
         * @param logger Logger to use
         */
        void setLoggingFunc(ABR_LOGGER_EX logger);
        /**
         * Returns the configured logger
         * @returns Logger to use or NULL if no logger set
         */
        ABR_LOGGER_EX getLoggingFunc();

        /**
         * Main logging function - used by logging macros
         * @param file The file raising the log message.
         * @param line The line number the log message was raised on.
         * @param logLevel The log level (one of the ABR_LOG_* log level macros).
         * @param logEntry Log text.
         */
        void log(const char *file, const int line, const int logLevel, const char *logEntry);

        /**
         * Sets the active ABR session for the current thread
         * @returns the previously set thread information
         * @param session New session
         */
        ThreadInfo setSessionForCurrentThread(ABR_SESSION session);
        /**
         * Sets the active ABR session and thread name for the current thread
         * @returns the previously set thread information
         * @param session New session
         * @param name New thread name
         */
        ThreadInfo setSessionAndNameForCurrentThread(ABR_SESSION session, const porting::string& name);
        /**
         * Sets the active ABR session and thread name for the current thread
         * @param info New info
         */
        void resetInfoForCurrentThread(const ThreadInfo& info);
    private:
        porting::mutex logMutex;
        ABR_LOGGER_EX loggingFunc;

        /**
         * Real logging function - calls external logging functions
         * @param session Active ABR session
         * @param threadName Descriptive name for the current thread
         * @param file The file raising the log message.
         * @param line The line number the log message was raised on.
         * @param logLevel The log level (one of the ABR_LOG_* log level macros).
         * @param logEntry Log text.
         */
        void logEx(ABR_SESSION session, const char *threadName, const char *file, const int line, const int logLevel, const char *logEntry);

        /**
         * Helper that gets the right info for this thread
         * Supports TLS
         * @returns thread info
         */
        ThreadInfo getInfoForCurrentThread();
        /**
         * Helper that sets the info for this thread
         * Supports TLS
         * @param info thread info
         */
        void setInfoForCurrentThread(const ThreadInfo& info);

#ifdef ABR_THREAD_LOCAL_SUPPORTED
        static const int ThreadNameLengthTLS = 16;
        struct ThreadInfoTLS {
            ABR_SESSION session;
            char name[ThreadNameLengthTLS];
        };
#if defined(__GNUC__)
        static __thread ThreadInfoTLS threadInfo;
#elif defined(_MSC_VER)
        static __declspec(thread) ThreadInfoTLS threadInfo;
#else
#error "Unsupported THREAD-LOCAL mode"
#endif
#else // no ABR_THREAD_LOCAL_SUPPORTED
        // Uses mutex and map instead of thread-local storage
        // needs one entry for each long-running thread
        // API calls will insert an entry and remove it at the end of the API call
        porting::mutex threadMutex;
        typedef porting::map<porting::thread::id, ThreadInfo> ThreadToSessionMap;
        ThreadToSessionMap threadMap;
#endif
    };
} // namespace abr

#endif // ABRLOGGINGMANAGER_H

#endif
