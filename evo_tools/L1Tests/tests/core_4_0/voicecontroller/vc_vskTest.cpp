/*
* Copyright (c) Synamedia Limited 2024
* P R O P R I E T A R Y & C O N F I D E N T I A L
*The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/
/*
* ============================
* vc_vskTest.cpp
* ============================
* @Author - Rohan Alli
* @Created date - 13-12-2024
* @brief This file contains the Test case implementation for core_4_0/code/voicecontroller/code/vc_vsk.c file.
* it has UNIT test cases for VCVSKHandleHTTPResponse,VCVSKEnableSkill ,VCVSKDisableSkill and VCVSKHandleMQTTNotification functions.
*/
#include <gtest/gtest.h>
#include <memory>
#include "vc_vskMock.h"

namespace {

class VcVskMock
    : public ::testing::NiceMock<Core_4_0_VoiceController_VcVskMock>
{
};

class Core_4_0_VoiceController_VcVskTest : public EvoBaseFixture<VcVskMock>
{
    public:
       void SetUp(){}
       void TearDown(){}
};
}

#ifdef ENABLE_MQTT_CLIENT_SUPPORT

class VCVSKHandleMQTTNotification_MQTT_StatusPayloadTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char*, VC_MQTT_CONNECT_ERROR,const char*>>
{
};

INSTANTIATE_TEST_SUITE_P(VCVSKHandleMQTTNotification_MQTT_StatusPayloadTests,
    VCVSKHandleMQTTNotification_MQTT_StatusPayloadTest,
    ::testing::Values(
    std::make_tuple(R"({"status":"MQTT_CONNECT_SUCCESS"})",VC_MQTT_CONNECT_ERROR_NONE,
            "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"SUCCESS\"}}"),
    std::make_tuple(R"({"status":"MQTT_CONNECT_FAILURE"})", VC_MQTT_CONNECT_ERROR_FAILURE,
            "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"FAILURE\"}}"),
    std::make_tuple(R"({"status":"MQTT_CERT_DOWNLOAD_FAILED"})", VC_MQTT_CONNECT_ERROR_CERTIFICATE_DOWNLOAD,
            "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"FAILURE\"}}"),
    std::make_tuple(R"({"status":"MQTT_CERT_REVOKED"}))", VC_MQTT_CONNECT_ERROR_CERTIFICATE_REVOKED,
            "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"CERT_REVOKED\"}}"),
    std::make_tuple(R"({"status":"MQTT_RETRY_IN_PROGRESS"})", VC_MQTT_CONNECT_ERROR_RETRY_IN_PROGRESS,
            "{\"command\":\"MQTTSTATUS\",\"params\":{\"status\":\"RETRY_IN_PROGRESS\"}}"),
    std::make_tuple(R"({"status":"invalid_string"})", VC_MQTT_CONNECT_ERROR_NONE,
            "invalid_string") // Placeholder error for invalid string
    ));

class VCVSKHandleMQTTNotificationPlybckControllerPyldTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char*>>
{
};

INSTANTIATE_TEST_SUITE_P(
    VCVSKHandleMQTTNotificationPlybckControllerPayloadTests,
    VCVSKHandleMQTTNotificationPlybckControllerPyldTest,
    ::testing::Values(
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
      std::make_tuple(R"({"voiceAction":{"name":"FastForward","source":"Alexa.PlaybackController"})"),
      std::make_tuple(R"({"voiceAction":{"name":"Rewind","source":"Alexa.PlaybackController"})"),
      std::make_tuple(R"({"voiceAction":{"name":"Pause","source":"Alexa.PlaybackController"})"),
      std::make_tuple(R"({"voiceAction":{"name":"Stop","source":"Alexa.PlaybackController"})"),
#endif
      std::make_tuple(R"({"voiceAction":{"name":"REWIND","source":"Alexa.PlaybackController"})")
    ));

#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
class VCVSKHandleMQTTNotificationPowerControllerPyldTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char*,OPERATING_MODES>>
{
};
INSTANTIATE_TEST_SUITE_P(
    VCVSKHandleMQTTNotificationPowerControllerPayloadTests,
    VCVSKHandleMQTTNotificationPowerControllerPyldTest,
    ::testing::Values(
      std::make_tuple(R"({"voiceAction":{"name":"TurnOn","source":"Alexa.PowerController"})",STANDBY_MODE),
      std::make_tuple(R"({"voiceAction":{"name":"TurnOff","source":"Alexa.PowerController"})",NORMAL_MODE)
    ));
#endif

class VCVSKHandleMQTTNotificationSpeakerSourcePyldTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char*,const char *>>
{
};

INSTANTIATE_TEST_SUITE_P(
    VCVSKHandleMQTTNotificationSpeakerPayloadTests,
    VCVSKHandleMQTTNotificationSpeakerSourcePyldTest,
    ::testing::Values(
    //Input raw Json payload for SetVolume
    std::make_tuple(R"({"voiceAction":{"name":"SetVolume","source":"Alexa.Speaker",\
    "payload":{"Volume":50}}})",
    // Expected json  string
    "{\"command\":\"VSKCOMMAND\",\"voiceAction\":{\"name\":\"SetVolume\",\"source\":\"Alexa.Speaker\",\
    \"payload\":{\"Volume\":50}}}"),
    //Input raw json payload for AdjustVolume
    std::make_tuple(R"({"voiceAction":{"name":"AdjustVolume","source":"Alexa.Speaker",\
    "payload":{"Volume":20,"volumeDefault":true}}})",
    // Expected json  string
    "{\"command\":\"VSKCOMMAND\",\"voiceAction\":{\"name\":\"AdjustVolume\",\"source\":\"Alexa.Speaker\",\
    \"payload\":{\"Volume\":20,\"volumeDefault\":true}}}")
));

class VCVSKHandleMQTTNotificationKeypdControllerSourceTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char*, const char*>>
{
};

INSTANTIATE_TEST_SUITE_P(
    VCVSKHandleMQTTNotificationKeypdControllerTests,
    VCVSKHandleMQTTNotificationKeypdControllerSourceTest,
    ::testing::Values(
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
            "payload":{"keystroke":"SELECT"}}})", ""),
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
            "payload":{"keystroke":"UP"}}})", ""),
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
            "payload":{"keystroke":"DOWN"}}})", ""),
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
            "payload":{"keystroke":"LEFT"}}})", ""),
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
            "payload":{"keystroke":"RIGHT"}}})", ""),
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
            "payload":{"keystroke":"BACK"}}})", ""),
#endif
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
             "payload":{"keystroke":"INFO"}}})",
             "{\"command\":\"VSKCOMMAND\",\"voiceAction\":{\"source\":\"Alexa.KeypadController\",\
               \"name\":\"SendKeystroke\",\"payload\":{\"keystroke\":\"INFO\"}}}"),
        std::make_tuple(R"({"voiceAction":{"source":"Alexa.KeypadController","name":"SendKeystroke",\
            "payload":{"keystroke":"MORE"}}})",
            "{\"command\":\"VSKCOMMAND\",\"voiceAction\":{\"source\":\"Alexa.KeypadController\",\
                \"name\":\"SendKeystroke\",\"payload\":{\"keystroke\":\"MORE\"}}})")
    ));
#endif //ENABLE_MQTT_CLIENT_SUPPORT
static errno_t MockStrcmp(const char *s1, rsize_t s1max, const char *s2, int *indicator)
{
    if (s1 == nullptr || s2 == nullptr)
    {
        if (indicator != nullptr)
        {
            *indicator = 0;
        }
        return EINVAL;
     }
     int result = strcmp(s1, s2);
     if (indicator != nullptr)
     {
        *indicator = (result == 0) ? 0 : 1;
     }
     return (result == 0) ? EOK : EINVAL;
}


/**************************************************************************************************
* Unit Test functions for vs_vsk.c of voicecontroller in core_4_0 evolution middleware component.
* Voicecontroller :
*           Handles the voice controller of Alexa feature.
*           @return Whether the request succeeded or failed to the caller.
**************************************************************************************************/

/**
* @Test Case Number: 1
* @breif : VCVSKEnableSkill function validation
*   To test VCVSKEnableSkill function for HTTPCLIENT_API_Initialise() failure
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKEnableSkillHTTP_InitTestNegative)
{
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(NOT_OK));
    EXPECT_EQ(VC_STATUS_FAILED,VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());
}

/**
* @Test Case Number: 2
* @brief : VCVSKHandleTimerCallback function validation
*   To test VCVSKHandleTimerCallback function for EnableSkill Failure as
*    HTTPCLIENT_API_Initialise() returns NOT_OK
* @param[in]    :  none
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleTimerCallback_EnableSkillFailure_TestNegative)
{
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(NOT_OK));

    VCVSKHandleTimerCallback(NULL);
}

/**
* @Test Case Number: 3
* @breif : VCVSKEnableSkill function validation
*	   To test VCVSKEnableSkill function  for  memory allocation failure
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKEnableSkill_MemoryAllocation_TestNegative)
{

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(nullptr));
    EXPECT_EQ(VC_STATUS_FAILED,VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());
}

/**
* @Test Case Number: 4
* @breif : VCVSKEnableSkill function validation
*   To test VCVSKEnableSkill function  for request_info->url memory allocation failure
*   Precondition: f_vc_vsk_session.vsk_state value should be VC_VSK_SESSION_STATE_NONE.
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKEnableSkill_MemoryAllocForRequestInfoUrl_Test_Negative)
{
    VC_VSK_HTTP_RequestInfo *request_info = NULL;

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(::testing::_))
        .Times(2)
        .WillOnce(::testing::Return(&request_info))
        .WillOnce(::testing::Return(nullptr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([](const char *str, size_t maxsize) {
        return strnlen(str, maxsize);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count); return 0;}));
    EXPECT_EQ(VC_STATUS_FAILED,VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());
}

/**
* @Test Case Number: 5
* @breif : VCVSKEnableSkill function validation
*   To test VCVSKEnableSkill function  returning Failure for HTTPCLIENT_API_SendAsyncRequest()
*   Precondition: f_vc_vsk_session.vsk_state value should be VC_VSK_SESSION_STATE_NONE.
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKEnableSkill_HTTPCLIENT_APISendAsyncRequest_TestNegative)
{
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = {0};
    size_t url_len = 0;
    HTTP_API_Slist_t *header_list = NULL;
    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);

    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(2)
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url));
    header_list = (HTTP_API_Slist_t *)malloc(sizeof(header_list));
    /* Assigning request_info->header_list with header_list value to return valid address while calling HTTP_API_SlistAppend() */
    request_info->header_list= header_list;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(3)
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTPCLIENT_API_SendAsyncRequest(testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                        VC_FreeStaticP(testing::_))
        .Times(2);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                        HTTP_API_SlistFreeAll(testing::_))
        .Times(1);
    EXPECT_EQ(VC_STATUS_FAILED,VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());
    if(request_info->header_list != NULL)
    {
        free(request_info->header_list);
        request_info->header_list = NULL;
    }
    if(request_info->url != NULL)
    {
        free(request_info->url);
        request_info->url = NULL;
    }
    if(request_info != NULL)
    {
        free(request_info);
        request_info = NULL;
    }
}

/**
* @Test Case Number: 6
* @breif : VCVSKEnableSkill function validation
*   To test VCVSKEnableSkill function  returning Success for state change
*   from VC_VSK_SESSION_STATE_NONE to VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS
*   and validating return failure when called again as Video Enable SKill is already in progress.
* @param[in]    :  none
* @return       :  VC_STATUS_SUCCESS and VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKEnableSkill_TestPositiveAndNegative)
{
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = {0};
    size_t url_len = 0;
    HTTP_API_Slist_t *header_list = NULL;
    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);
    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(2)
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url));
    header_list = (HTTP_API_Slist_t *)malloc(sizeof(header_list));
    request_info->header_list= header_list;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(3)
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTPCLIENT_API_SendAsyncRequest(testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_EQ(VC_STATUS_SUCCESS,VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());
    /* Validate failure if VCVSKEnableSkill is called again when f_vc_vsk_session.vsk_state value
       is equal to VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS*/
    EXPECT_EQ(VC_STATUS_FAILED,VCVSKEnableSkill());
    if(request_info->header_list != NULL)
    {
        free(request_info->header_list);
        request_info->header_list = NULL;
    }
    if(request_info->url != NULL)
    {
        free(request_info->url);
        request_info->url = NULL;
    }
    if(request_info != NULL)
    {
        free(request_info);
        request_info = NULL;
    }
}


/**
* @Test Case Number: 7
* @breif : VCVSKEnableSkill function validation
*   To test VCVSKEnableSkill function for state  transiton to VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS
        from VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED which is achieved using VCVSKHandleHTTPResponse method.
* @param[in]    :  none
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKEnableSkill_TransitionToEnableSKill_APIInProgress_TestPositive)
{
    // Prepare the payload for VCVSKHandleHTTPResponse
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    HTTP_API_Slist_t header_list;

    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    char response_buffer[] = "{\"access_token\":\"test_access_token\",\"redirect_uri\":\"test_redirect_uri\",\"verification_code\":\"test_verification_code\"}";
    request_info->http_response_buffer =(char *) malloc(sizeof(response_buffer)+1);
    strncpy(request_info->http_response_buffer,response_buffer,sizeof(response_buffer)+1);
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;

//  Expecting current_Value of f_vc_vsk_session.vsk_state
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(NOT_OK));// Returning NOT_OK for getting expected vsk_state.

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(3)
        .WillRepeatedly(Invoke([](size_t maxsize) { return malloc(maxsize);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(5)
        .WillRepeatedly(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(5)
        .WillOnce(Return("token_type"))
        .WillOnce(Return("access_token"))
        .WillOnce(Return("redirect_uri"))
        .WillOnce(Return("scope"))
        .WillOnce(Return("redirect_uri"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK;}));
    // Mock strnlen_s, memset_s, and strncpy_s with standard string library methods
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count); return 0;}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0;}));

    VCVSKHandleHTTPResponse(&vc_payload);

    EXPECT_EQ(VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED,VCVSK_GetState());

    //Adding below expect calls for VCVSKEnableSkill method
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(3)
        .WillRepeatedly(Invoke([](size_t maxsize) { return malloc(maxsize);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count); return 0;}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0;}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_EQ(VC_STATUS_SUCCESS,VCVSKEnableSkill());

    EXPECT_EQ(VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS,VCVSK_GetState());
    /* Validate failure if VCVSKEnableSkill is called again based on current value of f_vc_vsk_session.vsk_state value */

    EXPECT_EQ(VC_STATUS_FAILED,VCVSKEnableSkill());
}


/**
* @Test Case Number: 8
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function  for parsing json http response
   Precondition :f_vc_vsk_session.vsk_state value should be VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS
     which is acheived using VCVSKTerm() and VCVSKEnableSkill methods.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKHandleHTTPResponse_ParseJson_TestNegative)
{
    VCTASK_MESSAGE  vc_payload;
    VC_VSK_HTTP_RequestInfo *request_info = NULL;
    HTTP_API_Slist_t header_list;
    char response_buffer[] = "{\"access_token\":\"test_access_token\",\"redirect_uri\":\"test_redirect_uri\",\"verification_code\":\"test_verification_code\"}";

    //cleanup_outh_tokens
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK;}));

    VCVSKTerm(); // For State transition from VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS to NONE

    EXPECT_EQ(VC_VSK_SESSION_STATE_NONE,VCVSK_GetState());

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(Invoke([](size_t maxsize) { return malloc(maxsize);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTPCLIENT_API_SendAsyncRequest(testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count); return 0;}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0;}));

    EXPECT_EQ(VC_STATUS_SUCCESS,VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());

    request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    request_info->http_response_buffer =(char *) malloc(sizeof(response_buffer)+1);
    strncpy(request_info->http_response_buffer,response_buffer,sizeof(response_buffer)+1);
    vc_payload.payload = (uint32_t*)request_info;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                SYSTEMUTIL_JSON_Parse(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(nullptr));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK;}));

    VCVSKHandleHTTPResponse(&vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());

}

/**
* @Test Case Number: 9
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function  for http request type -> VC_VSK_HTTP_REQUEST_TYPE_NONE
*   Precondition: write test case for VCVSKEnableSkill() for  changing state to VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKHandleHTTPResponse_RequestType_TestNegative)
{
    VCTASK_MESSAGE          *vc_payload= NULL;
    VC_VSK_HTTP_RequestInfo *http_request_info = NULL;
    SYSTEMUTIL_JSON_Item json_root_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    size_t url_len = 0;
    HTTP_API_Slist_t *header_list = NULL;
    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc((uint32_t)sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);
    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(2)
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url));
    header_list = (HTTP_API_Slist_t *)malloc(sizeof(header_list));
    request_info->header_list= header_list;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(3)
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTPCLIENT_API_SendAsyncRequest(testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_EQ(VC_STATUS_SUCCESS,VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());
    vc_payload = (VCTASK_MESSAGE *)malloc(sizeof(VCTASK_MESSAGE));
    vc_payload->payload = (uint32_t*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN+1);
    http_request_info = (VC_VSK_HTTP_RequestInfo *)vc_payload->payload;
    http_request_info->type= (VC_VSK_HTTP_REQUEST_TYPE) VC_VSK_HTTP_REQUEST_TYPE_NONE;
    http_request_info->http_response_buffer= (char *)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN +1);
    json_root_object = (SYSTEMUTIL_JSON_ItemTag *)malloc(sizeof(json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                SYSTEMUTIL_JSON_Parse(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));

    VCVSKHandleHTTPResponse(vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());

    if(request_info->header_list != NULL)
    {
        free(request_info->header_list);
        request_info->header_list= NULL;
    }
    if(request_info->url != NULL)
    {
        free(request_info->url);
        request_info->url = NULL;
    }
    if(request_info != NULL)
    {
        free(request_info);
        request_info = NULL;
    }
    if(json_root_object != NULL)
    {
        free(json_root_object);
        json_root_object = NULL;
    }
    if(http_request_info->http_response_buffer != NULL)
    {
        free (http_request_info->http_response_buffer);
        http_request_info->http_response_buffer= NULL;
    }
    if(vc_payload->payload != NULL)
    {
        free(vc_payload->payload);
        vc_payload->payload = NULL;
    }
    if(vc_payload != NULL)
    {
        free(vc_payload);
        vc_payload = NULL;
    }
}

/**
* @Test Case Number: 10
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function
*   Precondition:http request state i.e. f_vc_vsk_session.vsk_state value should not either be equal to VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS
*    or VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS or VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS
*   which is acheived based on test case VCVSKHandleHTTPResponse_Request_type_Test_Negative where f_vc_vsk_session.vsk_state value becomes
*   VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED so that none of the switch cases matches in order to pass this test case.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_TestPositive) {
    VCTASK_MESSAGE vc_payload;
    VC_VSK_HTTP_RequestInfo request_info;
    char response_buffer[] = "HTTP response";
    vc_payload.payload = (uint32_t *)&request_info;
    request_info.http_response_buffer = response_buffer;

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(4);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistFreeAll(testing::_))
        .Times(1);
    VCVSKHandleHTTPResponse(&vc_payload);
}
/* Below two Test cases 11 and 12 are expected to crash since there is bug in VCVSKHandleHTTPResponse() in vc_vsk.c file
*  as there is no NUll check condition while  dereference the null pointer during cleanup.
*/
/**
* @Test Case Number: 11
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function  for null payload
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_NullPayload_TestNegative) {
    //VCTASK_MESSAGE payload = { nullptr, nullptr };
    void* payload = nullptr;
    EXPECT_DEATH(VCVSKHandleHTTPResponse(payload), ".*"); // Expecting crash and need to be handled gracefully in future.
}

/**
* @Test Case Number: 12
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function  for null request_info
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_NullRequestInfo_TestNegative) {
    // Prepare the payload with NULL request_info
    VCTASK_MESSAGE vc_payload;
    vc_payload.topic_name = "valid_name";  // Valid string pointer
    vc_payload.payload = NULL;
    EXPECT_DEATH(VCVSKHandleHTTPResponse((void *)&vc_payload),".*");// Expecting crash and need to be handled gracefully in future.
}

/**
* @Test Case Number: 13
* @breif : VCVSKDisableSkill function validation
*	   To test VCVSKDisableSkill function  for HTTPCLIENT_API_Initialise failure
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKDisableSkill_HTTPInitFailure_TestNegative)
{
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(NOT_OK));
    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_FAILED, VCVSKDisableSkill());

    VCVSKDisableSkill();
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED,VCVSK_GetState());
}

/**
* @Test Case Number: 14
* @breif : VCVSKDisableSkill function validation
*   To test VCVSKDisableSkill function  for memory allocation failure
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKDisableSkill_AllocFailure_TestNegative)
{

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(::testing::Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(::testing::_))
        .Times(1)
        .WillOnce(::testing::Return(nullptr));

    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_FAILED, VCVSKDisableSkill());

    VCVSKDisableSkill();
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED,VCVSK_GetState());
}

/**
* @Test Case Number: 15
* @breif : VCVSKDisableSkill function validation
*   To test VCVSKDisableSkill function  for create_http_header failure
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKDisableSkillSkill_CreateHttpHeader_TestNegative)
{

    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    size_t url_len = 0;

    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc((uint32_t)sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);

    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(2)
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(nullptr));

    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKDisableSkill());

    VCVSKDisableSkill();
    // create_http_Header failure is returning status as VC_STATUS_SUCCESS instead of VC_STATUS_FAILED
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS,VCVSK_GetState());
    if (request_info->url != NULL)
    {
        free(request_info->url);
        request_info->url = NULL;
    }
    if (request_info!= NULL)
    {
        free(request_info);
        request_info = NULL;
    }
}

/**
* @Test Case Number: 16
* @breif : VCVSKDisableSkill function validation
*   To test VCVSKDisableSkill function  for add_http_header failure
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/

TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKDisableSkillTest_AddHttpPayload_TestNegative)
{
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    size_t url_len = 0;
    HTTP_API_Slist_t *header_list = NULL;

    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc((uint32_t)sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);
    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(3)
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url))
        .WillOnce(Return(nullptr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize);}))
        .WillOnce(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize);}));

    header_list = (HTTP_API_Slist_t *)malloc(sizeof(header_list));
    request_info->header_list= header_list;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(3)
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                    VC_FreeStaticP(testing::_))
        .Times(2);

    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_FAILED, VCVSKDisableSkill());

    VCVSKDisableSkill();
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED,VCVSK_GetState());

    if (request_info->header_list)
    {
        free(request_info->header_list);
        request_info->header_list= NULL;
    }
    if(request_info->url != NULL)
    {
        free(request_info->url);
        request_info->url = NULL;
    }
    if(request_info != NULL)
    {
        free(request_info);
        request_info = NULL;
    }
}
/**
* @Test Case Number: 17
* @breif : VCVSKDisableSkill function validation
*   To test VCVSKDisableSkill function  for HTTPCLIENT_API_SendAsyncRequest() failure
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKDisableSkillTest_HTTPCLIENT_APISendAsyncRequest_TestNegative)
{
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    size_t url_len = 0;
    HTTP_API_Slist_t *header_list = NULL;
    char *payload = NULL;

    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc((uint32_t)sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);

    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    payload = (char *)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN +1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(3)
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url))
        .WillOnce(Return(payload));
    header_list = (HTTP_API_Slist_t *)malloc(sizeof(header_list));
    request_info->header_list= header_list;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(3)
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                    VC_FreeStaticP(testing::_))
        .Times(3);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                    HTTP_API_SlistFreeAll(testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                     HTTPCLIENT_API_SendAsyncRequest(testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(NOT_OK));

    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_FAILED, VCVSKDisableSkill());

    VCVSKDisableSkill();
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED,VCVSK_GetState());

    if (payload != NULL)
    {
        free(payload);
        payload = NULL;
    }
    if (request_info->header_list)
    {
        free(request_info->header_list);
        request_info->header_list= NULL;
    }
    if(request_info->url != NULL)
    {
        free(request_info->url);
        request_info->url = NULL;
    }
    if(request_info != NULL)
    {
        free(request_info);
        request_info = NULL;
    }
}

/**
* @Test Case Number: 18
* @breif : VCVSKDisableSkill function validation
*   To test VCVSKDisableSkill function  returning Success
* @param[in]    :  none
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKDisableSkill_TestPositive)
{

    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    size_t url_len = 0;
    HTTP_API_Slist_t *header_list = NULL;
    char *payload = NULL;

    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc((uint32_t)sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);
    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    payload = (char *)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN +1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url))
        .WillOnce(Return(payload));
    header_list = (HTTP_API_Slist_t *)malloc(sizeof(header_list));
    request_info->header_list= header_list;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTP_API_SlistAppend(testing::_,testing::_))
        .Times(3)
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list))
        .WillOnce(Return(request_info->header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 HTTPCLIENT_API_SendAsyncRequest(testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(OK));

    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKDisableSkill());

    VCVSKDisableSkill();
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS,VCVSK_GetState());

    if (payload != NULL)
    {
        free(payload);
        payload = NULL;
    }
    if (request_info->header_list)
    {
        free(request_info->header_list);
        request_info->header_list = NULL;
    }
    if(request_info->url != NULL)
    {
        free(request_info->url);
        request_info->url = NULL;
    }
    if(request_info != NULL)
    {
        free(request_info);
        request_info = NULL;
    }
}

/**
* @Test Case Number: 19
* @breif : VCVSKEnableSkill unhandled State validation
*   To test VCVSKEnableSkill function unhandled state validation.
*   Precondition:Currently f_vc_vsk_session.vsk_state value is VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS
       which is achieved in previous test case no 20.
* @param[in]    :  none
* @return       :  VC_STATUS_FAILED
**/
TEST_F(Core_4_0_VoiceController_VcVskTest,VCVSKEnableSkill_UnhandledState_TestNegative)
{
    // Get current value of f_vc_vsk_session.vsk_state value.
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS,VCVSK_GetState());
    EXPECT_EQ(VC_STATUS_FAILED,VCVSKEnableSkill());
}

/**
* @Test Case Number: 20
* @breif : State change from DisableSkillAPIInProgress to None state
*   To test VCVSKHandleHTTPResponse function  state transition.
*   Precondition:Currently f_vc_vsk_session.vsk_state value should be VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS.
* @param[in]    :  none
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_TransitionToNoneState_TestPositive)
{
    VCTASK_MESSAGE vc_payload;
    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    char response_buffer[] = "{\"status\":\"success\"}";
    request_info->http_response_buffer = (char*)malloc(sizeof(response_buffer) + 1);
    strncpy(request_info->http_response_buffer, response_buffer, sizeof(response_buffer) + 1);
    vc_payload.payload = (uint32_t*)request_info;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *ptr) {free(ptr);return SYSTEM_STATUS_OK;}));

    VCVSKHandleHTTPResponse(&vc_payload);
   EXPECT_EQ(VC_VSK_SESSION_STATE_NONE,VCVSK_GetState());

}
/**
* @Test Case Number: 21
* @breif : VCVSKEnableSkill Success State transition to OUTH_TOKEN_API_IN_PROGRESS
*   To test VCVSKHandleHTTPResponse function  state transition.
*   Precondition: In order to validate successful state transition to OUTH_TOKEN_API_IN_PROGRESS, switch case in VCVSKHandleHTTPResponse()
                 expects f_vc_vsk_session.vsk_state value should be "VC_VSK_SESSION_STATE_NONE" which is achieved in previous test case 20.
* @param[in]    :  none
* @return       :  VC_STATUS_SUCCESS
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKEnableSkill_TransitionToOuthTokenApiInProgress_TestPositive)
{

    HTTP_API_Slist_t header_list;

    EXPECT_EQ(VC_VSK_SESSION_STATE_NONE,VCVSK_GetState());
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count);
            return 0; }))
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](size_t size) { return malloc(size);}));

    // Set up the initial state using VCVSKEnableSkill
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_)).WillOnce(Return(OK));

    EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());
}

/**
* @Test Case Number: 22
* @breif : VCVSKHandleHTTPResponse State transition to ENABLESKILL_API_IN_PROGRESS
*   To test VCVSKHandleHTTPResponse function  state transition.
*   Precondition:Currently f_vc_vsk_session.vsk_state value should be VC_VSK_SESSION_STATE_NONE.
* @param[in]    :  none
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_TransitionToEnableSkillApiInProgress_TestPositive)
{
    // Prepare the payload for VCVSKHandleHTTPResponse
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    HTTP_API_Slist_t header_list;

    // Validate current value of f_vc_vsk_session.vsk_state
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());

    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    char response_buffer[] = "{\"access_token\":\"test_access_token\",\"redirect_uri\":\"test_redirect_uri\",\"verification_code\":\"test_verification_code\"}";
    request_info->http_response_buffer =(char *) malloc(sizeof(response_buffer)+1);
    strncpy(request_info->http_response_buffer,response_buffer,sizeof(response_buffer)+1);
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_AllocStaticP(testing::_))
        .Times(6)
        .WillRepeatedly(Invoke([](size_t maxsize) { return malloc(maxsize);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(5)
        .WillRepeatedly(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(5)
        .WillOnce(Return("token_type"))
        .WillOnce(Return("access_token"))
        .WillOnce(Return("redirect_uri"))
        .WillOnce(Return("scope"))
        .WillOnce(Return("redirect_uri"));

    // Mock strnlen_s, memset_s, and strncpy_s with standard string library methods
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(5)
        .WillRepeatedly(Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(6)
        .WillRepeatedly(Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count); return 0;}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(5)
        .WillRepeatedly(Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0;}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK;}));

    VCVSKHandleHTTPResponse(&vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS,VCVSK_GetState());
    /*Memory allocated for request_info and request_info->http_response_buffer will be freed
      during cleanup_request_info() by VC_FreeStaticP() expect_call which is called inside VCVSKHandleHTTPResponse() */
}

/**
* @Test Case Number: 23
* @breif : VCVSKHandleHTTPResponse Success State transition to ENABLESKILL_API_SUCCESS
*   To test VCVSKHandleHTTPResponse function  state transition.
*   Precondition:Currently f_vc_vsk_session.vsk_state value should be VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS.
* @param[in]    :  none
* @return       :  None
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_TransitionToEnableSkillApiSuccess_TestPositive)
{
    VCTASK_MESSAGE vc_payload;
    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    char response_buffer[] = "{\"access_token\":\"test_access_token\",\"redirect_uri\":\"test_redirect_uri\",\"verification_code\":\"test_verification_code\"}";
    request_info->http_response_buffer =(char *) malloc(sizeof(response_buffer)+1);
    strncpy(request_info->http_response_buffer,response_buffer,sizeof(response_buffer)+1);
    vc_payload.payload = (uint32_t*)request_info;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_SetState(testing::_))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VC_NotifytoIUXclients(testing::_))
        .Times(1);
    // Cleanup outh tokens ,request_info and request_info->http_response_buffer.
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(5)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK;}));
    VCVSKHandleHTTPResponse(&vc_payload);
    // Validate State transition
    EXPECT_EQ(VC_VSK_SESSION_STATE_ENABLESKILL_API_SUCCESS,VCVSK_GetState());
}

/**
* @Test Case Number: 24
* @breif : VCVSKHandleHTTPResponse Success State transition to None State
*   To test VCVSKHandleHTTPResponse function  state transition.to None state.
* @param[in]    :  none
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_TransitionToNoneState_AfterDisableSkill_TestPositive)
{
    VCTASK_MESSAGE vc_payload;
    HTTP_API_Slist_t header_list;
    static HTTP_OPTION_VALUES http_header_val[] = {
                      {HTTP_API_OPT_HTTPHEADER, (void*)NULL},
                      {HTTP_API_OPT_POSTFIELDS, (void*)NULL},
                      {HTTP_API_OPT_POSTFIELDSIZE, (void*)0}
                      };
    // Create a request_info object
    VC_VSK_HTTP_RequestInfo* request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    char response_buffer[] = "{\"status\":\"success\"}";
    request_info->http_response_buffer = (char*)malloc(sizeof(response_buffer) + 1);
    strncpy(request_info->http_response_buffer, response_buffer, sizeof(response_buffer) + 1);
    vc_payload.payload = (uint32_t*)request_info;

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](size_t size) { return malloc(size); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(
            testing::_,
            testing::NotNull(),  // Callbacks must be valid
            testing::NotNull(),
            testing::NotNull(),
            testing::Eq(HTTP_REQUEST_METHOD_POST), // Must be POST
            testing::Gt(0),  // request_info should be non-zero
            testing::NotNull(), // Header must be valid
            testing::Eq(sizeof(http_header_val) / sizeof(HTTP_OPTION_VALUES)), // Correct header size
            testing::NotNull())) // Session handle must be valid
            .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *ptr) {
                free(ptr);
                return SYSTEM_STATUS_OK;}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
                        strncpy(dest, src, slen);
                        return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
                    return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
                    memset(dest, ch, count);
                    return 0; }));

    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKDisableSkill());

    // Call VCVSKDisableSkill to set the state
    VCVSKDisableSkill();
    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS,VCVSK_GetState());
    // Call the function to handle HTTP response
    VCVSKHandleHTTPResponse(&vc_payload);
    //Validate State transition to None
    EXPECT_EQ(VC_VSK_SESSION_STATE_NONE,VCVSK_GetState());
}

/**
* @Test Case Number: 25
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function for Access token not present in payload.
*   Precondition: Achieve f_vc_vsk_session.vsk_state value as VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS using
*     VCVSKEnableSkill in the same test case as current f_vc_vsk_session.vsk_state is VC_VSK_SESSION_STATE_NONE from
*     previous test case 24.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_AccessTokenParsing_TestNegative)
{
    HTTP_API_Slist_t header_list;
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    VC_VSK_HTTP_RequestInfo* request_info;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
        { memset(dest, ch, count); return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](size_t size) { return malloc(size);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillOnce(Return(OK));

    VCVSKEnableSkill();
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());

    // Prepare the payload for VCVSKHandleHTTPResponse
    request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;
    request_info->http_response_buffer = (char*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    strncpy(request_info->http_response_buffer, "{\"redirect_uri\":\"test_redirect_uri\",\"verification_code\":\"test_verification_code\"}", VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                    VWS_ctxGet(testing::_)).WillOnce(Return(VWS_STATUS_OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(2)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(1)
        .WillOnce(Return("token_type"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleHTTPResponse(&vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());

}

/**
* @Test Case Number: 26
* @brief : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function for memory allocation failure for f_vc_vsk_session.access_token
*        inside parse_json_and_store_required_info method.
*   Precondition: Achieve f_vc_vsk_session.vsk_state value as VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS using
*           VCVSKEnableSkill in the same test case since current f_vc_vsk_session.vsk_state is
*           VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED from previous test case.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_MemoryAllocForAccessToken_TestNegative)
{
    HTTP_API_Slist_t header_list;
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    VC_VSK_HTTP_RequestInfo* request_info;
    char response_buffer[] = "{\"access_token\":\"test_access_token\",\"redirect_uri\":\"test_redirect_uri\",\"verification_code\":\"test_verification_code\"}";

    // Mock external function calls
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](size_t size) {
            return malloc(size); }));

    // Mock HTTP client initialization and request
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(Return(OK));

    // Call VCVSKEnableSkill to set the state
    EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,VCVSK_GetState());

    // Prepare the payload for VCVSKHandleHTTPResponse
    request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;
    request_info->http_response_buffer = (char*)malloc(sizeof(response_buffer) + 1);
    strncpy(request_info->http_response_buffer, response_buffer, sizeof(response_buffer) + 1);

    // Mock JSON parsing and item retrieval
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(2)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("token_type"))
        .WillOnce(Return("access_token"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .WillOnce(Return(nullptr)); // Simulate memory allocation failure for access_token
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](void *ptr)
            {free(ptr); return SYSTEM_STATUS_OK; }));

    // Call VCVSKHandleHTTPResponse to handle the response
    VCVSKHandleHTTPResponse(&vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());
}

/**
* @Test Case Number: 27
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function for Redirect Uri not present in payload.
*   Precondition: Achieve f_vc_vsk_session.vsk_state value as VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS using
*     VCVSKEnableSkill in the same test case as current f_vc_vsk_session.vsk_state is VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED from
*     previous test case 26.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_RedirectUriParsing_TestNegative)
{
    HTTP_API_Slist_t header_list;
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    VC_VSK_HTTP_RequestInfo* request_info;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_AllocStaticP(testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](size_t size) { return malloc(size);}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_)).WillOnce(Return(OK));

    VCVSKEnableSkill();

    // Prepare the payload for VCVSKHandleHTTPResponse
    request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;
    request_info->http_response_buffer = (char*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    strncpy(request_info->http_response_buffer, "{\"access_token\":\"test_access_token\",\"verification_code\":\"test_verification_code\"}", VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                    VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(3)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("token_type"))
        .WillOnce(Return("access_token"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleHTTPResponse(&vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());

}

/**
* @Test Case Number: 28
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function for memory allocation failure for f_vc_vsk_session.redirect_uri
*   inside parse_json_and_store_required_info method.
*   Precondition: Achieve f_vc_vsk_session.vsk_state value as VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS using
*     VCVSKEnableSkill in the same test case as current f_vc_vsk_session.vsk_state is VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED from
*     previous test case 27.
* @param[in]    :  payload
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_MemoryAllocForRedirectUri_TestNegative)
{
    HTTP_API_Slist_t header_list;
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    VC_VSK_HTTP_RequestInfo* request_info;
    char response_buffer[] = "{\"access_token\":\"test_access_token\",\"redirect_uri\":\"test_redirect_uri\",\"verification_code\":\"test_verification_code\"}";

    // Mock external function calls
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen)
            { strncpy(dest, src, slen); return 0;}));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) 
            { return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
        { memset(dest, ch, count); return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](size_t size) { return malloc(size); }))
        .WillOnce(testing::Invoke([](size_t size) { return malloc(size); }));

    // Mock HTTP client initialization and request
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise())
        .WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(Return(OK));

    // Call VCVSKEnableSkill to set the state
    VCVSKEnableSkill();

    // Prepare the payload for VCVSKHandleHTTPResponse
    request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;
    request_info->http_response_buffer = (char*)malloc(sizeof(response_buffer) + 1);
    strncpy(request_info->http_response_buffer, response_buffer, sizeof(response_buffer) + 1);

    // Mock JSON parsing and item retrieval
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(3)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(3)
        .WillOnce(Return("token_type"))
        .WillOnce(Return("access_token"))
        .WillOnce(Return("redirect_uri"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .WillOnce(testing::Invoke([](size_t size) { return malloc(size); }))
        .WillOnce(Return(nullptr)); // Simulate memory allocation failure for redirect_uri
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_FreeStaticP(testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK;}));

    // Call VCVSKHandleHTTPResponse to handle the response
    VCVSKHandleHTTPResponse(&vc_payload);

    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());
}

/**
* @Test Case Number: 29
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function for Verification code not present in payload.
*   Precondition: Achieve f_vc_vsk_session.vsk_state value as VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS using
*     VCVSKEnableSkill in the same test case as current f_vc_vsk_session.vsk_stte is VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED from
*     previous test case 28.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_VerificationCodeParsing_TestNegative)
{
    HTTP_API_Slist_t header_list;
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    VC_VSK_HTTP_RequestInfo* request_info;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
                return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](size_t size) { return malloc(size);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_)).WillOnce(Return(OK));

    VCVSKEnableSkill();

    // Prepare the payload for VCVSKHandleHTTPResponse
    request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;
    request_info->http_response_buffer = (char*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    strncpy(request_info->http_response_buffer, "{\"access_token\":\"test_access_token\",\"redirect_uri\":\"test_redirect_uri\"}", VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(5)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(4)
        .WillOnce(Return("token_type"))
        .WillOnce(Return("access_token"))
        .WillOnce(Return("redirect_uri"))
        .WillOnce(Return("scope"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleHTTPResponse(&vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());

}

/**
* @Test Case Number: 30
* @breif : VCVSKHandleHTTPResponse function validation
*   To test VCVSKHandleHTTPResponse function for memory allocation failure for f_vc_vsk_session.verification_code.
*   Precondition: Achieve f_vc_vsk_session.vsk_state value as VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS using
*     VCVSKEnableSkill in the same test case as current f_vc_vsk_session.vsk_stte is VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED from
*     previous test case 29.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleHTTPResponse_MemoryAllocForVerificationCode_TestNegative)
{
    HTTP_API_Slist_t header_list;
    VCTASK_MESSAGE vc_payload;
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    VC_VSK_HTTP_RequestInfo* request_info;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke([](char *dest, rsize_t dmax, const char *src, rsize_t slen) {
            strncpy(dest, src, slen);
            return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(2)
        .WillOnce(testing::Invoke([](size_t size) { return malloc(size);}))
        .WillOnce(testing::Invoke([](size_t size) { return malloc(size);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_Initialise()).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(Return(&header_list));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .WillOnce(Return(OK));

    VCVSKEnableSkill();

    // Prepare the payload for VCVSKHandleHTTPResponse
    request_info = (VC_VSK_HTTP_RequestInfo*)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    memset(request_info, 0, sizeof(VC_VSK_HTTP_RequestInfo));
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;
    vc_payload.payload = (uint32_t*)request_info;
    request_info->http_response_buffer = (char*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    strncpy(request_info->http_response_buffer, "{\"access_token\":\"test_access_token\",\
        \"redirect_uri\":\"test_redirect_uri\",\"redirect_uri\":\"test_redirect_uri\"}",
        VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VWS_ctxGet(testing::_)).WillOnce(Return(VWS_STATUS_OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(5)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(5)
        .WillOnce(Return("token_type"))
        .WillOnce(Return("access_token"))
        .WillOnce(Return("redirect_uri"))
        .WillOnce(Return("scope"))
        .WillOnce(Return("redirect_uri"));
   EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
        .WillOnce(testing::Invoke([](size_t size) { return malloc(size); }))
        .WillOnce(testing::Invoke([](size_t size) { return malloc(size);}))
        .WillOnce(Return(nullptr)); // Simulate memory allocation failure for verification_code
     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(4)
        .WillRepeatedly(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleHTTPResponse(&vc_payload);
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,VCVSK_GetState());

}


/**
* @Test Case Number: 31
* @brief : VCVSKRegisterWithRNC function validation
*   To test VCVSKRegisterWithRNC function for successful registration
* @param[in]    :  none
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKRegisterWithRNC_TestPositive)
{
    RNC_MQTT_EVO_SUBSCRIPTION_INFO captured_subscription ;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), RNC_MQTT_Evo_RegisterTopicSubscription(_))
        .Times(1)
         .WillOnce(DoAll(SaveArgPointee<0>(&captured_subscription), Return(RNC_MQTT_SUCCESS)));
    EXPECT_NE(captured_subscription.topic_type, nullptr);
    EXPECT_NE(captured_subscription.topic_type_len, NULL);
    EXPECT_NE(captured_subscription.callback, nullptr);

    VCVSKRegisterWithRNC();
}

/**
* @Test Case Number: 32
* @brief : VCVSKRegisterWithRNC function validation
*   To test VCVSKRegisterWithRNC function for registration failure
* @param[in]    :  none
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKRegisterWithRNC_TestNegative)
{
    RNC_MQTT_EVO_SUBSCRIPTION_INFO captured_subscription ;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), RNC_MQTT_Evo_RegisterTopicSubscription(_))
        .Times(1)
         .WillOnce(DoAll(SaveArgPointee<0>(&captured_subscription), Return(RNC_MQTT_ERROR)));
    ASSERT_NE(captured_subscription.topic_type, nullptr);
    ASSERT_NE(captured_subscription.topic_type_len, NULL);
    ASSERT_NE(captured_subscription.callback, nullptr);

    VCVSKRegisterWithRNC();

}

/**
* @Test Case Number: 33
* @brief : VCVSKSetAccessToken function validation
*   To test VCVSKSetAccessToken function with a valid access token
* @param[in]    :  sdk_access_token,size_t sdk_access_token_len
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKSetAccessToken_ValidToken_TestPositive)
{
    char sdk_access_token[] = "valid_access_token";
    size_t sdk_access_token_len = strlen(sdk_access_token);

    VC_STATUS status = VCVSKSetAccessToken(sdk_access_token, sdk_access_token_len);

    EXPECT_EQ(status, VC_STATUS_SUCCESS);

}

/**
* @Test Case Number: 34
* @brief : VCVSKSetAccessToken function validation
*   To test VCVSKSetAccessToken function with an empty access token
* @param[in]    :  sdk_access_token,size_t sdk_access_token_len
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKSetAccessToken_EmptyToken_TestPositive)
{
    char sdk_access_token[] = "";
    size_t sdk_access_token_len = strlen(sdk_access_token);

    VC_STATUS status = VCVSKSetAccessToken(sdk_access_token, sdk_access_token_len);

    EXPECT_EQ(status, VC_STATUS_SUCCESS);
}

/**
* @Test Case Number: 35
* @brief : VCVSKSetAccessToken function validation
*   To test VCVSKSetAccessToken function with token at maximum length
* @param[in]    :  sdk_access_token (2048 bytes), size_t sdk_access_token_len
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKSetAccessToken_MaximumLengthToken_TestPositive)
{
    std::unique_ptr<char[]> sdk_access_token;
    size_t sdk_access_token_len;
    VC_STATUS status;

    /* Create a token of exactly VSK_ACESSKEY_STR_MAX_LENGTH (2048) bytes */
    sdk_access_token = std::make_unique<char[]>(VSK_ACESSKEY_STR_MAX_LENGTH + 1);
    memset(sdk_access_token.get(), 'A', VSK_ACESSKEY_STR_MAX_LENGTH);
    sdk_access_token[VSK_ACESSKEY_STR_MAX_LENGTH] = '\0';
    sdk_access_token_len = VSK_ACESSKEY_STR_MAX_LENGTH;

    status = VCVSKSetAccessToken(sdk_access_token.get(), sdk_access_token_len);

    EXPECT_EQ(status, VC_STATUS_SUCCESS);
}

/**
* @Test Case Number: 36
* @brief : VCVSKSetAccessToken function validation
*   To test VCVSKSetAccessToken function with token at boundary (2047 bytes)
* @param[in]    :  sdk_access_token (2047 bytes), size_t sdk_access_token_len
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKSetAccessToken_BoundaryLengthToken_TestPositive)
{
    std::unique_ptr<char[]> sdk_access_token;
    size_t sdk_access_token_len;
    VC_STATUS status;

    /* Create a token of VSK_ACESSKEY_STR_MAX_LENGTH - 1 (2047) bytes */
    sdk_access_token = std::make_unique<char[]>(VSK_ACESSKEY_STR_MAX_LENGTH);
    memset(sdk_access_token.get(), 'B', VSK_ACESSKEY_STR_MAX_LENGTH - 1);
    sdk_access_token[VSK_ACESSKEY_STR_MAX_LENGTH - 1] = '\0';
    sdk_access_token_len = VSK_ACESSKEY_STR_MAX_LENGTH - 1;

    status = VCVSKSetAccessToken(sdk_access_token.get(), sdk_access_token_len);

    EXPECT_EQ(status, VC_STATUS_SUCCESS);
}

/**
* @Test Case Number: 37
* @brief : VCVSKSetAccessToken function validation
*   To test VCVSKSetAccessToken function with zero length
* @param[in]    :  sdk_access_token (valid pointer), size_t sdk_access_token_len = 0
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKSetAccessToken_ZeroLength_TestNegative)
{
    char sdk_access_token[] = "some_token";
    size_t sdk_access_token_len;
    VC_STATUS status;

    sdk_access_token_len = 0;

    /* Function does not validate zero length */
    /* snprintf with size 1 (0+1) will only copy null terminator */
    status = VCVSKSetAccessToken(sdk_access_token, sdk_access_token_len);

    EXPECT_EQ(status, VC_STATUS_SUCCESS);
}

/**
* @Test Case Number: 38
* @brief : VCVSKSetAccessToken function validation
*   To test VCVSKSetAccessToken function with mismatched length parameter
* @param[in]    :  sdk_access_token (short string), size_t sdk_access_token_len (larger than actual)
* @return       :  VC_STATUS_SUCCESS (documents current behavior when called with mismatched parameters)
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKSetAccessToken_MismatchedLength_TestNegative)
{
    char sdk_access_token[] = "short";
    size_t sdk_access_token_len;
    VC_STATUS status;

    sdk_access_token_len = 100;

    /* Function currently does not validate that sdk_access_token_len matches the actual
     * length of sdk_access_token. snprintf reads the format string until NUL byte,
     * so this doesn't cause undefined behavior, but callers should ensure consistency.
     * This test documents that VCVSKSetAccessToken returns VC_STATUS_SUCCESS even
     * with mismatched length parameters. */
    status = VCVSKSetAccessToken(sdk_access_token, sdk_access_token_len);

    EXPECT_EQ(status, VC_STATUS_SUCCESS);
}

/**
* @Test Case Number: 39
* @brief : VCVSKSetAccessToken function validation
*   To test VCVSKSetAccessToken function with token containing special characters
* @param[in]    :  sdk_access_token (with special characters), size_t sdk_access_token_len
* @return       :  VC_STATUS_SUCCESS
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKSetAccessToken_SpecialCharacters_TestPositive)
{
    char sdk_access_token[] = "token!@#$^&*()_+-={}[]|:;<>?,./~`";
    size_t sdk_access_token_len;
    VC_STATUS status;

    /* Note: '%' is excluded as it would be interpreted as a format specifier in snprintf */
    sdk_access_token_len = strlen(sdk_access_token);

    status = VCVSKSetAccessToken(sdk_access_token, sdk_access_token_len);

    EXPECT_EQ(status, VC_STATUS_SUCCESS);
}

#ifdef ENABLE_MQTT_CLIENT_SUPPORT
/**
* @Test Case Number: 40
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for Null Payload
* @param[in]    :  Null Payload
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationNullPayloadTestPositive)
{
    VCTASK_MESSAGE vc_message = {0}; // Initialize the message structure
    vc_message.payload = nullptr; // Set the payload to NULL

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::Eq(nullptr)))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);
}

/**
* @Test Case Number: 41
* @breif : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for VWS_ctxGet() failure
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotification_VWS_CtxGetTestNegative)
{
    VCTASK_MESSAGE *vc_payload = (VCTASK_MESSAGE *)malloc(sizeof(VCTASK_MESSAGE));
    vc_payload->payload = (uint32_t*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN+1);
    char *json_payload = (char *)"{\"directive\": \"test\"}";

    strncpy((char *)vc_payload->payload, json_payload, VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(Return(VWS_STATUS_FAILED));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(nullptr)); // Simulate "status not found"
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_FreeStaticP(testing::Eq(vc_payload->payload)))
        .Times(1)
        .WillOnce(testing::Invoke([vc_payload](void *ptr) {
            if(ptr != nullptr){
            free(ptr);
            }
            vc_payload->payload = nullptr; return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(vc_payload);

    EXPECT_EQ(nullptr,vc_payload->payload);

    if(vc_payload != NULL)
    {
        free(vc_payload);
        vc_payload = NULL;
    }
}

/**
* @Test Case Number: 42
* @breif : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for SYSTEMUTIL_JSON_Parse() failure
*   inside parse_json_and_extract_voice_action() method.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationJsonParseTestNegative)
{
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    VCTASK_MESSAGE *vc_payload = (VCTASK_MESSAGE *)malloc(sizeof(VCTASK_MESSAGE));
    vc_payload->payload = (uint32_t*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN+1);
    char *invalid_json_payload = (char *)"{\"directive: \"test\"}"; // Intentionally invalid JSON

    strncpy((char *)vc_payload->payload, invalid_json_payload, VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_,testing::_))
         .WillOnce(Return(nullptr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    //Mock VC_FreeStaticP to call free standard library function
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([vc_payload](void *ptr)
            {if(ptr != nullptr){
                free(ptr);
            }
            vc_payload->payload = nullptr; return SYSTEM_STATUS_OK;}));

    VCVSKHandleMQTTNotification(vc_payload);

    EXPECT_EQ(nullptr,vc_payload->payload);

    if(vc_payload != NULL)
    {
        free(vc_payload);
        vc_payload = NULL;
    }
}

/**
* @Test Case Number: 43
* @breif : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for Voice action not found in json payload
*   inside parse_json_and_extract_voice_action() method.
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationVoiceActionNotFoundInPayloadTestNegative)
{
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    VCTASK_MESSAGE *vc_payload = (VCTASK_MESSAGE *)malloc(sizeof(VCTASK_MESSAGE));
    vc_payload->payload = (uint32_t*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN+1);
    char *invalid_json_payload = (char *)"{\"invalid\": \"test\"}"; // Intentionally invalid JSON

    strncpy((char *)vc_payload->payload, invalid_json_payload, VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_,testing::_))
        .Times(2)
        .WillOnce(Return(nullptr)) // Simulate "Voice action not found"
        .WillOnce(Return(nullptr)); //Stimulate "status not found"
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    //Mock VC_FreeStaticP to call free standard library function
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([vc_payload](void *ptr)
            {if(ptr != nullptr){
                free(ptr);
            }
            vc_payload->payload = nullptr; return SYSTEM_STATUS_OK;}));

    VCVSKHandleMQTTNotification(vc_payload);

    EXPECT_EQ(nullptr,vc_payload->payload);

    if(vc_payload != NULL)
    {
        free(vc_payload);
        vc_payload = NULL;
    }
}

/**
* @Test Case Number: 44
* @breif : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for Source not found in json payload
*   inside parse_json_and_extract_voice_action() method.
*   Consider alexa_payload.result as VC_VSK_ACTION_RESULT_NONE
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationMissingSourceInPyldTestNegative)
{
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item voice_action_json_object;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    VCTASK_MESSAGE *vc_payload = (VCTASK_MESSAGE *)malloc(sizeof(VCTASK_MESSAGE));
    vc_payload->payload = (uint32_t*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN+1);
    char *invalid_json_payload = (char *)"{\"voiceAction\": {\"name\": \"test\"}}"; // Intentionally invalid JSON

    strncpy((char *)vc_payload->payload, invalid_json_payload, VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_,testing::_))
        .Times(3)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))// Simulate "Voice action found"
        .WillOnce(Return(nullptr)) // Simulate "source not  found"
        .WillOnce(Return(nullptr)); //Stimulate "status not found"
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
       .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([vc_payload](void *ptr)
            {if(ptr != nullptr){
                free(ptr);
            }
            vc_payload->payload = nullptr; return SYSTEM_STATUS_OK;}));

    VCVSKHandleMQTTNotification(vc_payload);

    EXPECT_EQ(nullptr,vc_payload->payload);

    if(vc_payload != NULL)
    {
        free(vc_payload);
        vc_payload = NULL;
    }
}

/**
* @Test Case Number: 45
* @breif : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for "name" not found in json payload
*   inside parse_json_and_extract_voice_action() method.
*   Consider alexa_payload.result as VC_VSK_ACTION_RESULT_NONE
* @param[in]    :  payload
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationMissingNameInPyloadTestNegative)
{
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item voice_action_json_object;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    VCTASK_MESSAGE *vc_payload = (VCTASK_MESSAGE *)malloc(sizeof(VCTASK_MESSAGE));
    vc_payload->payload = (uint32_t*)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN+1);
    char *invalid_json_payload = (char *)"{\"voiceAction\": {\"source\": \"Alexa.PowerController\"}}"; // Intentionally invalid JSON

    strncpy((char *)vc_payload->payload, invalid_json_payload, VC_VSK_MAX_VWS_SPECIFIC_STR_LEN + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_,testing::_))
        .Times(4)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))// Simulate "Voice action found"
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object)) // Simulate "source" found
        .WillOnce(Return(nullptr)) //Stimulate "name" not found
        .WillOnce(Return(nullptr)); //Stimulate "status not found"
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .WillOnce(Return("Alexa.PowerController"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
       .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([vc_payload](void *ptr)
            {if(ptr != nullptr){
                free(ptr);
            }
            vc_payload->payload = nullptr; return SYSTEM_STATUS_OK;}));

    VCVSKHandleMQTTNotification(vc_payload);

    EXPECT_EQ(nullptr,vc_payload->payload);

    if(vc_payload != NULL)
    {
        free(vc_payload);
        vc_payload = NULL;
    }
}

/**
* @Test Case Number: 46 to 51
* @breif : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function using paramterized suite for different MQTT status  json payload
*   Consider alexa_payload.result as VC_VSK_ACTION_RESULT_NONE
* @param[in]    :  payload
* @return       :  none
**/

TEST_P(VCVSKHandleMQTTNotification_MQTT_StatusPayloadTest, VCVSKHandleMQTTNotification_MQTTStatusPayloadTest)
{
    const char* json_payload = std::get<0>(GetParam());
    VC_MQTT_CONNECT_ERROR expected_error = std::get<1>(GetParam());

    const char* expected_notify_string = std::get<2>(GetParam());
    SYSTEMUTIL_JSON_Item json_root_object;
    SYSTEMUTIL_JSON_Item item_json_object;
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;

    vc_message.payload = (uint32_t*)malloc(sizeof(json_payload) + 1);
    strncpy((char*)vc_message.payload, json_payload,sizeof(json_payload) +1);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
    .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
      .Times(2)
      .WillOnce(Return(nullptr))// first time it will search for "voiceAction"
      .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));//second time it will search for status object
  EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
      .Times(1)
      .WillOnce(Invoke([json_payload](SYSTEMUTIL_JSON_Item item) {
          if (strstr(json_payload, "MQTT_CONNECT_SUCCESS")) return "MQTT_CONNECT_SUCCESS";
          if (strstr(json_payload, "MQTT_CONNECT_FAILURE")) return "MQTT_CONNECT_FAILURE";
          if (strstr(json_payload, "MQTT_CERT_DOWNLOAD_FAILED")) return "MQTT_CERT_DOWNLOAD_FAILED";
          if (strstr(json_payload, "MQTT_CERT_REVOKED")) return "MQTT_CERT_REVOKED";
          if (strstr(json_payload, "MQTT_RETRY_IN_PROGRESS")) return "MQTT_RETRY_IN_PROGRESS";
          if (strstr(json_payload, "invalid_string")) return "invalid_string";
          return "";
      }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](const char *str, size_t maxsize) {
          return strnlen(str, maxsize); }));

    if (strstr(json_payload, "invalid_string") == nullptr)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_SetState(testing::_))
           .Times(1);
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_NotifytoIUXclients(testing::_))
            .Times(1)
            .WillOnce(Invoke([expected_notify_string](const char* notify_string) {
            EXPECT_STREQ(notify_string, expected_notify_string);
        }));
    } else
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_SetState(testing::_))
            .Times(0);
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_NotifytoIUXclients(testing::_))
            .Times(0);
    }
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);

    if (strstr(json_payload, "invalid_string") == nullptr)
    {
        EXPECT_EQ(VCVSK_GetMqttConnectError(), expected_error);
    }
}

/**
* @Test Case Number: 52,53
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload.
*   payload:"{\"voiceAction\":{\"name\":\"TurnOn\",\"source\":\"Alexa.PowerController\"}}"
*   payload:"{\"voiceAction\":{\"name\":\"TurnOff\",\"source\":\"Alexa.PowerController\"}}"
* @param[in]    :  paylaod
* @return       :  none
**/
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
TEST_P(VCVSKHandleMQTTNotificationPowerControllerPyldTest, VCVSKHandleMQTTNotificationPowerControllerSourcePyldTest)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object;
    const char* json_payload = std::get<0>(GetParam());
    OPERATING_MODES stb_mode =std::get<1>(GetParam()); // Simulate Standby mode
    PL_KEY_HCI captured_payload_down ;
    PL_KEY_HCI captured_payload_up;
    vc_message.payload = (uint32_t*)malloc(sizeof(json_payload) + 1);
    ASSERT_NE(vc_message.payload, nullptr);

    strncpy((char*)vc_message.payload, json_payload, sizeof(json_payload) + 1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(3) // Once for voiceAction, once for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)); //for name;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.PowerController")) // for source
        .WillOnce(Invoke([json_payload](SYSTEMUTIL_JSON_Item item)
        {
            if (strstr(json_payload, "TurnOn")) return "TurnOn";
            if (strstr(json_payload, "TurnOff")) return "TurnOff";
            return "";
        })); //for name
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_mode),Return(OK)));
    //Mocks for post_key_to_core
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        OSQPostToCore(testing::_, testing::_, testing::_))
        .Times(2)
        .WillOnce([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI * payload_down = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(payload_down, nullptr);  // Ensure payload is not null
            captured_payload_down =*payload_down;
            return 0;
        })
        .WillOnce([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *payload_up = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(payload_up, nullptr);  // Ensure payload is not null
            captured_payload_up = *payload_up;
            return 0;
        });
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);

    EXPECT_EQ(captured_payload_up.key_event, HDI_EV_IR_KEY_STANDBY);

}

/**
* @Test Case Number: 54
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload.
*   payload:"{\"voiceAction\":{\"name\":\"TurnOff\",\"source\":\"Alexa.PowerController\"}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotification_ENGAPISysGetSTBOpertingModeFailTestNegative)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object;
    OPERATING_MODES stb_mode = NORMAL_MODE; // Simulate Standby mode
    const char* payload_str = "{\"voiceAction\":{\"name\":\"TurnOff\",\"source\":\"Alexa.PowerController\"}}";
    size_t payload_len = strlen(payload_str);

    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(4) // Once for voiceAction, once for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) //for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)); //for staus not found;
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.PowerController")) // for source
        .WillOnce(Return("TurnOff")); //for name

    // Mocks for map_action_to_hdi_key
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
    ENGAPISystemGetSTBOpertingMode(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_mode),Return(NOT_OK)));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);
}
#endif// ENABLE_VSK_EVENT_TO_KEY_MAP

/**
* @Test Case Number: 55,56,57,58,59
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for PlaybackController FF/Rewind/Pause/Stop/REWIND payloads.
*   payload:"{\"voiceAction\":{\"name\":\"FastForward\",\"source\":\"Alexa.PlaybackController\"}}"
*   payload:"{\"voiceAction\":{\"name\":\"Rewind\",\"source\":\"Alexa.PlaybackController\"}}"
*   payload:"{\"voiceAction\":{\"name\":\"Pause\",\"source\":\"Alexa.PlaybackController\"}}"
*   payload:"{\"voiceAction\":{\"name\":\"Stop\",\"source\":\"Alexa.PlaybackController\"}}"
*   payload:"{\"voiceAction\":{\"name\":\"REWIND\",\"source\":\"Alexa.PlaybackController\"}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_P(VCVSKHandleMQTTNotificationPlybckControllerPyldTest, VCVSKHandleMQTTNotificationPlybckControllerSourcePyldTestPositive)
{
    const char* json_payload =std::get<0>(GetParam());
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item item_json_object;
    SYSTEMUTIL_JSON_Item voice_action_json_object;
    SYSTEMUTIL_JSON_Item json_root_object;
    PL_KEY_HCI captured_payload_key_up;
    PL_KEY_HCI captured_payload_key_down;
    vc_message.payload = (uint32_t*)malloc(sizeof(json_payload) + 1);
    strncpy((char*)vc_message.payload, json_payload,sizeof(json_payload) +1);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));

#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    if (strstr(json_payload, "REWIND") == nullptr) {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
            .Times(3)
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object)) // for voice_action
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)); //for name
    }
    else
#endif
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
            .Times(2)
            .WillRepeatedly(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(4)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object)) // for voiceAction
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)); // For scan_empty_object_level1 payload object
    }
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.PlaybackController"))
        .WillOnce(Invoke([json_payload](SYSTEMUTIL_JSON_Item item) {
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
            if (strstr(json_payload, "FastForward")) return "FastForward";
            if (strstr(json_payload, "Rewind")) return "Rewind";
            if (strstr(json_payload, "Pause")) return "Pause";
            if (strstr(json_payload, "Stop")) return "Stop";
#endif
            if (strstr(json_payload, "REWIND")) return "REWIND";
            return "";
        }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .WillRepeatedly(Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize);
        }));
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    if (strstr(json_payload, "REWIND") == nullptr)//Not expecting OSQPostToCore() to be called  for "REWIND"
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), OSQPostToCore(testing::_, testing::_, testing::_))
            .Times(2)
            .WillOnce([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *saved_payload = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(saved_payload, nullptr);  // Ensure payload is not null
            captured_payload_key_up = *saved_payload;
            return 0;
        })
        .WillOnce([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *saved_payload = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(saved_payload, nullptr);  // Ensure payload is not null
            captured_payload_key_down = *saved_payload;
            return 0;
        });
    }
#endif
    if (strstr(json_payload, "REWIND") != nullptr)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_AddItem(testing::_, testing::_, testing::_))
            .Times(1);
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_PrintUnformatted(testing::_,testing::_))
            .Times(1)
            .WillOnce(Return((char*)vc_message.payload));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_HandleAVSNotification(testing::_))
            .Times(1);
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
            .Times(2);
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
            .Times(2)
            .WillOnce(Return(SYSTEM_STATUS_OK))
            .WillOnce(Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));
    }
    else
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
            .WillOnce(Return(SYSTEM_STATUS_OK));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
            .Times(1)
            .WillOnce(Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));
    }
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    VCVSKHandleMQTTNotification(&vc_message);

#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    // Validate the payload.key_event
    if (strstr(json_payload, "FastForward")) {
        EXPECT_EQ(captured_payload_key_up.key_event, HDI_EV_IR_KEY_FASTFORWARD);
    } else if (strstr(json_payload, "Rewind")) {
        EXPECT_EQ(captured_payload_key_up.key_event, HDI_EV_IR_KEY_REWIND);
    }
    else if (strstr(json_payload, "Pause")) {
        EXPECT_EQ(captured_payload_key_up.key_event, HDI_EV_IR_KEY_PAUSE);
    } else if (strstr(json_payload, "Stop")) {
        EXPECT_EQ(captured_payload_key_up.key_event, HDI_EV_IR_KEY_STOP);
    }
#endif

    if (strstr(json_payload, "REWIND")) {
        /*As "REWIND" sets alexa.result to VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
        instead of VC_VSK_ACTION_RESULT_KEY_PRESS and no key event is set, so left empty */
     }
}

/**
* @Test Case Number: 60
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload.
*   payload:"{\"voiceAction\":{\"name\":\"Play\",\"source\":\"Alexa.PlaybackController\"}}"
* @param[in]    :  paylaod
* @return       :  none
**/
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationPlybkControllerPlayPyldTestPositive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object;
    const char* payload_str = "{\"voiceAction\":{\"name\":\"Play\",\"source\":\"Alexa.PlaybackController\"}}";
    size_t payload_len = strlen(payload_str);
    PL_KEY_HCI captured_payload;

    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(3) // Once for voiceAction, once for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)); //for name

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(7)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.PlaybackController")) // for source
        .WillOnce(Return("Play")); //for name

    //Mocks for post_key_to_core
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        OSQPostToCore(testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *saved_payload = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(saved_payload, nullptr);  // Ensure payload is not null
            captured_payload = *saved_payload;
            return 0;
        }); // Times 2 because of KEY_DOWN and KEY_UP

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);

    EXPECT_EQ(captured_payload.key_event,HDI_EV_IR_KEY_PAUSE);
}

/**
* @Test Case Number: 61
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for invalid payload.
*   payload:"{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\"}}"
* @param[in]    :  paylaod
* @return       :  none
**/
TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationSpeakerNoPyldObjectTestNegative)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object; //item_json_object is NULL to simulate missing payload
    const char* payload_str = "{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\"}}";
    size_t payload_len = strlen(payload_str);

    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(5)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))//Once for voiceAction
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) //for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)) // Simulate missing payload item in map_volume_action_to_hdi_key()
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)); // Stimulate status object not found

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.Speaker"))
        .WillOnce(Return("SetMute"));

    //Mocks for SYSTEMUTIL_JSON_Item_Delete
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
    SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);

    //Mocks for VWS_ctxRelease
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);

}

/**
* @Test Case Number: 62
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for invalid payload.
*   payload:"{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationSpeakerPyldObjectEmptyTestNegative)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object,payload_json_object ;
    const char* payload_str = "{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{}}";
    size_t payload_len = strlen(payload_str);

    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(6)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))//Once for voiceAction
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) //for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for payload object
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)) // Stimulate VC_VSK_JSON_MUTE object not found
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)); // Stimulate status object not found
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.Speaker"))
        .WillOnce(Return("SetMute"));

     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);

     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);

}


/**
* @Test Case Number: 63
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload.
*   payload:"{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":false}}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationSpeakerMuteFalsePyldTestPositive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object,payload_json_object ;
    const char* payload_str = "{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":false}}}";

    size_t payload_len = strlen(payload_str);
    BOOLEAN stb_is_mute =(BOOLEAN)FALSE;
    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(6)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))//Once for voiceAction
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) //for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for payload object
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for mute object
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)); // Stimulate status object not found

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.Speaker"))
        .WillOnce(Return("SetMute"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetBool(testing::_))
        .WillOnce(Return(false)); // Mock payload_is_mute as false
    //Alexa.result will be set as VC_VSK_ACTION_RESULT_NONE
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_is_mute),Return(OK)));
     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);

     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);

}

/**
* @Test Case Number: 64
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload.
*   payload:"{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":true}}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationSpeakerMuteTruePyldTestPositive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object,payload_json_object ;
    const char* payload_str = "{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":true}}}";
    size_t payload_len = strlen(payload_str);
    BOOLEAN stb_is_mute =(BOOLEAN)FALSE;
    PL_KEY_HCI captured_payload;

    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(5)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))//Once for voiceAction
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) //for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for payload object
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));// for mute object
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.Speaker"))
        .WillOnce(Return("SetMute"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetBool(testing::_))
        .WillOnce(Return(true)); //mute object as true
    //Alexa.result will be set as VC_VSK_ACTION_RESULT_KEY_PRESS
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_is_mute),Return(OK)));
    //Mocks for post_key_to_core
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        OSQPostToCore(testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *saved_payload = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(saved_payload, nullptr);  // Ensure payload is not null
            captured_payload = *saved_payload;
            return 0;
        }); // Times 2 because of KEY_DOWN and KEY_UP

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);
    EXPECT_EQ(captured_payload.key_event,HDI_EV_IR_KEY_MUTE);

}

/**
* @Test Case Number: 65
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload.
*   payload:"{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":true}}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationSpeaker_STBMuteTruePlydTestPositive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object,payload_json_object ;
    const char* payload_str = "{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":true}}}";
    size_t payload_len = strlen(payload_str);
    BOOLEAN stb_is_mute =(BOOLEAN)TRUE;
    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);

    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(6)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))//Once for voiceAction
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) //for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for payload object
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object))// for mute object
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)); // Stimulate status object not found
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.Speaker"))
        .WillOnce(Return("SetMute"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetBool(testing::_))
        .WillOnce(Return(true)); //mute object as true
    //Alexa.result will be set as VC_VSK_ACTION_RESULT_NONE
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
    ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_is_mute),Return(OK))); // Return True
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);

}

/**
* @Test Case Number: 66
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload.
*   payload:"{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":false}}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationSpeaker_STBMuteTruePlydTest_2_Positive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item json_root_object, voice_action_json_object, item_json_object,payload_json_object ;
    const char* payload_str = "{\"voiceAction\":{\"name\":\"SetMute\",\"source\":\"Alexa.Speaker\",\"payload\":{\"mute\":false}}}";
    size_t payload_len = strlen(payload_str);
    BOOLEAN stb_is_mute =(BOOLEAN)TRUE;
    PL_KEY_HCI captured_payload;
    vc_message.payload = (uint32_t*)malloc(payload_len + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, payload_str, payload_len + 1);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(1)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(5)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object))//Once for voiceAction
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for source
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) //for name
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object)) // for payload object
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&item_json_object));// for mute object
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3)
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.Speaker"))
        .WillOnce(Return("SetMute"));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetBool(testing::_))
        .Times(1)
        .WillOnce(Return(false)); //mute object as false
    //Alexa.result will be set as VC_VSK_ACTION_RESULT_KEY_PRESS
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        ENGAPISystemGetMuteState(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(stb_is_mute),Return(OK))); // Return True
    //Mocks for post_key_to_core
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        OSQPostToCore(testing::_, testing::_, testing::_))
        .Times(2)
        .WillRepeatedly([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *saved_payload = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(saved_payload, nullptr);  // Ensure payload is not null
            captured_payload = *saved_payload;
            return 0;
    }); // Times 2 because of KEY_DOWN and KEY_UP
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *ptr) { free(ptr); return SYSTEM_STATUS_OK; }));

    VCVSKHandleMQTTNotification(&vc_message);
    EXPECT_EQ(captured_payload.key_event,HDI_EV_IR_KEY_MUTE);
}

#endif // ENABLE_VSK_EVENT_TO_KEY_MAP

/**
* @Test Case Number: 67, 68
* @brief : VCVSKHandleMQTTNotification function validation
*   To test paramterized suite VCVSKHandleMQTTNotification function for Speaker source  different payloads.
*   payload:"{\"voiceAction\":{\"name\":\"SetVolume\",\"source\":\"Alexa.Speaker\",\"payload\":{\"Volume\":50}}}"
*   payload:"{\"voiceAction\":{\"name\":\"AdjustVolume\",\"source\":\"Alexa.Speaker\",\"payload\":{\"Volume\":20,\"volumeDefault\":true}}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_P(VCVSKHandleMQTTNotificationSpeakerSourcePyldTest, VCVSKHandleMQTTNotificationSpeakerPyldTestPositive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item *json_root_object = NULL;
    SYSTEMUTIL_JSON_Item *json_command_root_object = NULL;
    SYSTEMUTIL_JSON_Item voice_action_json_object, item_json_object,source_json_object;
    SYSTEMUTIL_JSON_Item name_json_object,payload_json_object;
    const char* json_payload =std::get<0>(GetParam());
    const char* expected_json_str = std::get<1>(GetParam());
    char * jsonstr= strdup(expected_json_str);

    vc_message.payload = (uint32_t*)malloc(sizeof(json_payload) + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, json_payload, sizeof(json_payload) + 1);

    json_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_root_object, nullptr);

    json_command_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_command_root_object, nullptr);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(2)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)json_root_object))
        // Added below when Alexa.result value is set as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
        .WillOnce(Invoke([json_command_root_object](const char* key,SYSTEMUTIL_CTX_Context ctx) {
            EXPECT_STREQ(key, "{\"command\":\"VSKCOMMAND\"}"); // Validate the key
            EXPECT_NE(ctx, nullptr); // Ensure the ctx is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)json_command_root_object);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(8)
    // voice_action object validation
        .WillOnce(Invoke([voice_action_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "voice_action"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&voice_action_json_object);}))
         //source item validation
        .WillOnce(Invoke([source_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "source"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&source_json_object);}))

         // name item validation
        .WillOnce(Invoke([name_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "name"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&name_json_object);}))

         // payload object validation
        .WillOnce(Invoke([payload_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "payload"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&payload_json_object);}))

     // Returning null for channel object level2 validation
        .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "channel"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

     // Returning null for channelmetadata object level2 validation
        .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "channelMetadata"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

    // Returning null for entities object level2 validation
       .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
           EXPECT_STREQ(key, "entities"); // Validate the key
           EXPECT_NE(item, nullptr); // Ensure the item is not null
           return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

   // Returning null for channel object level1 validation
      .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
          EXPECT_STREQ(key, "channel"); // Validate the key
          EXPECT_NE(item, nullptr); // Ensure the item is not null
          return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.Speaker"))
        .WillOnce(Invoke([json_payload](SYSTEMUTIL_JSON_Item item) {
            if (strstr(json_payload, "SetVolume")) return "SetVolume";
            if (strstr(json_payload, "AdjustVolume")) return "AdjustVolume";
            return "";
        }));
    //Alexa.result will be set as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetType(testing::_))
        .Times(1)
        .WillOnce(Return(SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT));
    if (strstr(json_payload, "SetVolume"))
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Array_GetSize(testing::_))
        .Times(1)
        .WillOnce(Return(1)); //Return size as 1
    }
    else if (strstr(json_payload, "AdjustVolume"))
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Array_GetSize(testing::_))
        .Times(1)
        .WillOnce(Return(2)); //Return size as 2
    }
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_AddItem(testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_PrintUnformatted(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(jsonstr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_HandleAVSNotification(testing::_))
        .Times(1)
        .WillOnce(Invoke([expected_json_str](char * json_str) {
        // Validate whether captured json_str matches expected json payload.
         EXPECT_STREQ(json_str, expected_json_str);
         return 0;
        }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(2);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillOnce(Invoke([&jsonstr](void * ptr){
           free (jsonstr);
           jsonstr = NULL;
           return(SYSTEM_STATUS_OK);
        }))
        .WillOnce(Invoke([&vc_message](void *ptr){
         if(ptr != nullptr){
            free(ptr);
         }
         vc_message.payload = nullptr; return SYSTEM_STATUS_OK;}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    VCVSKHandleMQTTNotification(&vc_message);

    EXPECT_EQ(nullptr,jsonstr);
    EXPECT_EQ(nullptr,vc_message.payload);

    if(json_root_object)
    {
        free(json_root_object);
        json_root_object = nullptr;
    }
    if(json_command_root_object)
    {
        free(json_command_root_object);
        json_command_root_object = nullptr;
    }

}

/**
* @Test Case Numbers : 64,65,66,67,68,69,70,71
* @brief : VCVSKHandleMQTTNotification function validation
*   To test paramterized suite VCVSKHandleMQTTNotification function for KeypadController source  different payloads.
*  for eg: payload:"{\"voiceAction\":{\"name\":\"SendKeystroke\",\"source\":\"Alexa.KeypadController\",\"payload\":{\"keystroke\":"SELECT"}}}"
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_P(VCVSKHandleMQTTNotificationKeypdControllerSourceTest, VCVSKHandleMQTTNotificationKeypdControllerPyldTestPositive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item *json_root_object =NULL;
    SYSTEMUTIL_JSON_Item *json_command_root_object = NULL;
    SYSTEMUTIL_JSON_Item voice_action_json_object;
    SYSTEMUTIL_JSON_Item name_json_object;
    SYSTEMUTIL_JSON_Item keystroke_json_object;
    PL_KEY_HCI captured_payload_key_up,captured_payload_key_down;
    const char* json_payload =std::get<0>(GetParam());
    const char* expected_json_str = std::get<1>(GetParam());
    char * jsonstr= strdup(expected_json_str);

    vc_message.payload = (uint32_t*)malloc(sizeof(json_payload) + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, json_payload, sizeof(json_payload) + 1);

    json_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_root_object, nullptr);
    json_command_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_command_root_object, nullptr);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));

    // Adding check to set expectations based on keystroke value and alexa.result value.
    if (strstr(json_payload, "INFO") || strstr(json_payload, "MORE"))
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
            .Times(2)
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)json_root_object))
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)json_command_root_object));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
            .Times(6)
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object)) // voiceAction
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&name_json_object)) // name
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&keystroke_json_object)) // Sendkeystroke
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&keystroke_json_object)) // payload
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&keystroke_json_object)) // keystroke
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)nullptr)); // scan_empty_object_level1 return nullptr to break the loop
    }
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    else
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&json_root_object));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
            .Times(5)
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&voice_action_json_object)) // voiceAction
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&name_json_object)) // name
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&keystroke_json_object)) // Sendkeystroke
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&keystroke_json_object)) // payload
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)&keystroke_json_object)); // keystroke
    }
#endif
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(3)
        .WillOnce(Return("Alexa.KeypadController"))
        .WillOnce(Return("SendKeystroke"))
        .WillOnce(Invoke([json_payload](SYSTEMUTIL_JSON_Item item) {
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
            if (strstr(json_payload, "SELECT")) return "SELECT";
            if (strstr(json_payload, "UP")) return "UP";
            if (strstr(json_payload, "DOWN")) return "DOWN";
            if (strstr(json_payload, "LEFT")) return "LEFT";
            if (strstr(json_payload, "RIGHT")) return "RIGHT";
            if (strstr(json_payload, "BACK")) return "BACK";
#endif
            if (strstr(json_payload, "INFO")) return "INFO";
            if (strstr(json_payload, "MORE")) return "MORE";
            return "";
        }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));
    /*Alexa.result will be set as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
    when Setkeystroke = "INFO" or "MORE" so adding below expect_calls */
    if (strstr(json_payload, "INFO") || strstr(json_payload, "MORE"))
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_AddItem(testing::_, testing::_, testing::_))
            .Times(1);
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_PrintUnformatted(testing::_,testing::_))
            .Times(1)
            .WillOnce(Return(jsonstr));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_HandleAVSNotification(testing::_))
            .Times(1)
            .WillOnce(Invoke([expected_json_str](char * json_str) {
            // Validate whether captured json_str matches expected json payload.
             EXPECT_STREQ(json_str, expected_json_str);
             return 0;
            }));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
            .Times(2);
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
            .Times(2)
            .WillOnce(Invoke([&jsonstr](void * ptr){
               free (jsonstr);
               jsonstr = NULL;
               return(SYSTEM_STATUS_OK);
            }))
            .WillOnce(Invoke([&vc_message](void *ptr){
             if(ptr != nullptr){
                free(ptr);
             }
             vc_message.payload = nullptr; return SYSTEM_STATUS_OK;}));
    }
#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    else
    {
        //Capture key_event value
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            OSQPostToCore(testing::_, testing::_, testing::_))
            .Times(2)
            .WillOnce([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *saved_payload = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(saved_payload, nullptr);  // Ensure payload is not null
            captured_payload_key_up = *saved_payload;
            return 0;
         })
            .WillOnce([&](ULONG event, void* payload, USHORT payload_size) {
            PL_KEY_HCI *saved_payload = static_cast<PL_KEY_HCI*>(payload); // Cast void* to struct pointer
            EXPECT_NE(saved_payload, nullptr);  // Ensure payload is not null
            captured_payload_key_down = *saved_payload;
            return 0;
         });
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
            .WillOnce(Return(SYSTEM_STATUS_OK));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
            .Times(1)
            .WillOnce(Invoke([&vc_message](void *ptr) {
            if(ptr != nullptr){
                free(ptr);
            }
            vc_message.payload = nullptr; return SYSTEM_STATUS_OK;
            }));
    }
#endif
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    VCVSKHandleMQTTNotification(&vc_message);

#ifdef ENABLE_VSK_EVENT_TO_KEY_MAP
    if (strstr(json_payload, "SELECT")) {
        EXPECT_EQ(captured_payload_key_down.key_event, HDI_EV_IR_KEY_SELECT);
    } else if (strstr(json_payload, "UP")) {
        EXPECT_EQ(captured_payload_key_down.key_event, HDI_EV_IR_KEY_UP);
    } else if (strstr(json_payload, "DOWN")) {
        EXPECT_EQ(captured_payload_key_down.key_event, HDI_EV_IR_KEY_DOWN);
    } else if (strstr(json_payload, "LEFT")) {
        EXPECT_EQ(captured_payload_key_down.key_event, HDI_EV_IR_KEY_LEFT);
    } else if (strstr(json_payload, "RIGHT")) {
        EXPECT_EQ(captured_payload_key_down.key_event, HDI_EV_IR_KEY_RIGHT);
    } else if (strstr(json_payload, "BACK")) {
        EXPECT_EQ(captured_payload_key_down.key_event, HDI_EV_IR_KEY_CANCEL);
    }
#endif

    EXPECT_EQ(nullptr,vc_message.payload);

    if (strstr(json_payload, "INFO") || strstr(json_payload, "MORE")) {
        EXPECT_EQ(nullptr,jsonstr);
    }

    if(json_root_object)
    {
        free(json_root_object);
        json_root_object = nullptr;
    }
    if(json_command_root_object)
    {
        free(json_command_root_object);
        json_command_root_object = nullptr;
    }
}


/**
* @Test Case Numbers : 72,73
* @brief : VCVSKHandleMQTTNotification function validation
*   To test paramterized suite VCVSKHandleMQTTNotification function for ChannelController source  different payloads.
* Test case case 72: Negative test case for SYSTEMUTIL_JSON_Object_RemoveItemfailure to keep empty channelmetadata
      object in json payload based on param 1 value of testing values
* Test case case 73: Positive test case for SYSTEMUTIL_JSON_Object_RemoveItem success to remove empty channelmetadata
      object in json payload based on param 1 value of testing values
* @param[in]    :  paylaod
* @return       :  none
**/

class VCVSKHandleMQTTNotificationChannelControllerSourceTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char*, const char*,bool>>
{
};

INSTANTIATE_TEST_SUITE_P(
    VCVSKHandleMQTTNotificationChannelControllerTests,
    VCVSKHandleMQTTNotificationChannelControllerSourceTest,
    ::testing::Values(
    std::make_tuple( // keep empty channelmetadata object
     R"({"voice_action":{"source":"Alexa.ChannelController","name":"ChangeChannel",\
    "payload":{"channel":{"uri":"entity://provider/channel_num/200","number":"200"},"channelMetadata":{} }}})",
    "{\"command\":\"VSKCOMMAND\", \"voice_action\":{\"source\":\"Alexa.ChannelController\",\"name\":\"ChangeChannel\",\
    \"payload\":{\"channel\":{\"uri\":\"entity://provider/channel_num/200\",\"number\":\"200\"},\"channelMetadata\":{}}}}",
        false // removeEmpty
    ),
    std::make_tuple( // Remove empty channelmetadata object
     R"({"voice_action\":{"source\":"Alexa.ChannelController","name":"ChangeChannel",\
      "payload":{"channel":{"uri":"entity://provider/channel_num/200","number":"200"},"channelMetadata":{} }}})",
     "{\"command\":\"VSKCOMMAND\", \"voice_action\":{\"source\":\"Alexa.ChannelController\",\"name\":\"ChangeChannel\",\
      \"payload\":{\"channel\":{\"uri\":\"entity://provider/channel_num/200\",\"number\":\"200\"}}}}",
        true // removeEmpty
    ))
);


TEST_P(VCVSKHandleMQTTNotificationChannelControllerSourceTest, VCVSKHandleMQTTNotificationChannelControllerPyldTestsSuite)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item *json_root_object = NULL;
    SYSTEMUTIL_JSON_Item *json_command_root_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    SYSTEMUTIL_JSON_Item voice_action_json_object = NULL;
    SYSTEMUTIL_JSON_Item name_json_object =NULL;
    SYSTEMUTIL_JSON_Item source_json_object = NULL;
    SYSTEMUTIL_JSON_Item payload_json_object = NULL;

    const char* json_payload = std::get<0>(GetParam());
    const char* expected_json_str = std::get<1>(GetParam());
    bool removeEmptyobject =  std::get<2>(GetParam());
    char * jsonstr= strdup(expected_json_str);

    vc_message.payload = (uint32_t*)malloc(strlen(json_payload) + 1);
    strncpy((char*)vc_message.payload, json_payload, strlen(json_payload) + 1);

    json_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_root_object, nullptr);

    json_command_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_command_root_object, nullptr);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx), Return(VWS_STATUS_OK)));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(2)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag*)json_root_object))
        .WillOnce(Invoke([json_command_root_object](const char* key,SYSTEMUTIL_CTX_Context ctx) {
            EXPECT_STREQ(key, "{\"command\":\"VSKCOMMAND\"}"); // Validate the key
            EXPECT_NE(ctx, nullptr); // Ensure the ctx is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)json_command_root_object);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(10)
       // voice_action object
        .WillOnce(Invoke([voice_action_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "voice_action"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)&voice_action_json_object);}))
        //source item
        .WillOnce(Invoke([source_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "source"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)&source_json_object);}))

        // name item
        .WillOnce(Invoke([name_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "name"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)&name_json_object);}))

        // payload object validation
        .WillOnce(Invoke([payload_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "payload"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)&payload_json_object);}))

        // channel object level2 validation
        .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "channel"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)&item_json_object);}))

        // Returning null for level3 object validation as no externalIds item present
        .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "externalIds"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

        // for channelmetadata object level2 validation
        .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "channelMetadata"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)&item_json_object);}))

        // Returning null for level3 validation of externalIds
        .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "externalIds"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

        // returning null for entities level2 object validation
        .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "entities"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

         // Returning null for level1 channel object
        .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "channel"); // Validate the key
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.ChannelController"))
        .WillOnce(Return("ChangeChannel"));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    /*Adding below expect_calls for scan_empty_object() as Alexa.result will be set
     as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT */

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetType(testing::_))
        .Times(3) // 3 times for  payload object,channel object and channelmetadata object
        .WillRepeatedly(Return(SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Array_GetSize(testing::_))
        .Times(3)
        .WillOnce(Return(2)) //Return size as 2 for payload object
        .WillOnce(Return(2)) // Return size as 2 for channel object
        .WillOnce(Return(0)); // Return 0 for channelmetadata object

// Based on testing json payload data values validating the removeEmptyobject value to remove empty object or not
    if(removeEmptyobject)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_RemoveItem(testing::_,testing::_))
            .Times(1)
            .WillOnce(Return(SYSTEM_STATUS_OK));
    }
    else
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_RemoveItem(testing::_,testing::_))
            .Times(1)
            .WillOnce(Return(SYSTEM_STATUS_NOT_OK));
    }

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_AddItem(testing::NotNull(), testing::StrEq("voice_action"), testing::_))
        .Times(1)
        .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item parent, const char* key, SYSTEMUTIL_JSON_Item item) {
            EXPECT_STREQ(key, "voice_action"); // Validate the key
            return SYSTEM_STATUS_OK;}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
         SYSTEMUTIL_JSON_PrintUnformatted(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(jsonstr));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_HandleAVSNotification(testing::_))
        .Times(1)
        .WillOnce(Invoke([expected_json_str](char * json_str) {
        // Validate whether captured json_str matches expected json payload.
         EXPECT_STREQ(json_str, expected_json_str);
         return 0;
        }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(2) // one for json_root_object and json_command_root_object
        .WillRepeatedly(Return(SYSTEM_STATUS_OK));

    if(vc_sysutil_ctx)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    }

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillOnce(Invoke([&jsonstr](void * ptr){
           free (jsonstr);
           jsonstr = NULL;
           return(SYSTEM_STATUS_OK);
        }))
        .WillOnce(Invoke([&vc_message](void *ptr){
         if(ptr != nullptr){
            free(ptr);
         }
         vc_message.payload = nullptr; return SYSTEM_STATUS_OK;}));

    VCVSKHandleMQTTNotification(&vc_message);

    EXPECT_EQ(nullptr,jsonstr);
    EXPECT_EQ(nullptr,vc_message.payload);

    if(json_root_object)
    {
        free(json_root_object);
        json_root_object = nullptr;
    }
    if(json_command_root_object)
    {
        free(json_command_root_object);
        json_command_root_object = nullptr;
    }

}


/**
* @Test Case Numbers : 74,75,76,77
* @brief : VCVSKHandleMQTTNotification function validation
*   To test paramterized suite VCVSKHandleMQTTNotification function for Launchertarget source  different payloads
*    parsing for positive and negative test cases.
* Test case case 74: SYSTEMUTIL_JSON_Parse fails
* Test case case 75: Identifier missing injson payload
* Test case case 76: Settings launch target success scenario
* Test case case 77: Youtube  launch target success scenario
* @param[in]    :  paylaod
* @return       :  none
**/

class VCVSKHandleMQTTNotificationLauncherSourcePayloadTest :  public Core_4_0_VoiceController_VcVskTest,
public ::testing::WithParamInterface<std::tuple<const char *, bool,bool,const char *>>
{
};


INSTANTIATE_TEST_SUITE_P(
    VCVSKHandleMQTTNotificationLauncherPayloadTests,
    VCVSKHandleMQTTNotificationLauncherSourcePayloadTest,
    ::testing::Values(
    std::make_tuple( // Case 1 SYSTEMUTIL_JSON_Parse fails
        R"({"voice_action":{"version":1,"source":"Alexa.Launcher","name":"LaunchTarget",\
            "payload":{"name":"Settings","identifier":"amzn1.alexa-ask-target.shortcut.07395"}}})",
        true,  // SYSTEMUTIL_JSON_Parse fails
        false, // identifier missing
        "" // expected jsonstr value
        ),
    std::make_tuple( // Case 2 Identifier missing in payload
        R"({"voice_action":{"version":1,"source":"Alexa.Launcher","name":"LaunchTarget",\
            "payload":{"name":"Settings"}}})",
        false, // SYSTEMUTIL_JSON_Parse succeeds
        true, // identifier missing
        "{\"command\":\"VSKCOMMAND\",\"voice_action\":{\"version\":1,\"source\":\"Alexa.Launcher\",\
        \"name\":\"LaunchTarget\",\"payload\":{\"name\":\"Settings\"}}}" // expected jsonstr value
        ),
    std::make_tuple( // Case 3 Launchertarget with name as "Settings" success
        R"({"voice_action":{"version":1,"source":"Alexa.Launcher","name":"LaunchTarget",\
            "payload":{"name":"Settings","identifier":"amzn1.alexa-ask-target.shortcut.07395"}}})",
        false, // SYSTEMUTIL_JSON_Parse succeeds
        false, // identifier missing
        "{\"command\":\"VSKCOMMAND\",\"voice_action\":{\"version\":1,\"source\":\"Alexa.Launcher\",\
        \"name\":\"LaunchTarget\",\"payload\":{\"name\":\"Settings\",\"identifier\":\
        \"amzn1.alexa-ask-target.shortcut.07395\"}}}" // expected jsonstr value
        ),
    std::make_tuple( // Case 4 Launchertarget with name as "Youtube" success
        R"({"voice_action":{"version":1,"source":"Alexa.Launcher","name":"LaunchTarget",\
            "payload":{"name":"Youtube","identifier":"amzn1.alexa-ask-target.shortcut.07395"}}})",
        false, // SYSTEMUTIL_JSON_Parse succeeds
        false, // identifier missing
        "{\"command\":\"VSKCOMMAND\",\"voice_action\":{\"version\":1,\"source\":\"Alexa.Launcher\",\
        \"name\":\"LaunchTarget\",\"payload\":{\"name\":\"Youtube\",\"identifier\":\
        \"amzn1.alexa-ask-target.shortcut.70045\"}}}" // expected jsonstr value
        )
    )
);

TEST_P(VCVSKHandleMQTTNotificationLauncherSourcePayloadTest,VCVSKHandleMQTTNotificationLauncherSourcePayloadTestSuite)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item *json_root_object = NULL;
    SYSTEMUTIL_JSON_Item *json_command_root_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    SYSTEMUTIL_JSON_Item voice_action_json_object = NULL;
    SYSTEMUTIL_JSON_Item name_json_object =NULL;
    SYSTEMUTIL_JSON_Item source_json_object = NULL;
    SYSTEMUTIL_JSON_Item payload_json_object = NULL;

    const char* json_payload = std::get<0>(GetParam());
    bool jsonParseFailure =  std::get<1>(GetParam());
    bool identifierMissing =  std::get<2>(GetParam());
    const char* expected_json_str = std::get<3>(GetParam());
    char * jsonstr= strdup(expected_json_str);

    vc_message.payload = (uint32_t*)malloc(strlen(json_payload) + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, json_payload, strlen(json_payload) + 1);

    json_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_root_object, nullptr);
    json_command_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_command_root_object, nullptr);

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx), Return(VWS_STATUS_OK)));

    if(jsonParseFailure)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
            .Times(2)
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag*)json_root_object))
            //Returning Null ptr when Alexa.resut value is set as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag*)nullptr));
    }
    else
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
            .Times(2)
            .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag*)json_root_object))
            .WillOnce(Invoke([json_command_root_object](const char* key,SYSTEMUTIL_CTX_Context ctx) {
                EXPECT_STREQ(key, "{\"command\":\"VSKCOMMAND\"}"); // Validate the key
                EXPECT_NE(ctx, nullptr); // Ensure the ctx is not null
                return ((SYSTEMUTIL_JSON_ItemTag*)json_command_root_object);}));
    }

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strnlen_s(testing::_, testing::_))
        .WillRepeatedly(testing::Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

   /*Adding below expect_calls based on jsonParseFailure value in testing values
     param 1 as part of testsuite inside parse_json_and_extract_voice_action method and
    scan_empty_object methods.*/

    if(jsonParseFailure)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
            .Times(8)
           // voice_action object
            .WillOnce(Invoke([voice_action_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "voice_action"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&voice_action_json_object);}))
            //source item
            .WillOnce(Invoke([source_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "source"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&source_json_object);}))

            // name item
            .WillOnce(Invoke([name_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "name"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&name_json_object);}))

            // payload object validation
            .WillOnce(Invoke([payload_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "payload"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&payload_json_object);}))

            // Returning null for channel object level2 validation
            .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "channel"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

            // Returning null for channelMetadata level2 object validation
            .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "channelMetadata"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

            // Returning null for externalIds object level2 validation
            .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "entities"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

             // Returning null for level1 channel object
            .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "channel"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}));

        // Add below expectation based on SYSTEMUTIL_JSON_Parse() failure.
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Item_GetString(testing::_))
            .Times(2)
            .WillOnce(Return("Alexa.Launcher"))
            .WillOnce(Return("LaunchTarget"));
    }
    else
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
            .Times(10)
           // voice_action object
            .WillOnce(Invoke([voice_action_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "voice_action"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&voice_action_json_object);}))
            //source item
            .WillOnce(Invoke([source_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "source"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&source_json_object);}))

            // name item
            .WillOnce(Invoke([name_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "name"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&name_json_object);}))

            // payload object validation
            .WillOnce(Invoke([payload_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "payload"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&payload_json_object);}))

            // Returning null for channel object level2 validation
            .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "channel"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

            // Returning null for channelMetadata level2 object validation
            .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "channelMetadata"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

            // Returning null for externalIds object level2 validation
            .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "entities"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

             // Returning null for level1 channel object
            .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "channel"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

             // for payload object of voice_action object validation
            .WillOnce(Invoke([payload_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "payload"); // Validate the key
                return ((SYSTEMUTIL_JSON_ItemTag*)&payload_json_object);}))

             /* Returning value for "is_request_received_for_app_launch" method based on test case
              for identifier item of payload object validation */
            .WillOnce(Invoke([identifierMissing](SYSTEMUTIL_JSON_Item item, const char* key) {
                EXPECT_STREQ(key, "identifier"); // Validate the key
                if(identifierMissing)
                    return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);
                else
                   return ((SYSTEMUTIL_JSON_ItemTag*)item);
                }));

        /* Adding below expectations based on identifierMissing value in testing values
            param 2 as part of testsuite */
        if(identifierMissing)
        {
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                SYSTEMUTIL_JSON_Item_GetString(testing::_))
                .Times(2)
                .WillOnce(Return("Alexa.Launcher"))
                .WillOnce(Return("LaunchTarget"));
        }
        else
        {
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                SYSTEMUTIL_JSON_Item_GetString(testing::_))
                .Times(3)
                .WillOnce(Return("Alexa.Launcher"))
                .WillOnce(Return("LaunchTarget"))
                .WillOnce(Invoke([json_payload](SYSTEMUTIL_JSON_Item item) {
                    if(strstr(json_payload,"Youtube")) return "amzn1.alexa-ask-target.shortcut.70045";
                    if(strstr(json_payload,"Settings")) return "amzn1.alexa-ask-target.shortcut.07395";
                    return "";
                }));
        }
    }

    /*Adding below expect_calls as part of scan_empty_object() since Alexa.result will be set
     as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT */

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetType(testing::_))
        .Times(1) // for  payload object
        .WillOnce(Return(SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Array_GetSize(testing::_))
        .Times(1)
        .WillOnce(Return(2)); //Return size as 2 for payload object

    if(jsonParseFailure)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
            .Times(1)
            .WillOnce(Invoke([&vc_message](void *ptr){
             if(ptr != nullptr){
                free(ptr);
             }
             vc_message.payload = nullptr; return SYSTEM_STATUS_OK;}));
         EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
             SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
             .Times(1) // only for json_root_object
             .WillRepeatedly(Return(SYSTEM_STATUS_OK));
    }
    else
    {
       EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
           SYSTEMUTIL_JSON_Object_AddItem(testing::NotNull(), testing::StrEq("voice_action"), testing::_))
           .Times(1)
           .WillOnce(Invoke([jsonParseFailure](SYSTEMUTIL_JSON_Item parent,
                    const char* key, SYSTEMUTIL_JSON_Item item) {
               EXPECT_STREQ(key, "voice_action"); // Validate the key
               EXPECT_NE(item, nullptr); // Ensure the item is not null
               if(jsonParseFailure)
                    return SYSTEM_STATUS_NOT_OK;
               else
                    return SYSTEM_STATUS_OK;}));

        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
             SYSTEMUTIL_JSON_PrintUnformatted(testing::_,testing::_))
            .Times(1)
            .WillOnce(Return(jsonstr));

        if(strstr(json_payload,"YouTube"))
        {
            //Adding below expect_call when name and identifier matches for "Youtube" in json payload
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 VC_DismissAlertIfActive())
                 .Times(1);
        }
        else
        {   //Adding Times 0 as not expecting for VC_DismissAlertIfActive() to called for other cases
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 VC_DismissAlertIfActive())
                 .Times(0);
        }
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_HandleAVSNotification(testing::_))
            .Times(1)
            .WillOnce(Invoke([expected_json_str](char * json_str) {
            // Validate whether captured json_str matches expected json payload.
             EXPECT_STREQ(json_str, expected_json_str);
             return 0;
            }));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
            .Times(2) // one for json_root_object and one for json_command_root_object
            .WillRepeatedly(Return(SYSTEM_STATUS_OK));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
            .Times(2)
            .WillOnce(Invoke([&jsonstr](void * ptr){
               free (jsonstr);
               jsonstr = NULL;
               return(SYSTEM_STATUS_OK);
            }))
            .WillOnce(Invoke([&vc_message](void *ptr){
             if(ptr != nullptr){
                free(ptr);
             }
             vc_message.payload = nullptr; return SYSTEM_STATUS_OK;}));
    }

    if(vc_sysutil_ctx)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);
    }

    VCVSKHandleMQTTNotification(&vc_message);

    //Valiadation for test cases other than Jsonparse failure
    if(!jsonParseFailure)
    {
        EXPECT_EQ(nullptr,jsonstr);
    }

    EXPECT_EQ(nullptr,vc_message.payload);

    if(json_root_object)
    {
        free(json_root_object);
        json_root_object = nullptr;
    }
    if(json_command_root_object)
    {
        free(json_command_root_object);
        json_command_root_object = nullptr;
    }
}

/**
* @Test Case Number: 83
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for valid payload of seek controller.
*   payload:{"voice_action":{"version":3,"source":"Alexa.SeekController","name":"AdjustSeekPosition","payload":{"deltaPositionMilliseconds":2000}}}
* @param[in]    :  paylaod
* @return       :  none
**/

TEST_F(Core_4_0_VoiceController_VcVskTest, VCVSKHandleMQTTNotificationSeekControllerPyldTestPositive)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item *json_root_object = NULL;
    SYSTEMUTIL_JSON_Item *json_command_root_object = NULL;
    SYSTEMUTIL_JSON_Item voice_action_json_object, item_json_object,source_json_object;
    SYSTEMUTIL_JSON_Item name_json_object,payload_json_object;
    const char* json_payload = R"({"voice_action":{"version":3,"source":"Alexa.SeekController",\
        "name":"AdjustSeekPosition","payload":{"deltaPositionMilliseconds":2000}}})";
    const char* expected_json_str = "{\"command\":\"VSKCOMMAND\",\"voice_action\":{\"version\":3,\
        \"source\":\"Alexa.SeekController\",\"name\":\"AdjustSeekPosition\", \
        \"payload\":{\"deltaPositionMilliseconds\":2000}}}";
    char * jsonstr= strdup(expected_json_str);

    vc_message.payload = (uint32_t*)malloc(strlen(json_payload) + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, json_payload, strlen(json_payload) + 1);

    json_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_root_object, nullptr);
    json_command_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_command_root_object, nullptr);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(2)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)json_root_object))
        // Added below when Alexa.result value is set as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
        .WillOnce(Invoke([json_command_root_object](const char* key,SYSTEMUTIL_CTX_Context ctx) {
            EXPECT_STREQ(key, "{\"command\":\"VSKCOMMAND\"}"); // Validate the key
            EXPECT_NE(ctx, nullptr); // Ensure the ctx is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)json_command_root_object);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(8)
    // voice_action object validation
        .WillOnce(Invoke([voice_action_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "voice_action"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&voice_action_json_object);}))
         //source item validation
        .WillOnce(Invoke([source_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "source"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&source_json_object);}))

         // name item validation
        .WillOnce(Invoke([name_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "name"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&name_json_object);}))

         // payload object validation
        .WillOnce(Invoke([payload_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "payload"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)&payload_json_object);}))

     // Returning null for channel object level2 validation
        .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "channel"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

     // Returning null for channelmetadata object level2 validation
        .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
            EXPECT_STREQ(key, "channelMetadata"); // Validate the key
            EXPECT_NE(item, nullptr); // Ensure the item is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

   // Returning null for entities object level2 validation
      .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
          EXPECT_STREQ(key, "entities"); // Validate the key
          EXPECT_NE(item, nullptr); // Ensure the item is not null
          return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

       // Returning null for level1 channel object
      .WillOnce(Invoke([](SYSTEMUTIL_JSON_Item item, const char* key) {
          EXPECT_STREQ(key, "channel"); // Validate the key
          EXPECT_NE(item, nullptr); // Ensure the item is not null
          return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strcmp_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(testing::Invoke(MockStrcmp));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .WillRepeatedly(Invoke([](const char *str, size_t maxsize) {
            return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.SeekController"))
        .WillOnce(Return("AdjustSeekPosition"));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetType(testing::_))
        .Times(1)
        .WillOnce(Return(SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Array_GetSize(testing::_))
        .Times(1)
        .WillOnce(Return(1)); //Return size as 1

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_AddItem(testing::_,testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_PrintUnformatted(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(jsonstr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_HandleAVSNotification(testing::_))
        .Times(1)
        .WillOnce(Invoke([expected_json_str](char * json_str) {
        // Validate whether captured json_str matches expected json payload.
         EXPECT_STREQ(json_str, expected_json_str);
         return 0;
        }));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
        .Times(2);
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
        .Times(2)
        .WillOnce(Invoke([&jsonstr](void * ptr){
           free (jsonstr);
           jsonstr = NULL;
           return(SYSTEM_STATUS_OK);
        }))
        .WillOnce(Invoke([&vc_message](void *ptr){
         if(ptr != nullptr){
            free(ptr);
         }
         vc_message.payload = nullptr; return SYSTEM_STATUS_OK;}));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
        .Times(1);

    VCVSKHandleMQTTNotification(&vc_message);

    EXPECT_EQ(nullptr,jsonstr);
    EXPECT_EQ(nullptr,vc_message.payload);

    if(json_root_object)
    {
        free(json_root_object);
        json_root_object = nullptr;
    }
    if(json_command_root_object)
    {
        free(json_command_root_object);
        json_command_root_object = nullptr;
    }

}

/**
* @Test Case Number: 84,85
* @brief : VCVSKHandleMQTTNotification function validation
*   To test VCVSKHandleMQTTNotification function for differrent payloads of Remote Video Player source.
*   as input  for both positive and negative test cases.
* @param[in]    :  paylaod
* @return       :  none
**/

class VCVSKHandleMQTTNotificationRemoteVideoSourcePlyrTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char *,const char *,bool>>
{
};

INSTANTIATE_TEST_SUITE_P(
    VCVSKHandleMQTTNotificationRemoteVideoTests,
    VCVSKHandleMQTTNotificationRemoteVideoSourcePlyrTest,
    ::testing::Values(
    std::make_tuple(
    // Input JSON (raw string with entities object having size of 2 array items with externalId's object)
    "\"voice_action\":{\"version\":3,\"source\":\"Alexa.RemoteVideoPlayer\",\"name\":\"SearchAndPlay\",\
    \"payload\":{\"entities\":[{\
    \"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.aa433815bb67-f8d566c90d85\",\
    \"value\":\"The Rocket Man\",\"externalIds\":{\"imdb\":\"tt0047423\"}} ,\
    {\"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.bfed68d4a9ad-6851168debc0\",\
    \"value\":\"Rocket Man\",\"externalIds\":{}} ,\
    {\"type\":\"MediaType\",\"value\":\"MOVIE\"}],\
    \"searchText\":{\"transcribed\":\"rocket man movie\"}}}}",
    //Expected JSON (with "command":"VSKCOMMAND" appended and externalIds emptyobject not removed)
    "{\"command\":\"VSKCOMMAND\",\"voice_action\":{\"version\":3,\
    \"source\":\"Alexa.RemoteVideoPlayer\",\"name\":\"SearchAndPlay\",\
    \"payload\":{\"entities\":[{\
    \"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.aa433815bb67-f8d566c90d85\",\
    \"value\":\"The Rocket Man\",\"externalIds\":{\"imdb\":\"tt0047423\"}} ,\
    {\"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.bfed68d4a9ad-6851168debc0\",\
    \"value\":\"Rocket Man\",\"externalIds\":{}} ,\
    {\"type\":\"MediaType\",\"value\":\"MOVIE\"}],\
    \"searchText\":{\"transcribed\":\"rocket man movie\"}}}}",
    //removeEmpty object flag set as false for this test case.
    false),
    std::make_tuple(
    // Input JSON (raw string with entities object having size of 2 array items with externalId's object)
    "\"voice_action\":{\"version\":3,\"source\":\"Alexa.RemoteVideoPlayer\",\"name\":\"SearchAndPlay\",\
    \"payload\":{\"entities\":[\
    {\"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.aa433815-f8d566c90d85\",\
    \"value\":\"The Rocket Man\",\"externalIds\":{\"imdb\":\"tt0047423\"}} ,\
    {\"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.bfed68d4a9ad-6851168debc0\",\
    \"value\":\"Rocket Man\",\"externalIds\":{}} ,\
    {\"type\":\"MediaType\",\"value\":\"MOVIE\"}],\
    \"searchText\":{\"transcribed\":\"rocket man movie\"}}}}",
       //Expected JSON (with "command":"VSKCOMMAND" appended along with removed externalIds emptyobject)
   "{\"command\":\"VSKCOMMAND\",\"voice_action\":{\"version\":3,\
   \"source\":\"Alexa.RemoteVideoPlayer\",\"name\":\"SearchAndPlay\",\
    \"payload\":{\"entities\":[{\
    \"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.aa433815bb67-f8d566c90d85\",\
    \"value\":\"The Rocket Man\",\"externalIds\":{\"imdb\":\"tt0047423\"}} ,\
    {\"type\":\"Video\",\"uri\":\"entity://provider/program/amzn1.p11cat.merged-video.bfed68d4a9ad-6851168debc0\",\
    \"value\":\"Rocket Man\"},\
    {\"type\":\"MediaType\",\"value\":\"MOVIE\"}],\
    \"searchText\":{\"transcribed\":\"rocket man movie\"}}}}",
//removeEmpty object flag set as true for this test case.
     true)
     ));

TEST_P(VCVSKHandleMQTTNotificationRemoteVideoSourcePlyrTest,VCVSKHandleMQTTNotificationRemoteVideoSourcePlyrPyldTestSuite)
{
    VCTASK_MESSAGE vc_message;
    SYSTEMUTIL_CTX_Context vc_sysutil_ctx;
    SYSTEMUTIL_JSON_Item *json_root_object = NULL;
    SYSTEMUTIL_JSON_Item *json_command_root_object = NULL;
    SYSTEMUTIL_JSON_Item voice_action_json_object, item_json_object,source_json_object;
    SYSTEMUTIL_JSON_Item name_json_object,payload_json_object,entity_json_object,level3_json_object;
    const char* json_payload = std::get<0>(GetParam()); // input json payload
    const char* expected_json_str = std::get<1>(GetParam()); //expected json payload
    bool removeEmptyobject = std::get<2>(GetParam()); // removeEmpty object flag
    char * jsonstr= strdup(expected_json_str);

    vc_message.payload = (uint32_t*)malloc(strlen(json_payload) + 1);
    ASSERT_NE(vc_message.payload, nullptr);
    strncpy((char*)vc_message.payload, json_payload, strlen(json_payload) + 1);

    json_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_root_object, nullptr);
    json_command_root_object = (SYSTEMUTIL_JSON_Item *)malloc(sizeof(SYSTEMUTIL_JSON_Item));
    ASSERT_NE(json_command_root_object, nullptr);

    // Mocks for parse_json_and_extract_voice_action
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxGet(testing::_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(vc_sysutil_ctx),Return(VWS_STATUS_OK)));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Parse(testing::_, testing::_))
        .Times(2)
        .WillOnce(Return((SYSTEMUTIL_JSON_ItemTag *)json_root_object))
        // Added below when Alexa.result value is set as VC_VSK_ACTION_RESULT_SEND_TO_ACTIVE_CLIENT
        .WillOnce(Invoke([json_command_root_object](const char* key,SYSTEMUTIL_CTX_Context ctx) {
            EXPECT_STREQ(key, "{\"command\":\"VSKCOMMAND\"}"); // Validate the key
            EXPECT_NE(ctx, nullptr); // Ensure the ctx is not null
            return ((SYSTEMUTIL_JSON_ItemTag*)json_command_root_object);}));

    //Mock for strcmps_s
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
         strcmp_s(testing::_, testing::_, testing::_, testing::_))
         .WillRepeatedly(testing::Invoke(MockStrcmp));
      //Mock for strnlen_s
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), strnlen_s(testing::_, testing::_))
        .WillRepeatedly(Invoke([](const char *str, size_t maxsize) {
             return strnlen(str, maxsize); }));

      //Mock for SYSTEMUTIL_JSON_Object_GetItem
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Object_GetItem(testing::_, testing::_))
        .Times(10)
    // voice_action object validation
    .WillOnce(Invoke([voice_action_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "voice_action"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)&voice_action_json_object);}))

    //source item validation
    .WillOnce(Invoke([source_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "source"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)&source_json_object);}))

    // name item validation
    .WillOnce(Invoke([name_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "name"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)&name_json_object);}))

      // payload object validation
     .WillOnce(Invoke([payload_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "payload"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)&payload_json_object);}))

    // Returning null for channel object level2 validation
    .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "channel"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

     // Returning null for channelmetadata object level2 validation
    .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "channelMetadata"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}))

     // Returning entities object for level2 validation
     .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "entities"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)&item_json_object);}))

     // Returning externalIds object for level3 validation
     .WillOnce(Invoke([entity_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "externalIds"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)&entity_json_object);}))

    // Returning externalIds object for level3 validation
     .WillOnce(Invoke([entity_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "externalIds"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)&entity_json_object);}))

    // Returning null for level1 channel object
    .WillOnce(Invoke([item_json_object](SYSTEMUTIL_JSON_Item item, const char* key) {
        EXPECT_STREQ(key, "channel"); // Validate the key
        return ((SYSTEMUTIL_JSON_ItemTag*)nullptr);}));

   //Mock for SYSTEMUTIL_JSON_Item_GetType and SYSTEMUTIL_JSON_Array_GetSize
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Item_GetType(testing::_))
        .Times(2) // Called 2 times inside scan_empty_object method.
        .WillOnce(Return(SYSTEMUTIL_JSON_ITEM_TYPE_OBJECT)) // for payload object inside scan_empty_object.
        .WillOnce(Return(SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)); // for entities array object inside scan_empty_object.

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Array_GetSize(testing::_))
        .Times(5) // Called 5 times inside scan_empty_object method.
        .WillOnce(Return(2)) //Return size as 2 for payload object
        .WillOnce(Return(2)) //Return size as 2 for array items present inside entities object as part of level2 validation.
        .WillOnce(Return(2)) // Return size 2 for array items present for entities object inside remove_empty_object()
        .WillOnce (Return (1)) // Return size 1 of externalIds empty object for 1st array item of entities object inside remove_empty_object()
        .WillOnce (Return (0)); // Return size 0 for empty externalIds object for 2nd array item of entities object

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_Array_GetItem(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(Return((SYSTEMUTIL_JSON_ItemTag*)&level3_json_object));

     //Mock for SYSTEMUTIL_JSON_Item_GetString
     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
         SYSTEMUTIL_JSON_Item_GetString(testing::_))
        .Times(2)
        .WillOnce(Return("Alexa.RemoteVideoPlayer"))
        .WillOnce(Return("SearchAndPlay"));

     if(removeEmptyobject)
     {
         EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
             SYSTEMUTIL_JSON_Object_RemoveItem(testing::_,testing::_))
             .Times(1)
             .WillOnce(Return(SYSTEM_STATUS_OK));
     }
     else
     {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
             SYSTEMUTIL_JSON_Object_RemoveItem(testing::_,testing::_))
             .Times(1)
             .WillOnce(Return(SYSTEM_STATUS_NOT_OK));
     }

    //Mocks for SYSTEMUTIL_JSON_Object_AddItem and SYSTEMUTIL_JSON_PrintUnformatted
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
         SYSTEMUTIL_JSON_Object_AddItem(testing::_,testing::_,testing::_))
        .WillOnce(Return(SYSTEM_STATUS_OK));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        SYSTEMUTIL_JSON_PrintUnformatted(testing::_,testing::_))
        .Times(1)
        .WillOnce(Return(jsonstr));
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
         VC_HandleAVSNotification(testing::_))
         .Times(1)
         .WillOnce(Invoke([expected_json_str](char * json_str) {
         // Validate whether captured json_str matches expected json payload.
          EXPECT_STREQ(json_str, expected_json_str);
          return 0;
         }));
     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
         SYSTEMUTIL_JSON_Item_Delete(testing::NotNull()))
         .Times(2);
     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
         .Times(2)
         .WillOnce(Invoke([&jsonstr](void * ptr){
            free (jsonstr);
            jsonstr = NULL;
            return(SYSTEM_STATUS_OK);
         }))
         .WillOnce(Invoke([&vc_message](void *ptr){
          if(ptr != nullptr){
             free(ptr);
          }
          vc_message.payload = nullptr; return SYSTEM_STATUS_OK;}));

     EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VWS_ctxRelease())
         .Times(1);

     VCVSKHandleMQTTNotification(&vc_message);

     EXPECT_EQ(nullptr,jsonstr);
     EXPECT_EQ(nullptr,vc_message.payload);

     if(json_root_object)
     {
         free(json_root_object);
         json_root_object = nullptr;
     }
     if(json_command_root_object)
     {
         free(json_command_root_object);
         json_command_root_object = nullptr;
     }

}


class HandleMQTTNotificationCallbackTest : public Core_4_0_VoiceController_VcVskTest,
    public ::testing::WithParamInterface<std::tuple<const char*, bool, bool>>
{
};

INSTANTIATE_TEST_SUITE_P(HandleMQTTNotificationCallbackTests,
    HandleMQTTNotificationCallbackTest,
    ::testing::Values(
    std::make_tuple("{\"directive\": \"test\"}", false, false), // Test case 1: VC_AllocStaticP failure
    std::make_tuple("{\"directive\": \"test\"}", true, false), // Test case 2: VC_PostMsgToVCTask failure
    std::make_tuple("{\"directive\": \"test\"}", true, true) // Test case 3: Success
    ));

/**
* @Test Case Number: 86,87,88
* @brief : VCVSKHandleMQTTNotificationCallback function validation
*   To test VCVSKHandleMQTTNotificationCallback function for successful registration
*   and invoking callback with valid and invalid payload.
* @param[in]    :  topic_name,is_alloc_success,is_post_msg_success
* @return       :  none
**/
TEST_P(HandleMQTTNotificationCallbackTest, HandleMQTTNotificationCallback_TestSuite)
{
    RNC_MQTT_EVO_SUBSCRIPTION_INFO captured_subscription ;
    RNC_MQTT_Callback captured_callback = nullptr;
    RNC_MQTT_MSG msg;
    const char* topic_name = std::get<0>(GetParam()); // for topic_name
    bool is_alloc_success = std::get<1>(GetParam()); // VC_AllocStaticP failure or success
    bool is_post_msg_success = std::get<2>(GetParam()); // // VC_PostMsgToVCTask failure or success
    std::string json_payload = "{\"directive\": \"test\"}";
    msg.payload = json_payload.c_str();
    msg.payload_len = json_payload.length();

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        RNC_MQTT_Evo_RegisterTopicSubscription(testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArgPointee<0>(&captured_subscription), Return(RNC_MQTT_SUCCESS)));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count); return 0;}));

    ASSERT_NE(captured_subscription.callback, nullptr);

    VCVSKRegisterWithRNC();

    // Stimulate and adding below expect_Calls for captured callback invoke
    if(is_alloc_success)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_AllocStaticP(testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([](size_t size) { return malloc(size); }));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            memset_s(testing::_, testing::_, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, int ch, rsize_t count) {
                memset(dest, ch, count); return 0;}));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            memcpy_s(testing::_, testing::_, testing::_, testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([](void *dest, rsize_t destsz, const void *src, rsize_t count)
            { memcpy(dest, src, count); return 0;}));
        if(is_post_msg_success)
        {
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 VC_PostMsgToVCTask(testing::Eq((uintptr_t)VCTASK_EVENT_VSK_NOTIFICATION),
                                    testing::NotNull()))
                .Times(1)
                .WillOnce(Return(VC_STATUS_SUCCESS));
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                VC_FreeStaticP(testing::_))
                .Times(0);
        }
        else
        {
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                 VC_PostMsgToVCTask(testing::Eq((uintptr_t)VCTASK_EVENT_VSK_NOTIFICATION),
                                    testing::NotNull()))
                .Times(1)
                .WillOnce(testing::Return(VC_STATUS_FAILED));

            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                VC_FreeStaticP(testing::_))
                .Times(1)
                .WillOnce(testing::Invoke([](void *ptr) {
                    free(ptr); ptr = nullptr; return SYSTEM_STATUS_OK;}));
        }
    }
    else
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_AllocStaticP(testing::_))
            .Times(1)
            .WillOnce(testing::Return(nullptr));
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            memset_s(testing::_, testing::_, testing::_, testing::_))
            .Times(0); // Not expecting memset_s call
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            memcpy_s(testing::_, testing::_, testing::_, testing::_))
            .Times(0); // Not expecting memcpy_s call
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_PostMsgToVCTask(testing::_, testing::_))
            .Times(0); // Not expecting VC_PostMsgToVCTask call
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_FreeStaticP(testing::_))
            .Times(0);
    }
    captured_callback = captured_subscription.callback;
    //Invoke Callback method
    captured_callback(topic_name,strlen(topic_name),&msg);
}

// Structure to hold test parameters
struct HttpCallbackTestParams {
    HTTP_API_ASYNC_Event_t event;
    SYSTEM_STATUS status;
    ULONG http_responseCode; // Add HTTP response code as a parameter
    bool is_http_get_info_failed; // For Http_GetInfo() failure
};

class HttpAsyncNotificationCallbackTest : public Core_4_0_VoiceController_VcVskTest,
                             public ::testing::WithParamInterface<HttpCallbackTestParams>
{
public:
    void SetUp() override {
        retry_attempt = 0; // Reset the counter at start of first test case
    }

    int retry_attempt;

};

INSTANTIATE_TEST_SUITE_P(
    HttpAsyncNotificationCallbackTests,
    HttpAsyncNotificationCallbackTest,
    ::testing::Values(
        HttpCallbackTestParams{HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, SYSTEM_STATUS_OK,
            HTTP_STATUS_CODE_200,false}, // Success case
        HttpCallbackTestParams{HTTP_API_ASYNC_EVENT_ERROR, SYSTEM_STATUS_NOT_OK,
            HTTP_STATUS_CODE_500,false}, // HTTP_API_ASYNC_Event_t event failure
        HttpCallbackTestParams{HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, SYSTEM_STATUS_OK,
            HTTP_STATUS_CODE_400,true}, // HTTP_API_GetInfo failure
        HttpCallbackTestParams{HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, SYSTEM_STATUS_OK,
            HTTP_STATUS_CODE_404,false} // Example of a invalid http_responseCode
    ));

/**
* @Test Case Number: 89,90,91,92
* @breif : http_async_notification_CB function,vc_vsk_set_timer and vc_vsk_timer_expiry_callback validation
*   To test http_async_notification_CB function for for positive and negative scenarios after invoking VCVSKEnableSkill method.
*   Precondition: VCVSKEnableSkill() should be called first to set the state to VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS
*   and current state of f_vc_vsk_session.vsk_state should be either VC_VSK_SESSION_STATE_NONE or VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED
* @param[in]    :  none
* @return       :  none
**/

TEST_P(HttpAsyncNotificationCallbackTest, HttpAsyncNotificationCallbackAfterEnableSkillTestSuite)
{
    HTTP_API_Slist_t header_list;
    HTTP_API_ASYNC_NotificationCB_t captured_callback = nullptr;
    API_TIMER_CALLBACK captured_timer_callback = nullptr;
    ULONG timer_id = 0x123; // Capture the timer ID as well
    HTTP_API_Handle_t *session_handle = NULL; // Initialize appropriately
    static HTTP_OPTION_VALUES http_header_val[] = {
      {HTTP_API_OPT_HTTPHEADER, (void*)NULL},
      {HTTP_API_OPT_POSTFIELDS, (void*)NULL},
      {HTTP_API_OPT_POSTFIELDSIZE, (void*)0}
      };
    // Check initial state and reset if necessary
    VC_VSK_SESSION_STATE current_state = VCVSK_GetState();
    VC_VSK_SESSION_STATE updated_state;
    if(current_state != VC_VSK_SESSION_STATE_NONE || current_state != VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED) {
       //cleanup auth_tokens
       EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
           .WillRepeatedly(Return(SYSTEM_STATUS_OK));
           VCVSKTerm();
           updated_state = VCVSK_GetState();
       }
    EXPECT_TRUE(updated_state == VC_VSK_SESSION_STATE_NONE || updated_state == VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED);

    //Simplified Request Info creation - Adapt as needed for your actual structure
    std::unique_ptr<VC_VSK_HTTP_RequestInfo> request_info(new VC_VSK_HTTP_RequestInfo());

    EXPECT_CALL(GetInstance<VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(2) // one for request_info and one for request_info->url
        .WillRepeatedly(testing::Invoke([](size_t size) { return malloc(size); }));

    EXPECT_CALL(GetInstance<VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3) // Adjust based on your header count
        .WillRepeatedly(Return(&header_list));

    EXPECT_CALL(GetInstance<VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(1)
        .WillOnce(testing::Invoke([](const char* str, size_t maxsize) { return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2) // Adjust as needed
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<VcVskMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(1) // Adjust as needed
        .WillOnce(testing::Invoke([](char* dest, rsize_t dmax, const char* src, rsize_t slen)
            { strncpy(dest, src, slen); return 0; }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(
            testing::_,
            NotNull(),  // Callbacks must be valid
            NotNull(),
            NotNull(),
            Eq(HTTP_REQUEST_METHOD_POST), // Must be POST
            Gt(0),  // request_info should be non-zero
            NotNull(), // Header must be valid
            Eq(sizeof(http_header_val) / sizeof(HTTP_OPTION_VALUES)), // Correct header size
            NotNull())) // Session handle must be valid
    .WillOnce(DoAll(SaveArg<1>(&captured_callback), Return(OK)));

    EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS, VCVSK_GetState());
    ASSERT_NE(captured_callback, nullptr);

    // Simulate callback invocation
    HttpCallbackTestParams params = GetParam();
    //Test case 1 success
    if(params.event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED && params.http_responseCode == HTTP_STATUS_CODE_200)
    {
        EXPECT_CALL(GetInstance<VcVskMock>(),
            HTTP_API_GetInfoWrapper(testing::_, HTTP_API_INFO_RESPONSE_CODE, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::SetArgPointee<2>(params.http_responseCode),
                testing::Return(SYSTEM_STATUS_OK)));
        EXPECT_CALL(GetInstance<VcVskMock>(),
            VC_PostMsgToVCTask(testing::Eq(VCTASK_EVENT_VSK_ENABLE_HTTP_RESPONSE), testing::_))
            .Times(1)
            .WillOnce(Return(VC_STATUS_SUCCESS));
    }

    // Test case 2 ,test case 3 and test case 4
    if(params.http_responseCode != HTTP_STATUS_CODE_200)
    {
        if(params.event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        {
            if (params.is_http_get_info_failed == true)
            {
                EXPECT_CALL(GetInstance<VcVskMock>(),
                    HTTP_API_GetInfoWrapper(testing::_, HTTP_API_INFO_RESPONSE_CODE, testing::_))
                    .Times(1)
                    .WillOnce(testing::Return(SYSTEM_STATUS_NOT_OK));
            }
            else
            {
                EXPECT_CALL(GetInstance<VcVskMock>(),
                    HTTP_API_GetInfoWrapper(testing::_, HTTP_API_INFO_RESPONSE_CODE, testing::_))
                    .Times(1)
                    .WillOnce(testing::DoAll(testing::SetArgPointee<2>(params.http_responseCode),
                        testing::Return(SYSTEM_STATUS_OK)));
            }
        }
        //cleanup request_info
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_FreeStaticP(testing::_))
            .WillRepeatedly(Return (SYSTEM_STATUS_OK));

        // Check Max Retry attempts reached
        if(retry_attempt == MQTT_NOTIFY_RETRY_IN_PROGRESS_ON_ATTEMPT)
        {
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_SetState(testing::_))
               .Times(1)
               .WillOnce(Invoke([](const char* notify_string) {
                EXPECT_STREQ(notify_string, "RETRY_IN_PROGRESS");}));
            EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
                VC_NotifytoIUXclients(testing::_))
                .Times(1)
                .WillOnce(Invoke([](const char* notify_string) {
                EXPECT_STREQ(notify_string, "{\"command\":\"VIDEOSKILLSTATUS\",\
                        \"params\":{\"status\":\"RETRY_IN_PROGRESS\"}}");
            }));
            //reset retry_attempt value.
            retry_attempt = 0;
        }
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            APISetTimerCallback(testing::_, testing::_, testing::_, testing::_))
            .Times(1)
            .WillOnce(DoAll(SaveArg<2>(&captured_timer_callback),
                Return(SYSTEM_STATUS_OK)));

        EXPECT_CALL(GetInstance<VcVskMock>(),
            VC_PostMsgToVCTask(testing::Eq(VCTASK_EVENT_VSK_ENABLE_HANDLE_TIMER), testing::_))
            .Times(1)
            .WillOnce(Return(VC_STATUS_SUCCESS));
        VCVSKHandleTimerCallback(NULL);
    }

    EXPECT_CALL(GetInstance<VcVskMock>(), HTTP_API_SessionDestroy(testing::_))
       .Times(1)
       .WillOnce(Return());
    captured_callback(&session_handle, params.event, params.status, request_info.get());

    if(params.http_responseCode != HTTP_STATUS_CODE_200)
    {
       captured_timer_callback(timer_id, NULL); // Example invocation
    }
    retry_attempt++;
}

/**
* @Test Case Number: 93,94,95,96
* @breif : http_async_notification_CB function,vc_vsk_set_timer and vc_vsk_timer_expiry_callback
*  after invoking VCVSKDisableSkill method for positive and negative test cases.
* @param[in]    :  none
* @return       :  none
**/

TEST_P(HttpAsyncNotificationCallbackTest, HttpAsyncNotificationCallbackAfterDisableSkillTestSuite)
{
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = { 0 };
    size_t url_len = 0;
    HTTP_API_Slist_t header_list;
    HTTP_API_ASYNC_NotificationCB_t captured_callback = nullptr;
    HTTP_API_Handle_t *session_handle = NULL; // Initialize appropriately
    char *payload = nullptr;
    static HTTP_OPTION_VALUES http_header_val[] = {
                      {HTTP_API_OPT_HTTPHEADER, (void*)NULL},
                      {HTTP_API_OPT_POSTFIELDS, (void*)NULL},
                      {HTTP_API_OPT_POSTFIELDSIZE, (void*)0}
                      };
    VC_VSK_HTTP_RequestInfo *request_info = (VC_VSK_HTTP_RequestInfo *)malloc(sizeof(VC_VSK_HTTP_RequestInfo));
    snprintf((char*)url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
                        VC_VSK_HTTP_LOCALHOST,
                        VC_VSK_HTTP_LOCALHOST_PORT,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
                        VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);
    url_len = strnlen(url, (size_t)VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    request_info->url = (char *)malloc((uint32_t)url_len + 1);
    payload = (char *)malloc(VC_VSK_MAX_VWS_SPECIFIC_STR_LEN +1);
    strncpy(request_info->url,url,strlen(url) +1);
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_DISABLESKILL;
    //Simplified Request Info creation - Adapt as needed for your actual structure


    EXPECT_CALL(GetInstance<VcVskMock>(), HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<VcVskMock>(), VC_AllocStaticP(testing::_))
        .Times(3) // one for request_info , one for request_info->url and one for payload
        .WillOnce(Return(request_info))
        .WillOnce(Return(request_info->url))
        .WillOnce(Return(payload));

    EXPECT_CALL(GetInstance<VcVskMock>(), HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3) // Adjust based on your header count
        .WillRepeatedly(Return(&header_list));

    EXPECT_CALL(GetInstance<VcVskMock>(), strnlen_s(testing::_, testing::_))
        .Times(2)
        .WillRepeatedly(testing::Invoke([](const char* str, size_t maxsize) { return strnlen(str, maxsize); }));

    EXPECT_CALL(GetInstance<VcVskMock>(), memset_s(testing::_, testing::_, testing::_, testing::_))
        .Times(3) // Adjust as needed
        .WillRepeatedly(testing::Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count)
            { memset(dest, ch, count); return 0; }));

    EXPECT_CALL(GetInstance<VcVskMock>(), strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .Times(2) // Adjust as needed
        .WillRepeatedly(testing::Invoke([](char* dest, rsize_t dmax, const char* src, rsize_t slen)
            { strncpy(dest, src, slen); return 0; }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), HTTPCLIENT_API_SendAsyncRequest(
            testing::_,
            NotNull(),  // Callbacks must be valid
            NotNull(),
            NotNull(),
            Eq(HTTP_REQUEST_METHOD_POST), // Must be POST
            Gt(0),  // request_info should be non-zero
            NotNull(), // Header must be valid
            Eq(sizeof(http_header_val) / sizeof(HTTP_OPTION_VALUES)), // Correct header size
            NotNull())) // Session handle must be valid
    .WillOnce(DoAll(SaveArg<1>(&captured_callback), Return(OK)));

    /*
    * Fix the return value of VCVSKDisableSkill, Currently this function is not returning any value
    * so we are not checking the return value here. VCVSK_GetState() has coverage for the same.
    */
    // EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKDisableSkill());
    VCVSKDisableSkill();

    EXPECT_EQ(VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS, VCVSK_GetState());
    ASSERT_NE(captured_callback, nullptr);

    // Simulate callback invocation
    HttpCallbackTestParams params = GetParam();
    //Test case 1 success
    if(params.event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED && params.http_responseCode == HTTP_STATUS_CODE_200)
    {
        EXPECT_CALL(GetInstance<VcVskMock>(),
            HTTP_API_GetInfoWrapper(testing::_, HTTP_API_INFO_RESPONSE_CODE, testing::_))
            .Times(1)
            .WillOnce(testing::DoAll(testing::SetArgPointee<2>(params.http_responseCode),
                testing::Return(SYSTEM_STATUS_OK)));
        EXPECT_CALL(GetInstance<VcVskMock>(),
            VC_PostMsgToVCTask(testing::Eq(VCTASK_EVENT_VSK_ENABLE_HTTP_RESPONSE), testing::_))
            .Times(1)
            .WillOnce(Return(VC_STATUS_SUCCESS));
    }

    // Test case 2 ,test case 3 and test case 4
    if(params.http_responseCode != HTTP_STATUS_CODE_200)
    {
        if(params.event == HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED)
        {
            if (params.is_http_get_info_failed == true)
            {
                EXPECT_CALL(GetInstance<VcVskMock>(),
                    HTTP_API_GetInfoWrapper(testing::_, HTTP_API_INFO_RESPONSE_CODE, testing::_))
                    .Times(1)
                    .WillOnce(testing::Return(SYSTEM_STATUS_NOT_OK));
            }
            else
            {
                EXPECT_CALL(GetInstance<VcVskMock>(),
                    HTTP_API_GetInfoWrapper(testing::_, HTTP_API_INFO_RESPONSE_CODE, testing::_))
                    .Times(1)
                    .WillOnce(testing::DoAll(testing::SetArgPointee<2>(params.http_responseCode),
                        testing::Return(SYSTEM_STATUS_OK)));
            }
        }
        //cleanup request_info
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            VC_FreeStaticP(testing::_))
            .Times(3)
            .WillRepeatedly(testing::Invoke([](void *ptr) {
                    free(ptr); ptr = nullptr; return SYSTEM_STATUS_OK;}));
    }

    EXPECT_CALL(GetInstance<VcVskMock>(), HTTP_API_SessionDestroy(testing::_))
       .Times(1)
       .WillOnce(Return());
    captured_callback(&session_handle, params.event, params.status, request_info);


}


/**
 * @Test Case Number: 97-99
 * @brief: Parameterized test suite for http_write_CB callback method.
 * This test suite covers success, malloc failure, and null request_info scenarios for the http_write_CB callback method
 * after invoking VCVSKEnableSkill. It uses a parameterized test suite to efficiently test these different conditions.
 * Precondition: VCVSKEnableSkill() is called successfully before each test case to set the appropriate session state.
 * @param[in]: params (HttpWriteCallbackParams): Contains parameters for each test case (malloc_fails, request_info_null, expected_bytes_written).
 * @return: none
 */

// Structure to hold test parameters
struct HttpWriteCallbackParams {
    bool malloc_fails;      // Simulate malloc failure
    bool request_info_null; // Simulate null request_info
    size_t expected_bytes_written; // Expected bytes written
};

class HttpWriteCallbackParameterizedTest : public Core_4_0_VoiceController_VcVskTest,
                                         public ::testing::WithParamInterface<HttpWriteCallbackParams>
{

public:
    void SetUp() override {
        // Reset the state before each test
        VC_VSK_SESSION_STATE current_state = VCVSK_GetState();
        VC_VSK_SESSION_STATE updated_state;
        if (current_state != VC_VSK_SESSION_STATE_NONE && current_state != VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED) {
            VCVSKTerm();
            updated_state = VCVSK_GetState();
        }
        EXPECT_TRUE(updated_state == VC_VSK_SESSION_STATE_NONE || updated_state == VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED);
    }
};

INSTANTIATE_TEST_SUITE_P(HttpWriteCallbackTests,
                         HttpWriteCallbackParameterizedTest,
                         ::testing::Values(
                             HttpWriteCallbackParams{false, false, 9}, // Success case
                             HttpWriteCallbackParams{true, false, 9},    // malloc failure
                             HttpWriteCallbackParams{false, true, 9}     // null request_info
                         ));

TEST_P(HttpWriteCallbackParameterizedTest, HttpWriteCallbackAfterEnableSkillTestSuite)
{
    char url[VC_VSK_MAX_VWS_SPECIFIC_STR_LEN] = {0};
    size_t url_len = 0;
    HTTP_API_Slist_t header_list;
    HTTP_API_Handle_t* session_handle = NULL;
    size_t (*captured_write_callback)(char*, size_t, size_t, void*) = nullptr;
    HttpWriteCallbackParams params = GetParam();
    char test_buffer[100] = "Test data";
    size_t test_size = 1;
    size_t test_nmemb = strlen(test_buffer);
    void* test_user_data = nullptr;

    std::unique_ptr<VC_VSK_HTTP_RequestInfo> request_info(new VC_VSK_HTTP_RequestInfo());

    snprintf(url, VC_VSK_MAX_VWS_SPECIFIC_STR_LEN, "%s:%u/%s?%s&%s&%s&%s",
             VC_VSK_HTTP_LOCALHOST,
             VC_VSK_HTTP_LOCALHOST_PORT,
             VC_VSK_ENDPOINT_OAUTH_TOKEN,
             VC_VSK_ENDPOINT_OAUTH_TOKEN_VWS_FLAG,
             VC_VSK_ENDPOINT_OAUTH_TOKEN_GRANT_TYPE,
             VC_VSK_ENDPOINT_OAUTH_TOKEN_SUBJECT_TOKEN,
             VC_VSK_ENDPOINT_OAUTH_TOKEN_SCOPE);

    url_len = strnlen(url, VC_VSK_MAX_VWS_SPECIFIC_STR_LEN);
    request_info->url = (char*)malloc((uint32_t)url_len + 1);
    strncpy(request_info->url, url, url_len + 1);
    request_info->type = VC_VSK_HTTP_REQUEST_TYPE_POST_OUTH_TOKEN;

    // Mock necessary functions (adjust Times() as needed based on your code)
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        HTTPCLIENT_API_Initialise())
        .Times(1)
        .WillOnce(Return(OK));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        VC_AllocStaticP(testing::_))
        .Times(2) // Adjust based on your allocations
        .WillRepeatedly(testing::Invoke([](size_t size) { return malloc(size); }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        HTTP_API_SlistAppend(testing::_, testing::_))
        .Times(3) // Adjust based on your header count
        .WillRepeatedly(Return(&header_list));

    // Mock memset_s and strncpy_s with memset and strncpy respectively.
    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        memset_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count) {
            memset(dest, ch, count);
            return 0;
        }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        strncpy_s(testing::_, testing::_, testing::_, testing::_))
        .WillRepeatedly(Invoke([](char* dest, rsize_t dmax, const char* src, rsize_t n) {
            strncpy(dest, src, n);
            return 0;
        }));

    EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
        HTTPCLIENT_API_SendAsyncRequest(
            testing::_, testing::_, testing::_,
            testing::_, testing::_, testing::_, testing::_, testing::_, testing::_))
        .Times(1)
        .WillOnce(DoAll(SaveArg<2>((void **)&captured_write_callback), Return(OK)));

    EXPECT_EQ(VC_STATUS_SUCCESS, VCVSKEnableSkill());
    EXPECT_EQ(VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS, VCVSK_GetState());

    // Simulate malloc failure in http_write_CB
    if(params.malloc_fails)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
            .Times(1)
            .WillOnce(testing::Return(nullptr));
    }
    else if (!params.request_info_null)
    {
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(), VC_AllocStaticP(testing::_))
            .Times(1)
            .WillOnce(testing::Invoke([](size_t size) { return malloc(size); }));
    }

    test_user_data = params.request_info_null ? nullptr : request_info.get();

    if (!params.request_info_null && !params.malloc_fails)
    {// Mock memset_s and strncpy_s with memset and strncpy respectively.
        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            memset_s(testing::_, testing::_, testing::_, testing::_))
            .WillRepeatedly(Invoke([](void* dest, rsize_t destsz, int ch, rsize_t count) {
                memset(dest, ch, count);
                return 0;
            }));

        EXPECT_CALL(GetInstance<Core_4_0_VoiceController_VcVskMock>(),
            strncpy_s(testing::_, testing::_, testing::_, testing::_))
            .WillRepeatedly(Invoke([](char* dest, rsize_t dmax, const char* src, rsize_t n) {
                strncpy(dest, src, n);
                return 0;
            }));
     }
    size_t bytes_written = captured_write_callback(test_buffer, test_size, test_nmemb, test_user_data);
    EXPECT_EQ(bytes_written, params.expected_bytes_written);

    free(request_info->url); // Free manually allocated memory
    request_info->url = nullptr;
}

#endif //ENABLE_MQTT_CLIENT_SUPPORT