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
* appengtmsTest.cpp
* ============================
*
* @Author - Rohan Alli
* @Created date - 2025-04-16
*
* @brief This file contains the Test case implementation for MH_NOTIFICATION_SERVICES/RNC/src/server/evo/appeng_tmc.c file.
it has UNIT test cases for APPENGINE_TMS_Init,.VWSCEventChanged,AppengTMSWifiStatusHandler ,AppengTMSBmailStatusCallback
 and AppengTMSCommercialIconInfoChanged functions
*/

#include "appeng_tmsMock.h"
#include <gtest/gtest.h>
#include <gmock/gmock.h>

#define HTTP_STATUS_CODE_200    (200)
#define HTTP_STATUS_CODE_500    (500)
#define VWS_ID                  (0x01)

#define NOTIFY_MSG_JSON_STR_STATE                       "state"
#define NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO        "COMMERCIAL_ICON_INFO"

#ifdef FEATURE_WIFI_CLIENT_SUPPORT
#define MAX_WIFI_STATUS_STR_LEN (256)
#define TEST_AP_NAME            "TestAP"
#define TEST_MAC_ADDRESS        {0x00, 0x11, 0x22, 0x33, 0x44, 0x55}

struct WifiStatusTestCase {
    ULONG event_type;
    ULONG event_status;
    const char* expected_notification_str;
    UBYTE connection_type;
    UBYTE encryption_type;
    const char* password;
};

#endif

namespace {

class MH_NOTIFICATION_SERVICES_Appeng_TmsMocks
: public ::testing::NiceMock<MH_Notification_Serv_appengtmsMock>
{
public:
    MH_NOTIFICATION_SERVICES_Appeng_TmsMocks(){}
    ~MH_NOTIFICATION_SERVICES_Appeng_TmsMocks(){}
};

class MH_NOTIFICATION_SERVICES_Appeng_TmsTest : public EvoBaseFixture<MH_NOTIFICATION_SERVICES_Appeng_TmsMocks>
{
    public:
     void SetUp() override
     {
         // Mock all the external function calls used inside APPENGINE_TMS_Init method using ON_CALL()
         //to avoid repeating in all test cases.If we want to return different value, that can be overrideden
         // by Expect_call in the test cases.
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPITransportStreamRegisterTMSSignalLockHandler(testing::_))
             .WillByDefault(testing::Return());

         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPITransportStreamRegisterTransientSignalLockHandler(testing::_))
             .WillByDefault(testing::Return());

#ifndef ENABLE_RNC_REF_SCHEMA_SUPPORT
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPITransportStreamRegisterTMSSignalLockExHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIDvbSimRegisterTMSServiceListUpdateHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIDvbSimRegisterTMSServiceLogoUpdateHandler(testing::_))
             .WillByDefault(testing::Return());

         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIDvbSimRegisterTMSScheduleUpdateHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIDvbSimRegisterTMSTOTUpdateHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIDvbSimRegisterTMSTDTUpdateHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), APIOfsRegisterNetworkStatus(testing::_, testing::_))
             .WillByDefault(testing::Return(OK));

#if defined(FEATURE_PRE_INTEGRATED_OTT_APPS)
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIPREINTOTTAPPRegisterTMSProvStatusHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIVideoguardRegisterTMSCAStatusHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPISystemRegisterData2IRDHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIUserMonitoringRegisterCallbackHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIVideoguardRegisterTMSCASystemHandler(testing::_))
             .WillByDefault(testing::Return());
#ifdef FEATURE_HDSUPPORT
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIHdtvRegisterTMSHdcpStatusHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPISystemRegisterItvLoadStartHandler(testing::_))
             .WillByDefault(testing::Return());
#ifdef FEATURE_WIFI_CLIENT_SUPPORT
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIWifiRegisterTMSStatusHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
#if defined(FEATURE_AUTO_STANDBY) && defined(FEATURE_INFINITE_UX_SUPPORT)
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIAutoStandbyRegisterTMSAutoStandbyHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), APIRegisterDownloadSnoozeStatusHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPITransportStreamRegisterTMSSignalQualityExHandler(testing::_))
             .WillByDefault(testing::Return(OK));
#ifdef FEATURE_XTV_TWO_STEP_INIT
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPISystemRegisterTMSStateChangeHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
#ifdef FEATURE_OPEN_APP_SUPPORT
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPISystemRegisterTMSSEHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
#ifdef FEATURE_BMAIL
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIBmailRegisterBmailStatusHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
#ifdef FEATURE_DCSS_REPROGRAMMING
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIDCSSRegisterTMSReProgrammingNotificationHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPINetworkSearchTMSRegisterSearchHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
#ifdef FEATURE_NETWORK_SCAN
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPINetworkSearchTMSRegisterNetworkScanHandler(testing::_))
             .WillByDefault(testing::Return());
#endif
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIVideoGuardRegisterRtnUpdateHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPISystemRegisterTMSBatteryStatusHandler(testing::_))
             .WillByDefault(testing::Return());
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPIDvbSimRegisterTMSBroadcasterNetworkTuneHandler(testing::_))
             .WillByDefault(testing::Return());

         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), VWSC_API_RegisterTMSEventStatusHandler(testing::_))
             .WillByDefault(testing::Return(SYSTEM_STATUS_OK));
         ON_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(), ENGAPISystemRegisterCommercialIconInfoHandler(testing::_))
                      .WillByDefault(testing::Return());

        }
         void TearDown() override {}
    };
}

static void MockTMSListener(void *data, size_t length, uintptr_t user_tag)
{
}

/**************************************************************************************************
* Unit Test functions for appeng_tms.c of MH_NOTIFICATION_SERVICES evolution middleware component.
*  Handles the notifications callbacks to UI used in IVP stack.
**************************************************************************************************/


/**
* @Test Case Number: 1
* @breif : APPENGINE_TMS_Init function validation
*   To test APPENGINE_TMS_Init function for successful initialization
* @param[in]    :  none
* @return       :  OK
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, APPENGINE_TMS_InitTestPositive) {
    // Arrange
    // In this case, we don't need to set any expectations because we're only
    // testing the return value of APPENGINE_TMS_Init.

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPITransportStreamRegisterTMSSignalLockHandler(testing::_))
            .Times(1);

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPITransportStreamRegisterTransientSignalLockHandler(testing::_))
            .Times(1);

#ifdef ALIGN_WITH_OVP
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(::testing::AtLeast(1))
        .WillRepeatedly(Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count); return 0;}));
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(::testing::AtLeast(1))
        .WillRepeatedly(Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0;}));
#endif
#endif

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);
}


/*
* @Test Case Number: 2
* @breif : VWSCEventChanged function validation
*   To test VWSCEventChanged function for VWS_JSON_Context_Init failure
* @param[in]    :  vwsId, url, status, http_code
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, VWSCEventChanged_VWS_JSON_ContextInitFailureTestNegative) {
    // Arrange
    uint32_t vwsId = VWS_ID;
    char url[] = "http://example.com/error";
    char status[] = "Error";
    uint32_t http_code = HTTP_STATUS_CODE_200;
    VWS_JSON_Context_t json_context = {0};
    VWSCEventStatusHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWSC_API_RegisterTMSEventStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return(SYSTEM_STATUS_OK)));
    // Mock VWS_JSON_Context_Init to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_NOT_OK));
        // Mock VWS_JSON_Context_Term to return OK
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_JSON_Context_Term(testing::_))
            .Times(1)
            .WillOnce(testing::Return(VWS_STATUS_OK));

#ifdef  ENABLE_LP64_SUPPORT
            SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
            SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

        // Assert
        ASSERT_EQ(result, SYSTEM_STATUS_OK);

        // Now, call the captured callback and check its behavior
        ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

        captured_callback(vwsId, url, status, http_code);

}
/*
* @Test Case Number: 3
* @breif : VWSCEventChanged function validation
*   To test VWSCEventChanged function for ENGAPIAppBaseGetCurrentUTCTimeAsLong failure
* @param[in]    :  vwsId, url, status, http_code
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, VWSCEventChanged_ENGAPIAppBaseGetCurrentUTCTimeFailureTestNegative) {
    // Arrange
    uint32_t vwsId = VWS_ID;
    char url[] = "http://example.com/error";
    char status[] = "Error";
    uint32_t http_code = HTTP_STATUS_CODE_500;
    VWSCEventStatusHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWSC_API_RegisterTMSEventStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return(SYSTEM_STATUS_OK)));

    // Mock VWS_JSON_Context_Init to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    // Mock VWS_JSON_StartObject to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    // Mock VWS_Format_Int32_Property_To_JSON to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_Int32_Property_To_JSON(testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context,
            const char *key, int32_t value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "id");
            EXPECT_EQ(value,vwsId);
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context,
            const char *key, int32_t value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "httpCode");
            EXPECT_EQ(value,http_code);
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }));

    // Mock VWS_Format_String_Property_To_JSON to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "url");
            EXPECT_STREQ(value,"http://example.com/error");
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "status");
            EXPECT_STREQ(value,"Error");
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }));

    // Mock ENGAPIAppBaseGetCurrentUTCTimeAsLong to return ERROR
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(NOT_OK));

    // Mock VWS_JSON_Context_Term to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

#ifdef  ENABLE_LP64_SUPPORT
        SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
        SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    captured_callback(vwsId, url, status, http_code);

    // Assert (Implicit: EXPECT_CALL verifies that SendTMSEvent was not called)
}

/*
* @Test Case Number: 4
* @breif : VWSCEventChanged function validation
*   To test VWSCEventChanged function for VWS_JSON_Context_Term failure
* @param[in]    :  vwsId, url, status, http_code
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, VWSCEventChanged_VWS_JSON_ContextTermFailureTestNegative) {
    // Arrange
    uint32_t vwsId = VWS_ID;
    char url[] = "http://example.com/error";
    char status[] = "Error";
    uint32_t http_code = HTTP_STATUS_CODE_500;
    VWS_JSON_Context_t json_context = {0};
    VWSCEventStatusHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWSC_API_RegisterTMSEventStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return(SYSTEM_STATUS_OK)));
    // Mock VWS_JSON_Context_Init to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    // Mock VWS_JSON_StartObject to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    // Mock VWS_Format_Int32_Property_To_JSON to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_Int32_Property_To_JSON(testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context,
            const char *key, int32_t value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "id");
            EXPECT_EQ(value,vwsId);
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context,
            const char *key, int32_t value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "httpCode");
            EXPECT_EQ(value,http_code);
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }));

    // Mock VWS_Format_String_Property_To_JSON to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "url");
            EXPECT_STREQ(value,"http://example.com/error");
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "status");
            EXPECT_STREQ(value,"Error");
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "time");
            EXPECT_NE(value,nullptr);
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }));

    // Mock ENGAPIAppBaseGetCurrentUTCTimeAsLong to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // Mock VWSS_formatUtcTime to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWSS_formatUtcTime(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    // Mock VWS_JSON_EndObject to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_EndObject(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(::testing::AtLeast(1))
        .WillOnce(Return(RNC_MSG_STATUS_OK));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode_Free(testing::_))
        .Times(::testing::AtLeast(1));

    // Mock VWS_JSON_Context_Term to return ERROR
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_ERROR));
#ifdef  ENABLE_LP64_SUPPORT
        SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
        SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    captured_callback(vwsId, (char*)url,status , http_code);

}
/*
* @Test Case Number: 5
* @breif : VWSCEventChanged function validation
*   To test VWSCEventChanged function for VWS_JSON_EndObject failure
* @param[in]    :  vwsId, url, status, http_code
* @return       :  none
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, VWSCEventChanged_VWS_JSON_EndObjectFailureTestNegative) {
    // Arrange
    uint32_t vwsId = VWS_ID;
    char url[] = "http://example.com/error";
    char status[] = "Error";
    uint32_t http_code = HTTP_STATUS_CODE_200;
    VWS_JSON_Context_t json_context = {0};
    VWSCEventStatusHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWSC_API_RegisterTMSEventStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return(SYSTEM_STATUS_OK)));
    // Mock VWS_JSON_Context_Init to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Return(SYSTEM_STATUS_OK));

    // Mock VWS_JSON_StartObject to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    // Mock VWS_Format_Int32_Property_To_JSON to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_Int32_Property_To_JSON(testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context,
            const char *key, int32_t value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "id");
            EXPECT_EQ(value,vwsId);
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context,
            const char *key, int32_t value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "httpCode");
            EXPECT_EQ(value,http_code);
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }));

    // Mock VWS_Format_String_Property_To_JSON to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "url");
            EXPECT_STREQ(value,"http://example.com/error");
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "status");
            EXPECT_STREQ(value,"Error");
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "time");
            EXPECT_NE(value,nullptr);
            // Add more specific checks if needed, e.g., key or value content
            return VWS_STATUS_OK;
        }));

    // Mock ENGAPIAppBaseGetCurrentUTCTimeAsLong to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIAppBaseGetCurrentUTCTimeAsLong(testing::_))
        .Times(1)
        .WillOnce(testing::Return(OK));

    // Mock VWSS_formatUtcTime to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWSS_formatUtcTime(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    // Mock VWS_JSON_EndObject to return ERROR
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_EndObject(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_ERROR));

    // Mock VWS_JSON_Context_Term to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));
#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    captured_callback(vwsId, url, status, http_code);

}


#ifdef FEATURE_WIFI_CLIENT_SUPPORT

class AppengTMSWifiStatusHandlerTestSuite : public MH_NOTIFICATION_SERVICES_Appeng_TmsTest,
                                            public ::testing::WithParamInterface<WifiStatusTestCase>
{
    public:
        void SetUp() override {}
        void TearDown() override {}
};


INSTANTIATE_TEST_SUITE_P(
    AppengTMSWifiStatusHandlerTestCases,
    AppengTMSWifiStatusHandlerTestSuite,
    ::testing::Values(
        WifiStatusTestCase{WIFI_EV_SCAN, WIFI_EVENT_DESC_DEV_SCAN_COMPLETED,
            "scanCompleted", WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_NONE,
            WIFI_ENCRYPTION_NONE_STR},
        WifiStatusTestCase{WIFI_EV_SCAN, WIFI_EVENT_DESC_DEV_SCAN_TIMEOUT,
            "scanTimeout", WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_NONE,
            WIFI_ENCRYPTION_NONE_STR},
        WifiStatusTestCase{WIFI_EV_CONNECTION, WIFI_EVENT_DESC_AP_CONNECT_ESTABLISHED,
            "connectionEstablished", WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_WPA,
            "testpassword"},
        WifiStatusTestCase{WIFI_EV_CONNECTION, WIFI_EVENT_DESC_AP_CONNECT_DROPPED,
            "connectionDropped", WIFI_CONNECTION_TYPE_NETWORK, WIFI_ENCRYPTION_WEP64,
            "12345"},
        WifiStatusTestCase{WIFI_EV_CONNECTION, WIFI_EVENT_DESC_AP_CONNECT_TIMEOUT,
            "connectionTimeout", WIFI_CONNECTION_TYPE_WPS_PIN_BASED, WIFI_ENCRYPTION_WEP128,
            "1234567890123"},
        WifiStatusTestCase{WIFI_EV_WPS_REGISTRATION, WIFI_EVENT_DESC_WPS_REGISTRATION_SUCCESS,
            "wpsRegistrationSuccess", WIFI_CONNECTION_TYPE_WPS_PUSH_BUTTON, WIFI_ENCRYPTION_WPA2,
            "12345678901234567890123456789012"},
        WifiStatusTestCase{WIFI_EV_WPS_REGISTRATION, WIFI_EVENT_DESC_WPS_REGISTRATION_FAILED,
            "wpsRegistrationFailed", WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_NONE,
            WIFI_ENCRYPTION_NONE_STR},
        WifiStatusTestCase{WIFI_EV_WPS_REGISTRATION, WIFI_EVENT_DESC_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,
        "wpsMultiplePbcSessionDetected", WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_NONE,
            WIFI_ENCRYPTION_NONE_STR},
        WifiStatusTestCase{WIFI_EV_WPS_REGISTRATION, WIFI_EVENT_DESC_WPS_INVALID_PIN,
            "wpsInvalidPin", WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_NONE,
             WIFI_ENCRYPTION_NONE_STR},
        WifiStatusTestCase{WIFI_EV_WPS_REGISTRATION, WIFI_EVENT_DESC_WPS_REGISTRATION_TIMEOUT,
            "wpsRegistrationTimeout", WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_NONE,
            WIFI_ENCRYPTION_NONE_STR},
        WifiStatusTestCase{WIFI_EV_INVALID, 0,
            nullptr, WIFI_CONNECTION_TYPE_MANUAL, WIFI_ENCRYPTION_NONE,
            nullptr}
    ));

/**
* @Test Case Number: 6 to 16
* @breif : AppengTMSWifiStatusHandler function validation
*   To test AppengTMSWifiStatusHandler function for different wifi events and status
* @param[in]    :  event_type, event_status, connection_type, encryption_type, password
* @return       :  none
**/

TEST_P(AppengTMSWifiStatusHandlerTestSuite, AppengTMSWifiStatusHandlerTestPositive)
{
    // Arrange
    WifiStatusTestCase testCase = GetParam();
    NotifyWifiStatusCallBack captured_wifi_callback;
    ENG_WIFI_CONNECTION_INFO wifi_ap = {0};
    UBYTE mac_address[] = TEST_MAC_ADDRESS;
    UBYTE access_point_name[] = TEST_AP_NAME;
    UBYTE password[MAX_WIFI_STATUS_STR_LEN] = {0};
    UBYTE hex_password[MAX_WIFI_STATUS_STR_LEN] = {0};

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIWifiRegisterTMSStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_wifi_callback), Return()));

    wifi_ap.connection_type = testCase.connection_type;
    memcpy(wifi_ap.connection_info.wifi_ap.mac_address, mac_address, sizeof(mac_address));
    memcpy(wifi_ap.connection_info.wifi_ap.access_point_name, access_point_name,
        sizeof(access_point_name));

    wifi_ap.connection_info.encryption_info.encryption_type = testCase.encryption_type;
    wifi_ap.connection_info.encryption_info.encryption.wifi_wpa.is_ascii = TRUE;

    if (wifi_ap.connection_info.encryption_info.encryption_type ==WIFI_ENCRYPTION_WPA ||
        wifi_ap.connection_info.encryption_info.encryption_type == WIFI_ENCRYPTION_WPA2)
    {
        memcpy(wifi_ap.connection_info.encryption_info.encryption.wifi_wpa.wpa_select.pass_phrase.pass_phrase,
            testCase.password, strlen(testCase.password));
    }
    if (wifi_ap.connection_info.encryption_info.encryption_type ==WIFI_ENCRYPTION_WEP64)
    {
        memcpy(wifi_ap.connection_info.encryption_info.encryption.wifi_wep64.key,
            testCase.password, strlen(testCase.password));
    }

    if (wifi_ap.connection_info.encryption_info.encryption_type ==WIFI_ENCRYPTION_WEP128)
    {
        memcpy(wifi_ap.connection_info.encryption_info.encryption.wifi_wep128.key,
            testCase.password, strlen(testCase.password));
    }
    // Below expect_calls are added for AppengTMSWifiStatusHandler function call
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    if(testCase.event_type != WIFI_EV_INVALID && testCase.expected_notification_str != nullptr)
    {
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            strcpy_s(testing::_, testing::_, testing::_))
            .Times(::testing::AtLeast(1))
            .WillRepeatedly(Invoke([](char *dest, rsize_t destsz, const char *src) {
                strcpy(dest, src);
                return 0;
            }));

        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_JSON_AddItem(testing::_, testing::_))
            .Times(testing::AnyNumber())
            .WillRepeatedly(testing::Invoke([](VWS_JSON_Context_t *context, const char *key) {
                // Parameter validation
                EXPECT_NE(context, nullptr);
                EXPECT_NE(key, nullptr);
                return VWS_STATUS_OK;
            }));

        ::testing::InSequence seq;

        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(WIFI_NOTIFICATION_TYPE_STR),
                testing::_))
            .Times(1)
            .WillOnce(testing::Return(VWS_STATUS_OK));

        if (testCase.event_type == WIFI_EV_CONNECTION)
        {
            EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                VWS_JSON_StartObject(testing::NotNull()))
                .Times(1)
                .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
                    // Parameter validation
                    EXPECT_NE(context, nullptr);
                    return VWS_STATUS_OK;
                }));
            EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(JSON_REF_DEVICE_WIFI_AP_ID),
                    testing::_))
                .Times(1)
                .WillOnce(testing::Return(VWS_STATUS_OK));

            EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(JSON_REF_DEVICE_WIFI_SSID),
                    testing::_))
                .Times(1)
                .WillOnce(testing::Return(VWS_STATUS_OK));

            EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(JSON_REF_DEVICE_WIFI_CONNECTION_TYPE),
                    testing::_))
                .Times(1)
                .WillOnce(testing::Return(VWS_STATUS_OK));

            EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(JSON_REF_DEVICE_WIFI_PIN),
                    testing::_))
                .Times(1)
                .WillOnce(testing::Return(VWS_STATUS_OK));
        }

        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_JSON_EndObject(testing::NotNull()))
            .Times(testing::AnyNumber())
            .WillRepeatedly(testing::Invoke([](VWS_JSON_Context_t *context) {
                // Parameter validation
                EXPECT_NE(context, nullptr);
                return VWS_STATUS_OK;
            }));

        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
            .Times(::testing::AtLeast(1))
            .WillOnce(testing::Invoke([](RNC_ASN1_ENC_PLUGIN *rnc_asn1_enc_plugin, uint16_t functionID,
                unsigned long messageID, uint8_t *msg, uint32_t msg_size)
            {
                // Parameter validation
                EXPECT_EQ(functionID, TMS_MSG_TARGET_ID_WIFI_STATUS);
                EXPECT_EQ(messageID, 0);
                return RNC_MSG_STATUS_OK;
            }));

        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            RNC_ASN1_PLUGIN_Encode_Free(testing::_))
            .Times(1);

    }

    // Mock VWS_JSON_Context_Term to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));


#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_wifi_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_wifi_callback(0, testCase.event_type, testCase.event_status, wifi_ap);
}


/**
 * @Test Case Number: 17
 * @brief : AppengTMSWifiStatusHandler function validation
 *   To test AppengTMSWifiStatusHandler function for invalid event_type
 * @param[in]    : event_type, event_status, connection_type, encryption_type, password
 * @return       : none
 **/
TEST_F(AppengTMSWifiStatusHandlerTestSuite, AppengTMSWifiStatusHandlerInvalidEventTypeTestNegative)
{
    // Arrange
    NotifyWifiStatusCallBack captured_wifi_callback;
    ENG_WIFI_CONNECTION_INFO wifi_ap = {0};
    UBYTE mac_address[] = TEST_MAC_ADDRESS;
    UBYTE access_point_name[] = TEST_AP_NAME;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIWifiRegisterTMSStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_wifi_callback), Return()));

    wifi_ap.connection_type = WIFI_CONNECTION_TYPE_MANUAL;
    memcpy(wifi_ap.connection_info.wifi_ap.mac_address, mac_address, sizeof(mac_address));
    memcpy(wifi_ap.connection_info.wifi_ap.access_point_name, access_point_name, sizeof(access_point_name));
    wifi_ap.connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_NONE;


    // Below expect_calls are added for AppengTMSWifiStatusHandler function call
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    // Below methods are not expected to call.
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_AddItem(testing::_, testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::_,
            testing::_))
        .Times(0);
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_EndObject(testing::NotNull()))
        .Times(0);
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(0);

    // Mock VWS_JSON_Context_Term to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));


#ifdef ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);
    ASSERT_NE(captured_wifi_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_wifi_callback(0, WIFI_EV_INVALID, 0, wifi_ap);
}

/**
 * @Test Case Number: 18
 * @brief : AppengTMSWifiStatusHandler function validation
 *   To test AppengTMSWifiStatusHandler function for invalid encryption_type
 * @param[in]    : event_type, event_status, connection_type, encryption_type, password
 * @return       : none
 **/
TEST_F(AppengTMSWifiStatusHandlerTestSuite, AppengTMSWifiStatusHandlerInvalidEncryptionTypeTestNegative)
{
    // Arrange
    NotifyWifiStatusCallBack captured_wifi_callback;
    ENG_WIFI_CONNECTION_INFO wifi_ap = {0};
    UBYTE mac_address[] = TEST_MAC_ADDRESS;
    UBYTE access_point_name[] = TEST_AP_NAME;
    WifiStatusTestCase testcase;
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIWifiRegisterTMSStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_wifi_callback), Return()));
    testcase.event_status = 0;
    testcase.event_type = WIFI_EV_INVALID;
    wifi_ap.connection_type = WIFI_CONNECTION_TYPE_MANUAL;
    memcpy(wifi_ap.connection_info.wifi_ap.mac_address, mac_address, sizeof(mac_address));
    memcpy(wifi_ap.connection_info.wifi_ap.access_point_name, access_point_name, sizeof(access_point_name));
    wifi_ap.connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_UNDEF;

    // Below expect_calls are added for AppengTMSWifiStatusHandler function call
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    // Below methods are not expected to call if event_type and event_status are not
    // matching the wifi_status_handle global structure paramters.
    if (testcase.event_type != WIFI_EV_INVALID && testcase.event_status != 0)
    {
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_JSON_AddItem(testing::_, testing::_))
            .Times(0);
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_Format_String_Property_To_JSON(testing::_, testing::_,
                testing::_))
            .Times(0);
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_JSON_EndObject(testing::NotNull()))
            .Times(0);
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
            .Times(0);
    }
    // Mock VWS_JSON_Context_Term to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));


#ifdef ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);
    ASSERT_NE(captured_wifi_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_wifi_callback(testcase.event_type, WIFI_EV_CONNECTION, testcase.event_status, wifi_ap);
}

/**
 * @Test Case Number: 19
 * @brief : AppengTMSWifiStatusHandler function validation
 *   To test AppengTMSWifiStatusHandler function for invalid connection_type
 * @param[in]    : event_type, event_status, connection_type, encryption_type, password
 * @return       : none
 **/
TEST_F(AppengTMSWifiStatusHandlerTestSuite, AppengTMSWifiStatusHandlerInvalidConnectionTypeTestNegative)
{
    // Arrange
    NotifyWifiStatusCallBack captured_wifi_callback;
    ENG_WIFI_CONNECTION_INFO wifi_ap = {0};
    UBYTE mac_address[] = TEST_MAC_ADDRESS;
    UBYTE access_point_name[] = TEST_AP_NAME;
    WifiStatusTestCase testcase;
    testcase.event_status = 0;
    testcase.event_type = WIFI_EV_INVALID;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIWifiRegisterTMSStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_wifi_callback), Return()));

    wifi_ap.connection_type = static_cast<UBYTE>(-1); // Invalid connection type
    memcpy(wifi_ap.connection_info.wifi_ap.mac_address, mac_address, sizeof(mac_address));
    memcpy(wifi_ap.connection_info.wifi_ap.access_point_name, access_point_name, sizeof(access_point_name));
    wifi_ap.connection_info.encryption_info.encryption_type = WIFI_ENCRYPTION_NONE;

    // Below expect_calls are added for AppengTMSWifiStatusHandler function call
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    // Below methods are not expected to call if event_type and event_status are not
    // matching the wifi_status_handle global structure paramters.
    if (testcase.event_type != WIFI_EV_INVALID && testcase.event_status != 0)
    {
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_JSON_AddItem(testing::_, testing::_))
            .Times(0);
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_Format_String_Property_To_JSON(testing::_, testing::_,
                testing::_))
            .Times(0);
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            VWS_JSON_EndObject(testing::NotNull()))
            .Times(0);
        EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
            RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
            .Times(0);
    }

    // Mock VWS_JSON_Context_Term to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));


#ifdef ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */

    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);
    ASSERT_NE(captured_wifi_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_wifi_callback(testcase.event_type, WIFI_EV_CONNECTION, testcase.event_status, wifi_ap);
}

#endif // FEATURE_WIFI_CLIENT_SUPPORT


#ifdef FEATURE_BMAIL

struct BmailStatusTestCase {
       UBYTE bmail_status;
       USHORT num_unread_bmails;
       USHORT num_unread_urgent_bmails;
       USHORT total_num_bmails;
   };
class AppengTMSBmailStatusCallbackTestSuite : public MH_NOTIFICATION_SERVICES_Appeng_TmsTest,
                                            public ::testing::WithParamInterface<BmailStatusTestCase>
{
    public:
        void SetUp() override {}
        void TearDown() override {}
};

/**
* @Test Case Number: 20 to 24
* @breif : AppengTMSBmailStatusCallback function validation
*   To test AppengTMSBmailStatusCallback function for different bmail status and fill json response
* @param[in]    :  bmail_status, num_unread_bmails, num_unread_urgent_bmails, total_num_bmails
* @return       :  none
**/
INSTANTIATE_TEST_SUITE_P(
    AppengTMSBmailStatusCallbackTestCases,
    AppengTMSBmailStatusCallbackTestSuite,
    ::testing::Values(
        BmailStatusTestCase{BMAIL_STATUS_NEW, 1, 0, 10},
        BmailStatusTestCase{BMAIL_STATUS_DELETE, 0, 0, 9},
        BmailStatusTestCase{BMAIL_STATUS_READ, 0, 0, 10},
        BmailStatusTestCase{BMAIL_STATUS_CHANGED, 1, 1, 10},
        BmailStatusTestCase{BMAIL_STATUS_NO_CHANGE, 1, 0, 10}
    ));

TEST_P(AppengTMSBmailStatusCallbackTestSuite, AppengTMSBmailStatusCallbackTestPositive) {
    // Arrange
    BmailStatusHandler captured_bmail_callback;

    BmailStatusTestCase testCase = GetParam();
    BMAIL_STATUS_IMPL bmail_statistics = {0};
    bmail_statistics.Num_Unread_Bmails = testCase.num_unread_bmails;
    bmail_statistics.Num_Unread_Urgent_Bmails= testCase.num_unread_urgent_bmails;
    bmail_statistics.Total_Num_Bmails= testCase.total_num_bmails;
    // Expect call to ENGAPIBmailRegisterBmailStatusHandler within APPENGINE_TMS_Init
    // and capture the callback function pointer.
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIBmailRegisterBmailStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_bmail_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIBmailGetCurrentBmailStatus(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(bmail_statistics), Return(OK)));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq("bmailStatus"), testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "bmailStatus");
            return VWS_STATUS_OK;
        }));

    // Combined VWS_Format_Uint32_Property_To_JSON expectation
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_Uint32_Property_To_JSON(testing::_, testing::_, testing::_))
        .Times(3)
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context, const char *key,
            uint32_t value) {
            EXPECT_STREQ(key,"bmailNumUnread");
            EXPECT_EQ(value, testCase.num_unread_bmails);
        return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context, const char *key,
            uint32_t value) {
            EXPECT_STREQ(key,"bmailNumUnreadUrgent");
            EXPECT_EQ(value, testCase.num_unread_urgent_bmails);
        return VWS_STATUS_OK;
        }))
        .WillOnce(testing::Invoke([&](VWS_JSON_Context_t *context, const char *key,
            uint32_t value) {
            EXPECT_STREQ(key,"bmailNumTotal");
            EXPECT_EQ(value, testCase.total_num_bmails);
        return VWS_STATUS_OK;
       }));
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_EndObject(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(::testing::AtLeast(1))
        .WillOnce(testing::Invoke([](RNC_ASN1_ENC_PLUGIN *rnc_asn1_enc_plugin, uint16_t functionID,
            unsigned long messageID, uint8_t *msg, uint32_t msg_size)
        {
            // Parameter validation
            EXPECT_EQ(functionID, TMS_MSG_TARGET_ID_BMAIL_STATUS);
            EXPECT_EQ(messageID, 0);
            return RNC_MSG_STATUS_OK;
        }));


    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode_Free(testing::_))
        .Times(1);

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_bmail_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_bmail_callback(testCase.bmail_status);

}


/**
 * @Test Case Number: 25
 * @breif : AppengTMSBmailStatusCallback function validation
 *   To test AppengTMSBmailStatusCallback function for ENGAPIBmailGetCurrentBmailStatus failure
 * @param[in]    :  bmail_status, num_unread_bmails, num_unread_urgent_bmails, total_num_bmails
 * @return       :  none
 **/
TEST_F(AppengTMSBmailStatusCallbackTestSuite, AppengTMSBmailStatusCallback_ENGAPIBmailGetCurrentBmailStatusTestNegative)
{
    // Arrange
    BmailStatusHandler captured_bmail_callback;
    BmailStatusTestCase testCase = {BMAIL_STATUS_NEW, 1, 0, 10};

    // Expect call to ENGAPIBmailRegisterBmailStatusHandler within APPENGINE_TMS_Init
    // and capture the callback function pointer.
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                ENGAPIBmailRegisterBmailStatusHandler(testing::_))
            .Times(1)
            .WillOnce(DoAll(SaveArg<0>(&captured_bmail_callback), Return()));

    // Mock ENGAPIBmailGetCurrentBmailStatus to return ERROR
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                ENGAPIBmailGetCurrentBmailStatus(testing::_))
            .Times(1)
            .WillOnce(Return(NOT_OK));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_bmail_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_bmail_callback(testCase.bmail_status);

}

/**
 * @Test Case Number: 26
 * @breif : AppengTMSBmailStatusCallback function validation
 *   To test AppengTMSBmailStatusCallback function for VWS_JSON_Context_Init failure
 * @param[in]    :  bmail_status, num_unread_bmails, num_unread_urgent_bmails, total_num_bmails
 * @return       :  none
 **/
TEST_F(AppengTMSBmailStatusCallbackTestSuite, AppengTMSBmailStatusCallback_VWS_JSON_ContextInitFailureTestNegative) {
    // Arrange
    BmailStatusHandler captured_bmail_callback;
    BmailStatusTestCase testCase = {BMAIL_STATUS_NEW, 1, 0, 10};
    BMAIL_STATUS_IMPL bmail_statistics = {0};
    bmail_statistics.Num_Unread_Bmails = testCase.num_unread_bmails;
    bmail_statistics.Num_Unread_Urgent_Bmails = testCase.num_unread_urgent_bmails;
    bmail_statistics.Total_Num_Bmails = testCase.total_num_bmails;

    // Expect call to ENGAPIBmailRegisterBmailStatusHandler within APPENGINE_TMS_Init
    // and capture the callback function pointer.
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
         ENGAPIBmailRegisterBmailStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_bmail_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPIBmailGetCurrentBmailStatus(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(bmail_statistics), Return(OK)));

    // Mock VWS_JSON_Context_Init to return ERROR
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_ERROR;
        }));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_bmail_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_bmail_callback(testCase.bmail_status);

}

/**
 * @Test Case Number: 27
 * @breif : AppengTMSBmailStatusCallback function validation
 *   To test AppengTMSBmailStatusCallback function for VWS_JSON_StartObject failure
 * @param[in]    :  bmail_status, num_unread_bmails, num_unread_urgent_bmails, total_num_bmails
 * @return       :  none
 **/
TEST_F(AppengTMSBmailStatusCallbackTestSuite, AppengTMSBmailStatusCallback_VWS_JSON_StartObjectFailureTestNegative) {
    // Arrange
    BmailStatusHandler captured_bmail_callback;
    BmailStatusTestCase testCase = {BMAIL_STATUS_NEW, 1, 0, 10};
    BMAIL_STATUS_IMPL bmail_statistics = {0};
    bmail_statistics.Num_Unread_Bmails = testCase.num_unread_bmails;
    bmail_statistics.Num_Unread_Urgent_Bmails = testCase.num_unread_urgent_bmails;
    bmail_statistics.Total_Num_Bmails = testCase.total_num_bmails;

    // Expect call to ENGAPIBmailRegisterBmailStatusHandler within APPENGINE_TMS_Init
    // and capture the callback function pointer.
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                ENGAPIBmailRegisterBmailStatusHandler(testing::_))
            .Times(1)
            .WillOnce(DoAll(SaveArg<0>(&captured_bmail_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                ENGAPIBmailGetCurrentBmailStatus(testing::_))
            .Times(1)
            .WillOnce(DoAll(SetArgPointee<0>(bmail_statistics), Return(OK)));

    // Mock VWS_JSON_Context_Init to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    // Mock VWS_JSON_StartObject to return ERROR
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_ERROR;
        }));


#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_bmail_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_bmail_callback(testCase.bmail_status);

}

/**
 * @Test Case Number: 28
 * @breif : AppengTMSBmailStatusCallback function validation
 *   To test AppengTMSBmailStatusCallback function for VWS_Format_String_Property_To_JSON failure
 * @param[in]    :  bmail_status, num_unread_bmails, num_unread_urgent_bmails, total_num_bmails
 * @return       :  none
 **/
TEST_F(AppengTMSBmailStatusCallbackTestSuite, AppengTMSBmailStatusCallback_VWS_FormatStringPropertyTo_JSONTestNegative)
{
    // Arrange
    BmailStatusHandler captured_bmail_callback;
    BmailStatusTestCase testCase = {BMAIL_STATUS_NEW, 1, 0, 10};
    BMAIL_STATUS_IMPL bmail_statistics = {0};
    bmail_statistics.Num_Unread_Bmails = testCase.num_unread_bmails;
    bmail_statistics.Num_Unread_Urgent_Bmails = testCase.num_unread_urgent_bmails;
    bmail_statistics.Total_Num_Bmails = testCase.total_num_bmails;

    // Expect call to ENGAPIBmailRegisterBmailStatusHandler within APPENGINE_TMS_Init
    // and capture the callback function pointer.
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                ENGAPIBmailRegisterBmailStatusHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_bmail_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
                ENGAPIBmailGetCurrentBmailStatus(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(bmail_statistics), Return(OK)));

    // Mock VWS_JSON_Context_Init to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    // Mock VWS_JSON_StartObject to return OK
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    // Mock VWS_Format_String_Property_To_JSON to return ERROR
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq("bmailStatus"), testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context,
            const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, "bmailStatus");
            return VWS_STATUS_ERROR;
        }));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_bmail_callback, nullptr); // Ensure the callback was captured

    // Act
    captured_bmail_callback(testCase.bmail_status);

}

#endif // FEATURE_BMAIL

/**
* @Test Case Number: 29
* @breif : AppengTMSCommercialIconInfoChanged function validation
*   To test AppengTMSCommercialIconInfoChanged function for successful callback
* @param[in]    :  none
* @return       :  OK
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, AppengTMSCommercialIconInfoChangedTestPositive)
{
    // Arrange
    CommercialIconInfoHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPISystemRegisterCommercialIconInfoHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(NOTIFY_MSG_JSON_STR_STATE),
        testing::StrEq(NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO)))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context, const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, NOTIFY_MSG_JSON_STR_STATE);
            EXPECT_STREQ(value, NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_EndObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(::testing::AtLeast(1))
        .WillOnce(testing::Invoke([](RNC_ASN1_ENC_PLUGIN *rnc_asn1_enc_plugin, uint16_t functionID,
            unsigned long messageID, uint8_t *msg, uint32_t msg_size)
        {
            // Parameter validation
            EXPECT_NE(rnc_asn1_enc_plugin, nullptr);
            EXPECT_EQ(functionID, TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED);
            EXPECT_EQ(messageID, 0);
            return RNC_MSG_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode_Free(testing::_))
        .Times(::testing::AtLeast(1));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    // Act
    STATUS status = captured_callback();
    EXPECT_EQ(status, OK);

}

/**
* @Test Case Number: 30
* @breif : AppengTMSCommercialIconInfoChanged function validation
*   To test AppengTMSCommercialIconInfoChanged function for VWS_JSON_Context_Init failure
* @param[in]    :  none
* @return       :  ERROR
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, AppengTMSCommercialIconInfoChanged_JSON_ContextFailTestNegative)
{
    // Arrange
    CommercialIconInfoHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPISystemRegisterCommercialIconInfoHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_ERROR;
        }));
    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));


#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    // Act
    STATUS status = captured_callback();
    EXPECT_EQ(status, ERROR);

}

/**
* @Test Case Number: 31
* @breif : AppengTMSCommercialIconInfoChanged function validation
*   To test AppengTMSCommercialIconInfoChanged function for VWS_JSON_StartObject failure
* @param[in]    :  none
* @return       :  ERROR
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, AppengTMSCommercialIconInfoChanged_JSON_StartObjectFailTestNegative)
{
    // Arrange
    CommercialIconInfoHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPISystemRegisterCommercialIconInfoHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_ERROR;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    // Act
    STATUS status = captured_callback();
    EXPECT_EQ(status, ERROR);

}

/**
* @Test Case Number: 32
* @breif : AppengTMSCommercialIconInfoChanged function validation
*   To test AppengTMSCommercialIconInfoChanged function for VWS_Format_String_Property_To_JSON failure
* @param[in]    :  none
* @return       :  ERROR
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, AppengTMSCommercialIconInfoChanged_VWS_FormatStringTestNegative)
{
    // Arrange
    CommercialIconInfoHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPISystemRegisterCommercialIconInfoHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(NOTIFY_MSG_JSON_STR_STATE),
        testing::StrEq(NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO)))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context, const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, NOTIFY_MSG_JSON_STR_STATE);
            EXPECT_STREQ(value, NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO);
            return VWS_STATUS_ERROR;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    // Act
    STATUS status = captured_callback();
    EXPECT_EQ(status, ERROR);
}

/**
* @Test Case Number: 33
* @breif : AppengTMSCommercialIconInfoChanged function validation
*   To test AppengTMSCommercialIconInfoChanged function for VWS_JSON_EndObject failure
* @param[in]    :  none
* @return       :  ERROR
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, AppengTMSCommercialIconInfoChanged_JSON_EndObjectFailTestNegative)
{
    // Arrange
    CommercialIconInfoHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPISystemRegisterCommercialIconInfoHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(NOTIFY_MSG_JSON_STR_STATE),
         testing::StrEq(NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO)))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context, const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, NOTIFY_MSG_JSON_STR_STATE);
            EXPECT_STREQ(value, NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_EndObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_ERROR;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    // Act
    STATUS status = captured_callback();
    EXPECT_EQ(status, ERROR);
}

/**
* @Test Case Number: 34
* @breif : AppengTMSCommercialIconInfoChanged function validation
*   To test AppengTMSCommercialIconInfoChanged function for RNC_ASN1_PLUGIN_Encode Failure
* @param[in]    :  none
* @return       :  ERROR
**/
TEST_F(MH_NOTIFICATION_SERVICES_Appeng_TmsTest, AppengTMSCommercialIconInfoChanged_RNC_EncodeFailTestNegative)
{
    // Arrange
    CommercialIconInfoHandler captured_callback;

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        ENGAPISystemRegisterCommercialIconInfoHandler(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<0>(&captured_callback), Return()));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Init(testing::_))
        .Times(1)
        .WillOnce(testing::Return(VWS_STATUS_OK));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_StartObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_Format_String_Property_To_JSON(testing::_, testing::StrEq(NOTIFY_MSG_JSON_STR_STATE),
            testing::StrEq(NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO)))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context, const char *key, const char *value) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            EXPECT_STREQ(key, NOTIFY_MSG_JSON_STR_STATE);
            EXPECT_STREQ(value, NOTIFY_MSG_JSON_STR_COMMERCIAL_ICON_INFO);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_EndObject(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        RNC_ASN1_PLUGIN_Encode(testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(::testing::AtLeast(1))
        .WillOnce(testing::Invoke([](RNC_ASN1_ENC_PLUGIN *rnc_asn1_enc_plugin, uint16_t functionID,
            unsigned long messageID, uint8_t *msg, uint32_t msg_size)
        {
            // Parameter validation
            EXPECT_NE(rnc_asn1_enc_plugin, nullptr);
            EXPECT_EQ(functionID, TMS_MSG_TARGET_ID_COMMERCIAL_ICON_INFO_CHANGED);
            EXPECT_EQ(messageID, 0);
            return RNC_MSG_STATUS_FAILURE;
        }));

    EXPECT_CALL(GetInstance<MH_Notification_Serv_appengtmsMock>(),
        VWS_JSON_Context_Term(testing::NotNull()))
        .Times(1)
        .WillOnce(testing::Invoke([](VWS_JSON_Context_t *context) {
            // Parameter validation
            EXPECT_NE(context, nullptr);
            return VWS_STATUS_OK;
        }));

#ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uintptr_t)12345);
#else
    SYSTEM_STATUS result = APPENGINE_TMS_Init(MockTMSListener, (uint32_t)12345);
#endif /* ENABLE_LP64_SUPPORT */
    // Assert
    ASSERT_EQ(result, SYSTEM_STATUS_OK);

    // Now, call the captured callback and check its behavior
    ASSERT_NE(captured_callback, nullptr); // Ensure the callback was captured

    // Act
    STATUS status = captured_callback();
    EXPECT_EQ(status, ERROR);

}

