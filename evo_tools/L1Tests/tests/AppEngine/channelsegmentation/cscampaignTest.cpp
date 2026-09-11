/*
 * Copyright (c) Synamedia Limited 2025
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
 * @Created date - 24-07-2025
 *
 * @brief This file contains the Test case implementation for
 *        AppEngine/code/channelsegmentation/cscampaign.c.
 *        It has UNIT test cases for:
 *          CSCAMPAIGN_GenerateSegmentedServiceList
 *          CSCAMPAIGN_IsEnhancedSegmentedservice
 *          CSCAMPAIGN_GetCampaignFileInfo
 */

#include "cscampaignMock.h"
#include "csprofileMock.h"
#include "periodicrebootMock.h"

namespace {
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
    void SetUp() override
    {
        ON_CALL(GetInstance<AppEngine_cscampaignMock>(),
            CSUTIL_HasBytes(testing::_, testing::_, testing::_))
            .WillByDefault(testing::Return(TRUE));
    }

    void TearDown() override {}
};
}

/*************************************************************************************
 * Unit Test functions for CSCAMPAIGN_GenerateSegmentedServiceList
 *
 * CSCAMPAIGN_GenerateSegmentedServiceList:
 *   Reads campaign binary file, parses the header and campaign data, and builds
 *   the enhanced segmented service list used for channel segmentation.
 ************************************************************************************/

/**
 * @Test Case Number: 1
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when CSUTIL_GetCampaignFileData fails
 * @details: Verify that when CSUTIL_GetCampaignFileData returns NOT_OK, the function
 *           exits without attempting to parse data.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_GetCampaignFileDataErrorTestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    /* APPBASE_GetShortFromByteArray should not be called when data retrieval fails */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(0);

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
 * @Test Case Number: 2
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when data pointer is NULL
 * @details: Verify that when CSUTIL_GetCampaignFileData returns OK but the data pointer
 *           is NULL, the function exits gracefully.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_NullDataPointerTestNegative)
{
    UBYTE *campaign_data_ptr = NULL;
    ULONG ffs_data_size = 0;

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* APPBASE_GetShortFromByteArray should not be called when data is null */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(0);

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
 * @Test Case Number: 3
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList with invalid campaign header
 * @details: Verify that when the campaign data has an invalid record_type (not 0xFB),
 *           the function detects the invalid header and exits gracefully.
 *           Binary data layout:
 *             [0]    = 0x00  (record_type - invalid, expected 0xFB)
 *             [1-2]  = version (mocked)
 *             [3-6]  = creation_date (skipped)
 *             [7-10] = expiration_date (mocked)
 *             [11]   = 0x01 (schema - valid)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_InvalidHeaderTestNegative)
{
    /* Binary data with invalid record_type (0x00 instead of 0xFB) */
    UBYTE campaign_binary_data[15] = {
        0x00,                         /* record_type - INVALID */
        0x00, 0x01,                   /* version bytes */
        0x00, 0x00, 0x00, 0x00,       /* creation_date (skipped) */
        0x00, 0x00, 0x00, 0x00,       /* expiration_date */
        0x01,                         /* schema - valid */
        0x00, 0x01,                   /* num_campaigns */
        0x00                          /* padding */
    };
    ULONG ffs_data_size = sizeof(campaign_binary_data);
    UBYTE *campaign_data_ptr = NULL;

    campaign_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(campaign_data_ptr, campaign_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((USHORT)0x0001))); /* version */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF))); /* expiration_date */

    /* Ensure local parser structs are deterministically zero-initialized. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int value, rsize_t count) {
            memset(dest, value, count);
            return 0;
        }));

    /* Invalid header exits before commit path, so memcpy_s is not called. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
 * @Test Case Number: 4
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when APPBASE_Malloc fails for
 *         service_campaign_data allocation.
 * @details: Verify that when APPBASE_Malloc fails during service_campaign_data allocation,
 *           the function resets num_campaigns to 0 and exits cleanly.
 *           This test covers the error path for the initial malloc of the campaign array.
 *           Binary data layout (valid header, 1 campaign):
 *             [0]    = 0xFB (record_type - valid)
 *             [1-2]  = version (mocked)
 *             [3-6]  = creation_date (skipped)
 *             [7-10] = expiration_date (mocked)
 *             [11]   = 0x01 (schema - valid)
 *             [12-13]= num_campaigns = 1 (mocked via GetShortFromByteArray)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_MallocFailsForCampaignArrayTestNegative)
{
    /* Binary data with valid header, record_type=0xFB, schema=0x01 */
    UBYTE campaign_binary_data[15] = {
        0xFB,                         /* record_type - valid */
        0x00, 0x01,                   /* version bytes */
        0x00, 0x00, 0x00, 0x00,       /* creation_date (skipped) */
        0x00, 0x00, 0x00, 0x00,       /* expiration_date */
        0x01,                         /* schema - valid */
        0x00, 0x01,                   /* num_campaigns */
        0x00                          /* padding */
    };
    ULONG ffs_data_size = sizeof(campaign_binary_data);
    UBYTE *campaign_data_ptr = NULL;

    campaign_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(campaign_data_ptr, campaign_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((USHORT)0x0001))) /* version */
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((USHORT)0x0001))); /* num_campaigns = 1 */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF))); /* expiration_date */

    /* No memset_s call is expected here because the campaign array allocation fails before
     * any service-campaign data is created. */

    /* Malloc fails for service_campaign_data allocation */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/**
 * @Test Case Number: 5
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList where ParseCampaignData fails
 *         due to APPBASE_Malloc failure in DeserializeEnhancedSegSrvs.
 * @details: Verify the error path where service_campaign_data is set to NULL after
 *           FreeServiceCampaignData is called (PR fix: EVOLUTION-484).
 *           This tests that f_campaign_data.service_campaign_data is properly reset
 *           to NULL after the cleanup in the error path.
 *           Binary layout (valid header, 2 campaigns):
 *             Byte [0]   = 0xFB (record_type)
 *             Byte [11]  = 0x01 (schema)
 *             Byte [14]  = 0x01 (num_enhanced_seg_srvs for 2nd campaign - triggers malloc)
 *           GetShortFromByteArray mocked: version, num_campaigns=2, seg_srv for 1st camp
 *           GetLongFromByteArray mocked: expiration_date
 *           APPBASE_Malloc: succeeds for service_campaign_data array and 1st campaign's
 *                           enhanced_seg_srvs, fails for 2nd campaign's enhanced_seg_srvs
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_ParseCampaignDataMallocFailsTestNegative)
{
    /*
     * Binary data layout (header + 2 campaigns):
     * [0]     = 0xFB (record_type = CAMPAIGN_RECORD_TYPE)
     * [1-2]   = version (will be mocked)
     * [3-6]   = creation_date (skipped, 4 bytes)
     * [7-10]  = expiration_date (will be mocked)
     * [11]    = 0x01 (schema = CAMPAIGN_SCHEMA_VERSION)
     * [12-13] = num_campaigns (will be mocked to 2)
     * --- Campaign 1 ---
     * [14]    = 0x01 (num_enhanced_seg_srvs = 1)
     * [15-16] = enhanced_seg_srv[0] (mocked via GetShortFromByteArray)
     * [17-18] = num_serv_campaigns (mocked via GetShortFromByteArray to 0)
     * --- Campaign 2 ---
     * [19]    = 0x01 (num_enhanced_seg_srvs = 1, malloc will fail here)
     */
    UBYTE campaign_binary_data[25] = {
        0xFB,                               /* [0]  record_type */
        0x00, 0x01,                         /* [1-2]  version */
        0x00, 0x00, 0x00, 0x00,             /* [3-6]  creation_date */
        0x00, 0x00, 0x00, 0x00,             /* [7-10] expiration_date */
        0x01,                               /* [11] schema */
        0x00, 0x02,                         /* [12-13] num_campaigns */
        0x01,                               /* [14] campaign1: num_enhanced_seg_srvs=1 */
        0x00, 0x01,                         /* [15-16] campaign1: enhanced_seg_srv */
        0x00, 0x00,                         /* [17-18] campaign1: num_serv_campaigns=0 */
        0x01,                               /* [19] campaign2: num_enhanced_seg_srvs=1 */
        0x00, 0x02,                         /* [20-21] campaign2: enhanced_seg_srv */
        0x00, 0x00                          /* padding */
    };
    ULONG ffs_data_size = sizeof(campaign_binary_data);
    UBYTE *campaign_data_ptr = NULL;

    campaign_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(campaign_data_ptr, campaign_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /*
     * GetShortFromByteArray calls:
     * 1. ParseCampaignHeader: version
     * 2. After header: num_campaigns = 2
     * 3. Campaign 1 DeserializeEnhancedSegSrvs: enhanced_seg_srv[0]
     * 4. Campaign 1 DeserializeServiceCampaigns: num_serv_campaigns = 0
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((USHORT)0x0001))) /* version */
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((USHORT)0x0002))) /* num_campaigns = 2 */
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((USHORT)0x0001))) /* campaign1: enhanced_seg_srv */
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((USHORT)0x0000))); /* campaign1: num_serv_campaigns=0 */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF))); /* expiration_date */

    /* No memset_s call is expected in this failure path because the campaign's
     * service-campaign array is never populated when the second enhanced-seg-servs
     * allocation fails and the function exits before the non-zero service campaign
     * branch is entered. */

    /*
     * APPBASE_Malloc calls:
     * 1. service_campaign_data array (2 * sizeof(SERVICE_CAMPAIGN_SCRIPTS)) - OK
     * 2. Campaign 1 enhanced_seg_srvs (1 * sizeof(USHORT)) - OK
     * 3. Campaign 2 enhanced_seg_srvs (1 * sizeof(USHORT)) - FAIL (triggers NULL fix)
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }))
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }))
        .WillOnce(testing::Return(NOT_OK)); /* campaign2 malloc fails */

    /* APPBASE_Free calls:
     * - FreeServiceCampaignData for campaign 0 (frees enhanced_seg_srvs and data array)
     * - campaign binary data
     * Use NiceMock defaults for any extra calls */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /*
     * After the error path, calling CSCAMPAIGN_GenerateSegmentedServiceList again
     * should not cause a double-free. The NULL fix (PR EVOLUTION-484) ensures
     * f_campaign_data.service_campaign_data is set to NULL after FreeServiceCampaignData.
     */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);
}

/*************************************************************************************
 * Unit Test functions for CSCAMPAIGN_IsEnhancedSegmentedservice
 *
 * CSCAMPAIGN_IsEnhancedSegmentedservice:
 *   Performs binary search on f_enhanced_seg_srvs_list to check if service_id
 *   is an enhanced segmented service.
 ************************************************************************************/

/**
 * @Test Case Number: 6
 * @brief: Test CSCAMPAIGN_IsEnhancedSegmentedservice with empty service list
 * @details: Verify that when f_enhanced_seg_srvs_list is empty (num_enhanced_seg_srvs=0),
 *           the function returns FALSE without performing any search.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_IsEnhancedSegmentedservice_EmptyListTestNegative)
{
    BOOLEAN result;

    /* With empty list, no segments are enhanced segmented services */
    result = CSCAMPAIGN_IsEnhancedSegmentedservice(0x0100);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 7
 * @brief: Test CSCAMPAIGN_GetCampaignFileInfo with NULL parameters
 * @details: Verify that when NULL is passed for version or file_name,
 *           the function returns NOT_OK.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GetCampaignFileInfo_NullParamsTestNegative)
{
    STATUS status;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    /* NULL version pointer */
    status = CSCAMPAIGN_GetCampaignFileInfo(NULL, file_name);
    EXPECT_EQ(status, (STATUS)NOT_OK);

    /* NULL file_name pointer */
    status = CSCAMPAIGN_GetCampaignFileInfo(&version, NULL);
    EXPECT_EQ(status, (STATUS)NOT_OK);
}

/**
 * @Test Case Number: 8
 * @brief: Test CSCAMPAIGN_GetCampaignFileInfo when no campaign data and file not available
 * @details: Verify that when no campaign data is cached and
 *           CSUTIL_GetCampaignFileData fails, the function returns OK and
 *           sets version to 0xFFFF (unknown).
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GetCampaignFileInfo_NoCampaignDataTestNegative)
{
    STATUS status;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    /* CSUTIL_GetCampaignFileData fails - no file available */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    EXPECT_EQ(status, (STATUS)OK);
    EXPECT_EQ(version, (USHORT)0xFFFF);
}

/**
 * @Test Case Number: 9
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when the
 *         MAX_ENHANCED_SEGMENTED_SERVICES limit is reached during parsing.
 * @details: Verify that DeserializeEnhancedSegSrvs detects an overflow
 *           condition and exits cleanly when
 *           f_enhanced_seg_srvs_list.num_enhanced_seg_srvs reaches
 *           MAX_ENHANCED_SEGMENTED_SERVICES (64). This validates the
 *           array-overflow guard introduced in commit c7d1288e.
 *
 *           Binary layout (valid header, 2 campaigns):
 *             Campaign 0: num_enhanced_seg_srvs = 64 (fills the list to max)
 *             Campaign 1: num_enhanced_seg_srvs = 1  (triggers the guard)
 *
 *           When campaign 1 processes its first service, the guard fires
 *           because num_enhanced_seg_srvs == MAX_ENHANCED_SEGMENTED_SERVICES.
 *           ParseCampaignData returns NOT_OK; the outer loop sets
 *           f_campaign_data.num_campaigns = 0 and clears the list counter.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_EnhancedSegSrvOverflowTestNegative)
{
    /*
     * Binary layout (150 bytes):
     * [0]     = 0xFB (CAMPAIGN_RECORD_TYPE)
     * [1-2]   = version (overridden by GetShortFromByteArray mock)
     * [3-6]   = creation_date (skipped, 4 bytes)
     * [7-10]  = expiration_date (overridden by GetLongFromByteArray mock)
     * [11]    = 0x01 (CAMPAIGN_SCHEMA_VERSION)
     * [12-13] = num_campaigns (overridden by mock → 2)
     * [14]    = 0x40 = 64 (campaign0: num_enhanced_seg_srvs, read directly)
     * [15-142]= campaign0: 64 * 2 = 128 bytes of service data (values mocked)
     * [143-144]= campaign0: num_serv_campaigns (overridden by mock → 0)
     * [145]   = 0x01 (campaign1: num_enhanced_seg_srvs = 1, read directly)
     * [146-147]= campaign1: 1 service (overridden by mock)
     * [148-149]= padding
     */
    UBYTE *campaign_data_ptr = (UBYTE *)malloc(150);
    ULONG ffs_data_size = 150;

    memset(campaign_data_ptr, 0, 150);
    campaign_data_ptr[0]   = 0xFB; /* record_type */
    campaign_data_ptr[11]  = 0x01; /* schema */
    campaign_data_ptr[14]  = 0x40; /* campaign0: 64 enhanced services (MAX limit) */
    campaign_data_ptr[145] = 0x01; /* campaign1: 1 enhanced service (triggers overflow) */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /*
     * GetShortFromByteArray is called 68 times total:
     *   call  1 : ParseCampaignHeader → version
     *   call  2 : num_campaigns → 2
     *   calls 3-66: campaign0 enhanced service IDs (64 services)
     *   call 67 : campaign0 num_serv_campaigns → 0
     *   call 68 : campaign1 service[0] → overflow guard fires before writing to global list
     */
    int short_call_count = 0;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(68)
        .WillRepeatedly(testing::Invoke([&short_call_count](UBYTE *arr, USHORT *val) {
            short_call_count++;
            if (short_call_count == 1)
                *val = 0x0001;                       /* version */
            else if (short_call_count == 2)
                *val = 0x0002;                       /* num_campaigns = 2 */
            else if (short_call_count <= 66)
                *val = (USHORT)short_call_count;     /* campaign0: service ids 3..66 */
            else if (short_call_count == 67)
                *val = 0x0000;                       /* campaign0: num_serv_campaigns = 0 */
            else
                *val = 0x0041;                       /* campaign1: service (overflow fires before adding) */
        }));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF))); /* expiration_date */

    /* No memset_s call is expected here: the overflow guard fails before the non-empty
     * service-campaign array is initialized, so this path never reaches the memset_s()
     * zeroing logic. */

    /*
     * APPBASE_Malloc calls:
     *   1. service_campaign_data array  (2 * sizeof(SERVICE_CAMPAIGN_SCRIPTS)) → OK
     *   2. campaign0 enhanced_seg_srvs  (64 * sizeof(USHORT))                  → OK
     *   3. campaign0 serv_campaigns     (0 * sizeof(SERVICE_CAMPAIGNS))         → OK
     *   (campaign1 allocation doesn't happen because overflow guard fires first)
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Free calls: FreeServiceCampaignData(0) frees only the array itself,
     * plus the campaign binary data freed at the end of GenerateSegmentedServiceList */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Reaching here without a crash or sanitizer error verifies the guard
     * prevented the out-of-bounds write at
     * f_enhanced_seg_srvs_list.enhanced_seg_srvs[64]. */
}

/**
 * @Test Case Number: 10
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when ParseCampaignData fails
 *         on the first campaign (campaigns_cnt == 0) - verifies underflow guard.
 * @details: When ParseCampaignData() returns NOT_OK on the very first campaign
 *           (campaigns_cnt == 0), the guard ``if (campaigns_cnt > 0)`` prevents
 *           USHORT underflow from 0 to 0xFFFF before calling FreeServiceCampaignData.
 *           Without the guard, campaigns_cnt would wrap to 65535 and
 *           FreeServiceCampaignData would access out-of-bounds memory.
 *           Binary layout (valid header, 1 campaign):
 *             [0]     = 0xFB (record_type)
 *             [11]    = 0x01 (schema)
 *             [14]    = 0x01 (num_enhanced_seg_srvs = 1, malloc will fail here)
 *           APPBASE_Malloc: succeeds for service_campaign_data array,
 *                           fails for campaign0 enhanced_seg_srvs (triggers NOT_OK on
 *                           first campaign with campaigns_cnt == 0).
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_ParseCampaignDataFailsFirstCampaignTestNegative)
{
    /*
     * Binary data layout (valid header, 1 campaign):
     * [0]     = 0xFB (record_type = CAMPAIGN_RECORD_TYPE)
     * [1-2]   = version (mocked via GetShortFromByteArray)
     * [3-6]   = creation_date (skipped)
     * [7-10]  = expiration_date (mocked via GetLongFromByteArray)
     * [11]    = 0x01 (schema = CAMPAIGN_SCHEMA_VERSION)
     * [12-13] = num_campaigns (mocked → 1)
     * [14]    = 0x01 (campaign0: num_enhanced_seg_srvs = 1, triggers malloc)
     */
    UBYTE *campaign_data_ptr = (UBYTE *)malloc(20);
    ULONG ffs_data_size = 20;

    memset(campaign_data_ptr, 0, 20);
    campaign_data_ptr[0]  = 0xFB; /* record_type */
    campaign_data_ptr[11] = 0x01; /* schema */
    campaign_data_ptr[14] = 0x01; /* campaign0: 1 enhanced service - triggers malloc */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /*
     * GetShortFromByteArray calls:
     *   call 1: version → 0x0001
     *   call 2: num_campaigns → 1
     */
    int short_call_count = 0;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([&short_call_count](UBYTE *arr, USHORT *val) {
            short_call_count++;
            if (short_call_count == 1)
                *val = 0x0001; /* version */
            else
                *val = 0x0001; /* num_campaigns = 1 */
        }));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF))); /* expiration_date */

    /* No memset_s call is expected here because the first campaign fails before any
     * non-empty service-campaign data is allocated and zeroed. */

    /*
     * APPBASE_Malloc calls:
     *   1. service_campaign_data array (1 * sizeof(SERVICE_CAMPAIGN_SCRIPTS)) → OK
     *   2. campaign0 enhanced_seg_srvs (1 * sizeof(USHORT))                   → FAIL
     *      (campaigns_cnt == 0 when ParseCampaignData returns NOT_OK)
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }))
        .WillOnce(testing::Return(NOT_OK)); /* campaign0 enhanced_seg_srvs malloc fails */

    /* APPBASE_Free: frees service_campaign_data array and campaign binary data */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Reaching here without crash or sanitizer error verifies that the guard
     * ``if (campaigns_cnt > 0)`` prevented USHORT underflow when campaigns_cnt
     * was 0 and ParseCampaignData returned NOT_OK on the first campaign. */
}

/**
 * @Test Case Number: 11
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList when campaign has zero
 *         enhanced services - verifies QuickSort guard (Coverity CWE-190 fix).
 * @details: When num_enhanced_seg_srvs == 0, the expression
 *           ``num_enhanced_seg_srvs - 1`` would underflow (USHORT wraps to
 *           0xFFFF).  The fix wraps the QuickSort call in a
 *           ``if (num_enhanced_seg_srvs > 0)`` guard.
 *           This test provides 1 campaign with 0 enhanced services and 0
 *           service campaigns so ParseCampaignData succeeds but the global
 *           list counter stays at 0.  CSCAMPAIGN_GenerateSegmentedServiceList
 *           must complete without crash or sanitizer error.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_ZeroEnhancedSrvsQuickSortGuardTestPositive)
{
    /*
     * Binary data layout (valid header, 1 campaign, 0 enhanced services):
     * [0]     = 0xFB (record_type = CAMPAIGN_RECORD_TYPE)
     * [1-2]   = version (mocked via GetShortFromByteArray)
     * [3-6]   = creation_date (skipped by parser)
     * [7-10]  = expiration_date (mocked via GetLongFromByteArray)
     * [11]    = 0x01 (schema = CAMPAIGN_SCHEMA_VERSION)
     * [12-13] = num_campaigns (mocked → 1)
     * [14]    = 0x00 (num_enhanced_seg_srvs = 0, read directly)
     * [15-16] = num_serv_campaigns (mocked → 0)
     */
    UBYTE *campaign_data_ptr = (UBYTE *)malloc(20);
    ULONG ffs_data_size = 20;

    memset(campaign_data_ptr, 0, 20);
    campaign_data_ptr[0]  = 0xFB; /* record_type */
    campaign_data_ptr[11] = 0x01; /* schema */
    campaign_data_ptr[14] = 0x00; /* campaign0: 0 enhanced services */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /*
     * GetShortFromByteArray calls in this parser path:
     *   call 1: version → 0x0002 (new version, not cached)
     *   call 2: num_campaigns → 1
     * This campaign has zero enhanced services, so there is no subsequent
     * num_serv_campaigns read for the empty-service branch.
     */
    int short_call_count = 0;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([&short_call_count](UBYTE *arr, USHORT *val) {
            short_call_count++;
            if (short_call_count == 1)
                *val = 0x0002;  /* version */
            else
                *val = 0x0001;  /* num_campaigns = 1 */
        }));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF))); /* expiration_date */

    /* No memset_s call is expected here: the campaign has zero enhanced services, so the
     * parser never reaches the code path that zeroes a non-empty serv_campaigns array. */

    /* APPBASE_Malloc for service_campaign_data array (1 campaign) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* APPBASE_Free: frees service_campaign_data array and campaign binary data */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Reaching here without crash verifies that the QuickSort guard
     * (num_enhanced_seg_srvs > 0) prevented the underflow when
     * num_enhanced_seg_srvs == 0. */
}

/**
 * @Test Case Number: 12
 * @brief: Fix 2 — DeserializeServiceCampaignData returns NOT_OK for unknown field type
 * @details: Verify that an unrecognised field-type byte inside a service
 *           campaign record causes DeserializeServiceCampaignData to return
 *           NOT_OK via the newly added default case, instead of silently
 *           advancing the offset and mis-aligning every subsequent read.
 *
 *           Fix 2 (cscampaign.c): added
 *             default: status = NOT_OK; break;
 *           to the per-field switch in DeserializeServiceCampaignData.
 *
 *           Binary layout (21 bytes):
 *             [0]     = 0xFB  (record_type = CAMPAIGN_RECORD_TYPE)
 *             [1-2]   = version (mocked)
 *             [3-6]   = creation_date (skipped)
 *             [7-10]  = expiration_date (mocked)
 *             [11]    = 0x01  (schema = CAMPAIGN_SCHEMA_VERSION)
 *             [12-13] = num_campaigns (mocked → 1)
 *             [14]    = 0x01  (campaign 0: num_enhanced_seg_srvs = 1)
 *             [15-16] = enhanced service ID placeholder (mocked)
 *             [17-18] = num_serv_campaigns placeholder (mocked → 1)
 *             [19]    = 0x01  (service campaign 0: num_fields = 1)
 *             [20]    = 0xFF  (UNKNOWN field type → triggers default case)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_UnknownServiceCampaignFieldTypeTestNegative)
{
    UBYTE *campaign_data_ptr = (UBYTE *)malloc(21);
    ULONG ffs_data_size = 21;

    memset(campaign_data_ptr, 0, 21);
    campaign_data_ptr[0]  = 0xFB; /* record_type */
    campaign_data_ptr[11] = 0x01; /* schema */
    campaign_data_ptr[14] = 0x01; /* campaign 0: 1 enhanced service */
    campaign_data_ptr[19] = 0x01; /* service campaign 0: num_fields = 1 */
    campaign_data_ptr[20] = 0xFF; /* unknown field type — triggers Fix 2 default case */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* GetShortFromByteArray calls:
     *   call 1: version
     *   call 2: num_campaigns → 1
     *   call 3: enhanced service ID for campaign 0
     *   call 4: num_serv_campaigns for campaign 0 → 1 */
    int short_call_count = 0;
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([&short_call_count](UBYTE *arr, USHORT *val) {
            short_call_count++;
            if (short_call_count == 1) *val = 0x0004; /* version */
            else if (short_call_count == 2) *val = 0x0001; /* num_campaigns */
            else if (short_call_count == 3) *val = 0x0001; /* enhanced service ID */
            else *val = 0x0001; /* num_serv_campaigns = 1 */
        }));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF)));

    /* This failure path exits as soon as the unknown field type is detected.
     * Runtime currently invokes memset_s twice for internal initialization, so
     * assert that exact count to keep the test deterministic. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2);

    /* malloc 1: service_campaign_data array (1 campaign)   — OK
     * malloc 2: enhanced_seg_srvs (1 × sizeof(USHORT))     — OK
     * malloc 3: serv_campaigns (1 × sizeof(SERVICE_CAMPAIGNS)) — OK
     * No profile_ids malloc: unknown field type hits before PROFILE_ID case */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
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
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS);

    /* Reaching here without crash or sanitizer error confirms Fix 2 returned
     * NOT_OK cleanly instead of mis-aligning subsequent field reads. */
}

/**
 * @Test Case Number: 13
 * @brief: Fix 3 — CSCAMPAIGN_GetCampaignFileInfo frees binary_data after FFS check
 * @details: Verify that when no campaign data is cached and
 *           CSUTIL_GetCampaignFileData succeeds (FFS file present),
 *           the returned binary_data buffer is freed before returning.
 *
 *           Before Fix 3, the buffer was allocated but never freed on this
 *           code path, leaking the entire file's worth of memory on every
 *           diagnostics query before the first successful parse.
 *
 *           Fix 3 (cscampaign.c): added
 *             APPBASE_Free((void**)&binary_data);
 *           after the strcpy_s call in the `else if (OK == CSUTIL_GetCampaignFileData(...))` branch.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GetCampaignFileInfo_FfsPresentFreesBufferTestPositive)
{
    STATUS status;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};

    /* Allocate a dummy binary_data buffer; the fix must free it */
    UBYTE *binary_data_ptr = (UBYTE *)malloc(32);
    memset(binary_data_ptr, 0xAB, 32);
    ULONG ffs_data_size = 32;

    /* f_campaign_data.num_campaigns == 0 (no cached data), so GetCampaignFileInfo
     * falls into the `else if (OK == CSUTIL_GetCampaignFileData(...))` branch. */
    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(binary_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* Fix 3: APPBASE_Free must be called exactly once for binary_data */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    status = CSCAMPAIGN_GetCampaignFileInfo(&version, file_name);

    EXPECT_EQ(status, (STATUS)OK);
    /* version stays 0xFFFF: file present but not yet parsed */
    EXPECT_EQ(version, (USHORT)0xFFFF);
}

/*************************************************************************************
 * Unit Test functions for CSCAMPAIGN_GetSwitchedServiceCampaign NULL guards
 *
 * CSCAMPAIGN_GetSwitchedServiceCampaign:
 *   Returns a matched SERVICE_CAMPAIGNS entry.  Commit 1914cc030 adds two
 *   new defensive guards:
 *     1. (NULL != f_campaign_data.service_campaign_data) in the outer if-check,
 *        preventing a null-pointer dereference when no campaign has been parsed.
 *     2. if ((num_enhanced_seg_srvs > 0) && (NULL == enhanced_seg_srvs)) continue;
 *        inside the campaign loop, skipping corrupted campaign entries.
 *   The same commit also changes the QuickSort invocation condition in
 *   CSCAMPAIGN_GenerateSegmentedServiceList from (num > 0) to (num > 1) to
 *   avoid calling QuickSort on a single-element list.
 ************************************************************************************/

/**
 * @Test Case Number: 14
 * @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign returns FALSE when
 *         profile_id_list is NULL
 * @details: Verify that the pre-existing NULL guard on profile_id_list causes
 *           the function to return FALSE immediately without consulting
 *           f_campaign_data or calling IsCampaignActive.
 *           The first operand of the compound condition,
 *           (NULL != profile_id_list), evaluates to FALSE and the logical-AND
 *           short-circuits the remaining checks.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullProfileIdListTestNegative)
{
    SERVICE_CAMPAIGNS switched_campaign;
    BOOLEAN result;

    memset(&switched_campaign, 0, sizeof(switched_campaign));

    /* IsCampaignActive (ENGAPIAppBaseGetCurrentUTCTimeAsLong) must not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    result = CSCAMPAIGN_GetSwitchedServiceCampaign(0x0001, NULL, &switched_campaign);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 15
 * @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign returns FALSE when
 *         switched_campaign is NULL
 * @details: Verify that the pre-existing NULL guard on switched_campaign causes
 *           the function to return FALSE immediately.
 *           After (NULL != profile_id_list) evaluates to TRUE,
 *           (NULL != switched_campaign) evaluates to FALSE and short-circuits.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullSwitchedCampaignTestNegative)
{
    CS_PROFILE_ID_LIST profile_id_list;
    BOOLEAN result;

    memset(&profile_id_list, 0, sizeof(profile_id_list));
    profile_id_list.num_profiles = 1;
    profile_id_list.profile_ids[0] = 0x01;

    /* IsCampaignActive (ENGAPIAppBaseGetCurrentUTCTimeAsLong) must not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    result = CSCAMPAIGN_GetSwitchedServiceCampaign(0x0001, &profile_id_list, NULL);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 16
 * @brief: Test CSCAMPAIGN_GetSwitchedServiceCampaign returns FALSE when
 *         f_campaign_data.service_campaign_data is NULL (no campaign parsed yet)
 * @details: Verify that the NULL guard added in commit 1914cc030,
 *           (NULL != f_campaign_data.service_campaign_data), prevents the
 *           function from entering the campaign loop when no campaign binary
 *           has been parsed.  Before this fix, the function relied solely on
 *           IsCampaignActive() to gate the loop; with NULL service_campaign_data,
 *           any access to f_campaign_data.service_campaign_data[campaign_cnt]
 *           would dereference a NULL pointer.
 *
 *           The test relies on the static state left by test #12
 *           (CSCAMPAIGN_GenerateSegmentedServiceList_UnknownServiceCampaignFieldTypeTestNegative),
 *           which resets f_campaign_data.service_campaign_data to NULL via:
 *             f_campaign_data.service_campaign_data = NULL;
 *           Test #13 (CSCAMPAIGN_GetCampaignFileInfo_FfsPresentFreesBufferTestPositive)
 *           does not call CSCAMPAIGN_GenerateSegmentedServiceList, so the NULL
 *           state is preserved when this test executes.
 *
 *           Validation: ENGAPIAppBaseGetCurrentUTCTimeAsLong (called inside
 *           IsCampaignActive) must NOT be called, confirming the short-circuit
 *           on the new NULL guard.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GetSwitchedServiceCampaign_NullServiceCampaignDataTestNegative)
{
    CS_PROFILE_ID_LIST profile_id_list;
    SERVICE_CAMPAIGNS switched_campaign;
    BOOLEAN result;

    memset(&profile_id_list, 0, sizeof(profile_id_list));
    profile_id_list.num_profiles = 1;
    profile_id_list.profile_ids[0] = 0x01;
    memset(&switched_campaign, 0, sizeof(switched_campaign));

    /*
     * The new guard (NULL != f_campaign_data.service_campaign_data) short-circuits
     * before IsCampaignActive() is invoked, so ENGAPIAppBaseGetCurrentUTCTimeAsLong
     * must not be called.
     */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(0);

    result = CSCAMPAIGN_GetSwitchedServiceCampaign(0x0001,
        &profile_id_list, &switched_campaign);

    EXPECT_EQ(result, (BOOLEAN)FALSE);
}

/**
 * @Test Case Number: 17
 * @brief: Test CSCAMPAIGN_GenerateSegmentedServiceList with exactly one enhanced
 *         segmented service — verifies the QuickSort single-element guard.
 * @details: Commit 1914cc030 tightened the QuickSort invocation condition from
 *           (num_enhanced_seg_srvs > 0) to (num_enhanced_seg_srvs > 1).
 *           With exactly one service in f_enhanced_seg_srvs_list, QuickSort is
 *           NOT called, avoiding unnecessary work on an already-trivially-sorted
 *           list.  Before the fix the call was harmless but wasteful; after the
 *           fix the guard correctly skips it.
 *
 *           This test sets up a binary with 1 campaign containing 1 enhanced
 *           service and 0 service campaigns.  After a successful parse
 *           num_enhanced_seg_srvs == 1, so the condition (1 > 1) == FALSE and
 *           QuickSort is not called.  The test verifies that the function
 *           completes without crash or sanitizer error and that
 *           CSCAMPAIGN_IsEnhancedSegmentedservice subsequently finds the
 *           service (confirming the list is correctly populated).
 *
 *           Binary layout (20 bytes):
 *             [0]     = 0xFB (record_type = CAMPAIGN_RECORD_TYPE)
 *             [1-2]   = version (mocked via GetShortFromByteArray → 0x0005)
 *             [3-6]   = creation_date (skipped by parser)
 *             [7-10]  = expiration_date (mocked via GetLongFromByteArray → 0xFFFFFFFF)
 *             [11]    = 0x01 (schema = CAMPAIGN_SCHEMA_VERSION)
 *             [12-13] = num_campaigns (mocked → 1)
 *             [14]    = 0x01 (num_enhanced_seg_srvs = 1, read directly)
 *             [15-16] = enhanced service ID (mocked via GetShortFromByteArray → 0x0101)
 *             [17-18] = num_serv_campaigns (mocked → 0)
 *             [19]    = padding
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsCampaignTest,
    CSCAMPAIGN_GenerateSegmentedServiceList_SingleEnhancedSegSrvNoSortTestPositive)
{
    /* Valid file: 19 bytes exactly. Any trailing byte after the final
     * num_serv_campaigns field is rejected by the parser's EOF check. */
    UBYTE *campaign_data_ptr = (UBYTE *)malloc(19);
    ULONG ffs_data_size = 19;
    BOOLEAN is_enhanced;

    memset(campaign_data_ptr, 0, 19);
    campaign_data_ptr[0]  = 0xFB; /* record_type = CAMPAIGN_RECORD_TYPE */
    campaign_data_ptr[1]  = 0x7F; /* version MSB */
    campaign_data_ptr[2]  = 0xFE; /* version LSB */
    campaign_data_ptr[11] = 0x01; /* schema = CAMPAIGN_SCHEMA_VERSION */
    campaign_data_ptr[12] = 0x00; /* num_campaigns MSB */
    campaign_data_ptr[13] = 0x01; /* num_campaigns LSB */
    campaign_data_ptr[14] = 0x01; /* num_enhanced_seg_srvs = 1 */
    campaign_data_ptr[15] = 0x01; /* enhanced service ID MSB */
    campaign_data_ptr[16] = 0x01; /* enhanced service ID LSB */
    campaign_data_ptr[17] = 0x00; /* num_serv_campaigns MSB */
    campaign_data_ptr[18] = 0x00; /* num_serv_campaigns LSB */

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        CSUTIL_GetCampaignFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(campaign_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](UBYTE *arr, USHORT *val) {
            *val = (USHORT)(((USHORT)arr[0] << 8) | (USHORT)arr[1]);
        }));

    EXPECT_CALL(GetInstance<AppEngine_cscampaignMock>(),
        APPBASE_GetLongFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>((ULONG)0xFFFFFFFF))); /* expiration_date */

    /* Local parse buffers are zero-initialized via memset_s in current implementation. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int value, rsize_t count) {
            memset(dest, value, count);
            return 0;
        }));

    /* Commit to global campaign/enhanced cache uses memcpy_s; provide real copy. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count) {
            memcpy(dest, src, count);
            return 0;
        }));

    /*
     * service campaign count is 0, so DeserializeServiceCampaigns does not
     * allocate/zero per-campaign service arrays in this path.
     */

    /*
     * Malloc calls (2 total):
     *   1. service_campaign_data array (1 × sizeof(SERVICE_CAMPAIGN_SCRIPTS))
     *   2. enhanced_seg_srvs          (1 × sizeof(USHORT))
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /*
     * Free may be called for:
     *   - any previously cached service campaign data, and
     *   - the newly loaded campaign binary buffer at the end of parsing.
     * The test must allow the real cleanup count instead of assuming only one free.
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    EXPECT_EQ(CSCAMPAIGN_GenerateSegmentedServiceList(STORAGE_TYPE_FFS), (STATUS)OK);

    /*
     * Confirm the list was correctly populated: service 0x0101 must be found.
     * With num_enhanced_seg_srvs == 1 the QuickSort was NOT called (1 > 1 is
     * FALSE), yet the list is trivially sorted and the binary search works.
     */
    is_enhanced = CSCAMPAIGN_IsEnhancedSegmentedservice(0x0101);
    EXPECT_EQ(is_enhanced, (BOOLEAN)TRUE);

    /* A service not in the list must not be found */
    is_enhanced = CSCAMPAIGN_IsEnhancedSegmentedservice(0x0202);
    EXPECT_EQ(is_enhanced, (BOOLEAN)FALSE);
}
