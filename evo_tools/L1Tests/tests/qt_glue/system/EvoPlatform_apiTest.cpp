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
 * EvoPlatform_apiTest.cpp
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 22-04-2025
 *
 *@brief This file contains the Test case implementation for EvoPlatform.c file.
 * It has UNIT test cases for PLATFORM_setSTBHouseholdId, PLATFORM_getCommercialIconInfo,
 * PLATFORM_registerForVwsEventNotifications, PLATFORM_acquireAudioResources, PLATFORM_releaseAudioResources,
 * PLATFORM_registerForNotifications, PLATFORM_clearBroadcasterNetworkTuneTimer,
 * PLATFORM_controlCEScheduleReboot and PLATFORM_getRenewalCode functions.
 */

#include <gtest/gtest.h>
#include <regex>
#include "EvoPlatform_Mock.h"

using namespace ::testing;

namespace {

class Qt_GlueEvoPlatformMock : public::testing::NiceMock<qt_glueEvoPlatformMock>
{
    public:
       Qt_GlueEvoPlatformMock() {}
       ~Qt_GlueEvoPlatformMock() {}
};
}
class Qt_GlueEvoPlatformTest : public EvoBaseFixture<Qt_GlueEvoPlatformMock>
{
    public:
       void SetUp(){}
       void TearDown(){}
};

/**************************************************************************************************
 * Unit Test functions for PLATFORM_setSTBHouseholdId in EvoPlatform.c.
 * PLATFORM_setSTBHouseholdId:
 *           Sets the STB household ID in the engine.
 *           @param[in] hhid - The household ID to set.
 *           @return ePlatformSystem_Status indicating success or failure.
 **************************************************************************************************/
/**
 * @Test Case Number: 1
 * @brief : PLATFORM_setSTBHouseholdId function validation.
 *          Test when ENGAPISystemSetSTBHouseholdId returns OK.
 * @param[in]    : hhid - Valid household ID string.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_setSTBHouseholdId_SuccessTestPositive) {
    const char* hhid = "Household123";

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemSetSTBHouseholdId(hhid))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_setSTBHouseholdId(hhid));
}

/**
 * @Test Case Number: 2
 * @brief : PLATFORM_setSTBHouseholdId function validation.
 *          Test when ENGAPISystemSetSTBHouseholdId returns ERROR.
 * @param[in]    : hhid - Valid household ID string.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_setSTBHouseholdId_FailureTestNegative) {
    const char* hhid = "Household123";

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemSetSTBHouseholdId(hhid))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_setSTBHouseholdId(hhid));
}

/**
 * @Test Case Number: 3
 * @brief : PLATFORM_setSTBHouseholdId function validation.
 *          Test when hhid is a null pointer.
 * @param[in]    : hhid - Null pointer.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_setSTBHouseholdId_NullHhidTestNegative) {
    const char* hhid = nullptr;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemSetSTBHouseholdId(hhid))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_setSTBHouseholdId(hhid));
}

/**
 * @Test Case Number: 4
 * @brief : PLATFORM_setSTBHouseholdId function validation.
 *          Test when hhid is an empty string.
 * @param[in]    : hhid - Empty string.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_setSTBHouseholdId_EmptyHhidTestNegative) {
    const char* hhid = "";

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemSetSTBHouseholdId(hhid))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_setSTBHouseholdId(hhid));
}

/**
 * @Test Case Number: 5
 * @brief : PLATFORM_setSTBHouseholdId function validation.
 *          Test when hhid is a very long string.
 * @param[in]    : hhid - Long household ID string.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_setSTBHouseholdId_LongHhidTestNegative) {
    const char* hhid = "ThisIsAVeryLongHouseholdIDThatExceedsTheExpectedLengthForTestingPurposes";

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemSetSTBHouseholdId(hhid))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_setSTBHouseholdId(hhid));
}

/**
 * @Test Case Number: 6
 * @brief : PLATFORM_setSTBHouseholdId function validation.
 *          Test when ENGAPISystemSetSTBHouseholdId is called multiple times with different hhid values.
 * @param[in]    : hhid - Multiple household ID strings.
 * @return       : ePlatformSystem_OK/ePlatformSystem_Error based on the mocked behavior.
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_setSTBHouseholdId_MultipleCallsTestNegative) {
    const char* hhid1 = "Household123";
    const char* hhid2 = "Household456";

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemSetSTBHouseholdId(hhid1))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemSetSTBHouseholdId(hhid2))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_setSTBHouseholdId(hhid1));
    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_setSTBHouseholdId(hhid2));
}

/**************************************************************************************************
 * Unit Test functions for PLATFORM_getCommercialIconInfo in EvoPlatform.c.
 * PLATFORM_getCommercialIconInfo:
 *           Retrieves commercial icon information from the system.
 *           @param[in/out] commercial_icon_info - Pointer to the structure to store the icon info.
 *           @return ePlatformSystem_Status indicating success or failure.
 **************************************************************************************************/
/**
 * @Test Case Number: 7
 * @brief : PLATFORM_getCommercialIconInfo function validation.
 *          Test when ENGAPISystemGetCommercialIconInfo returns OK.
 * @param[in/out] : commercial_icon_info - Valid pointer to COMMERCIAL_ICON_INFO structure.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getCommercialIconInfo_SuccessTestPositive) {
    COMMERCIAL_ICON_INFO commercial_icon_info = {};
    SYSTEM_COMMERCIAL_ICON_INFO mock_icon_info;

    /* Initialize the fields explicitly */
    mock_icon_info.start_x = 10;
    mock_icon_info.start_y = 20;
    mock_icon_info.move_around_position = 1;
    mock_icon_info.move_around_timer = 30;
    strncpy(reinterpret_cast<char*>(mock_icon_info.icon_file), COMMERCIAL_ICON_FILE_PATH, sizeof(mock_icon_info.icon_file));

    /* Replace memset_s with actual memset */
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([](void *dest, size_t destMax, int value, size_t count) {
            memset(dest, value, count);
            return 0;
        }));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemGetCommercialIconInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_icon_info), Return(OK)));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([&](void* dest, size_t destSize, const void* src, size_t count) {
            /* Simulate the behavior of memcpy_s */
            memcpy(dest, src, count);
            return EOK;
        }));

    /* Validate output parameters */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_getCommercialIconInfo(&commercial_icon_info));
    EXPECT_EQ(10, commercial_icon_info.start_x);
    EXPECT_EQ(20, commercial_icon_info.start_y);
    EXPECT_EQ(1, commercial_icon_info.move_around_position);
    EXPECT_EQ(30, commercial_icon_info.move_around_timer);
    EXPECT_STREQ(COMMERCIAL_ICON_FILE_PATH, commercial_icon_info.icon_file);
}

/**
 * @Test Case Number: 8
 * @brief : PLATFORM_getCommercialIconInfo function validation.
 *          Test when commercial_icon_info is NULL.
 * @param[in/out] : commercial_icon_info - NULL pointer.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getCommercialIconInfo_NullPointerTestNegative) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemGetCommercialIconInfo(_))
        .Times(0);
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* Validate the function's return value when commercial_icon_info is NULL */
    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_getCommercialIconInfo(nullptr));
}

/**
 * @Test Case Number: 9
 * @brief : PLATFORM_getCommercialIconInfo function validation.
 *          Test when ENGAPISystemGetCommercialIconInfo fails.
 * @param[in/out] : commercial_icon_info - Valid pointer to COMMERCIAL_ICON_INFO structure.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getCommercialIconInfo_ENGAPIFailureTestNegative) {

    COMMERCIAL_ICON_INFO commercial_icon_info = {};

    /* Replace memset_s with actual memset */
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([](void *dest, size_t destMax, int value, size_t count) {
            memset(dest, value, count);
            return 0;
        }));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemGetCommercialIconInfo(_))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memcpy_s(_, COMMERCIAL_ICON_MAX_URL_LEN, _, COMMERCIAL_ICON_MAX_URL_LEN))
        .Times(0);

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_getCommercialIconInfo(&commercial_icon_info));
}

/**
 * @Test Case Number: 10
 * @brief : PLATFORM_getCommercialIconInfo function validation.
 *          Test when icon_info contains invalid or unexpected values.
 * @param[in/out] : commercial_icon_info - Valid pointer to COMMERCIAL_ICON_INFO structure.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getCommercialIconInfo_InvalidIconInfoTestPositive) {
    COMMERCIAL_ICON_INFO commercial_icon_info = {};
    SYSTEM_COMMERCIAL_ICON_INFO mock_icon_info;

    /* Initialize the fields with invalid values */
    mock_icon_info.start_x = -1;
    mock_icon_info.start_y = -1;
    mock_icon_info.move_around_position = -1;
    mock_icon_info.move_around_timer = -1;
    strncpy(reinterpret_cast<char*>(mock_icon_info.icon_file), "", sizeof(mock_icon_info.icon_file));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memset_s(_, sizeof(SYSTEM_COMMERCIAL_ICON_INFO), 0, sizeof(SYSTEM_COMMERCIAL_ICON_INFO)))
        .Times(1)
        .WillOnce(Return(EOK));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemGetCommercialIconInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_icon_info), Return(OK)));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memcpy_s(_, COMMERCIAL_ICON_MAX_URL_LEN, _, COMMERCIAL_ICON_MAX_URL_LEN))
        .Times(1)
        .WillOnce(Return(EOK));

    /* Validate the function's return value */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_getCommercialIconInfo(&commercial_icon_info));
}

/**
 * @Test Case Number: 11
 * @brief : PLATFORM_getCommercialIconInfo function validation.
 *          Test when COMMERCIAL_ICON_MAX_URL_LEN is at its maximum size.
 * @param[in/out] : commercial_icon_info - Valid pointer to COMMERCIAL_ICON_INFO structure.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getCommercialIconInfo_MaxUrlLenTestPositive) {
    COMMERCIAL_ICON_INFO commercial_icon_info = {};
    SYSTEM_COMMERCIAL_ICON_INFO mock_icon_info;

    /* Initialize the fields explicitly */
    mock_icon_info.start_x = 10;
    mock_icon_info.start_y = 20;
    mock_icon_info.move_around_position = 1;
    mock_icon_info.move_around_timer = 30;

    /* Create a string with COMMERCIAL_ICON_MAX_URL_LEN (256 characters) */
    char max_length_icon_file[COMMERCIAL_ICON_MAX_URL_LEN];
    memset(max_length_icon_file, 'A', COMMERCIAL_ICON_MAX_URL_LEN - 1); /* Fill with 'A' */
    max_length_icon_file[COMMERCIAL_ICON_MAX_URL_LEN - 1] = '\0';       /* Null-terminate the string */

    strncpy(reinterpret_cast<char*>(mock_icon_info.icon_file), max_length_icon_file, sizeof(mock_icon_info.icon_file));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memset_s(_, sizeof(SYSTEM_COMMERCIAL_ICON_INFO), 0, sizeof(SYSTEM_COMMERCIAL_ICON_INFO)))
        .Times(1)
        .WillOnce(Return(EOK));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemGetCommercialIconInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_icon_info), Return(OK)));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([&](void* dest, size_t destSize, const void* src, size_t count) {
            /* Simulate the behavior of memcpy_s */
            memcpy(dest, src, count);
            return EOK;
        }));

    /* Validate the function's return value */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_getCommercialIconInfo(&commercial_icon_info));

    /* Validate the output structure */
    EXPECT_EQ(10, commercial_icon_info.start_x);
    EXPECT_EQ(20, commercial_icon_info.start_y);
    EXPECT_EQ(1, commercial_icon_info.move_around_position);
    EXPECT_EQ(30, commercial_icon_info.move_around_timer);
    EXPECT_STREQ(max_length_icon_file, reinterpret_cast<const char*>(commercial_icon_info.icon_file));
}

/**
 * @Test Case Number: 12
 * @brief : PLATFORM_getCommercialIconInfo function validation.
 *          Test when COMMERCIAL_ICON_MAX_URL_LEN is 0.
 * @param[in/out] : commercial_icon_info - Valid pointer to COMMERCIAL_ICON_INFO structure.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getCommercialIconInfo_ZeroUrlLenTestPositive) {
    COMMERCIAL_ICON_INFO commercial_icon_info = {};
    SYSTEM_COMMERCIAL_ICON_INFO mock_icon_info;

    /* Initialize the fields explicitly */
    mock_icon_info.start_x = 10;
    mock_icon_info.start_y = 20;
    mock_icon_info.move_around_position = 1;
    mock_icon_info.move_around_timer = 30;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memset_s(_, sizeof(SYSTEM_COMMERCIAL_ICON_INFO), 0, sizeof(SYSTEM_COMMERCIAL_ICON_INFO)))
        .Times(1)
        .WillOnce(Return(EOK));

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPISystemGetCommercialIconInfo(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(mock_icon_info), Return(OK)));

    /* Mock memcpy_s to simulate failure due to zero-length copy */
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         memcpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([&](void* dest, size_t destSize, const void* src, size_t count) -> errno_t {
            if (destSize == 0 || count == 0) {
                return EINVAL; /* Simulate failure due to zero-length copy */
            }
            memcpy(dest, src, count);
            return EOK; /* Simulate success */
        }));

    /* Validate the function's return value */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_getCommercialIconInfo(&commercial_icon_info));
}

/********************************************************************************************************************
 * Unit Test functions for PLATFORM_registerForVwsEventNotifications in EvoPlatform.c.
 * PLATFORM_registerForVwsEventNotifications:
 *           Registers or unregisters for VWS event notifications in the system.
 *           @param[in] enable - Boolean value indicating whether to enable (true) or disable (false) notifications.
 *           @return ePlatformSystem_Status indicating success (ePlatformSystem_OK) or failure (ePlatformSystem_Error).
 *********************************************************************************************************************/
/**
 * @Test Case Number: 13
 * @brief : PLATFORM_registerForVwsEventNotifications function validation.
 *          Test when ENGAPISystemRegisterVwsEventStatus returns OK.
 * @param[in]    : enable - true.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForVwsEventNotifications_EnableSuccessTestPositive) {

    BOOLEAN vws_event_status = (BOOLEAN)TRUE;
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterVwsEventStatus(vws_event_status))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_registerForVwsEventNotifications(true));
}

/**
 * @Test Case Number: 14
 * @brief : PLATFORM_registerForVwsEventNotifications function validation.
 *          Test when ENGAPISystemRegisterVwsEventStatus returns OK.
 * @param[in]    : enable - false.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForVwsEventNotifications_DisableSuccessTestPositive) {

    BOOLEAN vws_event_status = (BOOLEAN)FALSE;
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterVwsEventStatus(vws_event_status))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_registerForVwsEventNotifications(false));
}

/**
 * @Test Case Number: 15
 * @brief : PLATFORM_registerForVwsEventNotifications function validation.
 *          Test when ENGAPISystemRegisterVwsEventStatus returns ERROR.
 * @param[in]    : enable - true.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForVwsEventNotifications_EnableFailureTestNegative) {

    BOOLEAN vws_event_status = (BOOLEAN)TRUE;
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterVwsEventStatus(vws_event_status))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForVwsEventNotifications(true));
}

/**
 * @Test Case Number: 16
 * @brief : PLATFORM_registerForVwsEventNotifications function validation.
 *          Test when ENGAPISystemRegisterVwsEventStatus returns ERROR.
 * @param[in]    : enable - false.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForVwsEventNotifications_DisableFailureTestNegative) {

    BOOLEAN vws_event_status = (BOOLEAN)FALSE;
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterVwsEventStatus(vws_event_status))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForVwsEventNotifications(false));
}

/**
 * @Test Case Number: 17
 * @brief : PLATFORM_registerForVwsEventNotifications function validation.
 *          Test when ENGAPISystemRegisterVwsEventStatus is called multiple times with different enable values.
 * @param[in]    : enable - true, false.
 * @return       : ePlatformSystem_OK/ePlatformSystem_Error based on the mocked behavior.
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForVwsEventNotifications_MultipleCallsTest) {

    BOOLEAN vws_event_status = (BOOLEAN)TRUE;
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterVwsEventStatus(vws_event_status))
        .Times(1)
        .WillOnce(Return(OK));

    vws_event_status = (BOOLEAN)FALSE;
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterVwsEventStatus(vws_event_status))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Validate the function's return value for the first and second call */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_registerForVwsEventNotifications(true));
    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForVwsEventNotifications(false));
}

/**
 * @Test Case Number: 18
 * @brief : PLATFORM_registerForVwsEventNotifications function validation.
 *          Test when an invalid value is passed as the enable parameter.
 * @param[in]    : enable - invalid value (e.g., casting an integer to bool).
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForVwsEventNotifications_InvalidInputNegativeTest) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterVwsEventStatus(testing::Eq((BOOLEAN)TRUE)))
        .Times(1)
        .WillOnce(Return(ERROR));
    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForVwsEventNotifications((bool)123));
}

/**************************************************************************************************
 * Unit Test functions for PLATFORM_acquireAudioResources in EvoPlatform.c.
 * PLATFORM_acquireAudioResources:
 *           Acquires audio resources for the platform.
 *           @return ePlatformSystem_Status indicating success or failure.
 **************************************************************************************************/
/**
 * @Test Case Number: 19
 * @brief : PLATFORM_acquireAudioResources function validation.
 *          Test when ENGAPIMEDIAPLAYERReacquireAudioResources returns OK.
 * @return : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_acquireAudioResources_SuccessTestPositive) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPIMEDIAPLAYERReacquireAudioResources())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_acquireAudioResources());
}

/**
 * @Test Case Number: 20
 * @brief : PLATFORM_acquireAudioResources function validation.
 *          Test when ENGAPIMEDIAPLAYERReacquireAudioResources returns ERROR.
 * @return : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_acquireAudioResources_FailureTestNegative) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPIMEDIAPLAYERReacquireAudioResources())
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_acquireAudioResources());
}

/**
 * @Test Case Number: 21
 * @brief : PLATFORM_acquireAudioResources function validation.
 *          Test when ENGAPIMEDIAPLAYERReacquireAudioResources is called multiple times.
 * @return : ePlatformSystem_OK/ePlatformSystem_Error based on the mocked behavior.
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_acquireAudioResources_MultipleCallsTest) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPIMEDIAPLAYERReacquireAudioResources())
        .Times(2)
        .WillOnce(Return(OK))
        .WillOnce(Return(ERROR));

    /* First call to PLATFORM_acquireAudioResources */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_acquireAudioResources());

    /* Second call to PLATFORM_acquireAudioResources */
    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_acquireAudioResources());
}

/**************************************************************************************************
 * Unit Test functions for PLATFORM_releaseAudioResources in EvoPlatform.c.
 * PLATFORM_releaseAudioResources:
 *           Releases audio resources for the platform.
 *           @return ePlatformSystem_Status indicating success or failure.
 **************************************************************************************************/
/**
 * @Test Case Number: 22
 * @brief : PLATFORM_releaseAudioResources function validation.
 *          Test when ENGAPIMEDIAPLAYERReleaseAudioResources returns OK.
 * @return : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_releaseAudioResources_SuccessTestPositive) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPIMEDIAPLAYERReleaseAudioResources())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_releaseAudioResources());
}

/**
 * @Test Case Number: 23
 * @brief : PLATFORM_releaseAudioResources function validation.
 *          Test when ENGAPIMEDIAPLAYERReleaseAudioResources returns ERROR.
 * @return : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_releaseAudioResources_FailureTestNegative) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPIMEDIAPLAYERReleaseAudioResources())
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_releaseAudioResources());
}

/**
 * @Test Case Number: 24
 * @brief : PLATFORM_releaseAudioResources function validation.
 *          Test when ENGAPIMEDIAPLAYERReleaseAudioResources is called multiple times.
 * @return : ePlatformSystem_OK/ePlatformSystem_Error based on the mocked behavior.
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_releaseAudioResources_MultipleCallsTest) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(), ENGAPIMEDIAPLAYERReleaseAudioResources())
        .Times(2)
        .WillOnce(Return(OK))
        .WillOnce(Return(ERROR));

    /* First call to PLATFORM_releaseAudioResources */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_releaseAudioResources());
    /* Second call to PLATFORM_releaseAudioResources */
    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_releaseAudioResources());
}

/**************************************************************************************************
 * Unit Test functions for PLATFORM_registerForNotifications in EvoPlatform.c.
 * PLATFORM_registerForNotifications:
 *           Registers or unregisters for battery status notifications in the system.
 *           @param[in] enable - Boolean value indicating whether to enable (true) or disable (false) notifications.
 *           @return ePlatformSystem_Status indicating success (ePlatformSystem_OK) or failure (ePlatformSystem_Error).
 **************************************************************************************************/
/**
 * @Test Case Number: 25
 * @brief : PLATFORM_registerForNotifications function validation.
 *          Test when ENGAPISystemRegisterBatteryStatus returns OK.
 * @param[in]    : enable - true.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForNotifications_EnableSuccessTestPositive) {

    BOOLEAN battery_status = (BOOLEAN)TRUE;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterBatteryStatus(battery_status))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_registerForNotifications(true));
}

/**
 * @Test Case Number: 26
 * @brief : PLATFORM_registerForNotifications function validation.
 *          Test when ENGAPISystemRegisterBatteryStatus returns OK.
 * @param[in]    : enable - false.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForNotifications_DisableSuccessTestPositive) {

    BOOLEAN battery_status = (BOOLEAN)FALSE;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterBatteryStatus(battery_status))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_registerForNotifications(false));
}

/**
 * @Test Case Number: 27
 * @brief : PLATFORM_registerForNotifications function validation.
 *          Test when ENGAPISystemRegisterBatteryStatus returns ERROR.
 * @param[in]    : enable - true.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForNotifications_EnableFailureTestNegative) {

    BOOLEAN battery_status = (BOOLEAN)TRUE;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterBatteryStatus(battery_status))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForNotifications(true));
}

/**
 * @Test Case Number: 28
 * @brief : PLATFORM_registerForNotifications function validation.
 *          Test when ENGAPISystemRegisterBatteryStatus returns ERROR.
 * @param[in]    : enable - false.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForNotifications_DisableFailureTestNegative) {

    BOOLEAN battery_status = (BOOLEAN)FALSE;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterBatteryStatus(battery_status))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForNotifications(false));
}

/**
 * @Test Case Number: 29
 * @brief : PLATFORM_registerForNotifications function validation.
 *          Test when ENGAPISystemRegisterBatteryStatus is called multiple times with different enable values.
 * @param[in]    : enable - true, false.
 * @return       : ePlatformSystem_OK/ePlatformSystem_Error based on the mocked behavior.
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForNotifications_MultipleCallsTest) {

    BOOLEAN battery_status = (BOOLEAN)TRUE;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterBatteryStatus(battery_status))
        .Times(1)
        .WillOnce(Return(OK));

    battery_status = (BOOLEAN)FALSE;

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterBatteryStatus(battery_status))
        .Times(1)
        .WillOnce(Return(ERROR));

    /* Validate the function's return value for the first and second call */
    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_registerForNotifications(true));
    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForNotifications(false));
}

/**
 * @Test Case Number: 30
 * @brief : PLATFORM_registerForNotifications function validation.
 *          Test when an invalid value is passed as the enable parameter.
 * @param[in]    : enable - invalid value (e.g., casting an integer to bool).
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_registerForNotifications_InvalidInputNegativeTest) {

    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPISystemRegisterBatteryStatus(testing::Eq((BOOLEAN)TRUE)))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_registerForNotifications((bool)123));
}

/**************************************************************************************************
 * Unit Test functions for PLATFORM_clearBroadcasterNetworkTuneTimer in EvoPlatform.c.
 * PLATFORM_clearBroadcasterNetworkTuneTimer:
 *           Clears the network tune timer.
 *           @return void
 **************************************************************************************************/
/**
 * @Test Case Number: 31
 * @brief : PLATFORM_clearBroadcasterNetworkTuneTimer function validation.
 *          Test that ENGAPIDvbSimClearBroadcasterNetworkTuneTimer is called once.
 * @param[in]    : None
 * @return       : void
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_clearBroadcasterNetworkTuneTimer_SuccessTest) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIDvbSimClearBroadcasterNetworkTuneTimer())
        .Times(1);

    PLATFORM_clearBroadcasterNetworkTuneTimer();
}

/**
 * @Test Case Number: 32
 * @brief : PLATFORM_clearBroadcasterNetworkTuneTimer function validation.
 *          Test that ENGAPIDvbSimClearBroadcasterNetworkTuneTimer is called multiple times.
 * @param[in]    : None
 * @return       : void
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_clearBroadcasterNetworkTuneTimer_MultipleCallsTest) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIDvbSimClearBroadcasterNetworkTuneTimer())
        .Times(3);

    PLATFORM_clearBroadcasterNetworkTuneTimer();
    PLATFORM_clearBroadcasterNetworkTuneTimer();
    PLATFORM_clearBroadcasterNetworkTuneTimer();
}

#ifdef FEATURE_AUTO_STANDBY_REBOOT
/**************************************************************************************************
 * Unit Test functions for PLATFORM_controlCEScheduleReboot in EvoPlatform.c.
 * PLATFORM_controlCEScheduleReboot:
 *           Controls the CE schedule reboot action.
 *           @param[in] reboot_action - The reboot action to perform.
 *           @return ePlatformSystem_Status indicating success or failure.
 **************************************************************************************************/
/**
 * @Test Case Number: 33
 * @brief : PLATFORM_controlCEScheduleReboot function validation.
 *          Test when ENGAPIPMMControlCEScheduleReboot returns OK with CE_SCHEDULE_REBOOT_NOW.
 * @param[in]    : reboot_action - CE_SCHEDULE_REBOOT_NOW.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_controlCEScheduleReboot_NowSuccessTestPositive) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_NOW))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK,
              PLATFORM_controlCEScheduleReboot((ePlatformCEScheduleReboot)CE_SCHEDULE_REBOOT_NOW));
}

/**
 * @Test Case Number: 34
 * @brief : PLATFORM_controlCEScheduleReboot function validation.
 *          Test when ENGAPIPMMControlCEScheduleReboot returns OK with CE_SCHEDULE_REBOOT_POSTPONE.
 * @param[in]    : reboot_action - CE_SCHEDULE_REBOOT_POSTPONE.
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_controlCEScheduleReboot_PostponeSuccessTestPositive) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_POSTPONE))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK,
              PLATFORM_controlCEScheduleReboot((ePlatformCEScheduleReboot)CE_SCHEDULE_REBOOT_POSTPONE));
}

/**
 * @Test Case Number: 35
 * @brief : PLATFORM_controlCEScheduleReboot function validation.
 *          Test when ENGAPIPMMControlCEScheduleReboot returns ERROR.
 * @param[in]    : reboot_action - CE_SCHEDULE_REBOOT_NOW.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_controlCEScheduleReboot_FailureTestNegative) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_NOW))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error,
              PLATFORM_controlCEScheduleReboot((ePlatformCEScheduleReboot)CE_SCHEDULE_REBOOT_NOW));
}

/**
 * @Test Case Number: 36
 * @brief : PLATFORM_controlCEScheduleReboot function validation.
 *          Test when CE_SCHEDULE_REBOOT_INVALID is passed as the reboot action.
 * @param[in]    : reboot_action - CE_SCHEDULE_REBOOT_INVALID.
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_controlCEScheduleReboot_InvalidActionTestNegative) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIPMMControlCEScheduleReboot(CE_SCHEDULE_REBOOT_INVALID))
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error,
              PLATFORM_controlCEScheduleReboot((ePlatformCEScheduleReboot)CE_SCHEDULE_REBOOT_INVALID));
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */

/**************************************************************************************************
 * Unit Test functions for PLATFORM_getRenewalCode in EvoPlatform.c.
 * PLATFORM_getRenewalCode:
 *           Requests the SBS subscription renewal code via the videoguard engine API.
 *           @return ePlatformSystem_Status
 **************************************************************************************************/
/**
 * @Test Case Number: 37
 * @brief : PLATFORM_getRenewalCode function validation.
 *          Test when ENGAPIVideoguardRequestSubscriptionRenewalCode returns OK.
 * @param[in]    : None
 * @return       : ePlatformSystem_OK
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getRenewalCode_SuccessTestPositive) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIVideoguardRequestSubscriptionRenewalCode())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(ePlatformSystem_OK, PLATFORM_getRenewalCode());
}

/**
 * @Test Case Number: 38
 * @brief : PLATFORM_getRenewalCode function validation.
 *          Test when ENGAPIVideoguardRequestSubscriptionRenewalCode returns ERROR.
 * @param[in]    : None
 * @return       : ePlatformSystem_Error
 */
TEST_F(Qt_GlueEvoPlatformTest, PLATFORM_getRenewalCode_FailureTestNegative) {
    EXPECT_CALL(GetInstance<qt_glueEvoPlatformMock>(),
         ENGAPIVideoguardRequestSubscriptionRenewalCode())
        .Times(1)
        .WillOnce(Return(ERROR));

    EXPECT_EQ(ePlatformSystem_Error, PLATFORM_getRenewalCode());
}

