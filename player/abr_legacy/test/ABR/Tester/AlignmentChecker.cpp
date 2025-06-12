#include "AlignmentChecker.h"

#include <cassert>

void AlignmentChecker::handleData(ABR_SESSION session, const char* const data, const unsigned long dataLength) {
    assert(data);
    assert(dataLength);
    assert(dataLength % 188 == 0);
}

