/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "GtestHelper.h"
#include "gmock/gmock.h"

#include "ABR.h"
#include "AbrCommon.h"

#include "SimOptions.h"

#include <fstream>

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
}

static bool IsLoggingAvailable() {
#ifdef ABR_ENABLE_LOGGING
    return true;
#else
    return false;
#endif
}

static abr::porting::mutex mutex;

abr::porting::mutex& getLoggingMutex() {
    return mutex;
}

// Customise Test output
class SimPrinter : public ::testing::EmptyTestEventListener {
    // Called before a test starts.
    virtual void OnTestStart(const ::testing::TestInfo& test_info) {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        std::cout << "[--------] "
            << "Sim " <<  test_info.test_case_name() << "." << test_info.name() << " starting.\n";
    }

    // Called after a failed assertion or a SUCCEED() invocation.
    virtual void OnTestPartResult(const ::testing::TestPartResult& test_part_result) {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        if(test_part_result.file_name() != NULL) {
            std::cout << (test_part_result.failed() ? "*** Failure" : "Success") << " in " << test_part_result.file_name() << ":" << test_part_result.line_number() << "\n"
                << test_part_result.summary() << "\n";
        } else {
            std::cout << (test_part_result.failed() ? "*** Failure" : "Success") << " in Unknown Location\n"
                << test_part_result.summary() << "\n";
        }
    }

    // Called after a test ends.
    virtual void OnTestEnd(const ::testing::TestInfo& test_info) {
        abr::porting::mutex::scoped_lock lock(getLoggingMutex());
        std::cout << "[--------] " << "Sim " <<  test_info.test_case_name() << "." << test_info.name() << " ending. (" << test_info.result()->elapsed_time() << "ms)\n";
    }
};

/**
 * Simulator for ABR-Client Async interface
 * Tests everything from ContentDirector to delivery of chunks to output thread
 * Simulates network interface, paced delivery, clock
 * Tests run much faster than real-time
 *
 * Input is: "Ini-file" "Output-file"
 * Ini-file describes initial configuration and changes to network bandwidth and external commands during the simulation
 * Results are logged in Output-file, using same log format as Tester so that log analysis can be performed
 */
int main(int argc, char **argv) {
    if (!IsLoggingAvailable()) {
        const char message[] = "!!! Logging compiled out, simulator will not give useful results !!!\n";
        std::cout << message;
        std::cerr << message;
    } 
    
    std::string filename = "Sim.ini";
    if(argc < 2) {
        std::cout << "Using default ini file " << filename << "\n";
    } else {
        filename = argv[1];
        std::cout << "Using configured ini file " << filename << "\n";
    }
    
    std::string logFilename = "sim.log";
    if(argc >= 3) {
        logFilename = argv[2];
    }
    int numClients = 1;
    if (argc >= 4) {
        std::string clients = argv[3];
        numClients = abr::porting::lexical_cast<int>(clients);
    }

    ConfigOptions::get().setLogFilename(logFilename);
    ConfigOptions::get().setNumberOfClients(numClients);
    
    if (numClients < 1 || numClients > 100) {
        std::cerr << "Can't use '" << argv[3] << "' clients\n";
        return 1;
    } else if(ConfigOptions::get().parseIniFile(filename)) {
        int noArgs = 0;
        char *nullArgs = NULL;
        
        if(ConfigOptions::get().logToFile())  {
            std::cout << "Using log file " << ConfigOptions::get().logFile() << "\n";
            // blank out log file
            std::ofstream file(ConfigOptions::get().logFile().c_str());
        }
        std::cout << "Using " << numClients << " clients\n";

        ConfigOptions::get().reportOptions(std::cout);

        if (numClients > 1) {
            // Only one test type for multi-session simulation
            ::testing::GTEST_FLAG(filter) = "*Test";
        } else {
            // Ignore tests that will not do anything due to the configuration
            switch(ConfigOptions::get().option().testType.value())
            {
            case ABR_ASSET_TYPE_LIVE:
                ::testing::GTEST_FLAG(filter) = "*Live";
                break;
            case ABR_ASSET_TYPE_VOD:
                ::testing::GTEST_FLAG(filter) = "*VOD";
                break;
            case ABR_ASSET_TYPE_GROWING_VOD:
                ::testing::GTEST_FLAG(filter) = "*Event";
                break;
            default:
                break;
            };
        }

        ::testing::GTEST_FLAG(catch_exceptions) = 0;
        ::testing::InitGoogleMock(&noArgs, &nullArgs);
        // replace default test output with custom version for simulator
        ::testing::TestEventListeners& listeners = ::testing::UnitTest::GetInstance()->listeners();
        delete listeners.Release(listeners.default_result_printer());
        listeners.Append(new SimPrinter);
        // start the simulation
        const int testResult = RUN_ALL_TESTS();
        (void)testResult; // no matter what, return that we finished
        return 0;
    } else {
        // Something went wrong parsing the options ini-file
        return 2;
    }
}