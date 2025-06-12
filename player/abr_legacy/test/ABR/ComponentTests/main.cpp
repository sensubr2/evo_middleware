/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Systems Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include "ABR.h"
//#include "AbrCommon.h"
#include "SystemCounter.h"

#include "gtest/gtest.h"

#include <iostream>
#include <typeinfo>

#ifdef WIN32
#include <Windows.h>
#endif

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

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

