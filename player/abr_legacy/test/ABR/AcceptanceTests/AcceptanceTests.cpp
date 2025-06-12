// AcceptanceTests.cpp : Defines the entry point for the console application.
//

#include "AcceptanceTests.h"

#include "Expectation.h"
#include "Sequence.h"
#include "MockCallbacks.h"
#include <Windows.h>

void log(const char *file, const int line, const int logLevel, const char *logEntry) {
    printf("%s(%u) : %s\n", file, line, logEntry);
}

void logf(const char *file, const int line, const int logLevel, const char *logEntry, ...) {
    char tmp[1024];
    va_list va;
    va_start(va, logEntry);
    vsnprintf(tmp, 1024, logEntry, va);
    va_end(va);

    log(file, line, logLevel, tmp);
}

int assertionCount = 0;

namespace abr {
    namespace test {
void reportExpectationDifference() {
    ++assertionCount;
}
    }
}

int main() { 
    AbrSetLogger(log);

    abr::test::Sequence::executeAll();

    return assertionCount;
}

