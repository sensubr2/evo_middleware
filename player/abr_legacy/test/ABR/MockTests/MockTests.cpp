// MockTests.cpp : Defines the entry point for the console application.
//

#include "gtest/gtest.h"
#include "AccessUnitFifo.h"
#include <iostream>

static abr::porting::mutex mutex;

void stdOutLogger(const char *file, const int line, const int logLevel, const char *logEntry) {
    abr::porting::mutex::scoped_lock lock(mutex);

    static unsigned long startTime = abr::porting::getMillisecondCounter();
    static abr::porting::vector<const char*> logLevelLabels =
            abr::porting::list_of<const char*>("Issue")("Problem")("Milestone")("Message")("Trace");

    std::cout << "[" << (abr::porting::getMillisecondCounter() - startTime) << "] " << file << ":" << line << " " << logLevelLabels[logLevel] << ":" << logEntry;

}

int main(int argc, char** argv) {
    AbrSetLogger(stdOutLogger);
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

