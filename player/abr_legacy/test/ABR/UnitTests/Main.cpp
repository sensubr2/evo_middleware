/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "ABR.h"
#include "AbrCommon.h"
#include "BufferReceiverCallbackHandler.h"

#include "gtest/gtest.h"

#include <iostream>
#include <typeinfo>

#include "GtestHelper.h"

#ifdef WIN32
#include <Windows.h>
#endif

namespace abr {
namespace test {
bool isDebugging() {
    return
#ifdef WIN32
        IsDebuggerPresent() == TRUE;
#else
        false;
#endif
}
}
}

/// Tries to suppress popup dialogs on asserts and other error conditions
void disableWindowsErrorDialogs() {
#ifdef WIN32
    if(getenv("SOAK_TEST") != NULL) {
        printf("SOAK_TEST: Disabling crash dialog boxes\n");
        // Force Access Violations and other Crashes to exit silently
        // See http://msdn.microsoft.com/en-us/library/windows/desktop/ms680621%28v=vs.85%29.aspx
        SetErrorMode(SetErrorMode(0) | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);

        // Supress dialogs from runtime checks, output goes to debugger and stderr
        // See http://msdn.microsoft.com/en-us/library/1y71x448.aspx
        
        // Send Warnings, messages, and information that does not need immediate attention to stderr instead of a dialog box.
        _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
        _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
        // Send Errors, unrecoverable problems, and issues that require immediate attention to stderr instead of a dialog box.
        _CrtSetReportMode( _CRT_ERROR, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG );
        _CrtSetReportFile( _CRT_ERROR, _CRTDBG_FILE_STDERR );
        // Assertion failures to stderr instead of a dialog box.
        _CrtSetReportMode( _CRT_ASSERT, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG );
        _CrtSetReportFile( _CRT_ASSERT, _CRTDBG_FILE_STDERR );
    }
#endif
}

#ifdef ABR_NO_STL
namespace abr {
namespace porting {
    // Teach GTest to print our abr::porting::string types
    void PrintTo(const string& value, ::std::ostream* os) {
        *os << value.c_str();
    }
}
}
#endif

static abr::porting::mutex mutex;

void stdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(mutex);

    static unsigned long startTime = abr::porting::getMillisecondCounter();
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    std::cout << "[" << (abr::porting::getMillisecondCounter() - startTime) << "] " << file << ":" << line << " " << logLevelLabels[logLevel] << ":" << logEntry;

}


int main(int argc, char **argv) {
    disableWindowsErrorDialogs();
    AbrSetLogger(stdOutLogger);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

