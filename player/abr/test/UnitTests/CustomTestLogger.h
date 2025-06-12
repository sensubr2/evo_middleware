/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef CUSTOMTESTLOGGER_H
#define CUSTOMTESTLOGGER_H

#include "AbrCommon.h"
#include "SystemCounter.h"

namespace abr {

    /**
     * Class that replaces the default log output with a different function that uses the given SystemCounter to determine the elapsed time
     */
    class CustomLogger
    {
        const abr::ElapsedSystemTimer m_timer;
    public:
        CustomLogger(abr::BaseSystemCounter& counter);
        ~CustomLogger();

        void log(const char *filename, const int line, const int logLevel, const int priority, const char *logEntry);
        void log(ABR_SESSION s, const char *thread, const char *filename, const int line, const int logLevel, const int priority, const char *logEntry);
    };

} // namespace abr

#endif // CUSTOMTESTLOGGER_H
