#include "csacquisitionMock.h"

#define CSUTIL_GetFileData CSUTIL_Test_GetFileData

extern "C" {
STATUS CSUTIL_Test_GetFileData(const UBYTE *path, UBYTE **data, ULONG *size);
STATUS CSUTIL_Test_ReadFileHeader(const UBYTE *path, UBYTE *header, ULONG capacity, ULONG *size);
STATUS CSUTIL_Test_GetCampaignFileHeader(UBYTE *header, ULONG capacity, ULONG *size);
}

namespace {

const STATUS injected_failure = static_cast<STATUS>(0x1234);

struct FileState
{
    STATUS open_status = OK;
    STATUS allocation_status = OK;
    STATUS read_status = OK;
    STATUS close_status = OK;
    ULONG expected_size = 4;
    ULONG actual_size = 4;
    ULONG requested_size = 0;
    const char *expected_path = NULL;
    unsigned opens = 0;
    unsigned allocations = 0;
    unsigned reads = 0;
    unsigned closes = 0;
    unsigned frees = 0;
    void *allocation = NULL;
};

FileState state;

class CsUtilFileReadTest : public ::testing::Test
{
protected:
    UBYTE path[5] = {0x74, 0x65, 0x73, 0x74, 0x00};
    UBYTE *data = NULL;
    ULONG size = 99;

    void SetUp() override
    {
        state = FileState{};
    }

    void TearDown() override
    {
        free(state.allocation);
        state.allocation = NULL;
    }

    STATUS Read()
    {
        return CSUTIL_Test_GetFileData(path, &data, &size);
    }

    void ExpectFailureOutputs()
    {
        EXPECT_EQ(nullptr, data);
        EXPECT_EQ(0u, size);
    }
};

} // namespace

unsigned CSUTIL_Test_FileActivityCount()
{
    return state.opens + state.allocations + state.reads + state.closes + state.frees;
}

extern "C" STATUS CSUTIL_Test_OFSOpen(const UBYTE *path, ULONG *tag,
    ULONG *size, UBYTE *)
{
    ++state.opens;
    if (state.expected_path != NULL)
    {
        EXPECT_STREQ(state.expected_path, reinterpret_cast<const char *>(path));
    }
    *tag = 42;
    *size = state.expected_size;
    return state.open_status;
}

extern "C" STATUS CSUTIL_Test_Malloc(ULONG size, void **data)
{
    ++state.allocations;
    EXPECT_EQ(state.expected_size, size);
    *data = NULL;
    if (state.allocation_status == OK)
    {
        state.allocation = calloc(1, size);
        *data = state.allocation;
        if (*data == NULL)
        {
            return NOT_OK;
        }
    }
    return state.allocation_status;
}

extern "C" STATUS CSUTIL_Test_OFSRead(ULONG tag, UBYTE *data, ULONG *size)
{
    ++state.reads;
    EXPECT_EQ(42u, tag);
    const ULONG expected_request = state.requested_size != 0 ? state.requested_size : state.expected_size;
    EXPECT_EQ(expected_request, *size);
    if (state.read_status == OK && state.actual_size == expected_request)
    {
        memset(data, 0x5A, *size);
    }
    *size = state.actual_size;
    return state.read_status;
}

extern "C" STATUS CSUTIL_Test_OFSClose(ULONG tag)
{
    ++state.closes;
    EXPECT_EQ(42u, tag);
    return state.close_status;
}

extern "C" STATUS CSUTIL_Test_Free(void **data)
{
    ++state.frees;
    EXPECT_EQ(state.allocation, *data);
    free(*data);
    *data = NULL;
    state.allocation = NULL;
    return OK;
}

TEST_F(CsUtilFileReadTest, CompleteReadReturnsOwnedBuffer)
{
    ASSERT_EQ(OK, Read());
    ASSERT_NE(nullptr, data);
    EXPECT_EQ(4u, size);
    EXPECT_EQ(0x5A, data[3]);
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(0u, state.frees);
}

TEST_F(CsUtilFileReadTest, OpenFailureDoesNotCloseOrAllocate)
{
    state.open_status = injected_failure;
    EXPECT_EQ(state.open_status, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(0u, state.closes);
    EXPECT_EQ(0u, state.allocations);
}

TEST_F(CsUtilFileReadTest, EmptyFileClosesWithoutAllocating)
{
    state.expected_size = 0;
    EXPECT_NE(OK, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(0u, state.allocations);
}

TEST_F(CsUtilFileReadTest, AllocationFailureClosesWithoutReading)
{
    state.allocation_status = NOT_OK;
    EXPECT_EQ(state.allocation_status, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(0u, state.reads);
}

TEST_F(CsUtilFileReadTest, ReadFailureFreesAndCloses)
{
    state.read_status = NOT_OK;
    EXPECT_EQ(state.read_status, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_F(CsUtilFileReadTest, ShortReadIsRejected)
{
    state.actual_size = 3;
    EXPECT_NE(OK, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_F(CsUtilFileReadTest, ZeroByteReadIsRejected)
{
    state.actual_size = 0;
    EXPECT_NE(OK, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_F(CsUtilFileReadTest, InconsistentOversizedReadCountIsRejected)
{
    state.actual_size = 5;
    EXPECT_NE(OK, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_F(CsUtilFileReadTest, CloseFailureDiscardsOtherwiseValidRead)
{
    state.close_status = NOT_OK;
    EXPECT_EQ(state.close_status, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_F(CsUtilFileReadTest, ReadFailureIsPreservedWhenCloseAlsoFails)
{
    state.read_status = injected_failure;
    state.close_status = NOT_OK;
    EXPECT_EQ(state.read_status, Read());
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_F(CsUtilFileReadTest, NullPathResetsOutputsWithoutOpening)
{
    EXPECT_NE(OK, CSUTIL_Test_GetFileData(NULL, &data, &size));
    ExpectFailureOutputs();
    EXPECT_EQ(0u, state.opens);
}

TEST_F(CsUtilFileReadTest, NullDataOutputResetsSizeWithoutOpening)
{
    EXPECT_NE(OK, CSUTIL_Test_GetFileData(path, NULL, &size));
    EXPECT_EQ(0u, size);
    EXPECT_EQ(0u, state.opens);
}

TEST_F(CsUtilFileReadTest, NullSizeOutputResetsDataWithoutOpening)
{
    data = path;
    EXPECT_NE(OK, CSUTIL_Test_GetFileData(path, &data, NULL));
    EXPECT_EQ(nullptr, data);
    EXPECT_EQ(0u, state.opens);
}

TEST_F(CsUtilFileReadTest, FixedPaths_CampaignFfsReadUsesCompletePath)
{
    state.expected_path = "ffs://campaign-binary.dat";
    ASSERT_EQ(OK, LOAD_CAMPAIGN_DATA_FROM_FFS(&data, &size));
    EXPECT_EQ(1u, state.opens);
    EXPECT_EQ(state.expected_size, size);
}

TEST_F(CsUtilFileReadTest, FixedPaths_CampaignRamReadUsesCompletePath)
{
#ifdef FEATURE_TMPFS_SUPPORT
    state.expected_path =
        APPENG_MHC_TMPFS_SCHEMA APPENG_MHC_DEFAULT_TMPFS_PATH "campaign-binary.dat";
    ASSERT_EQ(OK, LOAD_CAMPAIGN_DATA_FROM_RAM(&data, &size));
    EXPECT_EQ(1u, state.opens);
    EXPECT_EQ(state.expected_size, size);
#else
    EXPECT_NE(OK, LOAD_CAMPAIGN_DATA_FROM_RAM(&data, &size));
    ExpectFailureOutputs();
    EXPECT_EQ(0u, state.opens);
#endif
}

TEST_F(CsUtilFileReadTest, FixedPaths_ProfileRamReadUsesCompletePath)
{
#ifdef FEATURE_TMPFS_SUPPORT
    state.expected_path =
        APPENG_MHC_TMPFS_SCHEMA APPENG_MHC_DEFAULT_TMPFS_PATH "profile-binary.dat";
    ASSERT_EQ(OK, LOAD_PROFILE_DATA_FROM_RAM(&data, &size));
    EXPECT_EQ(1u, state.opens);
    EXPECT_EQ(state.expected_size, size);
#else
    EXPECT_NE(OK, LOAD_PROFILE_DATA_FROM_RAM(&data, &size));
    ExpectFailureOutputs();
    EXPECT_EQ(0u, state.opens);
#endif
}

TEST_F(CsUtilFileReadTest, FixedPaths_ProfileFfsPathIsCompileTimeLiteral)
{
    const char profile_path[] = CS_PROFILE_FFS_PATH;
    EXPECT_STREQ("ffs://profile-binary.dat", profile_path);
}

namespace {

class CsUtilLoadAliasTest : public CsUtilFileReadTest,
    public ::testing::WithParamInterface<unsigned>
{
protected:
    unsigned data_evaluations = 0;
    unsigned size_evaluations = 0;

    UBYTE **DataOutput() { ++data_evaluations; return &data; }
    ULONG *SizeOutput() { ++size_evaluations; return &size; }

    STATUS Load(UBYTE **output, ULONG *count)
    {
        switch (GetParam())
        {
            case 0: return LOAD_PROFILE_DATA_FROM_RAM(output, count);
            case 1: return LOAD_CAMPAIGN_DATA_FROM_RAM(output, count);
            default: return LOAD_CAMPAIGN_DATA_FROM_FFS(output, count);
        }
    }

    STATUS LoadWithSideEffects()
    {
        switch (GetParam())
        {
            case 0: return LOAD_PROFILE_DATA_FROM_RAM(DataOutput(), SizeOutput());
            case 1: return LOAD_CAMPAIGN_DATA_FROM_RAM(DataOutput(), SizeOutput());
            default: return LOAD_CAMPAIGN_DATA_FROM_FFS(DataOutput(), SizeOutput());
        }
    }
};

} // namespace

TEST_P(CsUtilLoadAliasTest, ExpressionArgumentsAreEvaluatedOnceAndBufferIsCallerOwned)
{
    STATUS status = LoadWithSideEffects();
    ASSERT_EQ(OK, status);
    EXPECT_EQ(1u, data_evaluations);
    EXPECT_EQ(1u, size_evaluations);
    EXPECT_EQ(1u, state.opens);
    EXPECT_EQ(1u, state.allocations);
    EXPECT_EQ(1u, state.reads);
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(0u, state.frees);
    EXPECT_EQ(state.expected_size, size);
    EXPECT_EQ(OK, CSUTIL_Test_Free(reinterpret_cast<void **>(&data)));
    EXPECT_EQ(1u, state.frees);
    EXPECT_EQ(nullptr, data);
}

TEST_P(CsUtilLoadAliasTest, OpenFailureStatusIsPropagatedAndOutputsCleared)
{
    state.open_status = injected_failure;
    data = path;
    EXPECT_EQ(injected_failure, Load(&data, &size));
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.opens);
    EXPECT_EQ(0u, state.allocations);
    EXPECT_EQ(0u, state.closes);
}

TEST_P(CsUtilLoadAliasTest, ReadFailureStatusIsPropagatedAndAllocationFreedOnce)
{
    state.read_status = injected_failure;
    EXPECT_EQ(injected_failure, Load(&data, &size));
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.reads);
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_P(CsUtilLoadAliasTest, CloseFailureStatusIsPropagatedAndAllocationFreedOnce)
{
    state.close_status = injected_failure;
    EXPECT_EQ(injected_failure, Load(&data, &size));
    ExpectFailureOutputs();
    EXPECT_EQ(1u, state.closes);
    EXPECT_EQ(1u, state.frees);
}

TEST_P(CsUtilLoadAliasTest, NullOutputsUseGenericReaderClearingContractWithoutIo)
{
    EXPECT_EQ(NOT_OK, Load(NULL, &size));
    EXPECT_EQ(0u, size);
    data = path;
    EXPECT_EQ(NOT_OK, Load(&data, NULL));
    EXPECT_EQ(nullptr, data);
    EXPECT_EQ(NOT_OK, Load(NULL, NULL));
    EXPECT_EQ(0u, CSUTIL_Test_FileActivityCount());
}

INSTANTIATE_TEST_SUITE_P(FixedPathAliases, CsUtilLoadAliasTest, ::testing::Values(0u, 1u, 2u));

namespace {

class CsUtilHeaderReadTest : public CsUtilFileReadTest
{
protected:
    UBYTE header[CAMPAIGN_BINARY_HEADER_SIZE];

    void SetUp() override
    {
        CsUtilFileReadTest::SetUp();
        memset(header, 0xCC, sizeof(header));
        state.expected_size = 4096;
        state.requested_size = sizeof(header);
        state.actual_size = sizeof(header);
    }

    STATUS ReadHeader()
    {
        return CSUTIL_Test_ReadFileHeader(path, header, sizeof(header), &size);
    }

    void ExpectClearedHeader()
    {
        EXPECT_EQ(0u, size);
        for (unsigned i = 0; i < sizeof(header); ++i) { EXPECT_EQ(0, header[i]); }
    }

    void TearDown() override
    {
        EXPECT_EQ(0u, state.allocations);
        EXPECT_EQ(0u, state.frees);
        CsUtilFileReadTest::TearDown();
    }
};

} // namespace

TEST_F(CsUtilHeaderReadTest, ReadsOnlyHeaderAndReturnsTotalFileSize)
{
    ASSERT_EQ(OK, ReadHeader());
    EXPECT_EQ(4096u, size);
    EXPECT_EQ(1u, state.reads);
    EXPECT_EQ(1u, state.closes);
    for (unsigned i = 0; i < sizeof(header); ++i) { EXPECT_EQ(0x5A, header[i]); }
}

TEST_F(CsUtilHeaderReadTest, ExactHeaderSizeSucceeds)
{
    state.expected_size = sizeof(header);
    ASSERT_EQ(OK, ReadHeader());
    EXPECT_EQ(sizeof(header), size);
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, ShortFileReadsOnlyAvailableBytesAndPadsWithZero)
{
    state.expected_size = 3;
    state.requested_size = 3;
    state.actual_size = 3;
    ASSERT_EQ(OK, ReadHeader());
    EXPECT_EQ(3u, size);
    EXPECT_EQ(0x5A, header[2]);
    for (unsigned i = 3; i < sizeof(header); ++i) { EXPECT_EQ(0, header[i]); }
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, EmptyFileClosesWithoutReading)
{
    state.expected_size = 0;
    EXPECT_NE(OK, ReadHeader());
    ExpectClearedHeader();
    EXPECT_EQ(0u, state.reads);
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, OpenFailureDoesNotClose)
{
    state.open_status = injected_failure;
    EXPECT_EQ(injected_failure, ReadHeader());
    ExpectClearedHeader();
    EXPECT_EQ(0u, state.reads);
    EXPECT_EQ(0u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, ReadFailureClearsOutputsAndCloses)
{
    state.read_status = injected_failure;
    EXPECT_EQ(injected_failure, ReadHeader());
    ExpectClearedHeader();
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, ShortReadIsRejected)
{
    state.actual_size = sizeof(header) - 1;
    EXPECT_NE(OK, ReadHeader());
    ExpectClearedHeader();
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, OversizedReadCountIsRejected)
{
    state.actual_size = sizeof(header) + 1;
    EXPECT_NE(OK, ReadHeader());
    ExpectClearedHeader();
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, CloseFailureClearsReadHeader)
{
    state.close_status = injected_failure;
    EXPECT_EQ(injected_failure, ReadHeader());
    ExpectClearedHeader();
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, ReadErrorTakesPrecedenceOverCloseError)
{
    state.read_status = injected_failure;
    state.close_status = NOT_OK;
    EXPECT_EQ(injected_failure, ReadHeader());
    ExpectClearedHeader();
    EXPECT_EQ(1u, state.closes);
}

TEST_F(CsUtilHeaderReadTest, NullPathResetsAvailableOutputs)
{
    EXPECT_NE(OK, CSUTIL_Test_ReadFileHeader(NULL, header, sizeof(header), &size));
    ExpectClearedHeader();
    EXPECT_EQ(0u, state.opens);
}

TEST_F(CsUtilHeaderReadTest, NullHeaderResetsFileSize)
{
    EXPECT_NE(OK, CSUTIL_Test_ReadFileHeader(path, NULL, sizeof(header), &size));
    EXPECT_EQ(0u, size);
    EXPECT_EQ(0u, state.opens);
}

TEST_F(CsUtilHeaderReadTest, NullSizeClearsAvailableHeader)
{
    EXPECT_NE(OK, CSUTIL_Test_ReadFileHeader(path, header, sizeof(header), NULL));
    for (unsigned i = 0; i < sizeof(header); ++i) { EXPECT_EQ(0, header[i]); }
    EXPECT_EQ(0u, state.opens);
}

TEST_F(CsUtilHeaderReadTest, ZeroCapacityIsRejectedWithoutOpening)
{
    EXPECT_NE(OK, CSUTIL_Test_ReadFileHeader(path, header, 0, &size));
    EXPECT_EQ(0u, size);
    EXPECT_EQ(0u, state.opens);
    EXPECT_EQ(0xCC, header[0]);
}

TEST_F(CsUtilHeaderReadTest, CampaignFfsWrapperUsesBoundedReader)
{
    state.expected_path = "ffs://campaign-binary.dat";
    ASSERT_EQ(OK, CSUTIL_Test_GetCampaignFileHeader(header, sizeof(header), &size));
    EXPECT_EQ(4096u, size);
    EXPECT_EQ(1u, state.reads);
    EXPECT_EQ(1u, state.closes);
}
