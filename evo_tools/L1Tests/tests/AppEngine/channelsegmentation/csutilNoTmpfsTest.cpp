/* Keep the unsupported-storage contract independent of the TMPFS-enabled suites. */
#undef FEATURE_TMPFS_SUPPORT
#include "csacquisitionMock.h"

#if defined(CS_PROFILE_RAM_PATH) || defined(CS_CAMPAIGN_RAM_PATH)
#error RAM paths must remain unavailable without FEATURE_TMPFS_SUPPORT
#endif

#define CSUTIL_GetFileData CSUTIL_Test_GetFileData
extern "C" STATUS CSUTIL_Test_GetFileData(const UBYTE *path, UBYTE **data, ULONG *size);
unsigned CSUTIL_Test_FileActivityCount();

namespace {

class CsUtilNoTmpfsTest : public ::testing::TestWithParam<bool>
{
protected:
    UBYTE sentinel = 0x5A;
    UBYTE *data = &sentinel;
    ULONG size = 99;
    unsigned data_evaluations = 0;
    unsigned size_evaluations = 0;
    unsigned initial_activity = 0;

    void SetUp() override { initial_activity = CSUTIL_Test_FileActivityCount(); }
    void TearDown() override
    {
        EXPECT_EQ(initial_activity, CSUTIL_Test_FileActivityCount());
    }

    UBYTE **DataOutput() { ++data_evaluations; return &data; }
    ULONG *SizeOutput() { ++size_evaluations; return &size; }

    STATUS Load(UBYTE **output, ULONG *count)
    {
        if (GetParam()) { return LOAD_PROFILE_DATA_FROM_RAM(output, count); }
        return LOAD_CAMPAIGN_DATA_FROM_RAM(output, count);
    }
};

} // namespace

TEST_P(CsUtilNoTmpfsTest, FailsAndClearsOutputsWithoutAnyFileActivity)
{
    STATUS status = Load(&data, &size);
    EXPECT_EQ(NOT_OK, status);
    EXPECT_EQ(nullptr, data);
    EXPECT_EQ(0u, size);
}

TEST_P(CsUtilNoTmpfsTest, OutputArgumentsAreEvaluatedOnce)
{
    STATUS status;
    if (GetParam())
    {
        status = LOAD_PROFILE_DATA_FROM_RAM(DataOutput(), SizeOutput());
    }
    else
    {
        status = LOAD_CAMPAIGN_DATA_FROM_RAM(DataOutput(), SizeOutput());
    }
    EXPECT_EQ(NOT_OK, status);
    EXPECT_EQ(1u, data_evaluations);
    EXPECT_EQ(1u, size_evaluations);
    EXPECT_EQ(nullptr, data);
    EXPECT_EQ(0u, size);
}

TEST_P(CsUtilNoTmpfsTest, NullDataOutputStillClearsSizeFollowingGenericContract)
{
    EXPECT_EQ(NOT_OK, Load(NULL, &size));
    EXPECT_EQ(0u, size);
}

TEST_P(CsUtilNoTmpfsTest, NullSizeOutputStillClearsDataFollowingGenericContract)
{
    EXPECT_EQ(NOT_OK, Load(&data, NULL));
    EXPECT_EQ(nullptr, data);
}

TEST_P(CsUtilNoTmpfsTest, BothNullOutputsFailSafely)
{
    EXPECT_EQ(NOT_OK, Load(NULL, NULL));
}

INSTANTIATE_TEST_SUITE_P(RamAliases, CsUtilNoTmpfsTest, ::testing::Bool());
