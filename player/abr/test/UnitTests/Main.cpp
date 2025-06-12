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

#include "WatchdogThread.h"

#include "GtestHelper.h"
#include "gmock/gmock.h"

#include <iostream>
#include <fstream>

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

namespace abr {
    // Teach GTest to print our abr::Uri types

    void PrintTo(const Uri& value, ::std::ostream* os) {
        *os << static_cast<const porting::string&>(value).c_str();
    }
    void PrintTo(const UriPair& value, ::std::ostream* os) {
        *os << "AbsUri=" << static_cast<const porting::string&>(value.absoluteUri).c_str()
            << ",RelUri=" << static_cast<const porting::string&>(value.relativeUri).c_str();
    }
    void PrintTo(const ByteRange& value, ::std::ostream* os) {
        *os << value.toString().c_str();
    }
    void PrintTo(const ByteRangeUri& value, ::std::ostream* os) {
        PrintTo(value.getUri(), os);
        if(value.hasByteRange()) {
            *os << ",Range=" << value.getByteRange().toString().c_str();
        }
    }

    namespace test {

        porting::vector<char> loadDocumentFromFile(const porting::string& file_path) {
            porting::vector<char> doc;
            std::ifstream file;
            file.open(file_path.c_str(), std::ios::in | std::ios::binary);

            EXPECT_FALSE(file.fail()) << "Failed to open " << file_path.c_str();
            if (!file.fail()) {
                LOG_LOW("Loaded test file: " + file_path);
                file.seekg(0, std::ios::end);
                std::streampos length(file.tellg());
                if (length) {
                    file.seekg(0, std::ios::beg);
                    doc.resize(static_cast<std::size_t>(length));
                    file.read(&doc.front(), static_cast<std::size_t>(length));
                }
            }
            // vector is not nul-terminated, matching http transfer behaviour
            return doc;
        }
    }
}

static abr::porting::mutex mutex;

void stdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(mutex);

    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    static unsigned long startTime = abr::porting::getMillisecondCounter();
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    std::cout << "[" << (abr::porting::getMillisecondCounter() - startTime) << "] " << file << ":" << line << " " << logLevelLabels[level] << (ABR_LOG_PRIORITY_PRODUCTION == priority ? "-PROD" : "")  << ":" << logEntry;

}

static const unsigned long second_in_milliseconds = 1000;
static const unsigned long minute_in_milliseconds = 60 * second_in_milliseconds;

void triggerSegfault() {
    {
        // try to ensure all logs are written before we exit - if we are stuck while writing to cout this doesn't help
        abr::porting::mutex::scoped_lock lock(mutex);
        std::cout << "\n\n** Aborting test due to timeout **\n" << std::flush;
    }
    // Watchdog has expired, crash so we can look at stack traces
    int* killProcess = NULL;
    *killProcess = 1;
    abort();
}

int main(int argc, char **argv) {
    disableWindowsErrorDialogs();

    if(abr::test::isDebugging()) {
        // automatically set --gtest_catch_exceptions=0 when a debugger is attached at startup
        ::testing::GTEST_FLAG(catch_exceptions) = 0;
    }

    AbrSetLogger(stdOutLogger);
    ::testing::InitGoogleMock(&argc, argv);


    /**
     * cap unit test run time at 30 minutes, crash if we exceed that limit
     * This should be long enough to always complete the unit tests unless deadlocks occur
     * Should be short enough that it triggers a crash dump before CI or Testotron abort a test run
     */
    unsigned long watchdogTimelimit = 30 * minute_in_milliseconds;
    bool showHelp = false;
    const char timelimitOption[] = "--timelimit="; // option to set timelimit for test in seconds
    // after InitGoogleTest we have any extra parameters, check for interesting ones
    for(int i = 1; i < argc; ++i) {
        abr::porting::string arg_string(argv[i]);
        if(strstr(argv[i], timelimitOption) == argv[i]) {
            long timelimit = 0;
            sscanf(argv[i] + strlen(timelimitOption), "%ld", &timelimit);
            if(timelimit > 0) {
                std::cout << "Setting test timelimit to " << timelimit << " seconds\n";
                watchdogTimelimit = timelimit * second_in_milliseconds;
            } else {
                std::cout << "Disabling test timelimit\n";
                watchdogTimelimit = 0;
            }
        }
        // check for same help flags as google test
        if(arg_string == "--help" || arg_string == "-h" || arg_string == "-?" || arg_string == "/?") {
            showHelp = true;
        }
    }

    if(showHelp) {
        std::cout << "\nAbr extensions:\n";
        std::cout << "  " << timelimitOption << "N" << "\n      Abort/Crash process after N seconds\n      Used to ensure we get a stack trace if a test gets stuck\n";
    }

    abr::WatchdogThread watchdog(watchdogTimelimit, triggerSegfault);
    return RUN_ALL_TESTS();
}

