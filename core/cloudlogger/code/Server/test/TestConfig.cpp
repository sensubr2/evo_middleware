#include <gtest/gtest.h>

#include "Context.h"
#include "FsUtils.h"

TEST(Config, jsonParse)
{
    auto config = Config::fromJsonPath(fs::path("/NDS/config/cloudlogger.json"));
    ASSERT_EQ(config.logRotationIntervalSec, 1200);
}
