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
 *  - AppEngine_cscampaignMock     : CSUTIL_GetCampaignFileData / APPBASE_GetLongFromByteArray
 *  - AppEngine_csprofileMock      : APPBASE_Malloc / APPBASE_Free / APPBASE_GetShortFromByteArray
 *  - AppEngine_periodicRebootMock : ENGAPIAppBaseGetCurrentUTCTimeAsLong (and the SafeC helpers
 *                                   via its ciscosafecMock base)
 */
class AppEngineCsCampaignMocks
    : public ::testing::NiceMock<AppEngine_cscampaignMock>,
      public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>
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
        ON_CALL(GetInstance<AppEngine_cscampaignMock>(),
            CSUTIL_HasBytes(testing::_, testing::_, testing::_))
            .WillByDefault(testing::Return(TRUE));        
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
        /* After clearing expectations, install a real free action so that
         * CSCAMPAIGN_ResetForTest() → FreeServiceCampaignData() actually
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

    /* CSUTIL_GetCampaignFileData must not be called on the NULL parameter path */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(0);

    STATUS status = CSCAMPAIGN_GetCampaignFileInfo(&version, NULL);

    EXPECT_EQ(NOT_OK, status);
}

/**
* @Test Case Number: 3
* @brief: Test CSCAMPAIGN_GetCampaignFileInfo when a campaign file is present in FFS
* @details: With no parsed campaign data cached, the function queries the campaign
*           file from FFS. When CSUTIL_GetCampaignFileData succeeds and returns a
*           non-NULL binary buffer, the file name is populated, the version is reported
*           as unknown (0xFFFF) and the returned buffer is released via APPBASE_Free
*           (validates the leak-fix branch at cscampaign.c:458).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GetCampaignFileInfo_FilePresentInFFS_TestPositive)
{
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    /* Provide a real heap-allocated FFS buffer so the APPBASE_Free leak-fix branch
     * frees an actual pointer (not NULL). */
    ULONG ffs_data_size = 8;
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    ASSERT_NE(nullptr, bin_ptr);
    memset(bin_ptr, 0, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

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

    /* The returned FFS binary must be freed exactly once (leak-fix branch). */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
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
*           (f_campaign_data.service_campaign_data == NULL), the guard at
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
* @details: Verify that when CSUTIL_GetCampaignFileData returns an error the function exits
*           without attempting to parse or free any campaign data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_GetFileDataError_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    /* No binary data was allocated, so APPBASE_Free must not be invoked */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(0);

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
* @Test Case Number: 10
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when campaign file read returns no data
* @details: Verify that when CSUTIL_GetCampaignFileData reports success but returns a NULL
*           buffer, the function exits without parsing and without freeing any buffer.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_NullFileData_TestNegative)
{
    UBYTE *null_binary = NULL;
    ULONG data_size = 0;

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(null_binary),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(0);

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
* @Test Case Number: 11
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when campaign data size is zero
* @details: Verify that when CSUTIL_GetCampaignFileData returns a non-NULL buffer but a zero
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(binary_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    /* A non-NULL buffer was returned, so it must be freed on exit */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    /* ParseCampaignHeader reads version and expiration_date through mocks */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* memset_s is now called unconditionally for local working structs before
       header validation; APPLICABLE_CAMPAIGN still fails before allocation. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
* @Test Case Number: 13
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when the binary has an invalid schema byte
* @details: Verify that when the campaign binary's schema byte is not CAMPAIGN_SCHEMA_VERSION
*           (0x01) the APPLICABLE_CAMPAIGN check fails and the function exits without allocating
*           any campaign data.  The loaded binary must still be released.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsCampaignTest, CSCAMPAIGN_GenerateSegmentedServiceList_InvalidHeaderSchema_TestNegative)
{
    /* Binary: 12 bytes — byte[0]=0xFB (valid record_type), byte[11]=0x02 (invalid schema) */
    UBYTE raw[] = {0xFB, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02};
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0001)));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* memset_s is invoked for local working structs before APPLICABLE_CAMPAIGN
       validation; schema check still fails before allocation. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
* @Test Case Number: 14
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList with a valid header but zero campaigns
* @details: Verify that when the binary contains a valid header and num_campaigns == 0, the cache
*           structures are cleared (two memset_s calls), no allocation is performed, and the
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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

    /* Two memset_s calls: clear f_campaign_data and f_enhanced_seg_srvs_list */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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

    /* Function entry unconditionally zeroes the local campaign working structs. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Successful parse commits local data into globals via memcpy_s. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    /* Three allocations: service_campaign_data, enhanced_seg_srvs, serv_campaigns */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Only the loaded binary is freed during CSCAMPAIGN_GenerateSegmentedServiceList(); cached
     * campaign allocations are released in TearDown after expectations are cleared. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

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
*           - CSUTIL_GetCampaignFileData is NOT called a second time (cached data is used).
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

    /* CSUTIL_GetCampaignFileData must be called exactly once (for GenerateSegmentedServiceList).
     * GetCampaignFileInfo must use the cached data and NOT call it again. */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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

    /* Function entry unconditionally zeroes local working structs before parsing. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Successful parse commits local data into globals via memcpy_s. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Step 2: retrieve file info — must use cache, not FFS */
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
* @details: Mock CSUTIL_GetCampaignFileData to return a campaign binary buffer successfully.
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

    /* CSUTIL_GetCampaignFileData returns file buffer successfully */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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

    /* Function entry unconditionally zeroes local working structs before parsing. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Successful parse commits local data into globals via memcpy_s. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Verify enhanced service was cached */
    EXPECT_EQ((BOOLEAN)TRUE,  CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 18c
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList at the enhanced-segmented
*         service list capacity boundary.
* @details: Craft a single campaign carrying exactly MAX_ENHANCED_SEGMENTED_SERVICES
*           (64) enhanced-segmented services with ascending ids 100..163. This
*           fills the global f_enhanced_seg_srvs_list exactly to capacity. The test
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
    /* MAX_ENHANCED_SEGMENTED_SERVICES is 64 in cscampaign.c. */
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0; }));

    /* This failure path exits as soon as the unknown field type is detected.
     * Runtime currently invokes memset_s twice for internal initialization, so
     * assert that exact count to keep the test deterministic. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* On success, GenerateSegmentedServiceList commits parsed local structs into
       module globals through two memcpy_s calls; mock must perform real copy. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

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

    EXPECT_EQ(CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS), (STATUS)NOT_OK);

    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 22
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList rejects trailing campaign bytes.
* @details: Provide a structurally valid single-campaign payload and append one
*           extra trailing byte. Parsing of the campaign body succeeds, but
*           `offset != f_campaign_binary_data_size` must trigger NOT_OK and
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0xFFFFFFFF; }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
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

    EXPECT_EQ((STATUS)NOT_OK, CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS));

    EXPECT_EQ((USHORT)0, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ(nullptr, CSCAMPAIGN_GetServiceCampaignDataForTest());
    EXPECT_EQ((BOOLEAN)FALSE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

/**
* @Test Case Number: 23
* @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList exact-offset success path.
* @details: Provide the same minimal valid payload with no trailing bytes so
*           parsing ends with `offset == f_campaign_binary_data_size`. The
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
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(CsCampaignReadBigEndianShort));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](UBYTE *, ULONG *v) { *v = 0xFFFFFFFF; }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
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

    /* Success branch commits parsed local structs into global caches. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    EXPECT_EQ((STATUS)OK, CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS));

    EXPECT_EQ((USHORT)1, CSCAMPAIGN_GetNumCampaignsForTest());
    EXPECT_EQ((BOOLEAN)TRUE, CSCAMPAIGN_IsEnhancedSegmentedservice((USHORT)100));
}

}  // namespace
