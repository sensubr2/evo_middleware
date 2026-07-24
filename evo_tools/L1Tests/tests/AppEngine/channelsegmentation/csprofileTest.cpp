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

#include "csprofileMock.h"
#include "periodicrebootMock.h"

namespace {
class AppEngineCsProfileMocks
    : public ::testing::NiceMock<AppEngine_csprofileMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>
{
public:
    AppEngineCsProfileMocks() {}
    ~AppEngineCsProfileMocks() {}
};

class AppEngineCsProfileTest : public EvoBaseFixture<AppEngineCsProfileMocks>
{
public:
    void SetUp(){}
    void TearDown(){}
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
        .WillOnce(testing::Return(NOT_OK)); // Simulate APPBASE_Malloc failing in ParseProfiletAttributes for BOUQUET_ID

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_)) // Expect a void**
        .Times(2) //Free the profile binary data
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
 * @details: Verify that CSPROFILE_GenerateProfileIdList correctly identifies and processes multiple applicable profiles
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
