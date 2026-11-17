#ifndef CSUTIL_MOCK_MATCHERS_H
#define CSUTIL_MOCK_MATCHERS_H

#include <cstring>
#include <gmock/gmock.h>

/* OFS paths use UBYTE pointers, which gmock's char-string matchers do not accept. */
MATCHER_P(CsUtilPathEq, expected_path, "")
{
    return arg != nullptr &&
        std::strcmp(reinterpret_cast<const char *>(arg), expected_path) == 0;
}

#endif
