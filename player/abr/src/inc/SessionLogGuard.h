/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef SESSIONLOGGUARD_H
#define SESSIONLOGGUARD_H

#include "AbrCommon.h"

namespace abr {
    /// Marker for no session - same as NULL
    extern const ABR_SESSION LoggerInvalidSession;
    /// Marker for destroyed session - indicates this session is dead
    extern const ABR_SESSION LoggerSessionDead;

    /**
     * Sets external logging function to be used
     * Internal LOG_* calls will get routed to the AbrLoggingManager interface
     * and session and thread info will be added to the message
     * @param logger Logging function
     */
    void setupLoggingManager(ABR_LOGGER_EX logger);

    /**
     * Structure to track per-thread information like
     * active session and thread name
     */
    struct ThreadInfo {
        ABR_SESSION session;
        porting::string name;

        ThreadInfo();
        ThreadInfo(ABR_SESSION s, const porting::string& threadName);
    };
    /**
     * Scoped setter for per-thread info
     * main interface to AbrLoggingManager
     * Possible to nest calls
     */
    struct SessionLogGuard : porting::noncopyable, NotAllocatable {
        /**
         * Sets the session to be logged in any logging calls while
         * this object is within scope
         * @param session Active ABR session
         */
        SessionLogGuard(ABR_SESSION session);
        /**
         * Sets the session and thread  name to be logged in any 
         * logging calls while this object is within scope
         * @param session Active ABR session
         * @param name Descriptive but short name for the current thread
         */
        SessionLogGuard(ABR_SESSION session, const porting::string& name);
        /**
         * Destructor - restores previous saved per-thread info
         */
        ~SessionLogGuard();
        /**
         * Sometimes the session changes while this object is active
         * Session creation - as soon as the session handle is known we want to log with it
         * Session destruction - after the session is destroyed the info can be reset
         * @param session Changed session
         */
        void setNewSession(ABR_SESSION session);
    private:
        /// flag to avoid setting any settings if the extended logger is not configured
        const bool enabled;
        /// Info to restore when this object is destroyed
        const ThreadInfo savedInfo;
    };
} // namespace abr

#endif // SESSIONLOGGUARD_H
