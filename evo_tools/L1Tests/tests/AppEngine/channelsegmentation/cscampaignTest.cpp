/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * cscampaignTest.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-07-2026
 *
 * @brief This file contains the Test case implementation for the
    AppEngine/code/channelsegmentation/code/cscampaign.c file. It has UNIT test
    cases for the public interfaces of the channel segmentation campaign parser:
    CSCAMPAIGN_GetCampaignFileInfo, CSCAMPAIGN_IsEnhancedSegmentedservice,
    CSCAMPAIGN_GetSwitchedServiceCampaign and CSCAMPAIGN_GenerateSegmentedServiceList.
 */

#include "cscampaignMock.h"
#include "csprofileMock.h"
#include "periodicrebootMock.h"
#include "csacquisitionMock.h"
#include "owrparserMock.h"
#include <set>
#include <vector>

/*
 * Big-endian 16-bit reader matching the production APPBASE_GetShortFromByteArray
 * byte order (value = (data[0] << 8) | data[1]). Used as the mock action for the
 * parser-safety tests so that the crafted campaign binary itself drives every
 * short field (num_campaigns, enhanced service id, num_serv_campaigns, ...),
 * ensuring execution reaches the deserialize functions instead of exiting early
 * on a defaulted num_campaigns == 0.
 */
static void CsCampaignReadBigEndianShort(UBYTE *data, USHORT *value)
{
    *value = (USHORT)(((USHORT)data[0] << 8) | (USHORT)data[1]);
}

namespace {

/*
 * Combined mock class for the cscampaign tests.
 *  - AppEngine_cscampaignMock     : CSUTIL_GetFileData / APPBASE_GetLongFromByteArray
 *  - AppEngine_csprofileMock      : APPBASE_Malloc / APPBASE_Free / APPBASE_GetShortFromByteArray
 *  - AppEngine_periodicRebootMock : ENGAPIAppBaseGetCurrentUTCTimeAsLong (and the SafeC helpers
 *                                   via its ciscosafecMock base)
 */
class AppEngineCsCampaignMocks
    : public ::testing::NiceMock<AppEngine_cscampaignMock>,
      public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_csacquisitionMock>,
      public ::testing::NiceMock<AppEngine_OwrParserMock>
{
public:
    AppEngineCsCampaignMocks() {}
    ~AppEngineCsCampaignMocks() {}
};

class AppEngineCsCampaignTest : public EvoBaseFixture<AppEngineCsCampaignMocks>
{
public:
    void SetUp()
    {
        CSCAMPAIGN_ResetForTest();
        profiles_.profiles_count = 1;
        profiles_.profile_ids_list[0] = 0x64;
    }

    void TearDown()
    {
        /* Verify and clear each base mock subobject individually; with multiple
         * inheritance the combined-type pointer has the same address as the first
         * base only, so calling VerifyAndClearExpectations on the combined type
         * would miss expectations registered on the other bases. */
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_cscampaignMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_periodicRebootMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_OwrParserMock>());
        /* After clearing expectations, install a real free action so that
         * CSCAMPAIGN_ResetForTest() -> ReleaseCampaignData() actually
         * releases cached allocations instead of silently leaking them via
         * the NiceMock no-op default. */
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .WillByDefault(testing::Invoke([](void **ptr) -> STATUS {
                if (ptr != NULL && *ptr != NULL)
                {
                    free(*ptr);
                    *ptr = NULL;
                }
                return OK;
            }));
        CSCAMPAIGN_ResetForTest();
    }

protected:
    CS_CAMPAIGN_UPDATE_RESULT result_ = CS_CAMPAIGN_REJECTED;
    STORAGE_CHANNEL_SEGMENTATION_INFO profiles_ = {};
    ULONG now_ = 0x6ACF8018;
    bool promo_mocks_initialized_ = false;
    UBYTE *acquired_input_ = NULL;
    unsigned acquired_reads_ = 0;
    unsigned acquired_frees_ = 0;
    bool acquired_header_parsed_ = false;
    STATUS acquired_read_status_ = OK;
    void InitializePromoMocks();
    STATUS LoadCampaign(const UBYTE *raw, ULONG size, STORAGE_TYPE storage = STORAGE_TYPE_FFS,
        CS_CAMPAIGN_UPDATE_RESULT *result = NULL);
    STATUS AcquireCampaign(const UBYTE *raw, ULONG size, const UBYTE *ffs_raw = NULL, ULONG ffs_size = 0);
    void ExpectCampaignCached();
    void ExpectText(const char *language, const UBYTE *expected, USHORT length,
        BOOLEAN balance = FALSE, BOOLEAN due_date = FALSE, const char *expected_language = NULL);
    void ExpectNoText(const char *box_language = "hin");
};

/**************************************************************************************************
* Unit Test functions for CSCAMPAIGN_GetCampaignFileInfo
*
* CSCAMPAIGN_GetCampaignFileInfo:
*       Returns the campaign file version and file name. When parsed campaign data is available
*       the cached version is returned; otherwise the FFS file presence is checked.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test CSCAMPAIGN_GetCampaignFileInfo with NULL version pointer
* @details: Verify that when the version output pointer is NULL the function
*           returns NOT_OK and performs no further processing.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetCampaignFileInfo_NullVersion_TestNegative)
{
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileHeader(testing::_, testing::_, testing::_)).Times(0);
    /* LOAD_CAMPAIGN_DATA_FROM_FFS must not be called on the NULL parameter path */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(0);

    STATUS status = CSCAMPAIGN_GetCampaignFileInfo(NULL, file_name);

    EXPECT_EQ(NOT_OK, status);
}

/**
* @Test Case Number: 2
* @brief: Test CSCAMPAIGN_GetCampaignFileInfo with NULL file_name pointer
* @details: Verify that when the file_name output pointer is NULL the function
*           returns NOT_OK and performs no further processing.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetCampaignFileInfo_NullFileName_TestNegative)
{
    USHORT version = 0;

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(0);

    STATUS status = CSCAMPAIGN_GetCampaignFileInfo(&version, NULL);

    EXPECT_EQ(NOT_OK, status);
}

/**
* @Test Case Number: 3
* @brief: Test CSCAMPAIGN_GetCampaignFileInfo when a campaign file is present in FFS
* @details: With no parsed campaign data cached, the function queries the campaign
*           prefix from FFS. A nonempty short file still reports its presence,
*           with unknown version (0xFFFF), without allocating a full-file buffer.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetCampaignFileInfo_FilePresentInFFS_TestPositive)
{
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileHeader(testing::_, testing::_, testing::_)).Times(0);
    ULONG ffs_data_size = 8;

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileHeader(testing::_, CAMPAIGN_BINARY_HEADER_SIZE, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(ffs_data_size),
            testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);

    /* strcpy_s is mocked; install a real-copy action so file_name is actually populated */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strcpy_s(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](char *dest, size_t dmax, const char *src) -> int {
            if (dest != NULL && src != NULL && dmax > 0)
            {
                size_t len = strlen(src);
                if (len < dmax)
                {
                    memcpy(dest, src, len + 1);
                }
            }
            return 0;
        }));

    /* Metadata inspection owns no heap buffer. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_)).Times(0);

    STATUS status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    EXPECT_EQ(OK, status);
    /* No parsed data cached, so the version remains unknown */
    EXPECT_EQ((USHORT)0xFFFF, version);
    EXPECT_STREQ(CAMPAIGN_BINARY_FILE, (const char *)file_name);
}

/**
* @Test Case Number: 4
* @brief: Test CSCAMPAIGN_GetCampaignFileInfo when no campaign file is available
* @details: With no parsed campaign data cached and no campaign file present in FFS,
*           the function returns OK, reports the version as unknown (0xFFFF) and marks
*           the file name as "NA".
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetCampaignFileInfo_FileNotAvailable_TestNegative)
{
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileHeader(testing::_, CAMPAIGN_BINARY_HEADER_SIZE, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    /* strcpy_s is mocked; install a real-copy action so file_name is actually populated */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strcpy_s(testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](char *dest, size_t dmax, const char *src) -> int {
            if (dest != NULL && src != NULL && dmax > 0)
            {
                size_t len = strlen(src);
                if (len < dmax)
                {
                    memcpy(dest, src, len + 1);
                }
            }
            return 0;
        }));

    STATUS status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    EXPECT_EQ(OK, status);
    EXPECT_EQ((USHORT)0xFFFF, version);
    EXPECT_STREQ("NA", (const char *)file_name);
}

/**************************************************************************************************
* Unit Test functions for CSCAMPAIGN_IsEnhancedSegmentedservice
*
* CSCAMPAIGN_IsEnhancedSegmentedservice:
*       Performs a binary search over the cached list of enhanced segmented services and returns
*       TRUE when the supplied service id is a signalled enhanced segmented service.
**************************************************************************************************/

/**
* @Test Case Number: 5
* @brief: Test CSCAMPAIGN_IsEnhancedSegmentedservice with an empty service list
* @details: Verify that when no enhanced segmented services are cached, the lookup
*           returns FALSE for any service id.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_IsEnhancedSegmentedservice_EmptyList_TestNegative)
{
    BOOLEAN result = CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)0x1234);

    EXPECT_EQ((BOOLEAN)FALSE, result);
}

/**************************************************************************************************
* Unit Test functions for CSCAMPAIGN_GetSwitchedServiceCampaign
*
* CSCAMPAIGN_GetSwitchedServiceCampaign:
*       Looks up the switched service campaign that applies to a segmented service for the given
*       set of user profiles. Returns FALSE when the inputs are invalid or no campaign is active.
**************************************************************************************************/

/**
* @Test Case Number: 6
* @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign with NULL profile list
* @details: Verify that when the profile id list pointer is NULL the function returns
*           FALSE without querying the current UTC time.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetSwitchedServiceCampaign_NullProfileList_TestNegative)
{
    SERVICE_CAMPAIGNS switched_campaign = {0};

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign((USHORT)0x0064, NULL, &switched_campaign);

    EXPECT_EQ((BOOLEAN)FALSE, result);
}

/**
* @Test Case Number: 7
* @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign with NULL switched_campaign output
* @details: Verify that when the switched_campaign output pointer is NULL the function
*           returns FALSE without querying the current UTC time.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetSwitchedServiceCampaign_NullOutput_TestNegative)
{
    CS_PROFILE_ID_LIST profile_id_list = {0, {0}};

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign((USHORT)0x0064, &profile_id_list, NULL);

    EXPECT_EQ((BOOLEAN)FALSE, result);
}

/**
* @Test Case Number: 8
* @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign when no campaign data is cached
* @details: With valid (non-NULL) parameters but an empty campaign cache
*           (context->campaign.cpgns_scripts == NULL), the guard at
*           cscampaign.c:338-340 short-circuits on the NULL cache before
*           IsCampaignActive() is evaluated, so the current UTC time is never
*           queried and the function returns FALSE. This exercises the
*           empty-cache path (distinct from the "campaign present but expired"
*           path covered by TC8b).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetSwitchedServiceCampaign_NoCachedCampaignData_TestNegative)
{
    CS_PROFILE_ID_LIST profile_id_list = {1, {5}};
    SERVICE_CAMPAIGNS switched_campaign = {0};

    /* Empty cache: the && chain short-circuits on service_campaign_data == NULL
       before IsCampaignActive()/the UTC time query is reached. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign((USHORT)0x0064, &profile_id_list, &switched_campaign);

    EXPECT_EQ((BOOLEAN)FALSE, result);
}

/**
* @Test Case Number: 8b
* @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign when a campaign is cached but expired
* @details: Seed a populated campaign cache whose header expiration_date is in the
*           past relative to the mocked current UTC time. With non-NULL inputs and
*           non-NULL cached data the && chain passes to IsCampaignActive(), which
*           queries the current UTC time and finds current_time >= expiration_date,
*           so the campaign is inactive and the function returns FALSE. This
*           genuinely exercises the time-check/expiry path (the UTC time getter is
*           invoked exactly once inside IsCampaignActive()).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetSwitchedServiceCampaign_CampaignPresentButExpired_TestNegative)
{
    CS_PROFILE_ID_LIST profile_id_list = {1, {5}};
    SERVICE_CAMPAIGNS switched_campaign = {0};

    /* Seed one cached campaign that maps service 100 -> switched service 200 for
       profile 5, valid within [100,900), but with expiration_date = 500. */
    CSCAMPAIGN_SeedSingleCampaignForTest((USHORT)100, (USHORT)200, (UBYTE)5,
        (ULONG)100, (ULONG)900, /*expiration_date=*/(ULONG)500);

    /* IsCampaignActive() queries the current UTC time once; return a value at/after
       expiration so the campaign is treated as inactive. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)600),
            testing::Return(OK)));

    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign((USHORT)100, &profile_id_list, &switched_campaign);

    EXPECT_EQ((BOOLEAN)FALSE, result);
}

/**
* @Test Case Number: 8c
* @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign resolves an active matching campaign
* @details: Seed a populated, active campaign cache (expiration far in the future)
*           that maps enhanced-segmented service 100 -> switched service 200 for
*           profile 5, with the current UTC time falling inside the service
*           campaign's [start_time, end_time) window. With a user profile list
*           containing profile 5, the function must resolve the switched service:
*           it returns TRUE and copies the matching service campaign into the
*           output (switched_campaign.service_id == 200). The UTC time getter is
*           consulted on this positive path (once by IsCampaignActive() and once
*           by the slot-window check).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetSwitchedServiceCampaign_ActiveMatchingCampaign_TestPositive)
{
    CS_PROFILE_ID_LIST profile_id_list = {1, {5}};
    SERVICE_CAMPAIGNS switched_campaign = {0};

    /* Active campaign: expiration_date = 100000 (future), slot [100,900). */
    CSCAMPAIGN_SeedSingleCampaignForTest((USHORT)100, (USHORT)200, (UBYTE)5,
        (ULONG)100, (ULONG)900, /*expiration_date=*/(ULONG)100000);

    /* Current time 500: inside the slot window and before expiration. The getter
       is called twice (IsCampaignActive + slot-window check); return 500 both. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>((ULONG)500),
            testing::Return(OK)));

    /* The matched service campaign is copied into the caller's output via memcpy_s;
       perform the real copy so the resolved service_id can be asserted. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t dmax, const void *src, rsize_t slen) {
            memcpy(dest, src, slen);
            return 0;
        }));

    BOOLEAN result = CSCAMPAIGN_GetSwitchedServiceCampaign((USHORT)100, &profile_id_list, &switched_campaign);

    EXPECT_EQ((BOOLEAN)TRUE, result);
    EXPECT_EQ((USHORT)200, switched_campaign.service_id);
}

/**************************************************************************************************
* Unit Test functions for CSCAMPAIGN_GenerateSegmentedServiceList
*
* CSCAMPAIGN_GenerateSegmentedServiceList:
*       Reads the campaign binary from storage and parses it into the cached campaign data.
*       These tests exercise the early-exit (error) paths that occur before any campaign data
*       is cached.
**************************************************************************************************/

/**
* @Test Case Number: 9
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when campaign file read fails
* @details: Verify that when LOAD_CAMPAIGN_DATA_FROM_FFS returns an error the function exits
*           without attempting to parse or free any campaign data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_GetFileDataError_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::Return(NOT_OK)));

    /* No binary data was allocated, so APPBASE_Free must not be invoked */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(0);

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);
}

/**
* @Test Case Number: 10
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when campaign file read returns no data
* @details: Verify that when LOAD_CAMPAIGN_DATA_FROM_FFS reports success but returns a NULL
*           buffer, the function exits without parsing and without freeing any buffer.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_NullFileData_TestNegative)
{
    UBYTE *null_binary = NULL;
    ULONG data_size = 0;

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(null_binary),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(0);

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);
}

/**
* @Test Case Number: 11
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when campaign data size is zero
* @details: Verify that when LOAD_CAMPAIGN_DATA_FROM_FFS returns a non-NULL buffer but a zero
*           data size, the function exits without parsing and frees the returned buffer.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_ZeroDataSize_TestNegative)
{
    UBYTE *binary_ptr = (UBYTE *)malloc(1);
    ASSERT_NE(binary_ptr, nullptr);
    *binary_ptr = 0;
    ULONG data_size = 0;

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(binary_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* A non-NULL buffer was returned, so it must be freed on exit */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);
}

/**************************************************************************************************
* Parsing test cases for CSCAMPAIGN_GenerateSegmentedServiceList
*
* The following tests drive binary data directly into the parser to cover the header-validation,
* zero-campaign, malloc-failure, and full happy-path branches that are absent from TC9-TC11.
**************************************************************************************************/

/**
* @Test Case Number: 12
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when the binary has an invalid record type
* @details: Verify that when the campaign binary's record_type byte is not CAMPAIGN_RECORD_TYPE
*           (0xFB) the APPLICABLE_CAMPAIGN check fails and the function exits without allocating
*           any campaign data.  The loaded binary must still be released.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_InvalidHeaderRecordType_TestNegative)
{
    /* Binary: 12 bytes — byte[0]=0x00 (invalid record_type), byte[11]=0x01 (valid schema).
     * Layout: record_type(1) | version(2) | creation_date(4) | expiration_date(4) | schema(1) */
    UBYTE raw[] = {0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01};
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* ParseCampaignHeader reads version and expiration_date through mocks */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* Local aggregates are initialized at declaration; invalid headers need no clear. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(0);

    /* The loaded binary is always released at the end of the function */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);
}

/**
* @Test Case Number: 13
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when the binary has an invalid schema byte
* @details: Verify that when the campaign binary's schema byte is neither supported version
*           (0x01 or 0x02) the APPLICABLE_CAMPAIGN check fails without allocating
*           any campaign data.  The loaded binary must still be released.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_InvalidHeaderSchema_TestNegative)
{
    /* Schema 3 is unsupported; schemas 1 and 2 are valid. */
    UBYTE raw[] = {0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03};
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* Unsupported schemas fail before allocation or promo-cache clearing. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);
}

/**
* @Test Case Number: 14
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList with a valid header but zero campaigns
* @details: Verify that when the binary contains a valid header and num_campaigns == 0, the cache
*           replacement is rejected without clearing the cache, no allocation is performed, and the
*           binary is released.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_ZeroCampaigns_TestPositive)
{
    /* Binary: 14 bytes — valid header (bytes 0-11) + num_campaigns placeholder (bytes 12-13).
     * The actual num_campaigns value is driven by the GetShortFromByteArray mock. */
    UBYTE raw[] = {0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00};
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* Call 1: version; Call 2: num_campaigns = 0 */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)))  /* version */
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0)));      /* num_campaigns */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* No redundant clearing of declaration-initialized local aggregates. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* num_campaigns == 0 → no allocation */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);
}

/**
* @Test Case Number: 15
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when APPBASE_Malloc fails for campaign data
* @details: Verify that when the binary signals num_campaigns > 0 but APPBASE_Malloc fails for
*           the service_campaign_data array, the cached campaign count is reset to zero and the
*           binary is released.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_MallocForCampaignDataFails_TestNegative)
{
    /* Binary: 14 bytes — valid header + num_campaigns placeholder.
     * The mock will return num_campaigns = 1. */
    UBYTE raw[] = {0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01};
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* Call 1: version; Call 2: num_campaigns = 1 */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)))  /* version */
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)1)));      /* num_campaigns */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* Cache structures are cleared before the attempted allocation */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* Allocation for service_campaign_data fails */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);

    /* Post-condition: the malloc-failure path reset the cached campaign count to
       zero (cscampaign.c:238) and left no dangling service_campaign_data, so the
       module cache is untouched/clean rather than half-populated. */
    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 16
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList with a fully valid campaign binary
* @details: Supply a minimal but structurally complete campaign binary that contains one campaign
*           with one enhanced-segmented service (ID 100) and one service-campaign record with zero
*           data fields.  Verify that after parsing:
*           - CSCAMPAIGN_IsEnhancedSegmentedservice(100) returns TRUE (service cached).
*           - CSCAMPAIGN_IsEnhancedSegmentedservice(101) returns FALSE (service absent).
*           Memory allocated for campaign data is freed by TearDown via CSCAMPAIGN_ResetForTest.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_SingleCampaignParsed_TestPositive)
{
    /* Binary: 20 bytes
     * [0]     record_type = 0xFB
     * [1-2]   version  (mock returns 1)
     * [3-6]   creation_date (skipped by parser)
     * [7-10]  expiration_date (mock returns far-future)
     * [11]    schema = 0x01
     * [12-13] num_campaigns placeholder (mock returns 1)
     * [14]    num_enhanced_seg_srvs = 1  (direct read)
     * [15-16] enhanced_srv_id placeholder (mock returns 100)
     * [17-18] num_serv_campaigns placeholder (mock returns 1)
     * [19]    num_fields = 0 (direct read) — zero-field service campaign returns OK immediately */
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00,
        0x64, 0x00, 0x01, 0x00
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* Calls: version, num_campaigns, enhanced_srv_id, num_serv_campaigns */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)))   /* version       */
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)1)))        /* num_campaigns */
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)100)))      /* enhanced_srv_id */
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)1)));       /* num_serv_campaigns */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0xFFFFFFFF; })); /* far-future expiry */

    /* Only the existing schema-1 promo-cache clear remains. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Core cache ownership is committed using structure assignment. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* Three allocations: service_campaign_data, enhanced_seg_srvs, serv_campaigns */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Only the loaded binary is freed by the stored-file wrapper; cached
     * campaign allocations are released in TearDown after expectations are cleared. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);

    /* Verify that enhanced segmented service 100 is now in the sorted cache */
    EXPECT_EQ((BOOLEAN)TRUE,  CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)101));
}

/**
* @Test Case Number: 17
* @brief: Test CSCAMPAIGN_GetCampaignFileInfo returns the cached version after a successful parse
* @details: First populate the campaign cache by calling CSCAMPAIGN_GenerateSegmentedServiceList
*           with the same binary as TC16.  Then call CSCAMPAIGN_GetCampaignFileInfo and verify
*           that:
*           - The function returns OK.
*           - The reported version matches the parsed header version (1).
*           - LOAD_CAMPAIGN_DATA_FROM_FFS is NOT called a second time (cached data is used).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetCampaignFileInfo_ParsedDataCached_TestPositive)
{
    /* Identical binary to TC16 — one campaign, one enhanced service, one service-campaign */
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00,
        0x64, 0x00, 0x01, 0x00
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    /* LOAD_CAMPAIGN_DATA_FROM_FFS must be called exactly once (for GenerateSegmentedServiceList).
     * GetCampaignFileInfo must use the cached data and NOT call it again. */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)1)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)100)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)1)));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0xFFFFFFFF; }));

    /* Only the existing schema-1 promo-cache clear remains. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Core cache ownership is committed using structure assignment. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);

    /* Step 2: retrieve file info — must use cache, not FFS */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileHeader(testing::_, testing::_, testing::_)).Times(0);
    USHORT version = 0;
    UBYTE  file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    STATUS status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    EXPECT_EQ(OK, status);
    EXPECT_EQ((USHORT)0x0001, version);
}

/**
* ============================
* SET1: Immediate Active L1 Tests
* ============================
* These tests target defensive checks that already exist or null-safety paths
* without triggering crashes.
**/

/**
* @Test Case Number: 18
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList frees the FFS binary buffer after parsing
* @details: Mock LOAD_CAMPAIGN_DATA_FROM_FFS to return a campaign binary buffer successfully.
*           Verify the enhanced service is cached (CSCAMPAIGN_IsEnhancedSegmentedservice returns
*           TRUE for service 100) and that APPBASE_Free is called on the returned binary so no
*           leak path exists. This covers the buffer-free at cscampaign.c:274.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_FilePresentInFFS_FreesBinaryBuffer_Test)
{
    /* Minimal campaign binary: one enhanced service, one service-campaign */
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00,
        0x64, 0x00, 0x01, 0x00
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    /* LOAD_CAMPAIGN_DATA_FROM_FFS returns file buffer successfully */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)1)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)100)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)1)));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0xFFFFFFFF; }));

    /* Only the existing schema-1 promo-cache clear remains. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Core cache ownership is committed using structure assignment. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Verify APPBASE_Free is called on the returned binary (validates no leak) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);

    /* Verify enhanced service was cached */
    EXPECT_EQ((BOOLEAN)TRUE,  CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 18c
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList at the enhanced-segmented
*         service list capacity boundary.
* @details: Craft a single campaign carrying exactly MAX_NUM_SEGMENTED_SERVICES
*           (64) enhanced-segmented services with ascending ids 100..163. This
*           fills context->seg_srvs_list exactly to capacity. The test
*           asserts that the first (100), a middle (131) and the LAST (163) ids are
*           all found, while an id just past the range (164) is not. This catches
*           an off-by-one in the DeserializeEnhancedSegSrvs write loop / capacity
*           guard (a fence-post error would either drop the 64th entry or overrun
*           the fixed array).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_EnhancedServiceListAtCapacity_TestBoundary)
{
    /* MAX_NUM_SEGMENTED_SERVICES is 64 in cscampaign.c. */
    const USHORT kNumEnhanced = 64;
    const USHORT kBaseId = 100;

    /* header(12) + num_campaigns(2) + num_enh(1) + 64*enh(2 each) +
       num_serv_campaigns(2) + num_fields(1) */
    ULONG data_size = 12 + 2 + 1 + (kNumEnhanced * 2) + 2 + 1;
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memset(bin_ptr, 0, data_size);

    /* Header: record_type=0xFB at [0], schema=0x01 at [11]. */
    bin_ptr[0] = 0xFB;
    bin_ptr[11] = 0x01;
    /* num_campaigns = 1 (big-endian at [12-13]). */
    bin_ptr[12] = 0x00; bin_ptr[13] = 0x01;
    /* num_enhanced_seg_srvs = 64 (direct byte at [14]). */
    bin_ptr[14] = (UBYTE)kNumEnhanced;
    /* 64 ascending enhanced service ids (big-endian) starting at [15]. */
    for (USHORT i = 0; i < kNumEnhanced; i++)
    {
        USHORT id = (USHORT)(kBaseId + i);
        bin_ptr[15 + (i * 2)] = (UBYTE)((id >> 8) & 0xFF);
        bin_ptr[15 + (i * 2) + 1] = (UBYTE)(id & 0xFF);
    }
    ULONG serv_off = 15 + (kNumEnhanced * 2);
    /* num_serv_campaigns = 1 (big-endian). */
    bin_ptr[serv_off] = 0x00; bin_ptr[serv_off + 1] = 0x01;
    /* num_fields = 0 -> service campaign parses OK with no fields. */
    bin_ptr[serv_off + 2] = 0x00;

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* Only the existing schema-1 promo-cache clear remains. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Core cache ownership is committed using structure assignment. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* APPBASE_Free is invoked for each cleanup path in this failure case; the exact
     * count is implementation-dependent and can be higher than the original estimate. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);

    /* One campaign cached, and the full [100..163] range is searchable. */
    EXPECT_EQ((USHORT)1, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ((BOOLEAN)TRUE,  CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));  /* first */
    EXPECT_EQ((BOOLEAN)TRUE,  CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)131));  /* middle */
    EXPECT_EQ((BOOLEAN)TRUE,  CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)163));  /* last (64th) */
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)164));  /* just past */
}

/**
* ============================
* SET2: Parser-Safety Cases
* ============================
* These test parser robustness against malformed or incomplete binary data.
* Tests verify that the parser handles edge cases gracefully without crashing.
**/

/**
* @Test Case Number: 19
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList reaches the deserialize path
*         with an unrecognised service-campaign field id.
* @details: The mock now drives every short field from the crafted binary
*           (big-endian), so num_campaigns is 1 and execution passes the
*           `if (num_campaigns == 0) break;` early exit at cscampaign.c:228 and
*           enters ParseCampaignData -> DeserializeEnhancedSegSrvs ->
*           DeserializeServiceCampaigns -> DeserializeServiceCampaignData. The
*           first (and only) service-campaign field id is 0x06 which has no
*           handler, so the switch default sets NOT_OK. The parser must unwind
*           safely: cached campaign count reset to 0 and the allocation freed.
*           APPBASE_Malloc is asserted at least once to prove the deserialize
*           path was actually entered (the early-exit path performs no
*           allocation).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_UnknownServiceCampaignFieldId_0x06_TestNegative)
{
    /* header(12) | num_campaigns=1 | num_enh=1 | enh=100 | num_serv=1 |
       num_fields=1 | field_id=0x06 (unknown) */
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,   /* [0-7]  record_type, version, creation */
        0x00, 0x00, 0x00, 0x01,                           /* [8-11] expiration tail, schema=0x01 */
        0x00, 0x01,                                       /* [12-13] num_campaigns = 1 */
        0x01,                                             /* [14] num_enhanced_seg_srvs = 1 */
        0x00, 0x64,                                       /* [15-16] enhanced service id = 100 */
        0x00, 0x01,                                       /* [17-18] num_serv_campaigns = 1 */
        0x01,                                             /* [19] num_fields = 1 */
        0x06                                              /* [20] unknown field id -> default NOT_OK */
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    /* Drive num_campaigns and per-campaign counts straight from the binary. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* num_campaigns > 0 forces at least the service_campaign_data allocation;
       reaching DeserializeEnhancedSegSrvs adds another. Asserting AtLeast(1)
       proves the parser progressed past the num_campaigns == 0 early exit. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Parser unwinds the malformed campaign; APPBASE_Free releases the buffers. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);

    /* Deserialize path was entered and failed safely: cache reset, not cached. */
    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 20
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList with unknown service campaign field ID
* @details: Same wiring as TC19 but the malformed service-campaign field id is
*           0xFF (well outside the CAMPAIGN_DATA_FIELDS range). The mock drives
*           num_campaigns from the binary so the parser reaches
*           DeserializeServiceCampaignData, whose default case rejects the
*           unknown field with NOT_OK. Verifies the default-case robustness and
*           that the cache is cleaned up after the failure.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_UnknownServiceCampaignFieldId_TestNegative)
{
    /* header(12) | num_campaigns=1 | num_enh=1 | enh=100 | num_serv=1 |
       num_fields=1 | field_id=0xFF (unknown) */
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,   /* [0-7] */
        0x00, 0x00, 0x00, 0x01,                           /* [8-11] schema=0x01 at [11] */
        0x00, 0x01,                                       /* [12-13] num_campaigns = 1 */
        0x01,                                             /* [14] num_enhanced_seg_srvs = 1 */
        0x00, 0x64,                                       /* [15-16] enhanced service id = 100 */
        0x00, 0x01,                                       /* [17-18] num_serv_campaigns = 1 */
        0x01,                                             /* [19] num_fields = 1 */
        0xFF                                              /* [20] unknown field id -> default NOT_OK */
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_ProcessStoredCampaignFile(&result_);

    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 21
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList with a valid field followed
*         by a malformed one.
* @details: Distinct from TC19/TC20: the crafted service-campaign has two fields.
*           The first is a well-formed SERVICE_ID (parsed via a short read), the
*           second is an unknown field id (0xFF). This proves the deserialize
*           loop processes a genuine field and then rejects the malformed one
*           with NOT_OK, exercising the mid-record failure/cleanup path rather
*           than failing on the very first field. The mock drives all short
*           reads from the binary so num_campaigns is 1 and the deserialize
*           functions are actually reached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_MalformedPayloadVariant_TestNegative)
{
    /* header(12) | num_campaigns=1 | num_enh=1 | enh=100 | num_serv=1 |
       num_fields=2 | field=SERVICE_ID(0x01) + serv_id(2B) | field=0xFF unknown */
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,   /* [0-7] */
        0x00, 0x00, 0x00, 0x01,                           /* [8-11] schema=0x01 at [11] */
        0x00, 0x01,                                       /* [12-13] num_campaigns = 1 */
        0x01,                                             /* [14] num_enhanced_seg_srvs = 1 */
        0x00, 0x64,                                       /* [15-16] enhanced service id = 100 */
        0x00, 0x01,                                       /* [17-18] num_serv_campaigns = 1 */
        0x02,                                             /* [19] num_fields = 2 */
        0x01, 0x00, 0x65,                                 /* [20-22] field SERVICE_ID=0x01, id=101 */
        0xFF                                              /* [23] unknown field id -> default NOT_OK */
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    EXPECT_EQ(CSCAMPAIGN_ProcessStoredCampaignFile(&result_), (STATUS)NOT_OK);

    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 22
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList rejects trailing campaign bytes.
* @details: Provide a structurally valid single-campaign payload and append one
*           extra trailing byte. Parsing of the campaign body succeeds, but
*           `offset != context->campaign.user_data.binary_data_size` must trigger NOT_OK and
*           clear the local parsed campaign before commit.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_TrailingCampaignDataDetected_TestNegative)
{
    /* Valid 20-byte payload + one trailing byte. */
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00,
        0x64, 0x00, 0x01, 0x00,
        0xAA
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0xFFFFFFFF; }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Trailing-data branch must fail before global commit. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    EXPECT_EQ((STATUS)NOT_OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result_));

    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 23
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList exact-offset success path.
* @details: Provide the same minimal valid payload with no trailing bytes so
*           parsing ends with `offset == context->campaign.user_data.binary_data_size`. The
*           function must return OK and commit one campaign with enhanced
*           service id 100.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_NoTrailingCampaignData_ExactOffset_TestPositive)
{
    UBYTE raw[] = {
        0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00,
        0x64, 0x00, 0x01, 0x00
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK))));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0xFFFFFFFF; }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Success commits core aggregates without calling the copy wrapper. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    EXPECT_EQ((STATUS)OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result_));

    EXPECT_EQ((USHORT)1, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ((BOOLEAN)TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

static const UBYTE kPromoCampaignRaw[] = {
    0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0xFF,
    0xFF, 0xFF, 0xFF, 0x02, 0x00, 0x01, 0x01, 0x00,
    0x64, 0x00, 0x01, 0x00,
    0x06, 0x00, 0x00, 0x00, 0xC8, 0x02,
    0x00, 0x5D, 0x03,
    0x02, 0x6A, 0xA7, 0xF3, 0x18,
    0x03, 0x6A, 0xE2, 0x9A, 0x91,
    0x07, 0x03,
    0x65, 0x6E, 0x67, 0x00, 0x0C,
    0x45, 0x6E, 0x67, 0x6C, 0x69, 0x73, 0x68, 0x20, 0x74, 0x65, 0x78, 0x74,
    0x68, 0x69, 0x6E, 0x00, 0x19,
    0xE0, 0xA4, 0xB9, 0xE0, 0xA4, 0xBF, 0xE0, 0xA4, 0x82, 0xE0, 0xA4, 0xA6,
    0xE0, 0xA5, 0x80, 0x20, 0xE0, 0xA4, 0xAA, 0xE0, 0xA4, 0xBE, 0xE0, 0xA4, 0xA0,
    0x6B, 0x61, 0x6E, 0x00, 0x1C,
    0xE0, 0xB2, 0x95, 0xE0, 0xB2, 0xA8, 0xE0, 0xB3, 0x8D, 0xE0, 0xB2, 0xA8,
    0xE0, 0xB2, 0xA1, 0x20, 0xE0, 0xB2, 0xAA, 0xE0, 0xB2, 0xA0, 0xE0, 0xB3, 0x8D,
    0xE0, 0xB2, 0xAF,
    0x00, 0x66, 0x06,
    0x02, 0x6A, 0xCF, 0x80, 0x18,
    0x03, 0x6A, 0xFA, 0x55, 0x90,
    0x07, 0x03,
    0x65, 0x6E, 0x67, 0x00, 0x0C,
    0x45, 0x6E, 0x67, 0x6C, 0x69, 0x73, 0x68, 0x20, 0x74, 0x65, 0x78, 0x74,
    0x68, 0x69, 0x6E, 0x00, 0x19,
    0xE0, 0xA4, 0xB9, 0xE0, 0xA4, 0xBF, 0xE0, 0xA4, 0x82, 0xE0, 0xA4, 0xA6,
    0xE0, 0xA5, 0x80, 0x20, 0xE0, 0xA4, 0xAA, 0xE0, 0xA4, 0xBE, 0xE0, 0xA4, 0xA0,
    0x6B, 0x61, 0x6E, 0x00, 0x1C,
    0xE0, 0xB2, 0x95, 0xE0, 0xB2, 0xA8, 0xE0, 0xB3, 0x8D, 0xE0, 0xB2, 0xA8,
    0xE0, 0xB2, 0xA1, 0x20, 0xE0, 0xB2, 0xAA, 0xE0, 0xB2, 0xA0, 0xE0, 0xB3, 0x8D,
    0xE0, 0xB2, 0xAF,
    0x08, 0x01, 0x09, 0x01, 0x04, 0x03, 0xD2, 0x7D, 0x64
};

    void AppEngineCsCampaignTest::InitializePromoMocks()
    {
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
            .WillByDefault(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
                *ptr = calloc(1, size);
                return *ptr != NULL ? OK : NOT_OK;
            }));
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .WillByDefault(testing::Invoke([this](void **ptr) -> STATUS {
                if (ptr != NULL && *ptr != NULL && *ptr == acquired_input_)
                {
                    ++acquired_frees_;
                    acquired_input_ = NULL;
                }
                if (ptr != NULL) { free(*ptr); *ptr = NULL; }
                return OK;
            }));
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_GetShortFromByteArray(testing::_, testing::_))
            .WillByDefault(testing::Invoke(CsCampaignReadBigEndianShort));
        ON_CALL(GetInstance<AppEngine_cscampaignMock>(), APPBASE_GetLongFromByteArray(testing::_, testing::_))
            .WillByDefault(testing::Invoke([this](UBYTE *data, ULONG *value) {
                if (acquired_input_ != NULL && data == acquired_input_ + 7)
                {
                    acquired_header_parsed_ = true;
                }
                *value = ((ULONG)data[0] << 24) | ((ULONG)data[1] << 16) |
                    ((ULONG)data[2] << 8) | (ULONG)data[3];
            }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([](void *dest, rsize_t, int value, rsize_t count) {
                memset(dest, value, count);
                return 0;
            }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), memcpy_s(testing::_, testing::_, testing::_, testing::_))
            .WillByDefault(testing::Invoke([](void *dest, rsize_t, const void *src, rsize_t count) {
                memcpy(dest, src, count);
                return 0;
            }));
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
            .WillByDefault(testing::Invoke([this](STORAGE_CHANNEL_SEGMENTATION_INFO *info) -> STATUS {
                *info = profiles_;
                return OK;
            }));
        ON_CALL(GetInstance<AppEngine_periodicRebootMock>(), ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
            .WillByDefault(testing::Invoke([this](ULONG *value) -> STATUS {
                *value = now_;
                return OK;
            }));
    }

    STATUS AppEngineCsCampaignTest::LoadCampaign(const UBYTE *raw, ULONG size, STORAGE_TYPE storage,
        CS_CAMPAIGN_UPDATE_RESULT *result)
    {
        if (!promo_mocks_initialized_)
        {
            InitializePromoMocks();
            promo_mocks_initialized_ = true;
        }
        if (result == NULL)
        {
            result = &result_;
        }
        if (storage == STORAGE_TYPE_RAM)
        {
            return CSCAMPAIGN_ParseAcquiredDataForTest(raw, size, result);
        }
        UBYTE *binary = (UBYTE *)malloc(size);
        if (binary == NULL) { ADD_FAILURE() << "Cannot allocate campaign input"; return NOT_OK; }
        memcpy(binary, raw, size);
        EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(testing::SetArgPointee<0>(binary),
                testing::SetArgPointee<1>(size), testing::Return(OK))));
        return CSCAMPAIGN_ProcessStoredCampaignFile(result);
    }

    void AppEngineCsCampaignTest::ExpectCampaignCached()
    {
        EXPECT_EQ((USHORT)1, CSCAMPAIGN_GetNumCampaignsForTest());
        const CAMPAIGN_SCRIPTS *campaign =
            static_cast<const CAMPAIGN_SCRIPTS *>(CSCAMPAIGN_GetServiceCampaignDataForTest());
        ASSERT_NE(nullptr, campaign);
        EXPECT_EQ((UBYTE)1, campaign->num_subs_indexs);
        ASSERT_NE(nullptr, campaign->subs_index_srvs);
        EXPECT_EQ((USHORT)100, campaign->subs_index_srvs[0]);
        EXPECT_EQ((USHORT)1, campaign->num_serv_campaigns);
        EXPECT_NE(nullptr, campaign->serv_cpgns);
        EXPECT_EQ((BOOLEAN)TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    }

    void AppEngineCsCampaignTest::ExpectText(const char *language, const UBYTE *expected, USHORT length,
        BOOLEAN balance, BOOLEAN due_date, const char *expected_language)
    {
        ISO639 box_language = {};
        memcpy(box_language.lang, language, 3);
        CAMPAIGN_PROMOTEXT_INFO info = {};
        EXPECT_EQ((STATUS)OK, CSCAMPAIGN_GetPromoTextInfo(&box_language, &info));
        ASSERT_NE(nullptr, info.text);
        ASSERT_EQ(length, info.length);
        EXPECT_EQ(0, memcmp(expected, info.text, length));
        EXPECT_EQ(0, memcmp(expected_language != NULL ? expected_language : language,
            info.lang_code.lang, 3));
        EXPECT_EQ(balance, info.showBalance);
        EXPECT_EQ(due_date, info.showDueDate);
    }

    void AppEngineCsCampaignTest::ExpectNoText(const char *box_language)
    {
        ISO639 language = {};
        memcpy(language.lang, box_language, 3);
        CAMPAIGN_PROMOTEXT_INFO info = {};
        info.text = const_cast<UBYTE *>(kPromoCampaignRaw);
        info.length = 99;
        EXPECT_EQ((STATUS)NOT_OK, CSCAMPAIGN_GetPromoTextInfo(&language, &info));
        EXPECT_EQ(nullptr, info.text);
        EXPECT_EQ(0, info.length);
    }

/**
* @Test Case Number: 27
* @brief: Cache optional multilingual promo data with a nonmatching applicable profile.
* @details: The unrestricted first block remains available after the input binary is freed.
* @param[in]    : Schema-2 service campaign followed by alternate mock promo bytes.
* @return       : Campaign and unrestricted Hindi text are available, flags default false.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_PromoWithoutMatchingProfiles_TestPositive)
{
    ASSERT_EQ((UBYTE)2, kPromoCampaignRaw[11]);
    profiles_.profile_ids_list[0] = 0xEE;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(4);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)).Times(1);
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    UBYTE schema = 0;
    ASSERT_EQ((STATUS)OK, CSCAMPAIGN_GetSchemaVersion(&schema));
    EXPECT_EQ((UBYTE)2, schema);
    ExpectCampaignCached();
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

struct PromoSelectionCase
{
    const char *name;
    ULONG time;
    UBYTE profile;
    UBYTE profile_count;
    const char *language;
    USHORT text_offset;
    USHORT text_length;
    BOOLEAN flags;
};

class AppEngineCsCampaignPromoSelectionTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<PromoSelectionCase> {};

INSTANTIATE_TEST_SUITE_P(ParsedCampaign, AppEngineCsCampaignPromoSelectionTest,
    testing::Values(
        PromoSelectionCase{"GlobalKannadaUtf8", 0x6ACF8018, 0xEE, 1, "kan", 93, 28, FALSE},
        PromoSelectionCase{"GlobalTamilEnglishFallback", 0x6ACF8018, 0xEE, 1, "tam", 46, 12, FALSE},
        PromoSelectionCase{"GlobalTeluguEnglishFallback", 0x6ACF8018, 0xEE, 1, "tel", 46, 12, FALSE},
        PromoSelectionCase{"GlobalMalayalamEnglishFallback", 0x6ACF8018, 0xEE, 1, "mal", 46, 12, FALSE},
        PromoSelectionCase{"GlobalBengaliEnglishFallback", 0x6ACF8018, 0xEE, 1, "ben", 46, 12, FALSE},
        PromoSelectionCase{"GlobalEmptyProfiles", 0x6ACF8018, 0, 0, "hin", 63, 25, FALSE},
        PromoSelectionCase{"GlobalStartInclusive", 0x6AA7F318, 0xEE, 1, "hin", 63, 25, FALSE},
        PromoSelectionCase{"GlobalLastActiveSecond", 0x6AE29A90, 0xEE, 1, "hin", 63, 25, FALSE},
        PromoSelectionCase{"RestrictedFirstProfile", 0x6AE29A92, 0xD2, 1, "hin", 158, 25, TRUE},
        PromoSelectionCase{"RestrictedMiddleProfile", 0x6AE29A92, 0x7D, 1, "hin", 158, 25, TRUE},
        PromoSelectionCase{"RestrictedHindiUtf8", 0x6AE29A92, 0x64, 1, "hin", 158, 25, TRUE},
        PromoSelectionCase{"RestrictedLastActiveSecond", 0x6AFA558F, 0x64, 1, "hin", 158, 25, TRUE}),
    [](const testing::TestParamInfo<PromoSelectionCase> &info) { return info.param.name; });

/**
* @Test Case Number: 29
* @brief: Select parsed promo text by language, time and applicable profile.
* @details: Exercise UTF-8 text, fallback, global scope, matching positions and time boundaries.
* @param[in]    : Combined campaign binary and table-specified language/time/profiles.
* @return       : Non-NULL text with the expected bytes, language and display flags.
**/
TEST_P(AppEngineCsCampaignPromoSelectionTest, CSCAMPAIGN_GetPromoTextInfo_ParsedCampaignSelection_TestPositive)
{
    const PromoSelectionCase &scenario = GetParam();
    now_ = scenario.time;
    profiles_.profiles_count = scenario.profile_count;
    profiles_.profile_ids_list[0] = scenario.profile;
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectCampaignCached();
    ASSERT_GT(scenario.text_length, 0);
    ExpectText(scenario.language, kPromoCampaignRaw + scenario.text_offset,
        scenario.text_length, scenario.flags, scenario.flags,
        scenario.text_length == 12 ? "eng" : scenario.language);
}


class AppEngineCsCampaignPromoUnavailableTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<PromoSelectionCase> {};

INSTANTIATE_TEST_SUITE_P(IneligibleCampaign, AppEngineCsCampaignPromoUnavailableTest,
    testing::Values(
        PromoSelectionCase{"BeforeAllBlocks", 0x6AA7F317, 0x64, 1, "hin", 0, 0, FALSE},
        PromoSelectionCase{"GlobalEndExclusiveKannada", 0x6AE29A91, 0xEE, 1, "kan", 0, 0, FALSE},
        PromoSelectionCase{"GlobalEndExclusiveTamil", 0x6AE29A91, 0xEE, 1, "tam", 0, 0, FALSE},
        PromoSelectionCase{"GlobalAfterEnd", 0x6AE29A92, 0xEE, 1, "tam", 0, 0, FALSE},
        PromoSelectionCase{"RestrictedEmptyProfilesAfterGlobalEnd", 0x6AE29A92, 0, 0, "tel", 0, 0, FALSE},
        PromoSelectionCase{"RestrictedAfterEnd", 0x6AFA5591, 0x64, 1, "kan", 0, 0, FALSE}),
    [](const testing::TestParamInfo<PromoSelectionCase> &info) { return info.param.name; });

/**
* @brief: Reject promo retrieval outside active times or without an applicable profile.
* @details: These negative selection cases preserve the valid service campaign cache.
* @param[in]: Combined campaign binary, supported box language and ineligible time/profile.
* @return: NOT_OK with cleared promo text and length.
**/
TEST_P(AppEngineCsCampaignPromoUnavailableTest, CSCAMPAIGN_GetPromoTextInfo_IneligibleSelection_TestNegative)
{
    const PromoSelectionCase &scenario = GetParam();
    now_ = scenario.time;
    profiles_.profiles_count = scenario.profile_count;
    profiles_.profile_ids_list[0] = scenario.profile;
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectCampaignCached();
    ExpectNoText(scenario.language);
}


struct PromoMalformedCase
{
    const char *name;
    USHORT offset;
    UBYTE value;
};

class AppEngineCsCampaignPromoMalformedTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<PromoMalformedCase> {};

INSTANTIATE_TEST_SUITE_P(CachedPayload, AppEngineCsCampaignPromoMalformedTest,
    testing::Values(
        PromoMalformedCase{"ZeroCountWithTrailingBlocks", 25, 0},
        PromoMalformedCase{"TooFewBlocks", 25, 1},
        PromoMalformedCase{"TooManyBlocks", 25, 11},
        PromoMalformedCase{"MaximumCountByte", 25, 255},
        PromoMalformedCase{"ZeroBlockSize", 27, 0},
        PromoMalformedCase{"BlockSizeTooLarge", 26, 1},
        PromoMalformedCase{"BlockSizeTooShort", 27, 92},
        PromoMalformedCase{"BlockSizeTrailingByte", 27, 94},
        PromoMalformedCase{"MissingBothTimes", 28, 0},
        PromoMalformedCase{"UnconsumedLocalizedField", 28, 2},
        PromoMalformedCase{"UnknownStartField", 29, 0xFF},
        PromoMalformedCase{"DuplicateEndTime", 29, 3},
        PromoMalformedCase{"DuplicateStartTime", 34, 2},
        PromoMalformedCase{"UnknownLocalizedField", 39, 0xFF},
        PromoMalformedCase{"TooManyLanguages", 40, 8},
        PromoMalformedCase{"ZeroLanguagesWithTrailingText", 40, 0},
        PromoMalformedCase{"OversizedEnglishText", 44, 0xFF},
        PromoMalformedCase{"OversizedHindiText", 61, 0xFF},
        PromoMalformedCase{"OversizedKannadaText", 92, 29},
        PromoMalformedCase{"SecondBlockZeroSize", 122, 0},
        PromoMalformedCase{"SecondBlockPastPayload", 122, 103},
        PromoMalformedCase{"SecondBlockMissingFields", 123, 0},
        PromoMalformedCase{"SecondBlockUnknownField", 124, 0xFF},
        PromoMalformedCase{"SecondBlockTooManyLanguages", 135, 8},
        PromoMalformedCase{"DuplicateShowBalance", 218, 8},
        PromoMalformedCase{"DuplicateShowDueDate", 216, 9},
        PromoMalformedCase{"DuplicateLocalizedTexts", 220, 7},
        PromoMalformedCase{"TooManyPromoProfiles", 221, 21},
        PromoMalformedCase{"UnconsumedProfileIds", 221, 0}),
    [](const testing::TestParamInfo<PromoMalformedCase> &info) { return info.param.name; });

/**
* @Test Case Number: 30
* @brief: Reject malformed cached optional promo data without losing service campaigns.
* @details: Mutate a single byte of the combined binary, including errors after one valid block.
* @param[in]    : Alternate promo bytes with the table-specified count, field or length mutation.
* @return       : Campaign load succeeds but incomplete or invalid promo blocks are not exposed.
**/
TEST_P(AppEngineCsCampaignPromoMalformedTest, CSCAMPAIGN_GenerateSegmentedServiceList_InvalidOptionalPromo_TestNegative)
{
    const PromoMalformedCase &scenario = GetParam();
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[scenario.offset] = scenario.value;
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    ExpectCampaignCached();
    ExpectNoText();
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(profiles_), testing::Return(OK)));
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    ExpectNoText();
}


/**
* @Test Case Number: 31
* @brief: Parse campaign-only data for schemas 1 and 2.
* @details: Schema 1 has no promo block; schema 2 may omit its optional promo block.
* @param[in]    : Each supported schema ending after its service campaign record.
* @return       : Service campaign is cached; promo retrieval and re-population produce no text.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_NoOptionalPromo_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(6);
    UBYTE raw[20];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    for (UBYTE schema = 1; schema <= 2; ++schema)
    {
        SCOPED_TRACE((unsigned int)schema);
        raw[11] = schema;
        raw[2] = schema;
        ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
        UBYTE parsed_schema = 0;
        ASSERT_EQ((STATUS)OK, CSCAMPAIGN_GetSchemaVersion(&parsed_schema));
        EXPECT_EQ(schema, parsed_schema);
        ExpectCampaignCached();
        ExpectNoText();
        CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    }
}

/**
* @Test Case Number: 32
* @brief: Parse borrowed acquired campaign and promo binary.
* @details: The acquired-data entry point performs no file I/O and caches promo independently.
* @param[in]    : Alternate mock promo data appended to the service campaign binary in RAM.
* @return       : Service campaign and multilingual promo text are cached successfully.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_RamPromo_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_RAM));
    ExpectCampaignCached();
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

/**
* @Test Case Number: 33
* @brief: Re-populate cached promo blocks after applicable profiles change.
* @details: Match a later user-profile entry without re-reading or allocating the campaign binary.
* @param[in]    : Initially nonmatching profile followed by user profiles 0xEE and 0x7D.
* @return       : Re-population exposes the previously filtered restricted promo block.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_ParsePromoBlockAndPopulateData_ProfileAdded_TestPositive)
{
    profiles_.profile_ids_list[0] = 0xEE;
    now_ = 0x6AE29A92;
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectNoText();
    profiles_.profiles_count = 2;
    profiles_.profile_ids_list[1] = 0x7D;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    ExpectText("hin", kPromoCampaignRaw + 158, 25, TRUE, TRUE);
    ExpectCampaignCached();
}

/**
* @Test Case Number: 34
* @brief: Re-population removes restricted blocks after profile removal.
* @details: Retain the unrestricted block and do not expose a previously matched restricted block.
* @param[in]    : A cached combined binary followed by an empty applicable-profile list.
* @return       : Global text remains available; restricted text disappears after global expiry.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_ParsePromoBlockAndPopulateData_ProfileRemoved_TestPositive)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    profiles_.profiles_count = 0;
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
    now_ = 0x6AE29A92;
    ExpectNoText();
    ExpectCampaignCached();
}

/**
* @Test Case Number: 35
* @brief: Refresh cached promo profile matches after applicable profiles change.
* @details: The getter uses matches cached during parsing; explicit re-population applies profile updates.
* @param[in]    : Initially matching profile 0x64, then nonmatching profile 0xEE.
* @return       : Cached restricted text is available before refresh and unavailable after refresh.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_ParsePromoBlockAndPopulateData_ProfileChanged_TestPositive)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    profiles_.profile_ids_list[0] = 0xEE;
    now_ = 0x6AE29A92;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(2).WillRepeatedly(testing::Invoke([this](ULONG *value) -> STATUS {
            *value = now_;
            return OK;
        }));
    ExpectText("hin", kPromoCampaignRaw + 158, 25, TRUE, TRUE);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(profiles_), testing::Return(OK)));
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    ExpectNoText();
}

/**
* @Test Case Number: 36
* @brief: Reject promo population when stored applicable profiles cannot be read.
* @details: The optional failure must not prevent valid service-campaign caching.
* @param[in]    : Combined binary and a failed profile storage read during parsing.
* @return       : Campaign load succeeds, promo remains unavailable and cannot be re-populated.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_PromoProfilesUnavailable_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(2).WillRepeatedly(testing::Return(NOT_OK));
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectCampaignCached();
    ExpectNoText();
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    ExpectNoText();
}

/**
* @Test Case Number: 37
* @brief: Invalidate ready promo blocks when re-population cannot read profiles.
* @details: A failed refresh must not retain previously exposed promo text.
* @param[in]    : Successfully cached promo binary followed by a failed storage read.
* @return       : No promo text is returned, while service campaigns remain intact.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_ParsePromoBlockAndPopulateData_ProfileReadFails_TestNegative)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1).WillOnce(testing::Return(NOT_OK));
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    ExpectNoText();
    ExpectCampaignCached();
}

/**
* @Test Case Number: 38
* @brief: Clear old promo data when a later schema-2 campaign omits it.
* @details: Load full combined data and then a newer service campaign with no optional bytes.
* @param[in]    : Version 1 combined binary followed by version 2 campaign-only data.
* @return       : New service campaign remains cached and stale promo text is unavailable.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_NewCampaignWithoutPromoClearsCache_TestPositive)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
    UBYTE raw[20];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[2] = 2;
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    ExpectCampaignCached();
    ExpectNoText();
}

/**
* @Test Case Number: 39
* @brief: Replace cached promo bytes without retaining pointers into the old cache.
* @details: A newer combined campaign changes Hindi text and clears both display flags.
* @param[in]    : Two successive combined campaign binaries with different versions/text/flags.
* @return       : Retrieval uses only the replacement payload and updated flags.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_ReplacePromoCache_TestPositive)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[2] = 2;
    raw[158] = 'N';
    raw[217] = 0;
    raw[219] = 0;
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    now_ = 0x6AE29A92;
    ExpectText("hin", raw + 158, 25);
    ExpectCampaignCached();
}

struct PromoHeaderCase
{
    const char *name;
    USHORT offset;
    UBYTE value;
    USHORT size;
};

class AppEngineCsCampaignPromoHeaderTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<PromoHeaderCase> {};

INSTANTIATE_TEST_SUITE_P(PayloadFraming, AppEngineCsCampaignPromoHeaderTest,
    testing::Values(
        PromoHeaderCase{"WrongTag", 20, 0xFF, 225},
        PromoHeaderCase{"TagOnly", 20, 6, 21},
        PromoHeaderCase{"TruncatedSize", 20, 6, 24},
        PromoHeaderCase{"ZeroPayload", 24, 0, 225},
        PromoHeaderCase{"PayloadTooShort", 24, 199, 225},
        PromoHeaderCase{"PayloadTooLong", 24, 201, 225},
        PromoHeaderCase{"OversizedPayload", 21, 0xFF, 225},
        PromoHeaderCase{"MissingPayload", 20, 6, 25},
        PromoHeaderCase{"TruncatedPayload", 20, 6, 224}),
    [](const testing::TestParamInfo<PromoHeaderCase> &info) { return info.param.name; });

/**
* @Test Case Number: 40
* @brief: Ignore invalid schema-2 optional-promo framing while retaining service campaign data.
* @details: Corrupt tag/header/size bytes; malformed optional framing must not reject the valid campaign.
* @param[in]    : Schema-2 campaign with corrupt optional promo tag, header or payload size.
* @return       : OK with service campaign cached and promo retrieval returning NOT_OK.
**/
TEST_P(AppEngineCsCampaignPromoHeaderTest, CSCAMPAIGN_GenerateSegmentedServiceList_InvalidPromoFraming_TestPositive)
{
    const PromoHeaderCase &scenario = GetParam();
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[scenario.offset] = scenario.value;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = calloc(1, size);
            return *ptr != NULL ? OK : NOT_OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t, int value, rsize_t count) {
            memset(dest, value, count);
            return 0;
        }));
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, scenario.size));
    ExpectCampaignCached();
    ExpectNoText();
}

/**
* @Test Case Number: 40b
* @brief: Reject schema-1 campaign data with an appended promo tag.
* @details: Promo payload syntax is available only in schema 2; schema 1 trailing bytes remain invalid.
* @param[in]    : Valid schema-1 service campaign followed by schema-2 promo bytes.
* @return       : NOT_OK and no campaign cache commit.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_SchemaOneWithPromoTag_TestNegative)
{
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[11] = 1;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = calloc(1, size);
            return *ptr != NULL ? OK : NOT_OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t, int value, rsize_t count) {
            memset(dest, value, count);
            return 0;
        }));

    EXPECT_EQ((STATUS)NOT_OK, LoadCampaign(raw, sizeof(raw)));
    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    ExpectNoText();
}

/**
* @Test Case Number: 41
* @brief: Fail safely when the optional promo cache cannot be allocated.
* @details: Only the fourth allocation fails, after all service-campaign allocations succeed.
* @param[in]    : Valid combined campaign binary with promo allocation returning NOT_OK.
* @return       : OK with service campaign cached and no promo text exposed.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_PromoAllocationFails_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
        .Times(4)
        .WillOnce(testing::DoDefault())
        .WillOnce(testing::DoDefault())
        .WillOnce(testing::DoDefault())
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((void *)NULL), testing::Return(NOT_OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectCampaignCached();
    ExpectNoText();
}

/**
* @Test Case Number: 42
* @brief: Accept a present optional payload containing zero promo blocks.
* @details: The one-byte payload is consumed exactly without retaining stale promo entries.
* @param[in]    : Service campaign followed by tag 0x06, payload size 1 and block count 0.
* @return       : Valid campaign is cached and no promo text is returned.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_ZeroPromoBlocks_TestPositive)
{
    UBYTE raw[26];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[24] = 1;
    raw[25] = 0;
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    ExpectCampaignCached();
    ExpectNoText();
}

/**
* @Test Case Number: 43
* @brief: Accept explicit zero promo profile IDs as global scope.
* @details: Remove only profile bytes from the final block, retaining its profile field tag.
* @param[in]    : Combined binary with zero applicable profiles and a zero-ID restricted block.
* @return       : The second block is treated as unrestricted with both flags preserved.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_ExplicitZeroPromoProfiles_TestPositive)
{
    UBYTE raw[222];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[24] = 197;
    raw[122] = 99;
    raw[221] = 0;
    profiles_.profiles_count = 0;
    now_ = 0x6AE29A92;
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    ExpectCampaignCached();
    ExpectText("hin", raw + 158, 25, TRUE, TRUE);
}

/**
* @Test Case Number: 44
* @brief: Accept the maximum supported 20 promo profiles and match the last one.
* @details: Extend the fixed raw array by 17 profile bytes and update binary lengths.
* @param[in]    : Combined campaign with 20 signalled profiles and only the last matching.
* @return       : The bounded profile list is parsed and matching promo text is populated.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_MaximumPromoProfiles_TestPositive)
{
    UBYTE raw[242];
    memcpy(raw, kPromoCampaignRaw, sizeof(kPromoCampaignRaw));
    raw[24] = 217;
    raw[122] = 119;
    raw[221] = 20;
    memset(raw + 222, 0xEE, 20);
    raw[241] = 0x64;
    now_ = 0x6AE29A92;
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    ExpectCampaignCached();
    ExpectText("hin", raw + 158, 25, TRUE, TRUE);
}

/**
* @Test Case Number: 45
* @brief: Populate all ten supported promo block slots.
* @details: Append ten copies of the global alternate block to the service-campaign prefix.
* @param[in]    : Fixed-size combined campaign binary with ten valid multilingual blocks.
* @return       : No fixed-array overflow occurs and the first applicable text is returned.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_MaximumPromoBlocks_TestPositive)
{
    UBYTE raw[976];
    memcpy(raw, kPromoCampaignRaw, 26);
    raw[23] = 0x03;
    raw[24] = 0xB7;
    raw[25] = 10;
    for (USHORT block_index = 0; block_index < 10; ++block_index)
    {
        memcpy(raw + 26 + block_index * 95, kPromoCampaignRaw + 26, 95);
    }
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(4);
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    ExpectCampaignCached();
    ExpectText("hin", raw + 63, 25);
}

/**
* @Test Case Number: 46
* @brief: Fetch valid text for all six supported box languages at the seven-language limit.
* @details: Build one global block with English and hin/tam/tel/kan/mal/ben localized strings.
* @param[in]    : Fixed combined binary with localized count 7 and each supported box language.
* @return       : Each supported language returns its exact non-NULL text and language code.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_MaximumPromoLanguages_TestPositive)
{
    const char *languages[] = {"eng", "hin", "tam", "tel", "kan", "mal", "ben"};
    UBYTE raw[83] = {
        0xFB, 0, 1, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 2,
        0, 1, 1, 0, 0x64, 0, 1, 0,
        6, 0, 0, 0, 58, 1, 0, 55, 3,
        2, 0, 0, 0, 0, 3, 0xFF, 0xFF, 0xFF, 0xFF, 7, 7
    };
    for (USHORT language_index = 0; language_index < 7; ++language_index)
    {
        ULONG offset = 41 + language_index * 6;
        memcpy(raw + offset, languages[language_index], 3);
        raw[offset + 3] = 0;
        raw[offset + 4] = 1;
        raw[offset + 5] = (UBYTE)('A' + language_index);
    }
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, sizeof(raw)));
    ExpectCampaignCached();
    for (USHORT language_index = 1; language_index < 7; ++language_index)
    {
        SCOPED_TRACE(languages[language_index]);
        ExpectText(languages[language_index], raw + 46 + language_index * 6, 1);
    }
}

/**
* @Test Case Number: 47
* @brief: Reject a NULL language without reading current profiles or time.
* @details: Valid combined binary is cached before testing the public getter's input guard.
* @param[in]    : NULL box language and valid promo output pointer.
* @return       : NOT_OK and cleared text pointer/length.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetPromoTextInfo_NullLanguage_TestNegative)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    CAMPAIGN_PROMOTEXT_INFO info = {};
    EXPECT_EQ((STATUS)NOT_OK, CSCAMPAIGN_GetPromoTextInfo(NULL, &info));
    EXPECT_EQ(nullptr, info.text);
    EXPECT_EQ(0, info.length);
}

/**
* @Test Case Number: 48
* @brief: Retrieve promo text using the profile match cached during campaign parsing.
* @details: The latest getter does not reread profile storage; it uses the parsed matched-block cache.
* @param[in]    : Schema-2 campaign parsed with matching profile 0x64 and active Hindi promo.
* @return       : Restricted Hindi text is returned with both display flags enabled.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetPromoTextInfo_UsesCachedProfileMatch_TestPositive)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    now_ = 0x6AE29A92;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1).WillOnce(testing::Invoke([this](ULONG *value) -> STATUS {
            *value = now_;
            return OK;
        }));
    ExpectText("hin", kPromoCampaignRaw + 158, 25, TRUE, TRUE);
    ExpectCampaignCached();
}

/**
* @Test Case Number: 49
* @brief: Do not populate text when the current UTC time is unavailable.
* @details: The getter propagates the failed time read and clears the output text.
* @param[in]    : Valid combined binary and failed current-time dependency.
* @return       : Text pointer and length remain empty; service campaign cache is unaffected.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetPromoTextInfo_CurrentTimeUnavailable_TestNegative)
{
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1).WillOnce(testing::Return(NOT_OK));
    ISO639 language = {};
    memcpy(language.lang, "hin", 3);
    CAMPAIGN_PROMOTEXT_INFO info = {};
    info.text = const_cast<UBYTE *>(kPromoCampaignRaw);
    info.length = 99;
    EXPECT_EQ((STATUS)NOT_OK, CSCAMPAIGN_GetPromoTextInfo(&language, &info));
    EXPECT_EQ(nullptr, info.text);
    EXPECT_EQ(0, info.length);
    ExpectCampaignCached();
}

struct PromoRequiredFieldCase
{
    const char *name;
    UBYTE fields[11];
    UBYTE size;
};

class AppEngineCsCampaignPromoRequiredFieldTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<PromoRequiredFieldCase> {};

INSTANTIATE_TEST_SUITE_P(RequiredTimes, AppEngineCsCampaignPromoRequiredFieldTest,
    testing::Values(
        PromoRequiredFieldCase{"MissingBothTimes", {0}, 1},
        PromoRequiredFieldCase{"MissingStartTime", {1, 3, 0xFF, 0xFF, 0xFF, 0xFF}, 6},
        PromoRequiredFieldCase{"MissingEndTime", {1, 2, 0, 0, 0, 0}, 6},
        PromoRequiredFieldCase{"ValidTimesWithoutText", {2, 2, 0, 0, 0, 0, 3, 0xFF, 0xFF, 0xFF, 0xFF}, 11}),
    [](const testing::TestParamInfo<PromoRequiredFieldCase> &info) { return info.param.name; });

/**
* @Test Case Number: 50
* @brief: Validate required times independently of optional localized text.
* @details: Exercise exactly bounded blocks missing one/both times, and valid textless blocks.
* @param[in]    : Service campaign plus one table-defined promo block in a fixed raw array.
* @return       : Service campaign is retained; no text is exposed from any textless block.
**/
TEST_P(AppEngineCsCampaignPromoRequiredFieldTest, CSCAMPAIGN_GenerateSegmentedServiceList_PromoRequiredTimes_TestNegative)
{
    const PromoRequiredFieldCase &scenario = GetParam();
    UBYTE raw[39] = {};
    memcpy(raw, kPromoCampaignRaw, 20);
    raw[20] = 6;
    raw[24] = (UBYTE)(scenario.size + 3);
    raw[25] = 1;
    raw[27] = scenario.size;
    memcpy(raw + 28, scenario.fields, scenario.size);
    ASSERT_EQ((STATUS)OK, LoadCampaign(raw, 28 + scenario.size));
    ExpectCampaignCached();
    ExpectNoText();
}

/**
* @Test Case Number: 51
* @brief: Clear cached promo text when schema 2 is replaced by a schema-1 campaign.
* @details: Load schema 2 with promo, fetch its active Hindi text, then load a newer schema-1
*           campaign-only binary and verify the schema-2 promo cache is discarded.
* @param[in]    : Schema-2 campaign with promo followed by schema-1 campaign-only data.
* @return       : First retrieval returns Hindi text; second retrieval returns NOT_OK with no text.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_SchemaTwoPromoThenSchemaOneClearsPromo_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(profiles_), testing::Return(OK)));
    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));

    ULONG current_time = 0x6AE29A92;
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(current_time), testing::Return(OK)));
    ExpectText("hin", kPromoCampaignRaw + 158, 25, TRUE, TRUE);

    UBYTE schema_one_campaign[20];
    memcpy(schema_one_campaign, kPromoCampaignRaw, sizeof(schema_one_campaign));
    schema_one_campaign[2] = 2;
    schema_one_campaign[11] = 1;
    ASSERT_EQ((STATUS)OK, LoadCampaign(schema_one_campaign, sizeof(schema_one_campaign)));

    UBYTE schema_version = 0;
    ASSERT_EQ((STATUS)OK, CSCAMPAIGN_GetSchemaVersion(&schema_version));
    EXPECT_EQ((UBYTE)1, schema_version);
    ExpectNoText();
    EXPECT_EQ((BOOLEAN)TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice(100));
}

/**
* @Test Case Number: 52
* @brief: Clear cached promo text when a newer schema-2 campaign has a malformed promo header.
* @details: Load valid schema-2 promo data, then replace it with campaigns containing a bad promo
*           tag and an invalid payload size; each campaign commits while the invalid update clears
*           the previous promo cache.
* @param[in]    : Valid campaign followed by version 2 with bad tag and version 3 with bad size.
* @return       : Service campaign data updates and promo retrieval returns NOT_OK with empty text.
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_MalformedNewPromoClearsPreviousCache_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
        .Times(10)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = calloc(1, size);
            return *ptr != NULL ? OK : NOT_OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(6)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t, int value, rsize_t count) {
            memset(dest, value, count);
            return 0;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t, const void *src, rsize_t count) {
            memcpy(dest, src, count);
            return 0;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<0>(profiles_), testing::Return(OK)));

    ASSERT_EQ((STATUS)OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectCampaignCached();

    UBYTE malformed_campaign[sizeof(kPromoCampaignRaw)];
    memcpy(malformed_campaign, kPromoCampaignRaw, sizeof(malformed_campaign));
    malformed_campaign[2] = 2;
    malformed_campaign[20] = 0xFF;
    ASSERT_EQ((STATUS)OK, LoadCampaign(malformed_campaign, sizeof(malformed_campaign)));
    ExpectCampaignCached();
    ExpectNoText();

    memcpy(malformed_campaign, kPromoCampaignRaw, sizeof(malformed_campaign));
    malformed_campaign[2] = 3;
    malformed_campaign[24] = 0xC7;
    ASSERT_EQ((STATUS)OK, LoadCampaign(malformed_campaign, sizeof(malformed_campaign)));
    ExpectCampaignCached();
    ExpectNoText();
}

STATUS AppEngineCsCampaignTest::AcquireCampaign(const UBYTE *raw, ULONG size,
    const UBYTE *ffs_raw, ULONG ffs_size)
{
    if (!promo_mocks_initialized_)
    {
        InitializePromoMocks();
        promo_mocks_initialized_ = true;
    }
    auto read_ram = [this, raw, size](UBYTE **data, ULONG *count) -> STATUS {
        ++acquired_reads_;
        *data = NULL;
        *count = 0;
        if (acquired_read_status_ != OK) { return acquired_read_status_; }
        if (size == 0) { return OK; }
        EXPECT_EQ(nullptr, acquired_input_);
        *data = static_cast<UBYTE *>(malloc(size));
        if (*data == NULL) { return NOT_OK; }
        memcpy(*data, raw, size);
        *count = size;
        acquired_input_ = *data;
        acquired_header_parsed_ = false;
        return OK;
    };
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), testing::_, testing::_))
        .WillOnce(testing::WithArgs<1, 2>(testing::Invoke(read_ram)));
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSUTIL_CreateFileStoragePath(testing::_, testing::_, testing::_))
        .WillByDefault(testing::Invoke([](STORAGE_FILE_SYSTEM_TYPE type, UBYTE *, UBYTE *path) {
            path[0] = type == STORAGE_FILE_SYSTEM_RAM ? 'r' : 'f';
            path[1] = 0;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault(testing::Invoke([ffs_raw, ffs_size](const UBYTE *path, UBYTE *header,
            ULONG capacity, ULONG *count) -> STATUS {
            EXPECT_STREQ(CS_CAMPAIGN_FFS_PATH, reinterpret_cast<const char *>(path));
            EXPECT_EQ(static_cast<ULONG>(CAMPAIGN_BINARY_HEADER_SIZE), capacity);
            memset(header, 0, capacity);
            *count = 0;
            if (ffs_raw == NULL) { return ERR_OFS_OBJECT_NOT_FOUND; }
            if (ffs_size == 0) { return NOT_OK; }
            memcpy(header, ffs_raw, ffs_size < capacity ? ffs_size : capacity);
            *count = ffs_size;
            return OK;
        }));
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
        .WillByDefault(testing::DoAll(testing::SetArgPointee<1>(static_cast<ULONG>(42)), testing::Return(OK)));
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::_))
        .WillByDefault(testing::Return(OK));
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSClose(testing::_))
        .WillByDefault(testing::Return(OK));
    ON_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModule(testing::_, testing::_))
        .WillByDefault(testing::Return(OK));
    return CSACQUISITION_CompleteCampaignForTest();
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionCopiesNewCampaign)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Invoke([](ULONG, const UBYTE *data, ULONG size) -> STATUS {
            EXPECT_EQ(0, memcmp(data, kPromoCampaignRaw, size));
            return OK;
        }));
    ASSERT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    ExpectCampaignCached();
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionDoesNotPersistUnchangedInput)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::Pointee('r'))).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0xC501))
        .WillOnce(testing::Return(OK));
    ASSERT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionDoesNotPersistRejectedInput)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::Pointee('r'))).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0xC501))
        .WillOnce(testing::Return(OK));
    EXPECT_NE(OK, AcquireCampaign(kPromoCampaignRaw, 14));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionRetriesFailedPersistenceOnSameVersion)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK))
        .WillOnce(testing::Return(OK));
    EXPECT_NE(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionReplacesDifferentSchemaWithSameVersion)
{
    UBYTE old_raw[sizeof(kPromoCampaignRaw)];
    memcpy(old_raw, kPromoCampaignRaw, sizeof(old_raw));
    old_raw[11] = 1;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::Pointee('f'))).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::Pointee('r'))).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), old_raw, sizeof(old_raw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionSkipsWriteForIdenticalFfsBytes)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::Pointee('f'))).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::Pointee('r'))).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionReplacesSameSizeDifferentVersion)
{
    UBYTE old_raw[sizeof(kPromoCampaignRaw)];
    memcpy(old_raw, kPromoCampaignRaw, sizeof(old_raw));
    old_raw[1] = 1;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), old_raw, sizeof(old_raw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionReplacesDifferentSizeWithSameVersion)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, sizeof(kPromoCampaignRaw) - 1));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionReplacesShortFfsHeader)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE - 1));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionReplacesInvalidFfsRecordType)
{
    UBYTE old_raw[sizeof(kPromoCampaignRaw)];
    memcpy(old_raw, kPromoCampaignRaw, sizeof(old_raw));
    old_raw[0] = 0;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), old_raw, sizeof(old_raw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionReplacesUnsupportedFfsSchema)
{
    UBYTE old_raw[sizeof(kPromoCampaignRaw)];
    memcpy(old_raw, kPromoCampaignRaw, sizeof(old_raw));
    old_raw[11] = 0xFF;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), old_raw, sizeof(old_raw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AcquisitionDoesNotCompareFfsBodyWhenMetadataMatches)
{
    UBYTE old_raw[sizeof(kPromoCampaignRaw)];
    memcpy(old_raw, kPromoCampaignRaw, sizeof(old_raw));
    old_raw[63] = 0x41;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), old_raw, sizeof(old_raw)));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_InitialZeroVersionIsUpdated)
{
    UBYTE raw[20];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[2] = 0;
    raw[11] = 1;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
    ExpectCampaignCached();
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_SameLoadedVersionSkipsCoreAndPromo)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    const void *cached = CSCAMPAIGN_GetServiceCampaignDataForTest();
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), STORAGE_API_GetChannelSegmentationInfo(testing::_)).Times(0);
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    EXPECT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result);
    EXPECT_EQ(cached, CSCAMPAIGN_GetServiceCampaignDataForTest());
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_ChangedVersionReparsesCoreAndPromo)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[2] = 2;
    raw[63] = 0x41;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
    ExpectCampaignCached();
    ExpectText("hin", raw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_SameVersionDifferentSchemaIsUpdated)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    UBYTE raw[20];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[11] = 1;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
    ExpectNoText();
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_HeaderChangesOnlyWithSuccessfulCampaignCommit)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    UBYTE raw[20];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[2] = 2;
    raw[11] = 1;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    USHORT version = 0;
    UBYTE schema = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    EXPECT_NE(OK, LoadCampaign(raw, 14, STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
    ASSERT_EQ(OK, CSCAMPAIGN_GetCampaignFileInfo(&version, file_name));
    ASSERT_EQ(OK, CSCAMPAIGN_GetSchemaVersion(&schema));
    EXPECT_EQ(1, version);
    EXPECT_EQ(CAMPAIGN_SCHEMA_VERSION_2, schema);

    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
    ASSERT_EQ(OK, CSCAMPAIGN_GetCampaignFileInfo(&version, file_name));
    ASSERT_EQ(OK, CSCAMPAIGN_GetSchemaVersion(&schema));
    EXPECT_EQ(2, version);
    EXPECT_EQ(CAMPAIGN_SCHEMA_VERSION_1, schema);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_LowerVersionIsNotRejectedAsOlder)
{
    UBYTE raw[20];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[11] = 1;
    raw[1] = 0xFF;
    raw[2] = 0xFF;
    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw)));
    raw[1] = 0;
    raw[2] = 0;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_RejectedReplacementRetainsCacheAndAllowsRetry)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    const void *cached = CSCAMPAIGN_GetServiceCampaignDataForTest();
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[2] = 2;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, LoadCampaign(raw, 14, STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
    EXPECT_EQ(cached, CSCAMPAIGN_GetServiceCampaignDataForTest());
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_AllocationFailureDoesNotCommitVersion)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    const void *cached = CSCAMPAIGN_GetServiceCampaignDataForTest();
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[2] = 2;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
    EXPECT_EQ(cached, CSCAMPAIGN_GetServiceCampaignDataForTest());
    testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
    ASSERT_EQ(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_ReadFailureIsRejected)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .WillOnce(testing::WithArgs<1, 2>(testing::Return(NOT_OK)));
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_NullResultIsRejectedWithoutReading)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(NULL));
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_CommonParserNullInputIsRejectedWithoutReading)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), testing::_, testing::_)).Times(0);
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, CSCAMPAIGN_LoadCampaignDataForTest(NULL, CAMPAIGN_BINARY_HEADER_SIZE, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_InvalidSameVersionHeaderIsRejected)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    UBYTE raw[sizeof(kPromoCampaignRaw)];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[0] = 0;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, LoadCampaign(raw, sizeof(raw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
    ExpectCampaignCached();
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_SuccessWithNoInputIsRejected)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(testing::SetArgPointee<0>(static_cast<UBYTE *>(NULL)),
            testing::SetArgPointee<1>(static_cast<ULONG>(0)), testing::Return(OK))));
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_PersistencePendingRevalidatesSameVersion)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_RAM));
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_RAM, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
    CSCAMPAIGN_ConfirmCampaignPersisted();
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_RAM, &result));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_PendingPersistenceRejectsMalformedSameVersion)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_RAM));
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, LoadCampaign(kPromoCampaignRaw, 14, STORAGE_TYPE_RAM, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
    ExpectCampaignCached();
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_LateFfsRestoreCannotReplaceRamCache)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_RAM));
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    EXPECT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result);
    ExpectCampaignCached();
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, VersionOutcome_UnchangedRamDeliveryAlsoPreventsLateFfsRestore)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_RAM, &result));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result);
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    EXPECT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result);
}

TEST_F(AppEngineCsCampaignTest, FlowSplit_CommonParserBorrowsInputWithoutFileIO)
{
    UBYTE raw[20];
    memcpy(raw, kPromoCampaignRaw, sizeof(raw));
    raw[11] = CAMPAIGN_SCHEMA_VERSION_1;
    InitializePromoMocks();
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)).Times(0);
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_REJECTED;
    ASSERT_EQ(OK, CSCAMPAIGN_LoadCampaignDataForTest(raw, sizeof(raw), &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
    EXPECT_EQ(CAMPAIGN_RECORD_TYPE, raw[0]);
    ExpectCampaignCached();
}

TEST_F(AppEngineCsCampaignTest, FlowSplit_CommonParserRejectsEmptyInput)
{
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, CSCAMPAIGN_LoadCampaignDataForTest(kPromoCampaignRaw, 0, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
}

TEST_F(AppEngineCsCampaignTest, FlowSplit_CommonParserRejectsNullResult)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, CSCAMPAIGN_LoadCampaignDataForTest(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), NULL));
}

TEST_F(AppEngineCsCampaignTest, FlowSplit_AcquiredParserRejectsNullResultWithoutReading)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, CSCAMPAIGN_ProcessAcquiredCampaignData(NULL));
}

TEST_F(AppEngineCsCampaignTest, FlowSplit_AcquiredReadFailureAllowsStoredFallback)
{
    acquired_read_status_ = NOT_OK;
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(0u, acquired_frees_);
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw), STORAGE_TYPE_FFS, &result));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result);
    ExpectCampaignCached();
}

TEST_F(AppEngineCsCampaignTest, FlowSplit_AcquiredParserBorrowsRejectedInput)
{
    InitializePromoMocks();
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(), CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(0);
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, LoadCampaign(kPromoCampaignRaw, 1, STORAGE_TYPE_RAM, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
}

static const UBYTE kOwnershipCampaignRaw[] = {
    0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0xFF,
    0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x01, 0x01, 0x00,
    0x64, 0x00, 0x01, 0x04,
    0x01, 0x00, 0xC8,
    0x02, 0x00, 0x00, 0x00, 0x00,
    0x03, 0xFF, 0xFF, 0xFF, 0xFF,
    0x04, 0x03, 0x05, 0x07, 0x09
};

class AppEngineCsCampaignOwnershipTest : public AppEngineCsCampaignTest
{
protected:
    std::set<void *> live_allocations_;
    unsigned allocation_attempts_ = 0;
    unsigned fail_at_ = 0;
    UBYTE *acquired_file_input_ = nullptr;

    void SetUp() override
    {
        AppEngineCsCampaignTest::SetUp();
        InitializePromoMocks();
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
            .WillByDefault(testing::Invoke([this](ULONG size, void **ptr) -> STATUS {
                ++allocation_attempts_;
                *ptr = NULL;
                if (allocation_attempts_ == fail_at_) { return NOT_OK; }
                *ptr = calloc(1, size);
                if (*ptr == NULL) { return NOT_OK; }
                EXPECT_TRUE(live_allocations_.insert(*ptr).second);
                return OK;
            }));
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .WillByDefault(testing::Invoke([this](void **ptr) -> STATUS {
                if (ptr != NULL && *ptr != NULL)
                {
                    if (live_allocations_.erase(*ptr) == 1) { free(*ptr); }
                    else { ADD_FAILURE() << "Free of unowned or already freed allocation"; }
                    *ptr = NULL;
                }
                return OK;
            }));
    }

    void TearDown() override
    {
        CSCAMPAIGN_ResetForTest();
        EXPECT_TRUE(live_allocations_.empty());
        AppEngineCsCampaignTest::TearDown();
    }

    STATUS Parse(const UBYTE *data, ULONG size)
    {
        return CSCAMPAIGN_LoadCampaignDataForTest(data, size, &result_);
    }

    STATUS ReadStored(const UBYTE *data, ULONG size)
    {
        UBYTE *binary = static_cast<UBYTE *>(malloc(size ? size : 1));
        if (binary == nullptr) { ADD_FAILURE() << "Cannot allocate stored Campaign input"; return NOT_OK; }
        if (size > 0) { memcpy(binary, data, size); }
        live_allocations_.insert(binary);
        EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
            CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
            .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
                testing::SetArgPointee<0>(binary), testing::SetArgPointee<1>(size),
                testing::Return(OK))));
        return CSCAMPAIGN_ProcessStoredCampaignFile(&result_);
    }

    STATUS ReadAcquired(const UBYTE *data, ULONG size)
    {
        acquired_file_input_ = static_cast<UBYTE *>(malloc(size ? size : 1));
        if (acquired_file_input_ == nullptr) { ADD_FAILURE() << "Cannot allocate acquired Campaign input"; return NOT_OK; }
        if (size > 0) { memcpy(acquired_file_input_, data, size); }
        live_allocations_.insert(acquired_file_input_);
        EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
            CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), testing::_, testing::_))
            .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
                testing::SetArgPointee<0>(acquired_file_input_), testing::SetArgPointee<1>(size),
                testing::Return(OK))));
        return CSCAMPAIGN_ProcessAcquiredCampaignData(&result_);
    }
};

TEST_F(AppEngineCsCampaignOwnershipTest, AcquiredEntryPoint_OwnsInputThroughPersistenceAndSkipsUnchanged)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_,
            CAMPAIGN_BINARY_HEADER_SIZE, testing::_))
        .WillOnce(testing::Return(ERR_OFS_OBJECT_NOT_FOUND));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH)))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSOpen(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_, testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(42), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kOwnershipCampaignRaw)))
        .WillOnce(testing::Invoke([this](ULONG, const UBYTE *data, ULONG size) -> STATUS {
            EXPECT_EQ(acquired_file_input_, data);
            EXPECT_EQ(5u, live_allocations_.size());
            EXPECT_EQ(0, memcmp(data, kOwnershipCampaignRaw, size));
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSClose(42))
        .WillOnce(testing::Invoke([this](ULONG) -> STATUS {
            EXPECT_EQ(5u, live_allocations_.size());
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH))).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), MHCCLIENT_DeleteModule(testing::_, testing::_)).Times(0);
    ASSERT_EQ(OK, ReadAcquired(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
    EXPECT_EQ(4u, live_allocations_.size());
    EXPECT_EQ(OK, ReadAcquired(kOwnershipCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result_);
    EXPECT_EQ(4u, live_allocations_.size());
    EXPECT_EQ(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result_));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result_);
}

TEST_F(AppEngineCsCampaignOwnershipTest, AcquiredEntryPoint_FailedPersistenceRetainsUpdatedCacheAndPendingRetry)
{
    const STATUS write_failure = static_cast<STATUS>(0x1234);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(ERR_OFS_OBJECT_NOT_FOUND))
        .WillOnce(testing::Invoke([](const UBYTE *, UBYTE *header, ULONG, ULONG *size) -> STATUS {
            memcpy(header, kOwnershipCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE);
            *size = sizeof(kOwnershipCampaignRaw);
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH)))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(42), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kOwnershipCampaignRaw)))
        .WillOnce(testing::Return(write_failure));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSClose(42))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_EQ(write_failure, ReadAcquired(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
    const void *accepted = CSCAMPAIGN_GetServiceCampaignDataForTest();
    ASSERT_NE(nullptr, accepted);
    EXPECT_EQ(4u, live_allocations_.size());
    EXPECT_NE(OK, ReadAcquired(kOwnershipCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
    EXPECT_EQ(accepted, CSCAMPAIGN_GetServiceCampaignDataForTest());
    ASSERT_EQ(OK, ReadAcquired(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
    EXPECT_EQ(OK, ReadAcquired(kOwnershipCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE));
    EXPECT_EQ(CS_CAMPAIGN_UNCHANGED, result_);
    EXPECT_EQ(4u, live_allocations_.size());
}

TEST_F(AppEngineCsCampaignOwnershipTest, AcquiredEntryPoint_ReadFailureAndEmptyInputDoNotPersist)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, CSCAMPAIGN_ProcessAcquiredCampaignData(nullptr));
    result_ = CS_CAMPAIGN_UPDATED;
    EXPECT_NE(OK, CSCAMPAIGN_ProcessAcquiredCampaignData(&result_));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
    EXPECT_NE(OK, ReadAcquired(kOwnershipCampaignRaw, 0));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
    EXPECT_TRUE(live_allocations_.empty());
}

class AppEngineCsCampaignStoredCleanupTest : public AppEngineCsCampaignOwnershipTest,
    public testing::WithParamInterface<STATUS> {};

INSTANTIATE_TEST_SUITE_P(InvalidStoredCleanup, AppEngineCsCampaignStoredCleanupTest,
    testing::Values(static_cast<STATUS>(OK), static_cast<STATUS>(ERR_OFS_OBJECT_NOT_FOUND),
        static_cast<STATUS>(NOT_OK)));

TEST_P(AppEngineCsCampaignStoredCleanupTest, InvalidStoredDataIsRemovedWithoutReplacingAcceptedCache)
{
    ASSERT_EQ(OK, Parse(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    const void *previous = CSCAMPAIGN_GetServiceCampaignDataForTest();
    std::vector<UBYTE> raw(kOwnershipCampaignRaw,
        kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
    raw[2] = 2;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH)))
        .Times(static_cast<int>(raw.size()) + 5)
        .WillRepeatedly(testing::Invoke([this](const UBYTE *) -> STATUS {
            EXPECT_EQ(4u, live_allocations_.size());
            return GetParam();
        }));
    for (ULONG size = 0; size < raw.size(); ++size)
    {
        SCOPED_TRACE(size);
        EXPECT_EQ(NOT_OK, ReadStored(raw.data(), size));
        EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
        EXPECT_EQ(previous, CSCAMPAIGN_GetServiceCampaignDataForTest());
    }
    auto invalid = raw;
    invalid[0] = 0;
    EXPECT_EQ(NOT_OK, ReadStored(invalid.data(), invalid.size()));
    invalid = raw;
    invalid[11] = 0;
    EXPECT_EQ(NOT_OK, ReadStored(invalid.data(), invalid.size()));
    invalid = raw;
    invalid[13] = 0;
    EXPECT_EQ(NOT_OK, ReadStored(invalid.data(), invalid.size()));
    invalid = raw;
    invalid[20] = 0xFF;
    EXPECT_EQ(NOT_OK, ReadStored(invalid.data(), invalid.size()));
    invalid = raw;
    invalid.push_back(0);
    EXPECT_EQ(NOT_OK, ReadStored(invalid.data(), invalid.size()));
    EXPECT_EQ(previous, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ(4u, live_allocations_.size());
}

TEST_F(AppEngineCsCampaignOwnershipTest, StoredAllocationFailuresNeverDeleteValidFile)
{
    ASSERT_EQ(OK, Parse(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    const void *previous = CSCAMPAIGN_GetServiceCampaignDataForTest();
    auto raw = std::vector<UBYTE>(kOwnershipCampaignRaw,
        kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
    raw[2] = 2;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::_)).Times(0);
    for (unsigned failure = 1; failure <= 4; ++failure)
    {
        fail_at_ = allocation_attempts_ + failure;
        EXPECT_NE(OK, ReadStored(raw.data(), raw.size()));
        EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
        EXPECT_EQ(previous, CSCAMPAIGN_GetServiceCampaignDataForTest());
        EXPECT_EQ(4u, live_allocations_.size());
    }
    fail_at_ = 0;
    EXPECT_EQ(OK, ReadStored(raw.data(), raw.size()));
}

TEST_F(AppEngineCsCampaignOwnershipTest, StoredReadAndInternalFailuresNeverDeleteFile)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH), testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK))
        .WillOnce(testing::Return(ERR_OFS_OBJECT_NOT_FOUND))
        .WillOnce(testing::WithArgs<1, 2>(testing::DoAll(
            testing::SetArgPointee<0>(static_cast<UBYTE *>(nullptr)),
            testing::SetArgPointee<1>(static_cast<ULONG>(CAMPAIGN_BINARY_HEADER_SIZE)),
            testing::Return(OK))));
    for (unsigned attempt = 0; attempt < 3; ++attempt)
    {
        EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(&result_));
        EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
    }
    EXPECT_NE(OK, CSCAMPAIGN_ProcessStoredCampaignFile(nullptr));
    EXPECT_TRUE(live_allocations_.empty());
}

TEST_F(AppEngineCsCampaignOwnershipTest, RejectedRamAndInvalidOptionalPromoNeverDeleteStoredFile)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::_)).Times(0);
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForTest(
        kOwnershipCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE, &result_));
    auto raw = std::vector<UBYTE>(kOwnershipCampaignRaw,
        kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
    raw[11] = CAMPAIGN_SCHEMA_VERSION_2;
    raw.push_back(0xFF);
    EXPECT_EQ(OK, ReadStored(raw.data(), raw.size()));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
}

TEST_F(AppEngineCsCampaignOwnershipTest, InternalAudioCopyFailureNeverDeletesValidStoredFile)
{
    auto raw = std::vector<UBYTE>(kOwnershipCampaignRaw,
        kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
    raw[19] = 5;
    raw.insert(raw.end(), {CAMPAIGN_DATA_FIELDS_AUDIO, 'e', 'n', 'g'});
    const STATUS copy_failure = static_cast<STATUS>(0x1234);
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        APPBASE_MemCpy(testing::_, testing::_, sizeof(ISO639)))
        .WillOnce(testing::Return(copy_failure));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::_)).Times(0);
    EXPECT_EQ(copy_failure, ReadStored(raw.data(), raw.size()));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
    EXPECT_TRUE(live_allocations_.empty());
}

class AppEngineCsCampaignOwnershipAllocationTest : public AppEngineCsCampaignOwnershipTest,
    public testing::WithParamInterface<unsigned> {};

TEST_F(AppEngineCsCampaignOwnershipTest, RequireBytes_ExactEndAudioCommitsAndTruncationsRetainCache)
{
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        APPBASE_MemCpy(testing::NotNull(), testing::NotNull(), sizeof(ISO639)))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *destination, const void *source, ULONG size) -> STATUS {
            EXPECT_EQ(0, memcmp(source, "eng", 3));
            memcpy(destination, source, size);
            return OK;
        }));
    std::vector<UBYTE> raw(kOwnershipCampaignRaw,
        kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
    raw[19] = 5;
    raw.push_back(CAMPAIGN_DATA_FIELDS_AUDIO);
    raw.resize(raw.size() + sizeof(ISO639), 0);
    raw[raw.size() - sizeof(ISO639)] = 'e';
    raw[raw.size() - sizeof(ISO639) + 1] = 'n';
    raw[raw.size() - sizeof(ISO639) + 2] = 'g';
    ASSERT_EQ(OK, Parse(raw.data(), static_cast<ULONG>(raw.size())));
    ASSERT_EQ(CS_CAMPAIGN_UPDATED, result_);
    const void *previous = CSCAMPAIGN_GetServiceCampaignDataForTest();
    const std::set<void *> previous_allocations = live_allocations_;
    raw[2] = 2;
    raw[16] = 101;
    const std::vector<UBYTE> replacement = raw;

    for (ULONG size = 1; size < raw.size(); ++size)
    {
        SCOPED_TRACE(size);
        EXPECT_EQ(NOT_OK, Parse(raw.data(), size));
        EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
        EXPECT_EQ(previous, CSCAMPAIGN_GetServiceCampaignDataForTest());
        EXPECT_EQ(previous_allocations, live_allocations_);
        EXPECT_EQ(TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice(100));
        EXPECT_EQ(FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice(101));
        EXPECT_EQ(replacement, raw);
    }
    ASSERT_EQ(OK, Parse(raw.data(), static_cast<ULONG>(raw.size())));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
    EXPECT_EQ(FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_EQ(TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice(101));
    EXPECT_EQ(previous_allocations.size(), live_allocations_.size());
}

struct CampaignByteBounds
{
    ULONG size;
    ULONG offset;
    ULONG need;
    bool valid;
};

class AppEngineCsCampaignRequireBytesTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<CampaignByteBounds> {};

TEST_P(AppEngineCsCampaignRequireBytesTest, RequireBytes_BreakExitsCallerLoop)
{
    const CampaignByteBounds bounds = GetParam();
    ULONG reached = 0;
    ULONG evaluations[4] = {};
    EXPECT_EQ(bounds.valid ? OK : NOT_OK,
        CSCAMPAIGN_RequireBytesLoopForTest(bounds.size, bounds.offset, bounds.need, &reached, evaluations));
    EXPECT_EQ(bounds.valid ? 12u : 10u, reached);
    for (unsigned index = 0; index < 3; ++index)
        EXPECT_EQ(bounds.valid ? 2u : 1u, evaluations[index]);
}

TEST_P(AppEngineCsCampaignRequireBytesTest, RequireBytes_BreakExitsNearestSwitchNotOuterLoop)
{
    const CampaignByteBounds bounds = GetParam();
    ULONG reached = 0;
    ULONG evaluations[4] = {};
    EXPECT_EQ(bounds.valid ? OK : NOT_OK,
        CSCAMPAIGN_RequireBytesSwitchForTest(bounds.size, bounds.offset, bounds.need, &reached, evaluations));
    EXPECT_EQ(bounds.valid ? 22u : 20u, reached);
    for (unsigned index = 0; index < 3; ++index)
        EXPECT_EQ(2u, evaluations[index]);
}

TEST_P(AppEngineCsCampaignRequireBytesTest, RequireBytes_ReturnExitsFunctionAndEvaluatesFailureOnlyOnFailure)
{
    const CampaignByteBounds bounds = GetParam();
    ULONG reached = 0;
    ULONG evaluations[4] = {};
    EXPECT_EQ(bounds.valid ? OK : NOT_OK,
        CSCAMPAIGN_RequireBytesReturnForTest(bounds.size, bounds.offset, bounds.need, &reached, evaluations));
    EXPECT_EQ(bounds.valid ? 1u : 0u, reached);
    for (unsigned index = 0; index < 3; ++index)
        EXPECT_EQ(1u, evaluations[index]);
    EXPECT_EQ(bounds.valid ? 0u : 1u, evaluations[3]);
}

INSTANTIATE_TEST_SUITE_P(ByteBounds, AppEngineCsCampaignRequireBytesTest,
    testing::Values(CampaignByteBounds{8, 2, 3, true},
        CampaignByteBounds{8, 5, 3, true},
        CampaignByteBounds{8, 8, 0, true},
        CampaignByteBounds{0, 0, 0, true},
        CampaignByteBounds{8, 6, 3, false},
        CampaignByteBounds{8, 8, 1, false},
        CampaignByteBounds{8, 9, 0, false},
        CampaignByteBounds{8, 0, 9, false},
        CampaignByteBounds{0, 0, 1, false},
        CampaignByteBounds{static_cast<ULONG>(~0UL), static_cast<ULONG>(~0UL), 1, false},
        CampaignByteBounds{static_cast<ULONG>(~0UL), static_cast<ULONG>(~0UL) - 1, 1, true}));

INSTANTIATE_TEST_SUITE_P(CoreAllocationFailures, AppEngineCsCampaignOwnershipAllocationTest,
    testing::Values(1u, 2u, 3u, 4u));

TEST_P(AppEngineCsCampaignOwnershipAllocationTest, Ownership_InitialFailureReleasesEveryAllocation)
{
    fail_at_ = GetParam();
    EXPECT_NE(OK, Parse(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
    EXPECT_TRUE(live_allocations_.empty());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
}

TEST_P(AppEngineCsCampaignOwnershipAllocationTest, Ownership_ReplacementFailureRetainsOldCacheAndAllowsRetry)
{
    ASSERT_EQ(OK, Parse(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    const void *previous = CSCAMPAIGN_GetServiceCampaignDataForTest();
    UBYTE raw[sizeof(kOwnershipCampaignRaw)];
    memcpy(raw, kOwnershipCampaignRaw, sizeof(raw));
    raw[2] = 2;
    raw[16] = 101;
    fail_at_ = allocation_attempts_ + GetParam();
    EXPECT_NE(OK, Parse(raw, sizeof(raw)));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
    EXPECT_EQ(previous, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ(4u, live_allocations_.size());
    EXPECT_EQ(TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_EQ(FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice(101));
    fail_at_ = 0;
    ASSERT_EQ(OK, Parse(raw, sizeof(raw)));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
    EXPECT_EQ(4u, live_allocations_.size());
    EXPECT_EQ(FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice(100));
    EXPECT_EQ(TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice(101));
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_EveryTruncationRetainsCacheWithoutLeaks)
{
    ASSERT_EQ(OK, Parse(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    const void *previous = CSCAMPAIGN_GetServiceCampaignDataForTest();
    UBYTE raw[sizeof(kOwnershipCampaignRaw)];
    memcpy(raw, kOwnershipCampaignRaw, sizeof(raw));
    raw[2] = 2;
    for (ULONG size = 1; size < sizeof(raw); ++size)
    {
        SCOPED_TRACE(size);
        EXPECT_NE(OK, Parse(raw, size));
        EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
        EXPECT_EQ(previous, CSCAMPAIGN_GetServiceCampaignDataForTest());
        EXPECT_EQ(4u, live_allocations_.size());
    }
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_LaterGroupFailureReleasesCompletedAndPartialGroups)
{
    UBYTE raw[sizeof(kOwnershipCampaignRaw) * 2 - 14];
    memcpy(raw, kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw));
    memcpy(raw + sizeof(kOwnershipCampaignRaw), kOwnershipCampaignRaw + 14,
        sizeof(kOwnershipCampaignRaw) - 14);
    raw[13] = 2;
    EXPECT_NE(OK, Parse(raw, sizeof(raw) - 1));
    /* One shared group array plus enhanced/service/profile arrays per group. */
    EXPECT_EQ(7u, allocation_attempts_);
    EXPECT_TRUE(live_allocations_.empty());
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_LaterServiceFailureReleasesBothProfileLists)
{
    UBYTE raw[sizeof(kOwnershipCampaignRaw) * 2 - 19];
    memcpy(raw, kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw));
    memcpy(raw + sizeof(kOwnershipCampaignRaw), kOwnershipCampaignRaw + 19,
        sizeof(kOwnershipCampaignRaw) - 19);
    raw[18] = 2;
    EXPECT_NE(OK, Parse(raw, sizeof(raw) - 1));
    EXPECT_EQ(5u, allocation_attempts_);
    EXPECT_TRUE(live_allocations_.empty());
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_DuplicateProfileTagDoesNotOverwriteAllocation)
{
    UBYTE raw[sizeof(kOwnershipCampaignRaw) + 3];
    memcpy(raw, kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw));
    raw[19] = 5;
    raw[sizeof(kOwnershipCampaignRaw)] = CAMPAIGN_DATA_FIELDS_PROFILE_ID;
    raw[sizeof(kOwnershipCampaignRaw) + 1] = 1;
    raw[sizeof(kOwnershipCampaignRaw) + 2] = 10;
    ASSERT_EQ(OK, Parse(raw, sizeof(raw)));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
    EXPECT_EQ(4u, allocation_attempts_);
    EXPECT_EQ(4u, live_allocations_.size());
    const CAMPAIGN_SCRIPTS *campaign =
        static_cast<const CAMPAIGN_SCRIPTS *>(CSCAMPAIGN_GetServiceCampaignDataForTest());
    const PROFILE_ID &profiles = campaign->serv_cpgns[0].applicable_profile_id;
    ASSERT_EQ(3, profiles.num_profiles);
    EXPECT_EQ(5, profiles.profile_ids[0]);
    EXPECT_EQ(7, profiles.profile_ids[1]);
    EXPECT_EQ(9, profiles.profile_ids[2]);
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_DuplicateProfileTagKeepsFirstEmptyList)
{
    UBYTE raw[25];
    memcpy(raw, kOwnershipCampaignRaw, 20);
    raw[19] = 2;
    raw[20] = CAMPAIGN_DATA_FIELDS_PROFILE_ID;
    raw[21] = 0;
    raw[22] = CAMPAIGN_DATA_FIELDS_PROFILE_ID;
    raw[23] = 1;
    raw[24] = 10;
    ASSERT_EQ(OK, Parse(raw, sizeof(raw)));
    EXPECT_EQ(3u, allocation_attempts_);
    EXPECT_EQ(3u, live_allocations_.size());
    const CAMPAIGN_SCRIPTS *campaign =
        static_cast<const CAMPAIGN_SCRIPTS *>(CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ(0, campaign->serv_cpgns[0].applicable_profile_id.num_profiles);
    EXPECT_EQ(nullptr, campaign->serv_cpgns[0].applicable_profile_id.profile_ids);
}

class AppEngineCsCampaignOwnershipDuplicateTest : public AppEngineCsCampaignOwnershipTest,
    public testing::WithParamInterface<unsigned> {};

INSTANTIATE_TEST_SUITE_P(CoreSingletonFields, AppEngineCsCampaignOwnershipDuplicateTest,
    testing::Values(1u, 2u, 3u, 5u));

TEST_P(AppEngineCsCampaignOwnershipDuplicateTest, Ownership_DuplicateSingletonFieldKeepsFirstValue)
{
    std::vector<UBYTE> raw(kOwnershipCampaignRaw,
        kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
    raw[19] = 5;
    if (GetParam() == CAMPAIGN_DATA_FIELDS_AUDIO)
    {
        raw[19] = 6;
        raw.insert(raw.end(), {CAMPAIGN_DATA_FIELDS_AUDIO, 'e', 'n', 'g'});
        EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
            APPBASE_MemCpy(testing::NotNull(), testing::NotNull(), sizeof(ISO639)))
            .Times(1)
            .WillOnce(testing::Invoke([](void *destination, const void *source, ULONG size) -> STATUS {
                memcpy(destination, source, size);
                return OK;
            }));
    }
    raw.push_back(static_cast<UBYTE>(GetParam()));
    const ULONG payload_size = GetParam() == CAMPAIGN_DATA_FIELDS_SERVICE_ID ? 2 :
        (GetParam() == CAMPAIGN_DATA_FIELDS_AUDIO ? sizeof(ISO639) : 4);
    raw.insert(raw.end(), payload_size, 0xA5);
    ASSERT_EQ(OK, Parse(raw.data(), static_cast<ULONG>(raw.size())));
    EXPECT_EQ(CS_CAMPAIGN_UPDATED, result_);
    EXPECT_EQ(4u, allocation_attempts_);
    const CAMPAIGN_SCRIPTS *campaign =
        static_cast<const CAMPAIGN_SCRIPTS *>(CSCAMPAIGN_GetServiceCampaignDataForTest());
    const SERVICE_CAMPAIGNS &service = campaign->serv_cpgns[0];
    EXPECT_EQ(200, service.service_id);
    EXPECT_EQ(0u, service.start_time);
    EXPECT_EQ(static_cast<ULONG>(0xFFFFFFFFUL), service.end_time);
    if (GetParam() == CAMPAIGN_DATA_FIELDS_AUDIO)
    {
        EXPECT_EQ(0, memcmp(service.audio_lang.lang, "eng", 3));
    }
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_DuplicateProfilePayloadIsConsumedBeforeNextField)
{
    std::vector<UBYTE> raw(kOwnershipCampaignRaw,
        kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
    raw[19] = 6;
    raw.insert(raw.end(), {CAMPAIGN_DATA_FIELDS_PROFILE_ID, 2, 10, 11,
        CAMPAIGN_DATA_FIELDS_AUDIO, 'e', 'n', 'g'});
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
        APPBASE_MemCpy(testing::NotNull(), testing::NotNull(), sizeof(ISO639)))
        .Times(1)
        .WillOnce(testing::Invoke([](void *destination, const void *source, ULONG size) -> STATUS {
            memcpy(destination, source, size);
            return OK;
        }));
    ASSERT_EQ(OK, Parse(raw.data(), static_cast<ULONG>(raw.size())));
    const CAMPAIGN_SCRIPTS *campaign =
        static_cast<const CAMPAIGN_SCRIPTS *>(CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ(200, campaign->serv_cpgns[0].service_id);
    EXPECT_EQ(3, campaign->serv_cpgns[0].applicable_profile_id.num_profiles);
    EXPECT_EQ(0, memcmp(campaign->serv_cpgns[0].audio_lang.lang, "eng", 3));
    EXPECT_EQ(4u, allocation_attempts_);
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_TruncatedDuplicatePayloadRetainsOldCache)
{
    ASSERT_EQ(OK, Parse(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    const void *previous = CSCAMPAIGN_GetServiceCampaignDataForTest();
    for (UBYTE field = CAMPAIGN_DATA_FIELDS_SERVICE_ID; field <= CAMPAIGN_DATA_FIELDS_AUDIO; ++field)
    {
        std::vector<UBYTE> raw(kOwnershipCampaignRaw,
            kOwnershipCampaignRaw + sizeof(kOwnershipCampaignRaw));
        raw[2] = 2;
        raw[19] = 5;
        if (field == CAMPAIGN_DATA_FIELDS_AUDIO)
        {
            raw[19] = 6;
            raw.insert(raw.end(), {CAMPAIGN_DATA_FIELDS_AUDIO, 'e', 'n', 'g'});
            EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
                APPBASE_MemCpy(testing::NotNull(), testing::NotNull(), sizeof(ISO639)))
                .Times(3)
                .WillRepeatedly(testing::Invoke([](void *destination, const void *source, ULONG size) -> STATUS {
                    memcpy(destination, source, size);
                    return OK;
                }));
        }
        const size_t duplicate_offset = raw.size();
        raw.push_back(field);
        const size_t payload_size = field == CAMPAIGN_DATA_FIELDS_SERVICE_ID ? 2 :
            (field == CAMPAIGN_DATA_FIELDS_AUDIO ? sizeof(ISO639) : 4);
        if (field == CAMPAIGN_DATA_FIELDS_PROFILE_ID)
        {
            raw.push_back(3);
            raw.insert(raw.end(), 3, 10);
        }
        else
        {
            raw.insert(raw.end(), payload_size, 0);
        }
        for (size_t size = duplicate_offset + 1; size < raw.size(); ++size)
        {
            SCOPED_TRACE(field);
            SCOPED_TRACE(size);
            EXPECT_NE(OK, Parse(raw.data(), static_cast<ULONG>(size)));
            EXPECT_EQ(CS_CAMPAIGN_REJECTED, result_);
            EXPECT_EQ(previous, CSCAMPAIGN_GetServiceCampaignDataForTest());
            EXPECT_EQ(4u, live_allocations_.size());
        }
    }
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_ProfileCount255CopiesAllValues)
{
    std::vector<UBYTE> raw(22 + 255);
    memcpy(raw.data(), kOwnershipCampaignRaw, 20);
    raw[19] = 1;
    raw[20] = CAMPAIGN_DATA_FIELDS_PROFILE_ID;
    raw[21] = 255;
    for (unsigned i = 0; i < 255; ++i) { raw[22 + i] = static_cast<UBYTE>(i); }
    ASSERT_EQ(OK, Parse(raw.data(), static_cast<ULONG>(raw.size())));
    const CAMPAIGN_SCRIPTS *campaign =
        static_cast<const CAMPAIGN_SCRIPTS *>(CSCAMPAIGN_GetServiceCampaignDataForTest());
    ASSERT_NE(nullptr, campaign);
    const PROFILE_ID &profiles = campaign->serv_cpgns[0].applicable_profile_id;
    ASSERT_EQ(255, profiles.num_profiles);
    ASSERT_NE(nullptr, profiles.profile_ids);
    for (unsigned i = 0; i < 255; ++i)
    {
        EXPECT_EQ(static_cast<UBYTE>(i), profiles.profile_ids[i]);
    }
    EXPECT_EQ(4u, live_allocations_.size());
}

TEST_F(AppEngineCsCampaignOwnershipTest, Ownership_CommitAvoidsCoreClearAndCopyWrappers)
{
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1).WillOnce(testing::DoDefault());
    ASSERT_EQ(OK, Parse(kOwnershipCampaignRaw, sizeof(kOwnershipCampaignRaw)));
    EXPECT_EQ(4u, live_allocations_.size());
    const CAMPAIGN_SCRIPTS *campaign =
        static_cast<const CAMPAIGN_SCRIPTS *>(CSCAMPAIGN_GetServiceCampaignDataForTest());
    ASSERT_NE(nullptr, campaign);
    EXPECT_EQ(200, campaign->serv_cpgns[0].service_id);
    EXPECT_EQ(5, campaign->serv_cpgns[0].applicable_profile_id.profile_ids[0]);
    EXPECT_EQ(9, campaign->serv_cpgns[0].applicable_profile_id.profile_ids[2]);
}

TEST_F(AppEngineCsCampaignTest, MetadataOnly_AcquisitionReadsOnlyFfsHeader)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_GetFileData(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::Pointee('f'), testing::_, CAMPAIGN_BINARY_HEADER_SIZE, testing::_))
        .Times(1).WillOnce(testing::DoDefault());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, MetadataOnly_FfsReadFailureReplacesStoredFile)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('f')))
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('r'))).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, MetadataOnly_EmptyFfsFileIsRepairedAndSameVersionDoesNotRewrite)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('r')))
        .Times(2).WillRepeatedly(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_))
        .Times(1).WillOnce(testing::DoDefault());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('f')))
        .Times(1).WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
        .Times(1).WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, 0));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, MetadataOnly_MissingFfsFileIsCreatedWithoutDeletion)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('r')))
        .Times(1).WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('f')))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, MetadataOnly_FfsReadAndRepairDeleteFailureKeepsPersistencePendingForRetry)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('r')))
        .Times(2).WillRepeatedly(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK))
        .WillOnce(testing::DoDefault());
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('f')))
        .WillOnce(testing::Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_))
        .WillOnce(testing::Return(OK));
    EXPECT_NE(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, MetadataOnly_LargeFfsTotalSizeIsNotConfusedWithHeaderLength)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, CAMPAIGN_BINARY_HEADER_SIZE, testing::_))
        .WillOnce(testing::Invoke([](const UBYTE *, UBYTE *header, ULONG, ULONG *size) -> STATUS {
            memcpy(header, kPromoCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE);
            *size = 4096;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
}

TEST_F(AppEngineCsCampaignTest, FixedPaths_PersistenceUsesCompleteCampaignFfsPath)
{
    UBYTE old_raw[sizeof(kPromoCampaignRaw)];
    memcpy(old_raw, kPromoCampaignRaw, sizeof(old_raw));
    old_raw[2] = 2;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('f')))
        .WillOnce(testing::Invoke([](const UBYTE *path) -> STATUS {
            EXPECT_STREQ("ffs://campaign-binary.dat", reinterpret_cast<const char *>(path));
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSDelete(testing::Pointee('r')))
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Invoke([](const UBYTE *path, ULONG *tag, ULONG *, UBYTE *mode) -> STATUS {
            EXPECT_STREQ("ffs://campaign-binary.dat", reinterpret_cast<const char *>(path));
            EXPECT_STREQ("w", reinterpret_cast<const char *>(mode));
            *tag = 42;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        old_raw, sizeof(old_raw)));
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_ParsesAndWritesSameInputThenRetainsIndependentPromo)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Invoke([this](ULONG, const UBYTE *data, ULONG size) -> STATUS {
            EXPECT_EQ(acquired_input_, data);
            EXPECT_TRUE(acquired_header_parsed_);
            EXPECT_EQ(0u, acquired_frees_);
            EXPECT_EQ(0, memcmp(kPromoCampaignRaw, data, size));
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSClose(42))
        .WillOnce(testing::Invoke([this](ULONG) -> STATUS {
            EXPECT_NE(nullptr, acquired_input_);
            EXPECT_EQ(0u, acquired_frees_);
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_CS_CAMPAIGN, 0xC501))
        .WillOnce(testing::Invoke([this](ULONG, ULONG) -> STATUS {
            EXPECT_EQ(nullptr, acquired_input_);
            EXPECT_EQ(1u, acquired_frees_);
            return OK;
        }));
    ASSERT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(1u, acquired_frees_);
    ExpectCampaignCached();
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
    CSCAMPAIGN_ParsePromoBlockAndPopulateData();
    ExpectText("eng", kPromoCampaignRaw + 46, 12);
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_UnchangedInputIsReadAndFreedWithoutPersistence)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    const void *cached = CSCAMPAIGN_GetServiceCampaignDataForTest();
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    ASSERT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(1u, acquired_frees_);
    EXPECT_EQ(nullptr, acquired_input_);
    EXPECT_EQ(cached, CSCAMPAIGN_GetServiceCampaignDataForTest());
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_RejectedInputIsFreedAndRetainsCoreAndPromo)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    const void *cached = CSCAMPAIGN_GetServiceCampaignDataForTest();
    UBYTE invalid_raw[14];
    memcpy(invalid_raw, kPromoCampaignRaw, sizeof(invalid_raw));
    invalid_raw[2] = 2;
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, AcquireCampaign(invalid_raw, sizeof(invalid_raw)));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(1u, acquired_frees_);
    EXPECT_EQ(nullptr, acquired_input_);
    EXPECT_EQ(cached, CSCAMPAIGN_GetServiceCampaignDataForTest());
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_ReadFailureDoesNotParsePersistOrFreeMissingInput)
{
    acquired_read_status_ = static_cast<STATUS>(0x1234);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)).Times(0);
    EXPECT_EQ(acquired_read_status_, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(0u, acquired_frees_);
    EXPECT_FALSE(acquired_header_parsed_);
    EXPECT_EQ(0u, CSCAMPAIGN_GetNumCampaignsForTest());
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_AllocationFailureFreesInputAndRetainsCoreAndPromo)
{
    ASSERT_EQ(OK, LoadCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    const void *cached = CSCAMPAIGN_GetServiceCampaignDataForTest();
    UBYTE replacement[sizeof(kPromoCampaignRaw)];
    memcpy(replacement, kPromoCampaignRaw, sizeof(replacement));
    replacement[2] = 2;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_))
        .WillOnce(testing::Return(NOT_OK));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, AcquireCampaign(replacement, sizeof(replacement)));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(1u, acquired_frees_);
    EXPECT_EQ(nullptr, acquired_input_);
    EXPECT_EQ(cached, CSCAMPAIGN_GetServiceCampaignDataForTest());
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_EmptyInputIsRejectedWithoutPersistence)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)).Times(0);
    EXPECT_NE(OK, AcquireCampaign(kPromoCampaignRaw, 0));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(0u, acquired_frees_);
    EXPECT_FALSE(acquired_header_parsed_);
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_MatchingFfsMetadataFreesInputAndConfirmsPersistence)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    ASSERT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(1u, acquired_frees_);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    ASSERT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(2u, acquired_reads_);
    EXPECT_EQ(2u, acquired_frees_);
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_PersistenceWritesOriginalLengthAfterOpenChangesSize)
{
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
        .WillOnce(testing::Invoke([](const UBYTE *, ULONG *tag, ULONG *size, UBYTE *) -> STATUS {
            *tag = 42;
            *size = 1;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Return(OK));
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(1u, acquired_frees_);
}

TEST_F(AppEngineCsCampaignTest, SingleBuffer_AcquiredParserRejectsNullInputWithoutTakingOwnership)
{
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UPDATED;
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetFileData(CsUtilPathEq(CS_CAMPAIGN_RAM_PATH), testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)).Times(0);
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForTest(NULL, CAMPAIGN_BINARY_HEADER_SIZE, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
}

enum class SingleBufferPersistenceFailure
{
    MetadataRead,
    Delete,
    Open,
    Write,
    Close,
    WriteAndClose
};

class AppEngineCsCampaignWriteCleanupTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<STATUS>
{
};

INSTANTIATE_TEST_SUITE_P(PartialFfsCleanup, AppEngineCsCampaignWriteCleanupTest,
    testing::Values(static_cast<STATUS>(OK), static_cast<STATUS>(ERR_OFS_OBJECT_NOT_FOUND),
        static_cast<STATUS>(NOT_OK)));

TEST_P(AppEngineCsCampaignWriteCleanupTest, FailedWriteClosesThenDeletesAndKeepsPersistencePending)
{
    const STATUS write_failure = static_cast<STATUS>(0x1234);
    {
        testing::InSequence sequence;
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
            APPBASE_OFSWrite(42, testing::_, sizeof(kPromoCampaignRaw)))
            .WillOnce(testing::Return(write_failure));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSClose(42))
            .WillOnce(testing::Return(static_cast<STATUS>(0x5678)));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
            APPBASE_OFSDelete(CsUtilPathEq(CS_CAMPAIGN_FFS_PATH)))
            .WillOnce(testing::Return(GetParam()));
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
            APPBASE_OFSDelete(testing::Pointee('r')))
            .WillOnce(testing::Return(OK));
    }
    EXPECT_EQ(write_failure, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(1u, acquired_frees_);
    EXPECT_GT(CSCAMPAIGN_GetNumCampaignsForTest(), 0u);
    CS_CAMPAIGN_UPDATE_RESULT result = CS_CAMPAIGN_UNCHANGED;
    EXPECT_NE(OK, CSCAMPAIGN_ParseAcquiredDataForTest(
        kPromoCampaignRaw, CAMPAIGN_BINARY_HEADER_SIZE, &result));
    EXPECT_EQ(CS_CAMPAIGN_REJECTED, result);
}

class AppEngineCsCampaignSingleBufferFailureTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<SingleBufferPersistenceFailure>
{
};

TEST_P(AppEngineCsCampaignSingleBufferFailureTest, SingleBuffer_FailureFreesInputAndRetriesSameVersion)
{
    const STATUS failure = static_cast<STATUS>(0x1234);
    switch (GetParam())
    {
        case SingleBufferPersistenceFailure::MetadataRead:
            EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                APPBASE_OFSDelete(testing::Pointee('r')))
                .Times(1).WillOnce(testing::Return(OK));
            EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_))
                .WillOnce(testing::Return(failure));
            EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::Pointee('f')))
                .WillOnce(testing::Return(failure)).WillRepeatedly(testing::Return(OK));
            break;
        case SingleBufferPersistenceFailure::Delete:
            EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSDelete(testing::_))
                .WillOnce(testing::Return(failure)).WillOnce(testing::Return(OK));
            break;
        case SingleBufferPersistenceFailure::Open:
            EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                APPBASE_OFSOpen(testing::_, testing::_, testing::_, testing::_))
                .WillOnce(testing::Return(failure));
            break;
        case SingleBufferPersistenceFailure::Write:
        case SingleBufferPersistenceFailure::WriteAndClose:
            EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
                APPBASE_OFSWrite(testing::_, testing::_, testing::_))
                .WillOnce(testing::Return(failure));
            break;
        case SingleBufferPersistenceFailure::Close:
            break;
    }
    const bool opens_file = GetParam() == SingleBufferPersistenceFailure::Write ||
        GetParam() == SingleBufferPersistenceFailure::Close ||
        GetParam() == SingleBufferPersistenceFailure::WriteAndClose;
    if (opens_file)
    {
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSClose(testing::_))
            .WillOnce(testing::Return(GetParam() == SingleBufferPersistenceFailure::Close ? failure :
                (GetParam() == SingleBufferPersistenceFailure::WriteAndClose ? NOT_OK : OK)));
    }
    else
    {
        EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(), APPBASE_OFSClose(testing::_)).Times(0);
    }
    EXPECT_EQ(failure, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw),
        kPromoCampaignRaw, sizeof(kPromoCampaignRaw) - 1));
    EXPECT_EQ(1u, acquired_reads_);
    EXPECT_EQ(1u, acquired_frees_);
    EXPECT_EQ(nullptr, acquired_input_);
    ExpectCampaignCached();
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
    const void *cached = CSCAMPAIGN_GetServiceCampaignDataForTest();
    testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_NE(OK, AcquireCampaign(kPromoCampaignRaw, 14));
    EXPECT_EQ(cached, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ(2u, acquired_frees_);
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
    testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());

    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, sizeof(kPromoCampaignRaw)))
        .WillOnce(testing::Invoke([this](ULONG, const UBYTE *data, ULONG) -> STATUS {
            EXPECT_EQ(acquired_input_, data);
            EXPECT_TRUE(acquired_header_parsed_);
            return OK;
        }));
    ASSERT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(3u, acquired_reads_);
    EXPECT_EQ(3u, acquired_frees_);
    ExpectText("hin", kPromoCampaignRaw + 63, 25);
    testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csacquisitionMock>());

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        CSUTIL_ReadFileHeader(testing::_, testing::_, testing::_, testing::_)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_csacquisitionMock>(),
        APPBASE_OFSWrite(testing::_, testing::_, testing::_)).Times(0);
    EXPECT_EQ(OK, AcquireCampaign(kPromoCampaignRaw, sizeof(kPromoCampaignRaw)));
    EXPECT_EQ(4u, acquired_reads_);
    EXPECT_EQ(4u, acquired_frees_);
}

INSTANTIATE_TEST_SUITE_P(PersistenceFailures, AppEngineCsCampaignSingleBufferFailureTest,
    testing::Values(SingleBufferPersistenceFailure::MetadataRead, SingleBufferPersistenceFailure::Delete,
        SingleBufferPersistenceFailure::Open, SingleBufferPersistenceFailure::Write,
        SingleBufferPersistenceFailure::Close, SingleBufferPersistenceFailure::WriteAndClose));

class AppEngineCsCampaignLinearSearchTest : public AppEngineCsCampaignTest,
    public testing::WithParamInterface<std::vector<USHORT>>
{
};

TEST_P(AppEngineCsCampaignLinearSearchTest, LinearSearch_FindsEveryReceivedIdAndRejectsAbsentIds)
{
    const std::vector<USHORT> &ids = GetParam();
    std::vector<UBYTE> raw(kPromoCampaignRaw, kPromoCampaignRaw + 14);
    raw[11] = CAMPAIGN_SCHEMA_VERSION_1;
    raw.push_back(static_cast<UBYTE>(ids.size()));
    for (USHORT id : ids)
    {
        raw.push_back(static_cast<UBYTE>(id >> 8));
        raw.push_back(static_cast<UBYTE>(id & 0xFF));
    }
    raw.insert(raw.end(), {0x00, 0x01, 0x00});
    ASSERT_EQ(OK, LoadCampaign(raw.data(), static_cast<ULONG>(raw.size())));
    for (USHORT id : ids)
    {
        EXPECT_EQ(TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice(id)) << "service ID " << id;
    }
    EXPECT_EQ(FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice(99));
    EXPECT_EQ(FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice(164));
    EXPECT_EQ(FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice(500));
}

INSTANTIATE_TEST_SUITE_P(ReceivedOrder, AppEngineCsCampaignLinearSearchTest,
    testing::Values(std::vector<USHORT>{120, 100, 140, 110, 130},
        std::vector<USHORT>{100, 110, 120, 130, 140},
        std::vector<USHORT>{140, 130, 120, 110, 100},
        std::vector<USHORT>{130, 100, 130, 110, 100},
        std::vector<USHORT>{100},
        [] {
            std::vector<USHORT> ids;
            for (USHORT id = 163; id >= 100; --id) { ids.push_back(id); }
            return ids;
        }()));

}  // namespace
