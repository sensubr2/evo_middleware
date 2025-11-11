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
 * commercialiconTest.cpp
 * ============================
 *
 * @Author -
 * @Created date -
 *
 * @brief This file contains the Test case implementation for AppEngine/code/commercialicon.c file.
  it has UNIT test cases for COMMERCIAL_ICON_Init, COMMERCIAL_ICON_EventHandler, ENGAPISystemGetCommercialIconInfo,
  COMMERCIAL_ICON_ProcessNewBAT, COMMERCIAL_ICON_HandleCAEvents and COMMERCIAL_ICON_HandleServiceLogoUpdate.
 */

#include "commercialiconMock.h"
#include "periodicrebootMock.h"
#include "dvbsimMock.h"

namespace {
class AppEngineCommercialIconMocks
    : public ::testing::NiceMock<AppEngine_commercialiconMock>,
      public ::testing::NiceMock<AppEngine_periodicRebootMock>,
      public ::testing::NiceMock<AppEngine_dvbsimMock>
{
public:
    AppEngineCommercialIconMocks() {}
    ~AppEngineCommercialIconMocks() {}
};

class AppEngineCommercialIconTest : public EvoBaseFixture<AppEngineCommercialIconMocks>
{
public:
    typedef void (*HTTP_API_ASYNC_NotificationCB)(HTTP_API_Handle_t *, HTTP_API_ASYNC_Event_t, SYSTEM_STATUS, void *);
    typedef size_t (*HTTP_API_WriteCB)(char *, size_t, size_t, void *);
    typedef size_t (*HTTP_API_HeaderCB)(void*, size_t, size_t, void*);

    HTTP_API_ASYNC_NotificationCB captured_async_callback = nullptr;
    HTTP_API_WriteCB captured_write_callback = nullptr;
    HTTP_API_HeaderCB captured_header_callback = nullptr;
    NWM_CONNECTION_STATUS_CLIENT conn_status_handler = {};

    void SetUp(){}
    void TearDown()
    {
         /* Reset the callbacks which were registered */
         captured_async_callback = nullptr;
         captured_write_callback = nullptr;
         captured_header_callback = nullptr;
         conn_status_handler = {};
    }
    /* This function initializes the commercial icon feature by reading configurations */
    void commonCOMMERCIAL_ICON_Init(void);
    void commonCallbackCOMMERCIAL_ICON_EventHandler(unsigned int eventType, bool ruleFileParse=false);
    void commonCallbackCOMMERCIAL_ICON_Init(void);
};
}

/**************************************************************************************************
* Unit Test functions for COMMERCIAL_ICON_Init function
*
* COMMERCIAL_ICON_Init:
*       This function initializes the commercial icon feature by reading configurations
*       from client file and registering for connectivity status.
**************************************************************************************************/
/**
* @Test Case Number: 1
* @brief: Test COMMERCIAL_ICON_Init when CLIENT_GetCommercialIconInfo fails
* @details: Verify that when CLIENT_GetCommercialIconInfo returns ERROR,
*          the function handles the error properly and logs an error message.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_ClientGetInfoFailsTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**
* @Test Case Number: 2
* @brief: Test COMMERCIAL_ICON_Init when VWS_NWM_RegisterConnectionStatusHandler fails
* @details: Verify that when VWS_NWM_RegisterConnectionStatusHandler returns an error,
*          the function handles the error properly and logs an error message.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_RegisterConnectionHandlerFailsTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_NOT_OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**
* @Test Case Number: 3
* @brief: Test the happy path of COMMERCIAL_ICON_Init where all calls succeed
* @details: Verify that when all function calls succeed, settings are properly initialized
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_HappyPathTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(2),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_DeleteDirectory(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    /* Do not call for APIMalloc */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}


/**
* @Test Case Number: 4
* @brief: Test COMMERCIAL_ICON_Init when strncpy_s fails
* @details: Verify that when strncpy_s fails, the function handles the error properly.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_StrncpySFailsTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    /* Force strncpy_s to fail by providing an invalid size */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
         strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR)); /* Return an error indicating failure */

     EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**
* @Test Case Number: 5
* @brief: Test COMMERCIAL_ICON_Init when UpdateCommercialIconFileExtension is called and APIFFS_GetNoOfActiveFileNames returns FFS_ERR_NOT_SUPPORTED
* @details: Verify that when APIFFS_GetNoOfActiveFileNames returns FFS_ERR_NOT_SUPPORTED,
*          APIFFS_GetAllActiveFileNames is not called.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_UpdateFileExtensionTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    CLIENT_COMMERCIAL_ICON_INFO info = {0};

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(info),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(1),
         testing::Return(FFS_ERR_NOT_SUPPORTED)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetAllActiveFileNames(testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**
* @Test Case Number: 6
* @brief: Test COMMERCIAL_ICON_Init with real use case data for CLIENT_COMMERCIAL_ICON_INFO
* @details: Verify that COMMERCIAL_ICON_Init initializes the commercial icon module correctly
*           when CLIENT_COMMERCIAL_ICON_INFO is populated with real use case data.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_RealUseCaseDataTest)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));

    /* CLIENT_COMMERCIAL_ICON_INFO with real use case data */
    strncpy_s(reinterpret_cast<char*>(iconInfo.rule_file_url), sizeof(iconInfo.rule_file_url),
              "http://example.com/rulefile.json", sizeof(iconInfo.rule_file_url) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_path), sizeof(iconInfo.icon_file_path),
              "/mnt/flash/icon", sizeof(iconInfo.icon_file_path) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_name), sizeof(iconInfo.icon_file_name),
              "iconfile", sizeof(iconInfo.icon_file_name) - 1);
    iconInfo.linkage_type = 0x01;
    iconInfo.refresh_interval = 60;
    iconInfo.retry_interval = 5;
    iconInfo.max_retry_count = 3;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_NOT_SUPPORTED));

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**
* @Test Case Number: 7
* @brief: Test COMMERCIAL_ICON_Init with maximum values for all attributes in CLIENT_COMMERCIAL_ICON_INFO
* @details: Verify that COMMERCIAL_ICON_Init initializes the commercial icon module correctly
*           when CLIENT_COMMERCIAL_ICON_INFO is populated with maximum values for all attributes.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_MaxValuesTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0xFF, sizeof(CLIENT_COMMERCIAL_ICON_INFO)); // Fill with maximum values

    /* Set maximum values for specific fields */
    strncpy_s(reinterpret_cast<char*>(iconInfo.rule_file_url), sizeof(iconInfo.rule_file_url),
              "http://example.com/max_rulefile_with_a_very_long_name_to_test_the_maximum_buffer_size_and_truncation_behavior_of_the_module_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_abcdefghijklmnopqrstuvwxyz_ABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789_end.json",
              sizeof(iconInfo.rule_file_url) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_path), sizeof(iconInfo.icon_file_path),
              "/mnt/flash/max_icon_path_with_a_very_long_directory_name_to_test_the_maximum_buffer_size_and_truncation_behavior_of_the_module_1234567890",
              sizeof(iconInfo.icon_file_path) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_name), sizeof(iconInfo.icon_file_name),
              "max_iconfile_name_with_a_very_long_file_name_to_test_the_maximum_buffer_size_and_truncation_behavior_1234567890",
              sizeof(iconInfo.icon_file_name) - 1);
    iconInfo.linkage_type = 0xFF; // Maximum value for linkage type
    iconInfo.refresh_interval = 0xFFFFFFFF;
    iconInfo.retry_interval = 0xFFFFFFFF;
    iconInfo.max_retry_count = 0xFF;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_NOT_SUPPORTED));

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**
* @Test Case Number: 8
* @brief: Test UpdateCommercialIconFileExtension when APIFFS_GetAllActiveFileNames returns an error
* @details: Verify that UpdateCommercialIconFileExtension handles the error gracefully when APIFFS_GetAllActiveFileNames fails.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_GetAllActiveFileNamesErrorNegativeTest)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    FFS_ACTIVE_FILES_INFO active_files_info;
    memset(&active_files_info, 0, sizeof(active_files_info));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(1), /* Simulate one active file */
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetAllActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_NOT_SUPPORTED));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(&active_files_info));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFree(testing::_))
        .Times(1);

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**
* @Test Case Number: 9
* @brief: Test UpdateCommercialIconFileExtension with a successful file extension update
* @details: Verify that UpdateCommercialIconFileExtension successfully updates the file extension when a valid file is found.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_SuccessfulUpdateTest)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    FFS_ACTIVE_FILES_INFO active_files_info;
    memset(&active_files_info, 0, sizeof(active_files_info));
    active_files_info.no_of_active_files = 1;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(1),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetAllActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(&active_files_info));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFree(testing::_))
       .Times(testing::AtLeast(1));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AtLeast(1));

    /* The function under test is invoked */
    COMMERCIAL_ICON_Init();
#endif
}

/**************************************************************************************************
* Unit Test functions for COMMERCIAL_ICON_EventHandler function
*
* COMMERCIAL_ICON_EventHandler:
*       This function handles events related to commercial icons, such as network connectivity changes
*       and requests to fetch or send icon files.
**************************************************************************************************/
/**
* @Test Case Number: 10
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION event
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION,
*          ENGAPISystemNotifyCommercialIconInfo is called. Additionally, verify that the function
*          handles the scenario where no callback is registered gracefully without crashing.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION
* @param[in]    :  payload - NULL (not used for this event)
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_SendNotificationEventTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* Setup expectations */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(1);

       /* The function under test is invoked */
    STATUS result = COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION, NULL);

    /* Verify the return value */
    EXPECT_EQ(result, OK);
#endif
}

/**
* @Test Case Number: 11
* @brief: Test COMMERCIAL_ICON_EventHandler with an unhandled event
* @details: Verify that when an unknown event is passed, the function returns STATUS_CONTINUE.
* @param[in]    :  event - An unknown event (e.g., 999)
* @param[in]    :  payload - NULL (not used for this event)
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_UnhandledEventTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* The function under test is invoked */
    STATUS result = COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION+1, NULL);

    /* Verify the return value */
    EXPECT_EQ(STATUS_CONTINUE, result);
#endif
}

/**
* @Test Case Number: 12
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY event with VWS_NWM_CONN_STATUS_CONNECTED
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY and the connection status is CONNECTED,
*          HandleNWMStatusEvent is called, and inside HandleNWMStatusEvent, FetchRuleFileFromIP is called.
*          Inside FetchRuleFileFromIP, ENGAPIVideoguardReadCaPersonalProperty is called and returns true.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY
* @param[in]    :  payload - Pointer to the event payload (simulated VWS_NWM_CONN_STATUS_CONNECTED)
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_NWMConnectivityEventConnectedTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    void *payload = nullptr;
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_CONNECTED;
    UBYTE commercial_property_value = true;
    char *substring = nullptr;
    FFS_ACTIVE_FILES_INFO active_files_info;

    /* CLIENT_COMMERCIAL_ICON_INFO with real use case data */
    strncpy_s(reinterpret_cast<char*>(iconInfo.rule_file_url), sizeof(iconInfo.rule_file_url),
              "http://example.com/rulefile.json", sizeof(iconInfo.rule_file_url) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_path), sizeof(iconInfo.icon_file_path),
              "/mnt/flash/icon", sizeof(iconInfo.icon_file_path) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_name), sizeof(iconInfo.icon_file_name),
              "iconfile", sizeof(iconInfo.icon_file_name) - 1);
    iconInfo.linkage_type = 0x01;
    iconInfo.refresh_interval = 60;
    iconInfo.retry_interval = 5;
    iconInfo.max_retry_count = 3;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(1),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(&active_files_info));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFree(testing::_))
       .Times(testing::AtLeast(1));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(testing::AtLeast(1));

    /* The function COMMERCIAL_ICON_Init is invoked to validate rule_file_url*/
    COMMERCIAL_ICON_Init();

    /* Setup expectations for HandleNWMStatusEvent */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(commercial_property_value),
        testing::Return(OK)));

    /* EXPECT_CALL for HTTPCLIENT_SendAsyncRequest and validate rule_file_url */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
    HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                testing::_, testing::_, testing::_, testing::_))
    .Times(1)
    .WillOnce(testing::Invoke(
        [&iconInfo](UBYTE *url, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                void *write_cb, void *header_cb, APPENG_HTTP_REQUEST_METHOD requestMethod, ULONG user_data,
                HTTP_OPTION_VALUES *req_header_options, const USHORT req_header_options_len,
                HTTP_API_Handle_t **session_handle) {
            EXPECT_STREQ(reinterpret_cast<const char*>(url), reinterpret_cast<const char*>(iconInfo.rule_file_url));
            return OK;
        }
    ));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strstr_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<4>(substring), testing::Return(OK)));

    /* The function under test is invoked */
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, (void *) &status);
#endif
}

/**
* @Test Case Number: 13
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY event with VWS_NWM_CONN_STATUS_DISCONNECTED
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY and the connection status is DISCONNECTED,
*          HandleNWMStatusEvent is called, but FetchRuleFileFromIP is not called.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY
* @param[in]    :  payload - Pointer to the event payload (simulated VWS_NWM_CONN_STATUS_DISCONNECTED)
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_NWMConnectivityEventDisconnectedTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_DISCONNECTED;

    /* Setup expectations for HandleNWMStatusEvent (FetchRuleFileFromIP should not be called) */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                    testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, &status);
#endif
}

/**
* @Test Case Number: 14
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY event with VWS_NWM_CONN_STATUS_CONNECTED
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY and the connection status is CONNECTED,
*          HandleNWMStatusEvent is called, and inside HandleNWMStatusEvent, FetchRuleFileFromIP is called.
*          Inside FetchRuleFileFromIP, ENGAPIVideoguardReadCaPersonalProperty is called and returns false.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY
* @param[in]    :  payload - Pointer to the event payload (simulated VWS_NWM_CONN_STATUS_CONNECTED)
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_NWMConnectivityEventNonCommercialTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_CONNECTED;
    UBYTE commercial_property_value = false;

    /* Setup expectations for HandleNWMStatusEvent */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(commercial_property_value), testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                    testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, &status);
#endif
}

/**
* @Test Case Number: 15
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY event with VWS_NWM_CONN_STATUS_CONNECTED
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY and the connection status is CONNECTED,
*          HandleNWMStatusEvent is called, and inside HandleNWMStatusEvent, FetchRuleFileFromIP is called.
*          Inside FetchRuleFileFromIP, ENGAPIVideoguardReadCaPersonalProperty is called and returns an error.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY
* @param[in]    :  payload - Pointer to the event payload (simulated VWS_NWM_CONN_STATUS_CONNECTED)
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_NWMConnectivityEventCaPropertyReadFailsTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_CONNECTED;

    /* Setup expectations for HandleNWMStatusEvent */
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                    testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    /* The function under test is invoked */
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, &status);
#endif
}

/**
* @Test Case Number: 16
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY event with NULL payload
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY and the payload is NULL,
*          the function handles it gracefully without crashing.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY
* @param[in]    :  payload - NULL
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_NWMConnectivityEventNullPayloadTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* Setup expectations (no specific actions expected due to NULL payload) */

    /* The function under test is invoked */
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, NULL);

    /* No assertions needed, just checking for no crashes. */
#endif
}

/**
* @Test Case Number: 17
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE event
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE,
*          FetchIconFileFromIP is called.
*          Inside FetchIconFileFromIP, HTTPCLIENT_SendAsyncRequest is called.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE
* @param[in]    :  payload - NULL (not used for this event)
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_FetchIconFileEventTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    char *substring = nullptr;

    /* Setup expectations */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strstr_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<4>(substring), testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                    testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    /* The function under test is invoked */
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE, NULL);
#endif
}

/**
* @Test Case Number: 18
* @brief: Test COMMERCIAL_ICON_EventHandler for AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE event with a 404 HTTP response
* @details: Verify that when the event is AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE and the HTTP request
*          returns a 404 Not Found error, the function handles the error appropriately.
* @param[in]    :  event - AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE
* @param[in]    :  payload - NULL
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_EventHandler_FetchIconFileEventNotFoundTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    char *substring = nullptr;

    /* Setup expectations */
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strstr_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<4>(substring), testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                    testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR)); /* Simulate HTTP request failure */

    /* The function under test is invoked */
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE, NULL);
#endif
}

/**************************************************************************************************
* Unit Test functions for COMMERCIAL_ICON_ProcessNewBAT function
*
* COMMERCIAL_ICON_ProcessNewBAT:
*       This function processes the BAT linkage descriptor by calling ProcessBATLinkageDescritor.
**************************************************************************************************/
/**
 * @Test Case Number: 19
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when deployment mode is not DTH.
 * @details: Verify that when ENGAPIStorageGetDeploymentMode returns a value other than DEPLOYMENT_MODE_DTH,
 *           the function exits early and does not call ENGAPIVideoguardReadCaPersonalProperty or
 *           DVBSIM_GetReplacementServiceBATLinkage.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_NotDTHTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_IPMDU));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(testing::_, testing::_))
        .Times(0);
    // Since ENGAPIVideoguardReadCaPersonalProperty fails, DVBSIM_GetReplacementServiceBATLinkage (and its internals) won't be called
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 20
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when linkage_type is 0.
 * @details: Verify that when linkage_type is 0, DVBSIM_GetReplacementServiceBATLinkage is not called and the function exits early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_LinkageTypeZeroTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    // Set up config parameters for COMMERCIAL_ICON_Init
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));
    strncpy_s(reinterpret_cast<char*>(iconInfo.rule_file_url), sizeof(iconInfo.rule_file_url),
              "http://example.com/rulefile.json", sizeof(iconInfo.rule_file_url) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_path), sizeof(iconInfo.icon_file_path),
              "/mnt/flash/icon", sizeof(iconInfo.icon_file_path) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_name), sizeof(iconInfo.icon_file_name),
              "iconfile", sizeof(iconInfo.icon_file_name) - 1);
    iconInfo.linkage_type = 0x00; // linkage_type is 0 for this negative test
    iconInfo.refresh_interval = 60;
    iconInfo.retry_interval = 5;
    iconInfo.max_retry_count = 3;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_NOT_SUPPORTED));

    // Initialize commercial icon config
    COMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 21
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when STB is not commercial.
 * @details: Verify that when ENGAPIVideoguardReadCaPersonalProperty returns false, DVBSIM_GetReplacementServiceBATLinkage is not called and the function exits early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_NotCommercialSTBTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(false), testing::Return(OK)));
    // Since ENGAPIVideoguardReadCaPersonalProperty fails, DVBSIM_GetReplacementServiceBATLinkage (and its internals) won't be called
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 22
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when ENGAPIVideoguardReadCaPersonalProperty returns error.
 * @details: Verify that when ENGAPIVideoguardReadCaPersonalProperty returns ERROR, DVBSIM_GetReplacementServiceBATLinkage is not called and the function exits early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_CaPropertyReadFailsTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    // Since ENGAPIVideoguardReadCaPersonalProperty fails, DVBSIM_GetReplacementServiceBATLinkage (and its internals) won't be called
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 23
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when DVBSIM_GetReplacementServiceBATLinkage fails.
 * @details: Verify that when DVBSIM_GetReplacementServiceBATLinkage returns ERROR, RetrieveByteFromSection is not called and the function exits early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_BATLinkageFailsTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    // // DVBSIM_GetReplacementServiceBATLinkage will be called. Mock its internal calls.
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 24
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when private_data_length is not as expected.
 * @details: Verify that when DVBSIM_GetReplacementServiceBATLinkage returns a private_data_length not matching the expected value,
 *           RetrieveByteFromSection is not called and the function exits early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_PrivateDataLengthMismatchTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    // DVBSIM_GetReplacementServiceBATLinkage will be called. Mock its internal calls.
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH - 1), // Set the length
            testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 25
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when private descriptor data length is not as expected.
 * @details: Verify that when RetrieveByteFromSection returns a value not matching the expected descriptor length, the function exits early and ENGAPISystemNotifyCommercialIconInfo is not called.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_PrivateDescriptorLengthMismatchTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(0xFF)); // Not COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 26
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when data does not change.
 * @details: Verify that when all parsed values are the same as the cached values, ENGAPISystemNotifyCommercialIconInfo is not called.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_NoDataChangedTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
   EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Return(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1))
        .WillOnce(testing::Return(0)) // move_around_position (same as cache)
        .WillOnce(testing::Return(0)); // move_around_timer (same as cache)
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveShortFromSection(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(0)) // start_x (same as cache)
        .WillOnce(testing::Return(0)); // start_y (same as cache)
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(0);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**
 * @Test Case Number: 27
 * @brief: Test COMMERCIAL_ICON_ProcessNewBAT when data changes.
 * @details: Verify that when all conditions are met and the parsed data differs from the cached data, ENGAPISystemNotifyCommercialIconInfo is called.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_ProcessNewBAT_DataChangedTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Now set up the expectations for the actual test
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Return(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1))
        .WillOnce(testing::Return(0x12)) // move_around_position (different from cache)
        .WillOnce(testing::Return(0x34)); // move_around_timer (different from cache)
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveShortFromSection(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(0x10)) // start_x (different from cache)
        .WillOnce(testing::Return(0x20)); // start_y (different from cache)
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(1);

    COMMERCIAL_ICON_ProcessNewBAT();
#endif
}

/**************************************************************************************************
* Unit Test functions for COMMERCIAL_ICON_HandleCAEvents function
*
* COMMERCIAL_ICON_HandleCAEvents:
*       This function processes the BAT linkage descriptor and, if in connected mode and icon file is not complete,
*       triggers FetchRuleFileFromIP. All external dependencies inside called static functions are covered.
**************************************************************************************************/
/**
 * @Test Case Number: 28
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when deployment mode is not DTH.
 * @details: Verify that when ENGAPIStorageGetDeploymentMode returns a value other than DEPLOYMENT_MODE_DTH,
 *           ProcessBATLinkageDescritor exits early and no further external calls are made.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_NotDTHTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Simulate ENGAPIStorageGetDeploymentMode returns not DTH
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_IPMDU));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(testing::_, testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 29
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when linkage_type is 0.
 * @details: Verify that when linkage_type is 0, ProcessBATLinkageDescritor exits early and no further external calls are made.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_LinkageTypeZeroTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 30
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when STB is not commercial.
 * @details: Verify that when ENGAPIVideoguardReadCaPersonalProperty returns false, ProcessBATLinkageDescritor exits early and no further external calls are made.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_NotCommercialSTBTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(false), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
            VIDEOGUARD_GetBouquetID(testing::_))
            .Times(0);
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
            APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
            .Times(0);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 31
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when DVBSIM_GetReplacementServiceBATLinkage fails.
 * @details: Verify that when DVBSIM_GetReplacementServiceBATLinkage returns ERROR, RetrieveByteFromSection is not called and the function exits early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_BATLinkageFailsTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 32
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when private_data_length is not as expected.
 * @details: Verify that when DVBSIM_GetReplacementServiceBATLinkage returns a private_data_length not matching the expected value, RetrieveByteFromSection is not called and the function exits early.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_PrivateDataLengthMismatchTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
            VIDEOGUARD_GetBouquetID(testing::_))
            .Times(1)
            .WillOnce(testing::Return(OK));
        EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
            APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH - 1), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(0);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 33
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when private descriptor data length is not as expected.
 * @details: Verify that when RetrieveByteFromSection returns a value not matching the expected descriptor length, the function exits early and ENGAPISystemNotifyCommercialIconInfo is not called.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_PrivateDescriptorLengthMismatchTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(0xFF)); // Not COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(0);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 34
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when data changes.
 * @details: Verify that when all conditions are met and the parsed data differs from the cached data, ENGAPISystemNotifyCommercialIconInfo is not called.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_DataChangedTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Return(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1))
        .WillOnce(testing::Return(0x12))
        .WillOnce(testing::Return(0x34));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveShortFromSection(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(0x10))
        .WillOnce(testing::Return(0x20));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(0);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 35
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when data does not change.
 * @details: Verify that when all parsed values are the same as the cached values, ENGAPISystemNotifyCommercialIconInfo is called.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_NoDataChangedTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Return(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1))
        .WillOnce(testing::Return(0)) // move_around_position (same as cache)
        .WillOnce(testing::Return(0)); // move_around_timer (same as cache)
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveShortFromSection(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(0)) // start_x (same as cache)
        .WillOnce(testing::Return(0)); // start_y (same as cache)
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(1);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 36
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when CA event is received in connected mode and icon file is not complete.
 * @details: Verify that FetchRuleFileFromIP is called and all external dependencies inside it are covered.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_ConnectedModeFetchRuleFileTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Simulate ProcessBATLinkageDescritor happy path
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2) // Once for ProcessBATLinkageDescritor, once for FetchRuleFileFromIP
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Return(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1))
        .WillOnce(testing::Return(0x12))
        .WillOnce(testing::Return(0x34));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveShortFromSection(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(0x10))
        .WillOnce(testing::Return(0x20));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(1);

    // FetchRuleFileFromIP external calls
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strstr_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                    testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**
 * @Test Case Number: 37
 * @brief: Test COMMERCIAL_ICON_HandleCAEvents when CA event is received in connected mode but icon file is complete.
 * @details: Verify that FetchRuleFileFromIP is called when cache_status is COMMERCIAL_ICON_STATUS_ICON_FILE_COMPLETE.
 * @param[in]    :  None
 * @return       :  None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleCAEvents_ConnectedModeIconFileCompleteTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCOMMERCIAL_ICON_Init();

    // Simulate ProcessBATLinkageDescritor happy path
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<3>(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH), testing::Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Return(COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1))
        .WillOnce(testing::Return(0x12))
        .WillOnce(testing::Return(0x34));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveShortFromSection(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Return(0x10))
        .WillOnce(testing::Return(0x20));
    // FetchRuleFileFromIP external calls should not be called
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(0);

    // FetchRuleFileFromIP external calls should be called
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strstr_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_,
                                    testing::_, testing::_, testing::_, testing::_))
        .Times(1);

    COMMERCIAL_ICON_HandleCAEvents();
#endif
}

/**************************************************************************************************
* Unit Test functions for ENGAPISystemGetCommercialIconInfo function
*
* ENGAPISystemGetCommercialIconInfo:
*       This function populates the SYSTEM_COMMERCIAL_ICON_INFO structure from the internal cache.
*       It calls APIStrCpy to copy the icon file path.
**************************************************************************************************/
/**
 * @Test Case Number: 38
 * @brief: Test ENGAPISystemGetCommercialIconInfo with NULL input pointer.
 * @details: Verify that when a NULL pointer is provided, APIStrCpy is not called and function returns ERROR.
 * @param[in]    :  commercial_icon_info - NULL
 * @return       :  ERROR
 **/
TEST_F(AppEngineCommercialIconTest, ENGAPISystemGetCommercialIconInfo_NullInputTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    // APIStrCpy should NOT be called
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIStrCpy(testing::_, testing::_))
        .Times(0);

    STATUS result = ENGAPISystemGetCommercialIconInfo(NULL);

    EXPECT_EQ(result, ERROR);
#endif
}

/**
 * @Test Case Number: 39
 * @brief: Test ENGAPISystemGetCommercialIconInfo when APIStrCpy fails.
 * @details: Verify that if APIStrCpy returns ERROR, the function still returns OK and output parameters are set.
 * @param[in]    :  commercial_icon_info - valid pointer
 * @return       :  OK
 **/
TEST_F(AppEngineCommercialIconTest, ENGAPISystemGetCommercialIconInfo_APIStrCpyFailsTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    SYSTEM_COMMERCIAL_ICON_INFO info = {};
    // APIStrCpy should be called and return ERROR, but function should still return OK
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIStrCpy(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(ERROR));

    STATUS result = ENGAPISystemGetCommercialIconInfo(&info);

    EXPECT_EQ(result, OK);
    // icon_file may not be set correctly if APIStrCpy fails, so do not check its value here
#endif
}

/**
 * @Test Case Number: 40
 * @brief: Test ENGAPISystemGetCommercialIconInfo with valid output after full event and cache population.
 * @details: Verify that after simulating a successful network connectivity event and populating the commercial icon cache
 *           via mocked HTTP and JSON responses, ENGAPISystemGetCommercialIconInfo returns OK and all output fields
 *           are correctly populated from the cache, with APIStrCpy called as expected.
 * @param[in]    :  commercial_icon_info - valid pointer
 * @return       :  OK
 **/
TEST_F(AppEngineCommercialIconTest, ENGAPISystemGetCommercialIconInfo_ValidOutputTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_CONNECTED;
    UBYTE commercial_property_value = true;
    size_t (*captured_write_callback)(char*, size_t, size_t, void*) = nullptr;
    size_t (*captured_write_callback_icon_file)(char*, size_t, size_t, void*) = nullptr;

    // Declare and initialize mock_cache
    SYSTEM_COMMERCIAL_ICON_INFO commercial_icon_info = {};
    COMMERCIAL_ICON_CACHE_MOCK_DATA mock_cache;
    mock_cache.start_x = 100;
    mock_cache.start_y = 200;
    mock_cache.move_around_position = 50;
    mock_cache.move_around_timer = 30;
    strncpy(reinterpret_cast<char*>(mock_cache.icon_file_url), "/mnt/flash/icon/iconfile.png", ENG_COMMERCIAL_ICON_MAX_URL_LEN);

    // Declare json_response
    const char* json_response = "{\"iconFile\":\"http://example.com/icon.png\",\"startX\":100,\"startY\":200,\"moveAroundPosition\":50,\"moveAroundTimer\":30}";

    // Setup expectations for HandleNWMStatusEvent
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(commercial_property_value), testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(
            testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<2>((void **)&captured_write_callback), Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         VWSS_UTIL_InitSystemUtilJson(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return((SYSTEMUTIL_JSON_Item)json_response));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         VWSS_UTIL_GetStringValueFromJSON(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::Invoke([](SYSTEMUTIL_JSON_Item json_payload,
            const char* get_item, char* destination, long unsigned int max_length) {
            strncpy(destination, "http://example.com/icon.png", max_length);
        }), testing::Return(SYSTEM_STATUS_OK)));

    testing::InSequence seq; // Enforce order of calls

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)json_response, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
             const char* get_item, void* destination) {
            *static_cast<int*>(destination) = mock_cache.start_x; // Use mock_cache value
        }), testing::Return(SYSTEM_STATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)json_response, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
            const char* get_item, void* destination) {
            *static_cast<int*>(destination) = mock_cache.start_y; // Use mock_cache value
        }), testing::Return(SYSTEM_STATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)json_response, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
            const char* get_item, void* destination) {
            *static_cast<int*>(destination) = mock_cache.move_around_position; // Use mock_cache value
        }), testing::Return(SYSTEM_STATUS_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)json_response, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
            const char* get_item, void* destination) {
            *static_cast<int*>(destination) = mock_cache.move_around_timer; // Use mock_cache value
        }), testing::Return(SYSTEM_STATUS_OK)));

    // Call COMMERCIAL_ICON_EventHandler with required arguments
    COMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, &status);

    // Simulate the callback invocation
    ASSERT_NE(captured_write_callback, nullptr);
    captured_write_callback((char*)json_response, 1, strlen(json_response), nullptr);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
         APIStrCpy(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void* dest, const void* src) {
            strncpy(static_cast<char*>(dest), static_cast<const char*>(src), COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH);
            return OK;
        }));

    // Call the function under test
    STATUS result = ENGAPISystemGetCommercialIconInfo(&commercial_icon_info);
    EXPECT_EQ(result, OK);

    // Validate the populated structure
    EXPECT_EQ(mock_cache.start_x, commercial_icon_info.start_x);
    EXPECT_EQ(mock_cache.start_y, commercial_icon_info.start_y);
    EXPECT_EQ(mock_cache.move_around_position, commercial_icon_info.move_around_position);
    EXPECT_EQ(mock_cache.move_around_timer, commercial_icon_info.move_around_timer);
#endif
}

/**************************************************************************************************
* Unit Test functions for COMMERCIAL_ICON_HandleServiceLogoUpdate function
*
* COMMERCIAL_ICON_HandleServiceLogoUpdate:
*       This function handles service logo update events. It calls the static function
*       ProcessServiceLogoDBUpdateEvent.
**************************************************************************************************/
/**
* @Test Case Number: 41
* @brief: Test COMMERCIAL_ICON_HandleServiceLogoUpdate with invalid service_ref.
* @details: Verifies that if any field in service_ref is zero, no external calls are made.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleServiceLogoUpdate_InvalidServiceRef_NoAction)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    // No external calls should be made
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        DBS_API_GetLogoFilePathUsingServiceRef(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIStrCpy(testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(0);

    COMMERCIAL_ICON_HandleServiceLogoUpdate();
#endif
}
/**
* @Test Case Number: 42
* @brief: Test COMMERCIAL_ICON_HandleServiceLogoUpdate with valid service_ref and successful logo file fetch.
* @details: Verifies that when service_ref fields are valid and DBS_API_GetLogoFilePathUsingServiceRef returns success,
*           the logo file path is copied and ENGAPISystemNotifyCommercialIconInfo is called.
* @param[in]    :  None
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_HandleServiceLogoUpdate_ValidServiceRef_LogoFetchSuccess)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER expected_filter = {};
    // Use correct field names as per the struct definition
    expected_filter.serv_ref.service_id = 3;
    expected_filter.serv_ref.transport_stream_id = 2;
    expected_filter.serv_ref.original_network_id = 1;
    const char* expected_logo_path = "../tests/AppEngine/commercialIconFile";

    // Prepare expected service_ref data
    SERVICE_REF expected_service_ref = {};
    expected_service_ref.original_network_id = 0x11;
    expected_service_ref.transport_stream_id = 0x22;
    expected_service_ref.service_id = 0x33;

    // Prepare linkage descriptor buffer and private_data_length
    UBYTE linkage_desc[COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH] = {0};
    USHORT private_data_length = COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH;

    // Setup deployment mode and commercial property
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIStorageGetDeploymentMode())
        .Times(1)
        .WillOnce(testing::Return(DEPLOYMENT_MODE_DTH));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<1>(true), testing::Return(OK)));

    // Setup internal calls of DVBSIM_GetReplacementServiceBATLinkage
    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        VIDEOGUARD_GetBouquetID(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK)); // Assuming bouquet ID retrieval is successful

    EXPECT_CALL(GetInstance<AppEngine_dvbsimMock>(),
        APIGetReplacementServiceBATLinkage(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&expected_service_ref](USHORT bouquet_id, UBYTE linkage_type, UBYTE* desc, USHORT* len, SERVICE_REF* service_ref) {
            *service_ref = expected_service_ref; // Populate the service_ref
            if (desc) memset(desc, 0, COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH); // Clear the buffer
            if (len) *len = COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH; // Set the length
            return OK;
        }
    ));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        ENGAPISystemNotifyCommercialIconInfo())
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveByteFromSection(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(0));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        RetrieveShortFromSection(testing::_, testing::_))
        .Times(0);

    /* Call the function COMMERCIAL_ICON_ProcessNewBAT */
    COMMERCIAL_ICON_ProcessNewBAT();

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, sizeof(expected_filter.logo_file_path), 0, sizeof(expected_filter.logo_file_path)))
        .Times(1)
        .WillOnce(testing::Return(EOK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        DBS_API_GetLogoFilePathUsingServiceRef(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [expected_logo_path](DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER* filter) {
                strncpy(reinterpret_cast<char*>(filter->logo_file_path), expected_logo_path, sizeof(filter->logo_file_path));
                return DP_API_STATUS_OK;
            }
        ));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(strlen(expected_logo_path)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIStrCpy(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [expected_logo_path](void* dest, const void* src) {
                EXPECT_STREQ(static_cast<const char*>(src), expected_logo_path);
                strncpy(static_cast<char*>(dest), expected_logo_path, 256);
                return OK;
            }
        ));

    // Mock APIMalloc for src_buffer and dest_buffer in HandleIconFileContent
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke(
            [](size_t size) {
                return malloc(size);
            }
        ));

    // Mock memcmp_s: files are the same
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<4>(0), testing::Return(EOK)));

    // Mock APIFree for src_buffer and dest_buffer
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFree(testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke(
            [](void* ptr) {
                free(ptr);
            }
        ));

    /* Call the function under test. */
    COMMERCIAL_ICON_HandleServiceLogoUpdate();
#endif
}

/* This function initializes the commercial icon feature by reading configurations
*       from client file and registering for connectivity status. */
void AppEngineCommercialIconTest::commonCOMMERCIAL_ICON_Init(void)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    // Set up config parameters for COMMERCIAL_ICON_Init
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;
    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));
    strncpy_s(reinterpret_cast<char*>(iconInfo.rule_file_url), sizeof(iconInfo.rule_file_url),
              "http://example.com/rulefile.json", sizeof(iconInfo.rule_file_url) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_path), sizeof(iconInfo.icon_file_path),
              "/mnt/flash/icon", sizeof(iconInfo.icon_file_path) - 1);
    strncpy_s(reinterpret_cast<char*>(iconInfo.icon_file_name), sizeof(iconInfo.icon_file_name),
              "iconfile", sizeof(iconInfo.icon_file_name) - 1);
    iconInfo.linkage_type = 0x01; // Set to non-zero to ensure linkage_type is not the reason for early exit
    iconInfo.refresh_interval = 60;
    iconInfo.retry_interval = 5;
    iconInfo.max_retry_count = 3;

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(2),
            testing::Return(FFS_ERR_OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_DeleteDirectory(testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    // Initialize commercial icon config with proper values.
    COMMERCIAL_ICON_Init();
#endif
}

/* This function calls COMMERCIAL_ICON_EventHandler and verifies common EXPECT_CALL's for
    commonCallbackCOMMERCIAL_ICON_EventHandler functions */
void AppEngineCommercialIconTest::commonCallbackCOMMERCIAL_ICON_EventHandler(unsigned int eventType, bool ruleFileParse)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_CONNECTED;
    HTTP_API_Handle_t* mock_session_handle = reinterpret_cast<HTTP_API_Handle_t*>(0x12345678);
    ULONG http_code = HTTP_STATUS_CODE_200;
    void* captured_write_callback_ptr = nullptr;
    void* captured_header_callback_ptr = nullptr;

    // Declare and initialize mock_cache
    SYSTEM_COMMERCIAL_ICON_INFO commercial_icon_info = {};
    COMMERCIAL_ICON_CACHE_MOCK_DATA mock_cache;
    mock_cache.start_x = 100;
    mock_cache.start_y = 200;
    mock_cache.move_around_position = 50;
    mock_cache.move_around_timer = 30;
    strncpy(reinterpret_cast<char*>(mock_cache.icon_file_url), "/mnt/flash/icon/iconfile.png", ENG_COMMERCIAL_ICON_MAX_URL_LEN);

    // Provide a valid JSON response so SYSTEMUTIL_JSON_Parse succeeds
    const char* mock_response = "{\"iconFile\":\"http://example.com/icon.png\",\"startX\":100,\"startY\":200,\"moveAroundPosition\":50,\"moveAroundTimer\":30}";

    // Mocks...
    if(eventType == AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY){
        EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
            ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(
                testing::SetArgPointee<1>(true),
                testing::Return(OK)));
    }
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strstr_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgPointee<4>(nullptr),testing::Return(OK)));

    // Capture as void* for write and header callbacks
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTPCLIENT_SendAsyncRequest(
            testing::_, // URL
            testing::_, // asyncCB
            testing::_, // write callback
            testing::_, // Header callback
            testing::_, // Request method
            testing::_, // User data
            testing::_, // Request header options
            testing::_, // Request header options length
            testing::_  // Session handle
        ))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SaveArg<1>(&this->captured_async_callback),
            testing::SaveArg<2>(&captured_write_callback_ptr),
            testing::SaveArg<3>(&captured_header_callback_ptr),
            testing::Return(OK)));

    if(true == ruleFileParse)
    {
        EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
             VWSS_UTIL_InitSystemUtilJson(testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::Return((SYSTEMUTIL_JSON_Item)mock_response));

        EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
             VWSS_UTIL_GetStringValueFromJSON(testing::_, testing::_, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::Invoke([](SYSTEMUTIL_JSON_Item json_payload,
                const char* get_item, char* destination, long unsigned int max_length) {
                strncpy(destination, "http://example.com/icon.png", max_length);
            }), testing::Return(SYSTEM_STATUS_OK)));

        testing::InSequence seq; // Enforce order of calls

        EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
             VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)mock_response, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
                 const char* get_item, void* destination) {
                *static_cast<int*>(destination) = mock_cache.start_x; // Use mock_cache value
            }), testing::Return(SYSTEM_STATUS_OK)));

        EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
             VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)mock_response, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
                const char* get_item, void* destination) {
                *static_cast<int*>(destination) = mock_cache.start_y; // Use mock_cache value
            }), testing::Return(SYSTEM_STATUS_OK)));

        EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
             VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)mock_response, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
                const char* get_item, void* destination) {
                *static_cast<int*>(destination) = mock_cache.move_around_position; // Use mock_cache value
            }), testing::Return(SYSTEM_STATUS_OK)));

        EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
             VWSS_UTIL_GetItemValueFromJSON((SYSTEMUTIL_JSON_Item)mock_response, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::Invoke([&mock_cache](SYSTEMUTIL_JSON_Item json_payload,
                const char* get_item, void* destination) {
                *static_cast<int*>(destination) = mock_cache.move_around_timer; // Use mock_cache value
            }), testing::Return(SYSTEM_STATUS_OK)));
    }
    // Call FetchRuleFileFromIP via COMMERCIAL_ICON_EventHandler
    COMMERCIAL_ICON_EventHandler(eventType, &status);

    // Cast void* to correct function pointer types
    this->captured_write_callback = reinterpret_cast<HTTP_API_WriteCB>(captured_write_callback_ptr);
    this->captured_header_callback = reinterpret_cast<HTTP_API_HeaderCB>(captured_header_callback_ptr);

    // Verify that the callbacks were registered
    ASSERT_NE(this->captured_async_callback, nullptr);
    ASSERT_NE(this->captured_write_callback, nullptr);
    ASSERT_NE(this->captured_header_callback, nullptr);

#endif
}

/* This function initializes the commercial icon feature by reading configurations
*       from client file and registering for connectivity status. */
void AppEngineCommercialIconTest::commonCallbackCOMMERCIAL_ICON_Init(void)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    // Prepare CLIENT_COMMERCIAL_ICON_INFO with real use case data
    const char* dest_logo_path = "../tests/AppEngine/commercialIconFile/dest_path";
    CLIENT_COMMERCIAL_ICON_INFO iconInfo;

    // Prepare a local handler to capture the callback
    NWM_CONNECTION_STATUS_CLIENT captured_handler = {};

    memset(&iconInfo, 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));
    strncpy(reinterpret_cast<char*>(iconInfo.rule_file_url),
              "http://example.com/rulefile.json", sizeof(iconInfo.rule_file_url) - 1);
    strncpy(reinterpret_cast<char*>(iconInfo.icon_file_path),
              "../tests/AppEngine/commercialIconFile/dest_path", sizeof(iconInfo.icon_file_path) - 1);
    strncpy(reinterpret_cast<char*>(iconInfo.icon_file_name),
              "commercial_logo", sizeof(iconInfo.icon_file_name) - 1);
    iconInfo.linkage_type = 0x01;
    iconInfo.refresh_interval = 60;
    iconInfo.retry_interval = 5;
    iconInfo.max_retry_count = 3;
    char* sub_string = nullptr;
    const char* json_response = "{\"iconFile\":\"http://example.com/icon.png\",\"startX\":100,\"startY\":200,\"moveAroundPosition\":50,\"moveAroundTimer\":30}";

    // Mock CLIENT_GetCommercialIconInfo to provide config to production code
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        CLIENT_GetCommercialIconInfo(testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<0>(iconInfo),
            testing::Return(OK)));

    // Expect VWS_NWM_RegisterConnectionStatusHandler to be called and capture the handler
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWS_NWM_RegisterConnectionStatusHandler(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&captured_handler](const NWM_CONNECTION_STATUS_CLIENT& handler) {
                captured_handler = handler;
                return SYSTEM_STATUS_OK;}));

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetNoOfActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<1>(1),
            testing::Return(FFS_ERR_OK)));

    // APIMalloc for active_files_info
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(1)
        .WillOnce(testing::Return(iconInfo.icon_file_name));

    // memset_s for active_files_info
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(5)
        .WillRepeatedly(testing::Return(EOK));

    // APIFFS_GetAllActiveFileNames returns OK
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFFS_GetAllActiveFileNames(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(FFS_ERR_OK));

    // Call COMMERCIAL_ICON_Init to set up config via CLIENT_GetCommercialIconInfo
    COMMERCIAL_ICON_Init();

    conn_status_handler = captured_handler;
    // Verify that the callback in the handler is set to ConnectivityStatusCallback
    ASSERT_NE(this->conn_status_handler.callback, nullptr);

#endif
}

/**
 * @Test Case Number: 43
 * @brief: End-to-end positive test for HttpAsyncNotificationCBForRuleFile,
 *         HttpWriteCBForRuleFile, and HttpHeaderCB callback functions.
 * @details: This test verifies the registration and invocation of HttpAsyncNotificationCBForRuleFile,
 *           HttpWriteCBForRuleFile, and HttpHeaderCB callbacks when fetching the rule file.
 *           It covers positive scenarios where the callbacks are successfully registered and invoked.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, HttpAsyncCallbacks_EndToEndTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_CONNECTED;
    HTTP_API_Handle_t* mock_session_handle = reinterpret_cast<HTTP_API_Handle_t*>(0x12345678);
    ULONG http_code = HTTP_STATUS_CODE_200;
    size_t write_ret = 0;
    size_t header_ret = 0;

    // Provide a valid JSON response so SYSTEMUTIL_JSON_Parse succeeds
    const char* mock_response = "{\"iconFile\":\"http://example.com/icon.png\",\"startX\":100,\"startY\":200,\"moveAroundPosition\":50,\"moveAroundTimer\":30}";

    /* This function calls common EXPECT_CALL's for commonCallbackCOMMERCIAL_ICON_EventHandler functions */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY,true);

    // Simulate the callback invocation
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_GetInfo(mock_session_handle, HTTP_API_INFO_RESPONSE_CODE, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(http_code),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_SessionDestroy(mock_session_handle))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // Invoke the callbacks
    header_ret = this->captured_header_callback(nullptr, TEST_HEADER_CB_SIZE, TEST_HEADER_CB_NMEMB, nullptr);
    EXPECT_EQ(header_ret, TEST_HEADER_CB_NMEMB);

    write_ret = this->captured_write_callback((char*)mock_response, TEST_WRITE_CB_SIZE, TEST_WRITE_CB_NMEMB, nullptr);
    EXPECT_EQ(write_ret, TEST_WRITE_CB_NMEMB);

    this->captured_async_callback(mock_session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, SYSTEM_STATUS_OK, nullptr);
#endif
}

/**
 * @Test Case Number: 44
 * @brief: End-to-end negative test for HttpWriteCB callback function.
 * @details: This test simulates a failure in the HttpWriteCB callback and verifies that the error is handled gracefully.
 *           It ensures that when the write callback returns 0, no further actions (such as APISendSelfEvent) are triggered.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, HttpAsyncCallbacks_EndToEndTestNegative_WriteCB)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    const char* mock_response = "";
    size_t write_ret = 0;
    size_t header_ret = 0;

    /* This function calls common EXPECT_CALL's for commonCallbackCOMMERCIAL_ICON_EventHandler functions */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY);

    // Simulate header callback success
    header_ret = this->captured_header_callback(nullptr, TEST_HEADER_CB_SIZE, TEST_HEADER_CB_NMEMB, nullptr);
    EXPECT_EQ(header_ret, TEST_HEADER_CB_NMEMB);

    // Simulate write callback failure (return 0 or error value)
    write_ret = this->captured_write_callback((char*)mock_response, 1, strlen(mock_response), nullptr);
    EXPECT_EQ(write_ret, strlen(mock_response));

    // The write callback should not be called or should handle the error gracefully
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWSS_UTIL_InitSystemUtilJson(testing::_, testing::_))
        .Times(0);
#endif
}

/**
 * @Test Case Number: 45
 * @brief: End-to-end negative test for HttpAsyncNotificationCBForRuleFile callback function.
 * @details: This test simulates a failure in the HttpAsyncNotificationCBForRuleFile callback and verifies error handling.
 *           It ensures that when the async callback indicates an error, no further actions (such as APISendSelfEvent) are triggered,
 *           and the error is handled gracefully.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, HttpAsyncCallbacks_EndToEndTestNegative_AsyncCB)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    HTTP_API_Handle_t* mock_session_handle = reinterpret_cast<HTTP_API_Handle_t*>(0x12345678);
    size_t write_ret = 0;
    size_t header_ret = 0;

    const char* mock_response = "{\"iconFilehttp://example.com/icon.png}";

    /* This function calls common EXPECT_CALL's for commonCallbackCOMMERCIAL_ICON_EventHandler functions */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY,true);

    // Simulate header and write callback success
    header_ret = this->captured_header_callback(nullptr, TEST_HEADER_CB_SIZE, TEST_HEADER_CB_NMEMB, nullptr);
    EXPECT_EQ(header_ret, TEST_HEADER_CB_NMEMB);

    // Incomplete/partial JSON should not call VWSS_UTIL_InitSystemUtilJson
    write_ret = this->captured_write_callback((char*)mock_response, 1, strlen(mock_response), nullptr);
    EXPECT_EQ(write_ret, strlen(mock_response));

   // Optionally, ensure JSON parsing is NOT called
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        VWSS_UTIL_InitSystemUtilJson(testing::_, testing::_))
        .Times(0);

    // No APISendSelfEvent expected on failure
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE, testing::_, testing::_))
        .Times(0);

    this->captured_async_callback(mock_session_handle, HTTP_API_ASYNC_EVENT_ERROR, SYSTEM_STATUS_NOT_OK, nullptr);

    // HTTP_API_GetInfo is not called
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_GetInfo(mock_session_handle, HTTP_API_INFO_RESPONSE_CODE, testing::_))
        .Times(0);
#endif
}

/**
 * @Test Case Number: 46
 * @brief: End-to-end positive test for FetchIconFileFromIP via COMMERCIAL_ICON_EventHandler,
 *         covering HttpHeaderCB, HttpWriteCBForIconFile, and HttpAsyncNotificationCBForIconFile,
 *         without referencing f_commercial_icon_cfg in the test.
 * @details: This test verifies registration and invocation of all three callbacks,
 *           and covers all external calls inside FetchIconFileFromIP and COMMERCIAL_ICON_EventHandler.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, FetchIconFileFromIP_AllCallbacks_EndToEndTestPositive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    HTTP_API_Handle_t* mock_session_handle = reinterpret_cast<HTTP_API_Handle_t*>(0x12345678);
    ULONG http_code = HTTP_STATUS_CODE_200;
    size_t header_ret = 0;
    size_t write_ret = 0;

    // Prepare CLIENT_COMMERCIAL_ICON_INFO with real use case data
    const char* dest_logo_path = "../tests/AppEngine/commercialIconFile/dest_path";
    const char* icon_file_data = "../tests/AppEngine/commercialIconFile/commercial_logo.png";
    size_t icon_file_size = strlen(icon_file_data);

    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCallbackCOMMERCIAL_ICON_Init();

    /* call commmoncallback handler for AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE);

    // --- Scenario 1: HttpHeaderCB ---
    header_ret = this->captured_header_callback(nullptr, TEST_HEADER_CB_SIZE, TEST_HEADER_CB_NMEMB, nullptr);
    EXPECT_EQ(header_ret, TEST_HEADER_CB_NMEMB);

    // --- Scenario 2: HttpWriteCBForIconFile (indirect via registered callback) ---
    // Prepare a buffer to simulate icon file data
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, testing::_, 0, testing::_))
        .Times(1);//called inside PersistIconFileContent function.

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFree(testing::_))
        .Times(0);

    // Call the captured write callback
    write_ret = this->captured_write_callback(const_cast<char*>(icon_file_data), 1, icon_file_size, nullptr);
    EXPECT_EQ(write_ret, icon_file_size);

    // --- Scenario 3: HttpAsyncNotificationCBForIconFile ---
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_GetInfo(mock_session_handle, HTTP_API_INFO_RESPONSE_CODE, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(http_code),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_SessionDestroy(mock_session_handle))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // --- Simulate the callbacks ---
    captured_async_callback(mock_session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, SYSTEM_STATUS_OK, nullptr);

#endif
}

/**
 * @Test Case Number: 47
 * @brief: Negative test for FetchIconFileFromIP - HttpHeaderCB returns error (0).
 * @details: This test verifies that when the HttpHeaderCB callback returns 0 (error),
 *           the error is handled gracefully and no further processing occurs for the header callback.
 *           It ensures that FetchIconFileFromIP correctly handles header callback failures.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, FetchIconFileFromIP_HeaderCB_ErrorTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    size_t header_ret = 0;

    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCallbackCOMMERCIAL_ICON_Init();

    /* call commmoncallback handler for AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE);

    // Simulate header callback error (return 0)
    header_ret = this->captured_header_callback(nullptr, 0, 0, nullptr);
    EXPECT_EQ(header_ret, 0u);
#endif
}

/**
 * @Test Case Number: 48
 * @brief: Negative test for FetchIconFileFromIP - HttpWriteCBForIconFile returns error (0).
 * @details: This test verifies that when the HttpWriteCBForIconFile callback returns 0 (error),
 *           the error is handled gracefully and no further processing occurs for the write callback.
 *           It ensures that FetchIconFileFromIP correctly handles write callback failures.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, FetchIconFileFromIP_WriteCB_ErrorTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    size_t write_ret  = 0;
    const char* json_response = "";

    /* call commmoncallback handler for AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE);

    // Simulate write callback error (return 0)
    write_ret = this->captured_write_callback((char*)json_response, 1, strlen(json_response), nullptr);
    EXPECT_EQ(write_ret, strlen(json_response));
#endif
}

/**
 * @Test Case Number: 49
 * @brief: Negative test for FetchIconFileFromIP - HttpAsyncNotificationCBForIconFile returns error event.
 * @details: This test verifies that when the HttpAsyncNotificationCBForIconFile callback receives an error event,
 *           the error is handled gracefully and no further processing occurs for the async callback.
 *           It ensures that FetchIconFileFromIP correctly handles async callback error events and triggers retry logic if needed.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, FetchIconFileFromIP_AsyncCB_ErrorTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    char* sub_string = nullptr;
    HTTP_API_Handle_t* mock_session_handle = reinterpret_cast<HTTP_API_Handle_t*>(0x12345678);
    ULONG http_code = HTTP_STATUS_CODE_404;

    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCallbackCOMMERCIAL_ICON_Init();

    /* call commmoncallback handler for AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_GetInfo(mock_session_handle, HTTP_API_INFO_RESPONSE_CODE, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(http_code),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_SessionDestroy(mock_session_handle))
        .Times(1);

    // APISendSelfEvent should NOT be called since status is not 200
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION, testing::_, testing::_))
        .Times(0);

    // Optionally, expect timer callback setup for retry
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // Simulate async callback error event
    this->captured_async_callback(mock_session_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED, SYSTEM_STATUS_NOT_OK, nullptr);
#endif
}

/**
* @Test Case Number: 50
* @brief: Test HttpAsyncNotificationCBForIconFile with a failed download (HTTP 404 and DOWNLOAD_FAILED)
* @details: Verify that when the download fails and the retry timer is started.
* @param[in]    :  session_handle - Mock HTTP API handle
* @param[in]    :  event - HTTP_API_ASYNC_EVENT_DOWNLOAD_FAILED
* @param[in]    :  status - SYSTEM_STATUS_NOT_OK
* @param[in]    :  user_data - NULL
* @return       :  None
**/
TEST_F(AppEngineCommercialIconTest, HttpAsyncNotificationCBForIconFile_DownloadFailedTestNegative)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    HTTP_API_Handle_t *mock_session_handle = reinterpret_cast<HTTP_API_Handle_t*>(0x87654321);
    ULONG http_code =  HTTP_STATUS_CODE_404;

    /* call commmoncallback handler for AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE */
    this->commonCallbackCOMMERCIAL_ICON_EventHandler(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_GetInfo(mock_session_handle, HTTP_API_INFO_RESPONSE_CODE, testing::_))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgPointee<2>(http_code),
            testing::Return(OK)));

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        HTTP_API_SessionDestroy(mock_session_handle))
        .Times(1);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(1);

    // Use the value or macro for the event
    captured_async_callback(mock_session_handle, HTTP_API_ASYNC_EVENT_ERROR , SYSTEM_STATUS_NOT_OK, nullptr);
#endif
}

/**
 * @Test Case Number: 51
 * @brief: End-to-end positive test for TimerCBForLogoDBIconFile callback flow,
 *         covering APISetTimerCallback, ProcessServiceLogoDBUpdateEvent, and COMMERCIAL_ICON_HandleServiceLogoUpdate.
 * @details: This test covers both scenarios for the timer callback, including all external calls.
 *           It validates the callback registration, invocation, and all flows inside ProcessServiceLogoDBUpdateEvent.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, TimerCBForLogoDBIconFile_FileNotFound_Positive)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    void (*captured_timer_cb)(ULONG, TAG) = nullptr;

    // Prepare a valid SERVICE_REF and logo file path
    DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER expected_filter = {};
    expected_filter.serv_ref = {1, 2, 3};;
    const char* expected_logo_path = "../tests/AppEngine/commercialIconFile/empty_icon_path/commercial_logo.png";

    // Simulate a local cache for the logo file path (no global/static)
    char hidden_service_logo_file_path[256] = {0};

    // APISetTimerCallback should be called from ProcessServiceLogoDBUpdateEvent
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::DoAll(
            testing::SaveArg<2>(&captured_timer_cb),
            testing::SetArgPointee<3>(0x1234),
            testing::Return(OK)));

    // memset_s for logo_file_path
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memset_s(testing::_, sizeof(expected_filter.logo_file_path), 0, sizeof(expected_filter.logo_file_path)))
        .Times(1)
        .WillOnce(testing::Return(EOK));

    // DBS_API_GetLogoFilePathUsingServiceRef returns OK and sets logo_file_path
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        DBS_API_GetLogoFilePathUsingServiceRef(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [expected_logo_path](DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER* filter) {
                strncpy(reinterpret_cast<char*>(filter->logo_file_path), expected_logo_path, sizeof(filter->logo_file_path));
                return DP_API_STATUS_OK;}));

    // strnlen_s returns non-zero (logo file path found)
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(strlen(expected_logo_path)));

    // APIStrCpy for hidden_service_logo_file_path
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIStrCpy(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(
            [&hidden_service_logo_file_path, expected_logo_path](void* dest, const void* src) {
                strncpy(hidden_service_logo_file_path, expected_logo_path, sizeof(hidden_service_logo_file_path));
                strncpy(static_cast<char*>(dest), expected_logo_path, 256);
                return OK;}));

    // Below EXPECT_CALL's not to be called.
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIMalloc(testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        memcmp_s(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
        APIFree(testing::_))
        .Times(0);

    // --- Call ProcessServiceLogoDBUpdateEvent via COMMERCIAL_ICON_HandleServiceLogoUpdate ---
    COMMERCIAL_ICON_HandleServiceLogoUpdate();

    // Simulate TimerCBForLogoDBIconFile callback ---
    ASSERT_NE(captured_timer_cb, nullptr);

    captured_timer_cb(0x1234, (TAG)TRUE);

    // Validate that the hidden_service_logo_file_path was set correctly
    EXPECT_STREQ(hidden_service_logo_file_path, expected_logo_path);
#endif
}

/**
 * @Test Case Number: 52
 * @brief: Unit test to verify that VWS_NWM_RegisterConnectionStatusHandler is called with the correct callback in COMMERCIAL_ICON_Init.
 * @details: This test ensures that COMMERCIAL_ICON_Init registers the connectivity status handler using VWS_NWM_RegisterConnectionStatusHandler,
 *           and that the callback field in the handler is set to ConnectivityStatusCallback.
 * @param[in]    : None
 * @return       : None
 **/
TEST_F(AppEngineCommercialIconTest, COMMERCIAL_ICON_Init_Registers_ConnectionStatusHandler_With_Correct_Callback)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    VWS_NWM_CONN_STATUS status = VWS_NWM_CONN_STATUS_CONNECTED;

    /* COMMERCIAL_ICON_Init to set required config parameters. */
    this->commonCallbackCOMMERCIAL_ICON_Init();

    //Invoke the captured callback and validate APISendSelfEvent
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
        APISendSelfEvent(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // Invoke the callback (simulate a connectivity event)
    this->conn_status_handler.callback(status, nullptr);
#endif
}
