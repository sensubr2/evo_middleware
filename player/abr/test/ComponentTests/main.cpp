/*
 * Copyright (c) Synamedia. All rights reserved
 */

#include "ABR.h"

#include "gtest/gtest.h"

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

int main(int argc, char **argv) {
    disableWindowsErrorDialogs();

    if(abr::test::isDebugging()) {
        // automatically set --gtest_catch_exceptions=0 when a debugger is attached at startup
        ::testing::GTEST_FLAG(catch_exceptions) = 0;
    }

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

