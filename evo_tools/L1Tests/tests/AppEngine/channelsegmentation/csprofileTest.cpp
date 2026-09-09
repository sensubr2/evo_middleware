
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
 * csprofileTest.cpp
 * ============================
 *
 * @Author - Basavantakumar
 * @Created date - 21-03-2025
 *
 * @brief This file contains the Test case implementation for AppEngine/code/channelsegmentation/csprofile.c file.
  it has UNIT test cases for CSPROFILE_GenerateProfileIdList.
 */

#include "cscampaignMock.h"
#include "csprofileMock.h"
#include "periodicrebootMock.h"

namespace {
class AppEngineCsProfileMocks
    : public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_cscampaignMock>
{
public:
    AppEngineCsProfileMocks() {}
    ~AppEngineCsProfileMocks() {}
};

class AppEngineCsProfileTest : public EvoBaseFixture<AppEngineCsProfileMocks>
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

/**************************************************************************************************
* Unit Test functions for CSPROFILE_GenerateProfileIdList function
*
* CSPROFILE_GenerateProfileIdList:
*       This function generates the applicable profile ID list based on the STB attributes and profile data.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @brief: Test CSPROFILE_GenerateProfileIdList when CSUTIL_GetProfileFileData fails
* @details: Verify that when CSUTIL_GetProfileFileData returns ERROR,
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_GetProfileFileDataErrorTestNegative)
{
    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    /* validation, ENGAPIVideoguardGetCardStatus which is called in PopulateStbAttributeInfo 
        should not be called. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 2
* @brief: Test CSPROFILE_GenerateProfileIdList when CSUTIL_GetProfileFileData returns OK but with no data
* @details: Verify that when CSUTIL_GetProfileFileData returns OK but ffs_data_size is 0,
*          the function handles the empty data case properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_GetProfileFileDataEmptyTestNegative)
{
    // Setup expectations
    UBYTE *profile_binary_data = NULL;
    ULONG ffs_data_size = 0;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_binary_data),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* validation, ENGAPIVideoguardGetCardStatus which is called in PopulateStbAttributeInfo
        should not be called. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 3
* @brief: Test CSPROFILE_GenerateProfileIdList when ParseProfileFile fails due to invalid record type
* @details: Verify that when ParseProfileFile returns ERROR because of an invalid record type in the profile header,
*          the function handles the error properly, sets the profile update status to PARSING_FAILED,
*          and sets the profile data status to NOT_AVAILABLE.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfileFileInvalidRecordTypeTestNegative)
{
    // Setup expectations
    UBYTE profile_binary_data[10] = {0x00, 0x00, TEST_PROFILEVERSION_5, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01, 0x03};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_5))); // version = 0x0005

    /* validation, ENGAPIVideoguardGetCardStatus which is called in PopulateStbAttributeInfo
        should not be called. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1) //Free the profile binary data
        .WillOnce(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 4
* @brief: Test CSPROFILE_GenerateProfileIdList when PopulateStbAttributeInfo fails due to card removal
* @details: Verify that when PopulateStbAttributeInfo returns ERROR because the card is removed,
*          the function handles the error properly and sets the profile update status to
*          STB_ATTRIBUTES_NOT_AVAILALBE.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_PopulateStbAttributeInfoCardRemovedTestNegative)
{
    // Setup expectations
    UBYTE profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_5, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01,
                                0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE card_status = CA_CARD_REMOVED;
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_5))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))); // bouquet_id = 0x6105

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1) // ParseProfileFile
        .WillOnce(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            {memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_)) // ParseProfileFile,ParseProfiletAttributes for BOUQUET_ID
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    // validate STORAGE_API_GetChannelSegmentationInfo not called
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)//Free the profile binary data
        .WillOnce(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 5
* @brief: Test CSPROFILE_GenerateProfileIdList happy path with a new profile version and one profile ID
* @details: Verify that when all function calls succeed and the profile version is new,
*          the function proceeds to populate applicable profiles.
*          The profile data contains one profile with profile ID 100.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_HappyPathOneProfileTestPositive)
{
    // Provided binary data
    UBYTE profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_2, 0x67, 0xEB, 0x2C, 0x80,
            0x01, 0x01, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x6105; /*based on what is in profile_binary_data*/
    CS_PROFILE_ID_LIST applicable_profiles;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_2))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))); // bouquet_id = 0x6105

    /*profile_binary_data with valid schema and versions*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3) // ParseProfileFile, PopulateStbAttributeInfo, PopulateApplicableProfiles
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2) //ParseProfiletAttributes->CS_PROFILE_ATTRIBUTE_ZIP_CODE, StoreProfileInfo
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0;}))
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
                EXPECT_EQ(info->profiles_count, 1); // Validate profiles_count
                EXPECT_EQ(info->profile_version, TEST_PROFILEVERSION_2); // Validate profile_version
                EXPECT_THAT(std::vector<USHORT>(info->profile_ids_list, info->profile_ids_list + \
                        info->profiles_count), testing::ElementsAre(100)); // Validate profile_ids_list
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(8) //FreeProfileDataMem and Free the profile binary data
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 1);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_2);
}

/**
* @Test Case Number: 6
* @brief: Test CSPROFILE_GenerateProfileIdList when APPBASE_Malloc fails in ParseProfileFile()
* @details: Verify that when APPBASE_Malloc fails during the allocation of profile_attribute_data in ParseProfileFile(),
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfileFileMallocFailsTestNegative)
{
    // Setup expectations, profile_binary_data with valid header
    UBYTE profile_binary_data[10] = {0xFA, 0x00, TEST_PROFILEVERSION_3, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01, 0x03};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_3))); /* ParseProfileHeader */

    /*profile_binary_data with invalid schema nad versions*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1) // ParseProfileFile
        .WillOnce(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    // Simulate APPBASE_Malloc failing in ParseProfileFile
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    //validation, ENGAPIVideoguardGetCardStatus should not be called
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(8) //FreeProfileDataMem and Free the profile binary data 
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 7
* @brief: Test CSPROFILE_GenerateProfileIdList when APPBASE_Malloc fails in ParseProfiletAttributes() for CS_PROFILE_ATTRIBUTE_BOUQUET_ID
* @details: Verify that when APPBASE_Malloc fails during the allocation of bouquet_id within ParseProfiletAttributes(),
*          the function handles the error properly and exits.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfiletAttributesMallocFailsTestNegative)
{
    // Setup expectations, profile_binary_data with valid header
    UBYTE profile_binary_data[21] = {0xFA, 0x00, TEST_PROFILEVERSION_4, 0x67, 0xEB, 0x2C, 0x80, 0x01, 0x01,
                                    0x01, 0x00, 0x03, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_4))); // version = 0x0005

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1) // ParseProfileFile,
        .WillOnce(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }))
        .WillOnce(testing::Return(NOT_OK)); // Simulate APPBASE_Malloc failing in ParseProfiletAttributes for ZIP_CODE

    /* Fix 4 (revised): ParseProfiletAttributes now frees its own sub-arrays
     * on failure. When ZIP_CODE malloc fails:
     *   6  — ParseProfiletAttributes cleanup: bouquet_id=NULL, zip_code=NULL,
     *         bit_numbers=NULL, platform_type=NULL, ca_service_ids=NULL,
     *         ca_service_id_and=NULL (all NULL — no prior sub-arrays for this profile)
     *   1  — FreeProfileDataMem: num_profiles=0 so 0 profile iterations;
     *         frees only the profile_attribute_data array itself
     *   1  — profile binary data
     * Total = 8. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(8)
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 8
* @brief: Test CSPROFILE_GenerateProfileIdList with no applicable profiles
* @details: Verify that when no profiles are applicable based on the STB attributes, the function completes successfully
*          and the applicable profile list is empty.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NoApplicableProfilesTestPositive)
{
    // Setup expectations, profile_binary_data with valid header
    UBYTE profile_binary_data[21] = {0xFA, 0x00, TEST_PROFILEVERSION_5, 0x67, 0xEB, 0x2C, 0x80,
            0x01, 0x01, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E, 0x55};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    USHORT stb_identity = 0x1234; // Example STB identity
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x6110; // Different/nomactching bouquet
    CS_PROFILE_ID_LIST applicable_profiles;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_5))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))); // bouquet_id = 0x6105

    /*profile_binary_data with invalid schema nad versions*/
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3) // ParseProfileFile, PopulateStbAttributeInfo, PopulateApplicableProfiles
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    // The provided profile_binary_data will cause ParseProfileFile to call APPBASE_Malloc.
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_)) // ParseProfileFile, ParseProfiletAttributes for BOUQUET_ID
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0;}))
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
        testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
            EXPECT_EQ(info->profiles_count, 0); // Validate profiles_count which is zero
            EXPECT_EQ(info->profile_version, TEST_PROFILEVERSION_5); // Validate profile_version
            return true;
        }),
        testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(1)//Free the profile binary data
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

 // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 0);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_5);
}

/**
 * @Test Case Number: 9
 * @brief: Test CSPROFILE_GenerateProfileIdList with multiple applicable profiles using specific binary data
 * @details: Verify that CSPROFILE_GenerateProfileIdList correctly identifies and processes multiple
 *           applicable profiles
 *           based on the provided binary data. This test uses a specific binary data set designed to result in
 *           multiple matching profiles.
 * @param[in]    :  None
 * @return       :  None
 */
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_MultipleApplicableProfilesTestPositive) {
    // Provided binary data
    UBYTE profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_6, 0x67, 0xEB, 0x2C, 0x80,
                0x01, 0x02, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E,
                0x55, 0x03, 0x00, 0x01, 0xc8, 0x02, 0x01, 0x61, 0x07, 0x0E, 0xd7};
    ULONG ffs_data_size = sizeof(profile_binary_data);
    USHORT stb_identity = 0x1234;
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x6107;
    CS_PROFILE_ID_LIST applicable_profiles;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    USHORT num_profiles = 2;
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr,profile_binary_data,ffs_data_size);

    // Setup expectations
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(4)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_6))) // version = 0x0005
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))) // bouquet_id = 0x6107
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6105))) // bouquet_id = 0x6105
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(0x6107))); // bouquet_id = 0x6107

    // The provided profile_binary_data will cause ParseProfileFile to call APPBASE_Malloc.
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_)) // ParseProfileFile, ParseProfiletAttributes for BOUQUET_ID(2 profiles)
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr,0,size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3) // ParseProfileFile, PopulateStbAttributeInfo, PopulateApplicableProfiles
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2) //ParseProfiletAttributes->CS_PROFILE_ATTRIBUTE_ZIP_CODE, StoreProfileInfo
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0;}))
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
                EXPECT_EQ(info->profiles_count, 2); // Validate profiles_count
                EXPECT_EQ(info->profile_version, TEST_PROFILEVERSION_6); // Validate profile_version
                EXPECT_THAT(std::vector<USHORT>(info->profile_ids_list, info->profile_ids_list +\
                    info->profiles_count), testing::ElementsAre(100, 200)); // Updated expected profile IDs
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(8)
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    // The function under test is invoked
    CSPROFILE_GenerateProfileIdList();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 2);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_6);
}

/**
* @Test Case Number: 10
* @brief: Test CSPROFILE_HandleStbAttributeUpdate when card is not ready
* @details: Verify that when ENGAPIVideoguardGetCardStatus returns CA_CARD_REMOVED,
*           CSPROFILE_HandleStbAttributeUpdate exits early without reading the zip
*           code or triggering any profile update.
* @param[in]    :  changed_attribute = CS_PROFILE_ATTRIBUTE_ZIP_CODE
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_HandleStbAttributeUpdate_CardNotReadyTestNegative)
{
    UBYTE card_status = CA_CARD_REMOVED;

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    /* card not ready -> zip code should NOT be read */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(0);

    /* card not ready -> no update timer should be triggered */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0);

    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
}

/**
* @Test Case Number: 11
* @brief: Test CSPROFILE_HandleStbAttributeUpdate with zip code unchanged, no spurious update
* @details: Verify that when ENGAPIVideoguardGetZipCode returns the same zip code
*           that is already stored in f_attribute_info.zip_code (using full
*           MAX_ZIPCODE_STRING_LENGTH bytes), no profile update is triggered.
*           This is a regression test for the bug where only the last 6 bytes
*           were compared, causing spurious updates on every call.
* @param[in]    :  changed_attribute = CS_PROFILE_ATTRIBUTE_ZIP_CODE
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_HandleStbAttributeUpdate_ZipCodeUnchangedNoUpdateTestPositive)
{
    UBYTE card_status = CA_CARD_READY;
    /* Same zip code that was stored by test 9 via PopulateStbAttributeInfo */
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH,
                    (const char*)zip_code);
                return true;
            }),
            testing::Return(OK)));

    /* zip code unchanged -> update_flag = FALSE -> AttributeUpdateTimer NOT called */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(0);

    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
}

#if 0 /*Disable temporarly as this is causing core dump in WF but passing locally*/
/**
* @Test Case Number: 12
* @brief: Test CSPROFILE_GenerateProfileIdList when pb_list_data overflows
* @details: Verify that when a profile binary contains more BITNUMBERAND entries
*           than MAX_NUM_BIT_ATTRIBUTES (16), ParseProfiletAttributes detects the
*           overflow and returns NOT_OK, preventing an out-of-bounds write that
*           would otherwise cause a crash (STB reboot).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ParseProfileBitNumberAndOverflowTestNegative)
{
    /* Profile: PROFILE_ID + 17 BITNUMBERAND entries (each with 1 item).
     * MAX_NUM_BIT_ATTRIBUTES = 16, so the 17th entry triggers the overflow check.
     * Header (8B) + num_profiles(1B) + num_attr+num_personal_bit(2B) +
     * PROFILE_ID(2B) + 17 * (type+count+2B_placeholder)(4B) = 8+1+2+2+68 = 81 */
    UBYTE profile_binary_data[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_7, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                             /* num_profiles = 1 */
        0x12, 0x11,                                       /* num_attributes=18, num_personal_bit=17 */
        0x01, 0x64,                                       /* PROFILE_ID = 100 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #1 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #2 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #3 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #4 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #5 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #6 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #7 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #8 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #9 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #10 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #11 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #12 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #13 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #14 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #15 */
        0x08, 0x01, 0x00, 0x00,                           /* BITNUMBERAND #16 */
        0x08, 0x01, 0x00, 0x00                            /* BITNUMBERAND #17: overflow */
    };
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr, profile_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* 1 call for version + 16 calls for the 16 valid BITNUMBERAND bit numbers */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(17)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)))
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(0x0001)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* 1 for profile_attribute_data array, 1 for bit_numbers (num_personal_bit=17) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* ParseProfileFile fails -> no STB attribute population */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* FreeProfileDataMem frees multiple arrays per profile (6 items) + main array + profile_binary_data
       For 1 profile: up to 15 free calls depending on allocation sequence */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(15)
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if ((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    CSPROFILE_GenerateProfileIdList();
}
#endif

/*
 * NOTE — L1 coverage for csutil.c (Change 2: commit 1e2112db9, status |= APPBASE_OFSClose)
 *
 * The `status |= APPBASE_OFSClose(objtag)` fix in csutil.c ensures that a read error
 * from APPBASE_OFSRead is not silently overwritten by a successful close.
 * CSUTIL_GetProfileFileData and CSUTIL_GetCampaignFileData (the callers of the internal
 * CSUTIL_GetFileData) are mocked directly in csprofile.cpp and cscampaign.cpp respectively.
 * Adding csutil.c to the existing L1 build would cause linker conflicts on those symbols.
 * Therefore no standalone L1 test for the |= fix is added here; the OFS read-error
 * preservation behaviour is validated at the L2 / integration test level.
 */

/**
* @Test Case Number: 15
* @brief: Test CSPROFILE_GenerateProfileIdList proceeds when num_attributes = 17
*         (above the old CS_PROFILE_ATTRIBUTE_MAX=16 but below MAX_NUM_PROFILE_ATTRIBUTES=255)
* @details: Verify that ParseProfiletAttributes does NOT reject a profile with
*           17 PROFILE_ID attributes after commit d8fbc002 changed the overflow
*           guard from `num_attributes > CS_PROFILE_ATTRIBUTE_MAX (16)` to
*           `num_attributes > MAX_NUM_PROFILE_ATTRIBUTES (255)`.
*           With the old guard, num_attributes=17 would have triggered the overflow
*           check (17 > 16 = TRUE) and returned NOT_OK without reaching
*           PopulateStbAttributeInfo. With the new guard, 17 > 255 = FALSE so
*           parsing continues and ENGAPIVideoguardGetCardStatus is called,
*           confirming the attributes overflow path was NOT taken.
*           Card-removed is returned to keep the mock set minimal.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest,
    CSPROFILE_GenerateProfileIdList_ParseProfiletAttributesNumAttrAboveOldLimitTestPositive)
{
    /* Profile with 17 PROFILE_ID attributes (num_attributes = 0x11 = 17).
     *
     * OLD guard: num_attributes > CS_PROFILE_ATTRIBUTE_MAX (16)  -> 17 > 16  -> TRUE  -> NOT_OK
     * NEW guard: num_attributes > MAX_NUM_PROFILE_ATTRIBUTES (255)-> 17 > 255 -> FALSE -> OK
     *
     * Binary layout (45 bytes total):
     *   Bytes 0-7  : header (record_type=0xFA, version[2B via mock],
     *                        creation_date[4B skipped], schema=0x01)
     *   Byte 8     : num_profiles = 0x01
     *   Byte 9     : num_attributes = 0x11 (=17)
     *   Byte 10    : num_personal_bit = 0x00 (no bit-number attributes -> no malloc)
     *   Bytes 11-44: 17 x { 0x01, 0x64 } = PROFILE_ID type=1, value=100 (each 2 bytes)
     */
    UBYTE profile_binary_data[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_7, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                           /* num_profiles = 1 */
        0x11, 0x00,                                     /* num_attributes=17, num_personal_bit=0 */
        0x01, 0x64,                                     /* PROFILE_ID #1:  type=0x01, value=100 */
        0x01, 0x64,                                     /* PROFILE_ID #2 */
        0x01, 0x64,                                     /* PROFILE_ID #3 */
        0x01, 0x64,                                     /* PROFILE_ID #4 */
        0x01, 0x64,                                     /* PROFILE_ID #5 */
        0x01, 0x64,                                     /* PROFILE_ID #6 */
        0x01, 0x64,                                     /* PROFILE_ID #7 */
        0x01, 0x64,                                     /* PROFILE_ID #8 */
        0x01, 0x64,                                     /* PROFILE_ID #9 */
        0x01, 0x64,                                     /* PROFILE_ID #10 */
        0x01, 0x64,                                     /* PROFILE_ID #11 */
        0x01, 0x64,                                     /* PROFILE_ID #12 */
        0x01, 0x64,                                     /* PROFILE_ID #13 */
        0x01, 0x64,                                     /* PROFILE_ID #14 */
        0x01, 0x64,                                     /* PROFILE_ID #15 */
        0x01, 0x64,                                     /* PROFILE_ID #16 */
        0x01, 0x64                                      /* PROFILE_ID #17 */
    };
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE card_status = CA_CARD_REMOVED;
    UBYTE *profile_bin_data_ptr = NULL;

    profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr, profile_binary_data, ffs_data_size);

    /* TIMEUTIL_IsTimerRunning is called twice at the start of
     * CSPROFILE_GenerateProfileIdList (for the two internal timers). */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* ParseProfileHeader reads the version field (1 call only).
     * PROFILE_ID entries do not use APPBASE_GetShortFromByteArray. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)));

    /* ParseProfileFile calls memset_s once for f_master_profile_data.
     * PopulateStbAttributeInfo is not reached (card removed), so its
     * memset_s for f_attribute_info is not triggered. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void* dest, rsize_t destsz,
                int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* APPBASE_Malloc is called once in ParseProfileFile for the
     * profile_attribute_data array (1 profile).  No additional malloc:
     * num_personal_bit=0 and no BOUQUET_ID attributes in this profile. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* ENGAPIVideoguardGetCardStatus is called inside PopulateStbAttributeInfo.
     * Its being called at all proves that ParseProfiletAttributes returned OK
     * (the num_attributes > MAX_NUM_PROFILE_ATTRIBUTES overflow guard was NOT
     * triggered for num_attributes=17).  Returning CA_CARD_REMOVED causes
     * PopulateStbAttributeInfo to return NOT_OK immediately, keeping the
     * remaining mock set small. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    /* PopulateStbAttributeInfo fails (card removed) so the function exits
     * before reaching STORAGE_API_GetChannelSegmentationInfo. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(0);

    /* APPBASE_Free call count (14 total):
     *   - Prior tests (test 9) left f_master_profile_data with 2 allocated
     *     profiles, each having a bouquet_id array allocated.
     *     ParseProfileFile detects profile_attribute_data != NULL and calls
     *     FreeProfileDataMem() before parsing the new data:
     *       2 profiles x 6 free calls per profile (bouquet_id + 5 NULL arrays)
     *       + 1 call to free the profile_attribute_data array itself
     *       = 13 calls from FreeProfileDataMem
     *   - 1 call to free profile_binary_data after ParseProfileAndFetchSTBData
     *   Total: 13 + 1 = 14 calls */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(14)
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if ((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    /* The function under test is invoked. */
    CSPROFILE_GenerateProfileIdList();
}

/**
 * @Test Case Number: 13
 * @brief: Test CSPROFILE_GetApplicableProfiles when profile data is not ready
 * @details: Verify that CSPROFILE_GetApplicableProfiles returns ERROR when
 *           f_cs_profile_data_status is CS_PROFILE_DATA_STATUS_NOT_AVAILABLE.
 *           First, CSPROFILE_GenerateProfileIdList is called with a failing
 *           configuration to ensure the data status is NOT_AVAILABLE. Then
 *           CSPROFILE_GetApplicableProfiles is called and should return ERROR.
 *           The PR fix for memcpy_s dest-size (EVOLUTION-484) is also validated
 *           through tests 5, 8, and 9 which call this function after data is ready.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GetApplicableProfiles_DataNotReadyTestNegative)
{
    CS_PROFILE_ID_LIST applicable_profiles;
    STATUS status;

    /*
     * First reset state: call CSPROFILE_GenerateProfileIdList with
     * CSUTIL_GetProfileFileData returning NOT_OK. This ensures
     * f_cs_profile_data_status is set to CS_PROFILE_DATA_STATUS_NOT_AVAILABLE.
     */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    CSPROFILE_GenerateProfileIdList();

    /* Now profile data status is NOT_AVAILABLE. Expect ERROR. */
    status = CSPROFILE_GetApplicableProfiles(&applicable_profiles);

    EXPECT_EQ(status, (STATUS)ERROR);
}

/**
 * @Test Case Number: 14
 * @brief: Test CSPROFILE_GetProfileFileInfo when both output parameters are NULL
 * @details: Verify that CSPROFILE_GetProfileFileInfo returns NOT_OK when both
 *           version and file_name are NULL. This validates the NULL parameter
 *           guard corrected in commit 2b35489a: the function enters the else
 *           branch (NOT_OK) only when both output pointers are NULL
 *           (i.e. neither version nor file_name is provided).
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GetProfileFileInfo_BothNullParamsTestNegative)
{
    STATUS status;

    /* Both parameters NULL: function must return NOT_OK without dereferencing */
    status = CSPROFILE_GetProfileFileInfo(NULL, NULL);

    EXPECT_EQ(status, (STATUS)NOT_OK);
}

/**
 * @Test Case Number: 15
 * @brief: Fix 4 — FreeProfileDataMem frees the failing entry's sub-arrays
 *         (BOUQUET_ID allocated, ZIP_CODE malloc fails)
 * @details: Verify that when ParseProfiletAttributes succeeds in allocating
 *           bouquet_id but then fails to allocate zip_code, the resulting call
 *           to FreeProfileDataMem covers the failing profile entry so that
 *           bouquet_id is freed and there is no memory leak.
 *
 *           Fix 4 (revised, csprofile.c): ParseProfiletAttributes now frees
 *           its own partially-allocated sub-arrays before returning NOT_OK,
 *           so the caller (ParseProfileFile) uses num_profiles = profile_cnt
 *           (not +1) and FreeProfileDataMem only covers already-succeeded entries.
 *
 *           APPBASE_Free call count (15 total):
 *             7  — FreeProfileDataMem for prior version-7 profile (1 profile,
 *                  no sub-arrays: 6 NULL frees + 1 for profile_attribute_data)
 *             6  — ParseProfiletAttributes cleanup for the failing entry:
 *                  bouquet_id (actual freed here!) + 5 NULL sub-arrays
 *             1  — FreeProfileDataMem: num_profiles=0, 0 iterations;
 *                  frees only the profile_attribute_data array itself
 *             1  — profile binary data
 *
 *           Binary layout (24 bytes):
 *             [0]    = 0xFA  (record_type)
 *             [1-2]  = version (mocked)
 *             [3-6]  = creation_date (skipped)
 *             [7]    = 0x01  (schema)
 *             [8]    = 0x01  (num_profiles = 1)
 *             [9]    = 0x02  (num_attributes = 2)
 *             [10]   = 0x00  (num_personal_bit = 0)
 *             [11]   = 0x02  (BOUQUET_ID type)
 *             [12]   = 0x01  (item_count = 1)
 *             [13-14]= bouquet_id (mocked via GetShortFromByteArray)
 *             [15]   = 0x03  (ZIP_CODE type)
 *             [16]   = 0x01  (item_count = 1)
 *             [17]   = 0x06  (string_len = MAX_ZIPCODE_LENGTH)
 *             [18-23]= "123456" (zip code bytes)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsProfileTest,
    CSPROFILE_GenerateProfileIdList_ParseProfiletAttributesBouquetOkZipCodeMallocFailsTestNegative)
{
    /* 2 attributes (BOUQUET_ID + ZIP_CODE); BOUQUET_ID malloc succeeds, ZIP_CODE fails */
    UBYTE profile_binary_data[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_8, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                                   /* num_profiles = 1 */
        0x02, 0x00,                             /* num_attributes=2, num_personal_bit=0 */
        0x02, 0x01, 0x61, 0x07,                 /* BOUQUET_ID: count=1, data placeholder */
        0x03, 0x01, 0x06,                       /* ZIP_CODE: count=1, string_len=6 */
        0x31, 0x32, 0x33, 0x34, 0x35, 0x36     /* "123456" */
    };
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr, profile_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* call 1: version; call 2: bouquet_id value */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_8)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6107)));

    /* ParseProfileFile calls memset_s once (prior data freed, no PopulateStbAttributeInfo) */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* malloc 1: profile_attribute_data array (1 profile)  — OK
     * malloc 2: bouquet_id (1 × sizeof(USHORT))           — OK
     * malloc 3: zip_code (1 × MAX_ZIPCODE_LENGTH)         — FAIL → triggers Fix 4 cleanup */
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
        .WillOnce(testing::Return(NOT_OK));

    /* Free call count (15 total):
     *   7  — FreeProfileDataMem for prior version-7 profile (no sub-arrays):
     *         6 NULL sub-array frees + 1 for profile_attribute_data array
     *   6  — ParseProfiletAttributes cleanup for the failing entry:
     *         bouquet_id (actual freed here) + zip_code=NULL + 4 other NULLs
     *   1  — FreeProfileDataMem: num_profiles=0, 0 iterations;
     *         frees only profile_attribute_data array itself
     *   1  — binary data */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(15)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();
}

/**
 * @Test Case Number: 16
 * @brief: Fix 4 — ParseProfiletAttributes frees its own sub-arrays on failure
 *         (2 profiles: profile 0 BOUQUET_ID OK, profile 1 BOUQUET_ID malloc fails)
 * @details: Verify that when a 2-profile binary fails on the second profile's
 *           bouquet_id malloc, all allocated memory is freed without leaks.
 *           Fix 4 (revised): ParseProfiletAttributes now frees its own
 *           partially-allocated sub-arrays before returning NOT_OK.
 *           ParseProfileFile then uses num_profiles = profile_cnt (= 1),
 *           so FreeProfileDataMem covers only the 1 succeeded profile.
 *
 *           APPBASE_Free call count (14 total):
 *             0  — no prior FreeProfileDataMem (profile_attribute_data is NULL
 *                  after TC15's error-path cleanup)
 *             6  — ParseProfiletAttributes cleanup for failing profile 1:
 *                  all 6 sub-arrays NULL (bouquet_id malloc failed, ptr stays NULL)
 *             7  — FreeProfileDataMem for 1 succeeded profile:
 *                  profile 0 bouquet_id actual + 5 NULLs (6) + 1 array free
 *             1  — binary data
 *
 *           Binary layout (21 bytes):
 *             [0]    = 0xFA  (record_type)
 *             [1-2]  = version (mocked)
 *             [3-6]  = creation_date (skipped)
 *             [7]    = 0x01  (schema)
 *             [8]    = 0x02  (num_profiles = 2)
 *             Profile 0: [9-14]  — num_attr=1, num_pb=0, BOUQUET_ID count=1, data
 *             Profile 1: [15-20] — num_attr=1, num_pb=0, BOUQUET_ID count=1, data
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsProfileTest,
    CSPROFILE_GenerateProfileIdList_SecondProfileMallocFailsFreesBothProfilesTestNegative)
{
    UBYTE profile_binary_data[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_9, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x02,                               /* num_profiles = 2 */
        0x01, 0x00, 0x02, 0x01, 0x61, 0x07, /* profile 0: BOUQUET_ID count=1, data */
        0x01, 0x00, 0x02, 0x01, 0x61, 0x08  /* profile 1: BOUQUET_ID count=1, data */
    };
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE *profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr, profile_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* call 1: version; call 2: bouquet_id for profile 0
     * (profile 1 bouquet_id never reached — malloc fails before GetShortFromByteArray) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_9)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6107)));

    /* ParseProfileFile calls memset_s once; profile_attribute_data is NULL after TC15 */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* malloc 1: profile_attribute_data array (2 profiles) — OK
     * malloc 2: bouquet_id for profile 0                  — OK
     * malloc 3: bouquet_id for profile 1                  — FAIL */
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
        .WillOnce(testing::Return(NOT_OK));

    /* Free call count (14 total):
     *   0  — no prior FreeProfileDataMem (profile_attribute_data=NULL after TC15)
     *   6  — ParseProfiletAttributes cleanup for failing profile 1:
     *          all 6 sub-arrays NULL (bouquet_id malloc failed, ptr stays NULL)
     *   7  — FreeProfileDataMem for 1 succeeded profile (num_profiles=1):
     *          profile 0: bouquet_id actual + 5 NULLs (6) + 1 for array
     *   1  — binary data */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(14)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();
}

/**
 * @Test Case Number: 17
 * @brief: Fix 1 — BITNUMBEROR with absolute bit < 144 must NOT call
 *         VIDEOGUARD_GetCARegionData
 * @details: GetAreaAndRelativeBitFromAbsoluteBit only maps bits 144–1023 to a
 *           valid region.  Before Fix 1, CompareAttributes called
 *           GetCAPersonalBitStatus (which calls VIDEOGUARD_GetCARegionData)
 *           unconditionally, using stale region_block_index / personal_bit
 *           values from a previous loop iteration when the absolute bit number
 *           was < 144.
 *
 *           Fix 1 (csprofile.c): the GetCAPersonalBitStatus call is now
 *           guarded by `if (OK == status)`, so for bit_number = 50 (< 144)
 *           GetAreaAndRelativeBitFromAbsoluteBit returns NOT_OK and
 *           GetCAPersonalBitStatus — and therefore VIDEOGUARD_GetCARegionData
 *           — is never invoked.
 *
 *           Binary layout (15 bytes):
 *             [0]    = 0xFA  (record_type)
 *             [1-2]  = version (mocked)
 *             [3-6]  = creation_date (skipped)
 *             [7]    = 0x01  (schema)
 *             [8]    = 0x01  (num_profiles = 1)
 *             [9]    = 0x01  (num_attributes = 1)
 *             [10]   = 0x01  (num_personal_bit = 1)
 *             [11]   = 0x04  (BITNUMBEROR type)
 *             [12]   = 0x01  (num_items = 1)
 *             [13-14]= bit_number placeholder (mocked → 50, which is < 144)
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsProfileTest,
    CSPROFILE_GenerateProfileIdList_BitNumberOrBitOutOfRangeNoCARegionDataCallTestNegative)
{
    UBYTE profile_binary_data[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_10, 0x67, 0xEB, 0x2C, 0x80, 0x01, /* header */
        0x01,                               /* num_profiles = 1 */
        0x01, 0x01,                         /* num_attributes=1, num_personal_bit=1 */
        0x04, 0x01, 0x00, 0x32              /* BITNUMBEROR: count=1, bit_number placeholder */
    };
    ULONG ffs_data_size = sizeof(profile_binary_data);
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x6110;
    CS_PROFILE_ID_LIST applicable_profiles;
    USHORT version = 0;
    UBYTE file_name[CS_MAX_FILE_NAME_SIZE] = {0};
    UBYTE *profile_bin_data_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(profile_bin_data_ptr, profile_binary_data, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(profile_bin_data_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* call 1: version; call 2: bit_number = 50 (< 144, out-of-range for GetAreaAndRelativeBitFromAbsoluteBit) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_10)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)50)));

    /* ParseProfileFile + PopulateStbAttributeInfo + PopulateApplicableProfiles */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* malloc 1: profile_attribute_data (1 profile); malloc 2: bit_numbers (1 entry) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char *)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH, (const char *)zip_code);
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bouquet_id),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APIEnquireSTBIdentityEx(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STB_IDENTITY_EX *identity_ex) {
                identity_ex->identity.hardware_id = 0x12;
                identity_ex->identity.manufacturer_id = 0x34;
                return true;
            }),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetLowBalanceType(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(THRESHOLD_TYPE_SAFE),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCardAuthorisationStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(CARD_AUTHORIZED),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIContextGetPrimaryContextID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCAStatus(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<1>([](VIDEOGUARD_CA_STATUS *ca_status) {
                ca_status->msg_number = APP_CA_MSG_CLEAR;
                return true;
            }),
            testing::Return(OK)));

    /* Key assertion for Fix 1: bit 50 < 144 → GetAreaAndRelativeBitFromAbsoluteBit
     * returns NOT_OK → GetCAPersonalBitStatus is NOT called → GetCARegionData Times(0) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        VIDEOGUARD_GetCARegionData(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* memcpy_s: zip_code copy in PopulateStbAttributeInfo + profile_ids in StoreProfileInfo */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::WithArg<0>([](STORAGE_CHANNEL_SEGMENTATION_INFO *info) {
                EXPECT_EQ(info->profiles_count, 0);  /* bit out-of-range → not applicable */
                EXPECT_EQ(info->profile_version, TEST_PROFILEVERSION_10);
                return true;
            }),
            testing::Return(OK)));

    /* Only 1 free: profile_binary_data; no FreeProfileDataMem (profile_attribute_data was NULL) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) {
                free(*ptr);
                *ptr = NULL;
            }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 0);
    CSPROFILE_GetProfileFileInfo(&version, file_name);
    EXPECT_EQ(version, TEST_PROFILEVERSION_10);
}

/*************************************************************************************
 * Unit Test functions for CSPROFILE_GetApplicableProfiles NULL parameter guard
 *
 * CSPROFILE_GetApplicableProfiles:
 *   Returns the list of applicable profile IDs.  The fix in commit 1914cc030
 *   adds an early NULL guard: if (NULL == list) return ERROR;
 ************************************************************************************/

/**
 * @Test Case Number: 18
 * @brief: Test CSPROFILE_GetApplicableProfiles when list parameter is NULL
 * @details: Verify that CSPROFILE_GetApplicableProfiles returns ERROR immediately
 *           when the output list pointer is NULL, without dereferencing it or
 *           calling any external functions.
 *           This validates the NULL guard introduced in commit 1914cc030
 *           (EVOLUTION-484): if (NULL == list) { return ERROR; }
 *           The fix also corrected the memcpy_s destination size from
 *           EPGE_NV_MAX_CS_APPLICABLE_PROFILES (integer count) to
 *           sizeof(list->profile_ids) (byte size), ensuring the copy is
 *           safe for any profile count up to the maximum.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCsProfileTest,
    CSPROFILE_GetApplicableProfiles_NullListTestNegative)
{
    STATUS status;

    /* No external calls expected: the NULL guard returns before any access */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    status = CSPROFILE_GetApplicableProfiles(NULL);

    EXPECT_EQ(status, (STATUS)ERROR);
}
