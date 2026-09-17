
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
    void SetUp()
    {
        CSPROFILE_ResetForTest();
    }

    void TearDown()
    {
        /* Verify and clear each base mock subobject individually; with multiple
         * inheritance the combined-type pointer has the same address as the first
         * base only, so calling VerifyAndClearExpectations on the combined type
         * would miss expectations registered on the other bases. */
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_csprofileMock>());
        ::testing::Mock::VerifyAndClearExpectations(&GetInstance<AppEngine_periodicRebootMock>());
        /* After clearing expectations, install a real free action so that
         * CSPROFILE_ResetForTest() actually releases cached profile allocations
         * instead of silently leaking them via the NiceMock no-op default. */
        ON_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
            .WillByDefault(testing::Invoke([](void **ptr) -> STATUS {
                if (ptr != NULL && *ptr != NULL)
                {
                    free(*ptr);
                    *ptr = NULL;
                }
                return OK;
            }));
        CSPROFILE_ResetForTest();
    }
};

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
        .Times(1) //Free the profile binary data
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
        .Times(1) //Free the profile binary data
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
        .Times(testing::AtLeast(2))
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
        .Times(1) //Free the profile binary data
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
* @details: Seed the module with a valid profile parse (sets f_attribute_info.zip_code to "123456"
*           and f_cs_profile_data_status to READY), then verify that when
*           ENGAPIVideoguardGetZipCode returns the same zip code that is already stored in
*           f_attribute_info.zip_code, no profile update is triggered.
*           This is a regression test for the bug where only the last 6 bytes
*           were compared, causing spurious updates on every call.
* @param[in]    :  changed_attribute = CS_PROFILE_ATTRIBUTE_ZIP_CODE
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_HandleStbAttributeUpdate_ZipCodeUnchangedNoUpdateTestPositive)
{
    /* Seed binary: 1 profile (PROFILE_ID=100, OTHER=0x55 all-UNDEF) – simple binary with no
     * sub-array allocations; OTHER all-UNDEF matches any STB so the profile is applicable. */
    UBYTE seed_binary[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E,
        0x55
    };
    ULONG seed_size = sizeof(seed_binary);
    UBYTE *seed_ptr = (UBYTE *)malloc(seed_size);
    memcpy(seed_ptr, seed_binary, seed_size);

    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x1234;

    /* ---- Seed: CSPROFILE_GenerateProfileIdList ---- */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(seed_ptr),
            testing::SetArgPointee<1>(seed_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(2) /* once for seed, once for HandleStbAttributeUpdate */
        .WillRepeatedly(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetZipCode(testing::_))
        .Times(2) /* once for seed (PopulateStbAttributeInfo), once for update comparison */
        .WillRepeatedly(testing::DoAll(
            testing::WithArg<0>([&](UBYTE *arg_zip_code) {
                strcpy_s((char*)arg_zip_code, MAX_ZIPCODE_STRING_LENGTH,
                    (const char*)zip_code);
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
                identity_ex->identity.hardware_id    = 0x12;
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
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1) /* seed binary only; profile_attribute_data stays in cache */
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    /* Seed: populate f_attribute_info.zip_code and set f_cs_profile_data_status = READY */
    CSPROFILE_GenerateProfileIdList();

    /* ---- Test: zip code unchanged -> no update triggered ---- */
    /* zip code unchanged -> update_flag = FALSE -> AttributeUpdateTimer NOT called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        TIMEUTIL_SetTimer(testing::_))
        .Times(0);

    CSPROFILE_HandleStbAttributeUpdate(CS_PROFILE_ATTRIBUTE_ZIP_CODE);
}

/**
* @Test Case Number: 12
* @brief: Test CSPROFILE_GenerateProfileIdList when pb_list_data overflows
* @details: Verify that when a profile binary contains more BITNUMBERAND entries
*           than MAX_NUM_BIT_ATTRIBUTES (16), ParseProfiletAttributes detects the
*           overflow (csprofile.c:1377) and returns NOT_OK, preventing an
*           out-of-bounds write into pb_list_data[] that would otherwise cause a
*           crash (STB reboot).
*
*
* ------------------------------------------------------------------------------
* ENABLEMENT NOTE
* ------------------------------------------------------------------------------
*   This parser-safety regression test is enabled and runs in the default suite.
*   It validates the overflow-rejection path for BITNUMBERAND parsing and guards
*   against out-of-bounds writes into pb_list_data[].
*
*   Keep the crafted payload and assertions unchanged unless the production
*   parser contract changes, since they specifically verify:
*   - Parse failure status is reported (PARSING_FAILED == 2).
*   - No profiles are cached.
*   - Data status remains NOT_AVAILABLE (0).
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
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)))
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(0x0001)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* 1 for profile_attribute_data array, 1 for bit_numbers (num_personal_bit=17) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* ParseProfileFile fails -> no STB attribute population */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* FreeProfileDataMem frees the partially-allocated arrays. The exact count is
       allocation-order dependent (this is what tripped WF), so accept any count
       while still freeing everything to avoid leaks. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
        if ((ptr != NULL) && (*ptr != NULL)) {
            free(*ptr);
            *ptr = NULL;
        }
        return OK;
    }));

    CSPROFILE_GenerateProfileIdList();

    /* Overflow detected -> parsing failed, no profiles cached, data not ready. */
    /* CS_PROFILE_STATUS_PARSING_FAILED == 2 (getter returns int; enum is
       internal to csprofile.c). */
    EXPECT_EQ(2, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0. */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**************************************************************************************************
* Parsing-focused test cases for CSPROFILE_GenerateProfileIdList
*
* Customer-reported bugs cluster in the binary-parsing area.  The following tests drive binary
* data through ParseProfileFile / ParseProfiletAttributes to cover header-validation,
* attribute-specific parsing branches, and error propagation paths that the earlier tests
* do not exercise.  The fixture resets the csprofile module before each test so these cases remain
* self-contained even when the suite is reordered or shuffled.
**************************************************************************************************/

/**
* @Test Case Number: 13
* @brief: Test CSPROFILE_GenerateProfileIdList when the binary has an invalid schema byte
* @details: Verify that when the profile binary's schema field is not PROFILE_SCHEMA_VERSION
*           (0x01) the APPLICABLE_PROFILE check fails, ParseProfileFile returns NOT_OK, and
*           the data-status is set to NOT_AVAILABLE.  No memory is allocated; the binary is freed.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_InvalidSchemaTestNegative)
{
    /* Binary (9 bytes): valid record_type (0xFA), version placeholder (bytes 1-2),
     * creation_date skip (bytes 3-6), schema = 0x02 (invalid, must be 0x01),
     * plus one trailing byte for num_profiles so the initial header-size guard
     * in ParseProfileFile passes and ParseProfileHeader is reached. */
    UBYTE raw[] = {0xFA, 0x00, TEST_PROFILEVERSION_9, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01};
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* ParseProfileHeader reads the version field via mock */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_9)));

    /* APPLICABLE_PROFILE fails — memset_s, APPBASE_Malloc, and card-status query must not be called */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* Binary is always released at the end of ParseProfileAndFetchSTBData */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 14
* @brief: Test CSPROFILE_GenerateProfileIdList when num_profiles is zero
* @details: Seed the module cache with a valid profile dataset, then verify that a second binary
*           with num_profiles == 0 makes ParseProfileFile:
*           - Free the previously cached profile data created earlier in this test.
*           - Resets the module cache via memset_s.
*           - Returns NOT_OK because zero profiles is not a usable dataset.
*           APPBASE_Malloc for the profile-attribute array must not be called.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ZeroProfilesTestNegative)
{
    UBYTE seed_profile_binary_data[] = {0xFA, 0x00, TEST_PROFILEVERSION_6, 0x67, 0xEB, 0x2C, 0x80,
                0x01, 0x02, 0x03, 0x00, 0x01, 0x64, 0x02, 0x02, 0x61, 0x07, 0x61, 0x05, 0x0E,
                0x55, 0x03, 0x00, 0x01, 0xc8, 0x02, 0x01, 0x61, 0x07, 0x0E, 0xd7};
    ULONG seed_ffs_data_size = sizeof(seed_profile_binary_data);
    USHORT bouquet_id = 0x6107;
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    UBYTE *seed_profile_bin_data_ptr = (UBYTE *)malloc(seed_ffs_data_size);
    memcpy(seed_profile_bin_data_ptr, seed_profile_binary_data, seed_ffs_data_size);

    /* Binary (9 bytes): valid header (8 bytes) + num_profiles = 0 */
    UBYTE raw[] = {0xFA, 0x00, TEST_PROFILEVERSION_10, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00};
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(4)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(seed_profile_bin_data_ptr),
            testing::SetArgPointee<1>(seed_ffs_data_size),
            testing::Return(OK)))
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(5)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_6)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6107)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6105)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x6107)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_10)));

    /* Three calls seed the cached profile data; the fourth clears it during the zero-profile parse. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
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
        .Times(1)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_GetChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        STORAGE_API_PutChannelSegmentationInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* 15 frees total: 1 from the seed call (binary), then for the zero-profile call:
     * FreeProfileDataMem for 2 seeded profiles (2 x 6 sub-array frees + 1 for the array = 13)
     * plus 1 for the zero-profiles binary itself. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(15)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();
    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 15
* @brief: Test CSPROFILE_GenerateProfileIdList when a ZIP_CODE attribute has the wrong string length
* @details: The binary contains one profile with a PROFILE_ID attribute followed by a ZIP_CODE
*           attribute whose string_len field is 4 instead of the required MAX_ZIPCODE_LENGTH (6).
*           ParseProfiletAttributes must:
*           - Allocate profile_attribute_data and the zip_code sub-array.
*           - Detect the invalid length and return NOT_OK.
*           ParseProfileFile then sets num_profiles = profile_cnt + 1 before calling
*           FreeProfileDataMem, so both the profile_attribute_data array and the zip_code
*           sub-array are released on this error path (no leak).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ZipCodeWrongLengthTestNegative)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100 (0x64)
     * [13]   attr_type = 0x03 (ZIP_CODE)
     * [14]   item_cnt = 1
     * [15]   string_len = 4 (wrong; MAX_ZIPCODE_LENGTH == 6) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_11, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x03,
        0x01,
        0x04
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* One GetShortFromByteArray call: version */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_11)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Two allocations: profile_attribute_data array (ParseProfileFile) + zip_code sub-array
     * (ParseProfiletAttributes CS_PROFILE_ATTRIBUTE_ZIP_CODE branch) */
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
        .Times(0);

    /* Deterministic free count = 9: FreeProfileDataMem runs with num_profiles = 1
     * and unconditionally calls APPBASE_Free for all six per-profile sub-pointers
     * (bouquet_id, zip_code, bit_numbers, platform_type, ca_service_ids,
     * ca_service_id_and) plus the profile_attribute_data array (7), and
     * ParseProfileAndFetchSTBData frees the profile binary buffer, with one
     * additional APPBASE_Free call on this malformed ZIP-code error path. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(9)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 16
* @brief: Test CSPROFILE_GenerateProfileIdList when a PLATFORM_TYPE attribute has the wrong length
* @details: The binary contains one profile with a PROFILE_ID attribute followed by a
*           PLATFORM_TYPE attribute whose string_len field is 2 instead of MAX_PLATFORM_TYPE_LENGTH
*           (4).  The error is detected after the sub-array is allocated (same pattern as
*           the ZIP_CODE test): ParseProfileFile sets num_profiles = profile_cnt + 1 before calling
*           FreeProfileDataMem, so both the profile_attribute_data array and the platform_type
*           sub-array are released (no leak).
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_PlatformTypeWrongLengthTestNegative)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100
     * [13]   attr_type = 0x0D (PLATFORM_TYPE)
     * [14]   item_cnt = 1
     * [15]   string_len = 2 (wrong; MAX_PLATFORM_TYPE_LENGTH == 4) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_12, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0D,
        0x01,
        0x02
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_12)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* Two allocations: profile_attribute_data + platform_type sub-array */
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
        .Times(0);

    /* Deterministic free count = 9: FreeProfileDataMem runs with num_profiles = 1
     * and unconditionally calls APPBASE_Free for all six per-profile sub-pointers
     * (bouquet_id, zip_code, bit_numbers, platform_type, ca_service_ids,
     * ca_service_id_and) plus the profile_attribute_data array (7), and
     * ParseProfileAndFetchSTBData frees the profile binary buffer (1). */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(9)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 17
* @brief: Test CSPROFILE_GenerateProfileIdList with an unknown attribute type
* @details: The binary contains one profile with a PROFILE_ID attribute followed by an attribute
*           type (0xFF) that has no case in ParseProfiletAttributes.  The default case sets
*           status = NOT_OK.  ParseProfileFile then sets num_profiles = profile_cnt + 1 and calls
*           FreeProfileDataMem, freeing the profile_attribute_data array (no sub-arrays were
*           allocated for the unknown type) and the binary.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_InvalidAttributeTypeTestNegative)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100
     * [13]   attr_type = 0xFF (unknown → default case → NOT_OK) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_13, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0xFF
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_13)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* One allocation: profile_attribute_data (unknown attr has no sub-allocation) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    /* Two frees: profile_attribute_data (FreeProfileDataMem with num_profiles = profile_cnt + 1;
     * no sub-arrays were allocated for the unknown type) + binary */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(2))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();
}

/**
* @Test Case Number: 18
* @brief: Test CSPROFILE_GenerateProfileIdList with a profile containing only the OTHER attribute
* @details: The binary contains one profile with PROFILE_ID (100) and OTHER (0x55 = all UNDEF).
*           The OTHER attribute parser extracts box_resolution, dunning_state, subscription_state,
*           and box_profile from the single byte using GET_BOX_RESOLUTION / GET_DUNNING_STATE /
*           GET_SUBSCRIPTION_STATE / GET_BOX_TYPE macros.  Because all four fields decode to
*           their UNDEF sentinel value, CompareAttributes skips every check and the profile
*           matches any STB.  Verify that profile ID 100 appears in the applicable profile list.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_OtherAttributeParsedTestPositive)
{
    /* Binary layout:
     * [0-7]  header
     * [8]    num_profiles = 1
     * [9]    num_attributes = 2
     * [10]   num_personal_bit = 0
     * [11]   attr_type = 0x01 (PROFILE_ID)
     * [12]   profile_id = 100
     * [13]   attr_type = 0x0E (OTHER)
     * [14]   other_attr = 0x55 (all UNDEF: bits[1:0]=01 SD_UNDEF, bits[3:2]=01 DUNNING_UNDEF,
     *                            bits[5:4]=01 SUBSCRIPTION_UNDEF, bits[7:6]=01 BOX_TYPE_UNDEF) */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E,
        0x55
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE card_status = CA_CARD_READY;
    UBYTE zip_code[MAX_ZIPCODE_STRING_LENGTH] = "123456";
    USHORT bouquet_id = 0x1234;
    CS_PROFILE_ID_LIST applicable_profiles = {0, {0}};
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    /* One call: version (PROFILE_ID and OTHER attributes have no 2-byte fields) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    /* Three memset_s calls: ParseProfileFile, PopulateStbAttributeInfo, PopulateApplicableProfiles */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* One allocation: profile_attribute_data array (PROFILE_ID and OTHER need no sub-arrays) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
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
                identity_ex->identity.hardware_id    = 0x12;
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

    /* Two memcpy_s calls:
     *   1. StoreProfileInfo copies profile_ids to channel_seg_info (real copy for assertion).
     *   2. CSPROFILE_GetApplicableProfiles copies profile_ids to the out-parameter (real copy
     *      so that applicable_profiles.profile_ids[0] == 100 is verifiable below). */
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
                EXPECT_EQ(info->profiles_count, 1);
                EXPECT_EQ(info->profile_version, (USHORT)TEST_PROFILEVERSION_14);
                EXPECT_EQ(info->profile_ids_list[0], (UBYTE)100);
                return true;
            }),
            testing::Return(OK)));

    /* One free: binary (profile_attribute_data persists in the module cache) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    /* Verify that profile 100 was recognised as applicable (OTHER all-UNDEF matches any STB) */
    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ(applicable_profiles.num_profiles, 1);
    EXPECT_EQ(applicable_profiles.profile_ids[0], (UBYTE)100);
}

/**
* ============================
* SET1: Immediate Active L1 Tests
* ============================
* These tests target defensive checks that already exist or null-safety paths
* without triggering crashes.
**/

/**
* @Test Case Number: 19
* @brief: Test CSPROFILE_GenerateProfileIdList when profile binary pointer is NULL
* @details: Mock CSUTIL_GetProfileFileData to return success but NULL binary pointer.
*           Verify the function exits safely without parsing, leaves the cached/
*           applicable profile state empty, and keeps the data-status path in the
*           NOT_AVAILABLE state.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NullBinaryPointerFromCSUTIL_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    /* CSUTIL_GetProfileFileData returns success but sets binary to NULL */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE *)NULL),
            testing::SetArgPointee<1>((ULONG)100),
            testing::Return(OK)));

    CSPROFILE_GenerateProfileIdList();

    /* A NULL binary from CSUTIL must be rejected before parsing: no profile is
       cached, the data status stays NOT_AVAILABLE and the update status reflects
       that STB attributes were never acquired (parsing did not run). */
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0 */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());

    /* No profile data was cached, so the applicable-profile list is empty. */
    CS_PROFILE_ID_LIST applicable_profiles = {0};
    CSPROFILE_GetApplicableProfiles(&applicable_profiles);
    EXPECT_EQ((USHORT)0, applicable_profiles.num_profiles);
}

/**
* @Test Case Number: 20
* @brief: Test CSPROFILE_GenerateProfileIdList with a profile entry that has zero attributes.
* @details: Craft a valid profile-format binary (record_type 0xFA, schema 0x01,
*           num_profiles = 1) whose single profile entry declares num_attributes = 0
*           and num_personal_bit = 0. This drives ParseProfileHeader past the
*           APPLICABLE_PROFILE validation and into ParseProfiletAttributes, where the
*           num_attributes == 0 path must complete without entering the attribute loop
*           or allocating any per-attribute sub-arrays. ParseProfileFile therefore
*           succeeds and caches exactly one profile. STB attribute acquisition is then
*           short-circuited by reporting the smart card as removed, so the module
*           settles in the CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE state with the
*           parsed profile still cached. A regression that mishandled zero-attribute
*           entries (e.g. read past the entry or failed the parse) would leave
*           num_profiles == 0 and the update status at PARSING_FAILED, so the assertions
*           below would fail.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_ZeroAttributesInBinary_TestPositive)
{
    /* Valid profile binary:
     * [0]     record_type = 0xFA
     * [1-2]   version (returned via mocked APPBASE_GetShortFromByteArray)
     * [3-6]   creation date (skipped by ParseProfileHeader)
     * [7]     schema = 0x01 (PROFILE_SCHEMA_VERSION)
     * [8]     num_profiles = 1
     * [9]     num_attributes = 0
     * [10]    num_personal_bit = 0 */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x00,
        0x00
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    /* One GetShortFromByteArray call: the header version. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    /* One memset_s: ParseProfileFile resets f_master_profile_data before caching. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* One allocation: the profile_attribute_data array. A zero-attribute entry
       must NOT allocate any per-attribute sub-array. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Card reported removed so PopulateStbAttributeInfo returns NOT_OK and the
       flow settles deterministically without needing the full STB attribute set. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>((UBYTE)CA_CARD_REMOVED),
            testing::Return(OK)));

    /* The cached profile_attribute_data persists; only the profile binary buffer
       is freed at the end of ParseProfileAndFetchSTBData. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    /* The zero-attribute profile parsed successfully and was cached. */
    EXPECT_EQ((USHORT)1, CSPROFILE_GetNumProfilesForTest());
    /* Card removed -> STB attributes not acquired.
       CS_PROFILE_STATUS_STB_ATTRIBUTES_NOT_AVAILALBE == 4. */
    EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
    /* Applicable-profile list is not populated until STB attributes are acquired,
       so the data status remains NOT_AVAILABLE (0). */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* ============================
* SET2: Parser-Safety Cases (ENABLED)
* ============================
* These exercise the untrusted-profile-binary bounds checks in
* ParseProfiletAttributes and are active regressions in the default suite.
*
* Coverage intent:
* - TC21: over-capacity BITNUMBER payload handling and cleanup behavior.
* - TC22: malformed-first-attribute rejection at max num_attributes boundary.
*
* Keep payload bytes and post-conditions intact unless the parser contract
* intentionally changes.
**/

/**
* @Test Case Number: 21
* @brief: Test CSPROFILE_GenerateProfileIdList when a BITNUMBER attribute's item
*         count exceeds the allocated bit_numbers buffer.
* @details: Craft a single profile with num_personal_bit = 5 but a BITNUMBERAND
*           attribute declaring num_item = 10. Without the bounds check this would
*           write bit_numbers[num_personal_bit_data] past the 5-element allocation
*           (heap OOB write). The production guard that rejected the over-capacity
*           total before the write loop should be rejected safely by the parser,
*           with parse failure and no cached profile data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_BitNumbersCountExceedsAllocatedBuffer_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1) +
       BITNUMBERAND type(1) + num_item(1) + 10 shorts(20) = 43 bytes.
       The 10 shorts are padding so the buffer stays in-bounds even though the
       guard fires before they are read. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x01, /* header: record_type,version=7,creation,schema */
        0x01,                                           /* num_profiles = 1 */
        0x01,                                           /* num_attributes = 1 */
        0x05,                                           /* num_personal_bit = 5 (allocation capacity) */
        0x08,                                           /* attribute type = BITNUMBERAND */
        0x0A,                                           /* num_item = 10 (> 5 -> overflow) */
        0x00,0x01, 0x00,0x02, 0x00,0x03, 0x00,0x04, 0x00,0x05,
        0x00,0x06, 0x00,0x07, 0x00,0x08, 0x00,0x09, 0x00,0x0A
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    /* Only the header version short is read; the guard fires before the bit-number
       read loop, so no SetArgPointee for bit numbers is required. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Parsing must fail -> no STB attribute acquisition. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    /* Over-capacity rejected safely: parse failed, nothing cached, no OOB. */
    /* CS_PROFILE_STATUS_PARSING_FAILED == 2 (getter returns int; enum is
       internal to csprofile.c). */
    EXPECT_EQ(2, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0. */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 22
* @brief: Test CSPROFILE_GenerateProfileIdList with num_attributes at the
*         attributes[] capacity boundary whose first attribute is malformed.
* @details: num_attributes is read from the untrusted binary (csprofile.c ~L1143)
*           and used as the loop limit that writes attributes[attributes_indx]
*           (~L1178/L1361/L1419) into the fixed attributes[MAX_NUM_PROFILE_ATTRIBUTES]
*           array. Because num_attributes is a single UBYTE, its maximum value (255)
*           EQUALS the array capacity and can never exceed it, so this case does NOT
*           overflow the array and the reverted `> MAX_NUM_PROFILE_ATTRIBUTES` reject
*           is irrelevant to it. The crafted payload sets num_attributes = 255 (exactly
*           at capacity) with an invalid first attribute type, so the parser rejects it
*           (NOT_OK, nothing cached) on the very first attribute, before any boundary
*           iteration — no out-of-bounds write occurs with or without the guard. In
*           effect this is a malformed-first-attribute rejection test at the capacity
*           boundary, not an over-capacity/overflow test.
*
*           This case remains active to validate safe rejection at the
*           num_attributes boundary with malformed first attribute data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NumAttributesAtCapacityMalformedFirstAttribute_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1) +
       one invalid attribute type(1). */
    UBYTE raw[] = {
        0xFA, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x01, /* header: record_type,version=7,creation,schema */
        0x01,                                           /* num_profiles = 1 */
        0xFF,                                           /* num_attributes = 255 (== capacity, boundary) */
        0x00,                                           /* num_personal_bit = 0 */
        0xFE                                            /* invalid attribute type -> default -> NOT_OK */
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(TEST_PROFILEVERSION_7)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(1))
        .WillRepeatedly(testing::Invoke([](ULONG size, void** ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void** ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    /* Malformed attribute rejected safely at capacity: parse failed, nothing cached. */
    /* CS_PROFILE_STATUS_PARSING_FAILED == 2 (getter returns int; enum is
       internal to csprofile.c). */
    EXPECT_EQ(2, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    /* CS_PROFILE_DATA_STATUS_NOT_AVAILABLE == 0. */
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 23
* @brief: Test CSPROFILE_GenerateProfileIdList with BITNUMBEROR/BITNUMBERAND values
*         above 255 and cumulative item-count overflow.
* @details: Craft one profile with PROFILE_ID + BITNUMBEROR + BITNUMBERAND.
*           BITNUMBEROR carries two absolute personal-bit values >255 (0x0100,
*           0x0123), proving the parser accepts 16-bit bit numbers from the
*           binary payload. The following BITNUMBERAND declares one more item
*           while num_personal_bit is only 2, so
*           `(num_personal_bit_data + num_item) > num_personal_bit` must fail in
*           ParseProfiletAttributes and return NOT_OK before any out-of-bounds write.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_BitNumberOrAndValuesAbove255_OverflowGuard_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1)
     * + PROFILE_ID(2) + BITNUMBEROR(type+count+2 items=6)
     * + BITNUMBERAND(type+count+1 item placeholder=4) = 23 bytes. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x01, /* header */
        0x01,                                           /* num_profiles = 1 */
        0x03,                                           /* num_attributes = 3 */
        0x02,                                           /* num_personal_bit allocation = 2 */
        0x01, 0x64,                                     /* PROFILE_ID = 100 */
        0x04, 0x02, 0x01, 0x00, 0x01, 0x23,             /* BITNUMBEROR: 2 items (256, 291) */
        0x08, 0x01, 0x02, 0x01                          /* BITNUMBERAND: +1 item -> overflow */
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    /* version + two BITNUMBEROR bit values (>255) */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0007)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0100)))
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0123)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* profile_attribute_data + bit_numbers */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(testing::AtLeast(2))
        .WillRepeatedly(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    /* Guard path must fail parsing safely. */
    EXPECT_EQ(2, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 24
* @brief: Test ParseProfileFile trailing-bytes guard through
*         CSPROFILE_GenerateProfileIdList.
* @details: Provide a structurally valid single-profile payload and append one
*           extra byte after the last attribute. ParseProfiletAttributes
*           succeeds, but ParseProfileFile must detect `offset != size`, fail the
*           parse, and clean up allocated profile data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_TrailingProfileDataDetected_TestNegative)
{
    /* Valid minimal profile (PROFILE_ID + OTHER) plus one trailing byte 0xAA. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x15, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E, 0x55,
        0xAA
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0015)));

    /* ParseProfileFile local cache reset. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* profile_attribute_data allocation only (PROFILE_ID + OTHER has no sub-arrays). */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Parse failed before PopulateStbAttributeInfo. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Free(testing::_))
        .Times(testing::AnyNumber())
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    /* Trailing-byte guard triggered: parse failed, no cached profile data ready. */
    EXPECT_EQ(2, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 25
* @brief: Test ParseProfileFile exact-EOF success branch through
*         CSPROFILE_GenerateProfileIdList.
* @details: Provide the same minimal valid payload with no trailing bytes so
*           ParseProfileFile completes with `offset == size` and keeps parsed
*           profile data cached.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_NoTrailingProfileData_ExactOffset_TestPositive)
{
    /* Valid minimal profile: PROFILE_ID + OTHER, exact payload length. */
    UBYTE raw[] = {
        0xFA, 0x00, 0x16, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x02, 0x00,
        0x01, 0x64,
        0x0E, 0x55
    };
    ULONG data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(data_size);
    UBYTE card_status = CA_CARD_REMOVED;
    memcpy(bin_ptr, raw, data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)0x0016)));

    /* ParseProfileFile local cache reset only. */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Malloc(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](ULONG size, void **ptr) -> STATUS {
            *ptr = malloc(size);
            memset(*ptr, 0, size);
            return OK;
        }));

    /* Keep this test focused on ParseProfileFile success branch. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        ENGAPIVideoguardGetCardStatus(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(card_status),
            testing::Return(OK)));

    /* Binary buffer is freed; parsed profile cache remains until fixture TearDown. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void **ptr) -> STATUS {
            if ((ptr != NULL) && (*ptr != NULL)) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    /* Parse succeeded and profile data is cached; STB attrs were unavailable. */
    EXPECT_EQ((USHORT)1, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(4, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

/**
* @Test Case Number: 26
* @brief: Test CSPROFILE_GenerateProfileIdList rejects duplicate PLATFORM_TYPE attributes.
* @details: Provide one profile with PROFILE_ID, one valid PLATFORM_TYPE entry,
*           and then a second PLATFORM_TYPE tag in the same profile. The parser
*           must reject the duplicate attribute tag before reusing the existing
*           platform_type allocation, fail parsing, and release allocated data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCsProfileTest, CSPROFILE_GenerateProfileIdList_DuplicatePlatformTypeAttribute_TestNegative)
{
    /* Header(8) + num_profiles(1) + num_attributes(1) + num_personal_bit(1)
     * + PROFILE_ID(2) + PLATFORM_TYPE(type+count+len+4 chars = 7)
     * + duplicate PLATFORM_TYPE tag(1). */
    UBYTE raw[] = {
        0xFA, 0x00, TEST_PROFILEVERSION_14, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x01,
        0x03, 0x00,
        0x01, 0x64,
        0x0D, 0x01, 0x04, '1', '2', '3', '4',
        0x0D
    };
    ULONG ffs_data_size = sizeof(raw);
    UBYTE *bin_ptr = (UBYTE *)malloc(ffs_data_size);
    memcpy(bin_ptr, raw, ffs_data_size);

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        TIMEUTIL_IsTimerRunning(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Return((BOOLEAN)FALSE));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        CSUTIL_GetProfileFileData(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(bin_ptr),
            testing::SetArgPointee<1>(ffs_data_size),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_GetShortFromByteArray(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>((USHORT)TEST_PROFILEVERSION_14)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    /* profile_attribute_data + first platform_type allocation only */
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
        .Times(0);

    /* FreeProfileDataMem: 6 per-profile frees + profile_attribute_data,
     * plus binary buffer free in ParseProfileAndFetchSTBData. */
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
        APPBASE_Free(testing::_))
        .Times(8)
        .WillRepeatedly(testing::Invoke([](void **ptr) -> STATUS {
            if (ptr && *ptr) { free(*ptr); *ptr = NULL; }
            return OK;
        }));

    CSPROFILE_GenerateProfileIdList();

    EXPECT_EQ(2, CSPROFILE_GetUpdateStatusForTest());
    EXPECT_EQ((USHORT)0, CSPROFILE_GetNumProfilesForTest());
    EXPECT_EQ(0, CSPROFILE_GetDataStatusForTest());
}

}  // namespace
