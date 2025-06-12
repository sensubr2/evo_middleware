#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include <string.h>

#include "abr_wrapper_api.fff.h"
#include "avcu_cdm_api.fff.h"
#include "systemlocator_api.fff.h"
#include "avcu_common.fff.h"

extern "C"
{
    /* Add c only include files here */
#include "avcu_api.h"
#include "avcu_api_adapter.h"
#include "CppUTestExt/MockSupport_c.h"


    SYSTEM_STATUS AVCU_CONFIG_GetURLMaxLength(uint32_t	*p_max_url_len)
    {
        *p_max_url_len = 128;

        return mock_c()->actualCall("AVCU_CONFIG_GetURLMaxLength")
            ->returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
    }


}

#define BASE_STRING "http://server.does.not.exist/asset_name.ext"

class TEST_GROUP_CppUTestGroupAVCU_API * avcuApiTestInstance;


SYSTEM_STATUS AVCU_ABR_WRAPPER_API_CreateSession(AVCU_ABR_WRAPPER_Handle * p_handle,
                                                 AVCU_ABR_WRAPPER_API_StreamingSessionParams * session_params)
{
    mock().setData("avcu_session", session_params->avcu_session);

    return mock().actualCall("AVCU_ABR_WRAPPER_API_CreateSession")
        .withOutputParameter("p_handle", p_handle)
        .withParameter("cmd_region_size", session_params->cmd_region_size)
        .withPointerParameter("p_cmd_region", session_params->p_cmd_region)
        .withStringParameter("p_manifest_uri", (const char *)session_params->p_manifest_uri)
        .withPointerParameter("decryption_params", session_params->decryption_params)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_CreateDownloadSession(AVCU_ABR_WRAPPER_Handle * p_handle,
                                                 uint32_t avcu_session,
                                                 uint8_t * p_manifest_uri,
                                                 uint8_t * p_cache_folder)
{
    mock().setData("avcu_session", avcu_session);

    return mock().actualCall("AVCU_ABR_WRAPPER_API_CreateDownloadSession")
        .withOutputParameter("p_handle", p_handle)
        .withStringParameter("p_manifest_uri", (const char *)p_manifest_uri)
        .withStringParameter("p_cache_folder", (const char *)p_cache_folder)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_SetSpeed(AVCU_ABR_WRAPPER_Handle handle,
                                            AVCU_API_SPEED speed)
{
    return mock().actualCall("AVCU_ABR_WRAPPER_API_SetSpeed")
        .withParameter("handle", handle)
        .withParameter("speed", speed)
        .returnUnsignedIntValueOrDefault(AVCU_API_STATUS_OK);
}

SYSTEM_STATUS SYSTEMLOCATOR_GetStringProperty(SYSTEMLOCATOR_Handle handle,
        SYSTEMLOCATOR_Propid property_id,
        uint32_t max_size,
        uint8_t *property_value)
{
    return mock().actualCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("handle", handle)
        .withParameter("property_id", property_id)
        .withOutputParameter("property_value", property_value)
        .returnUnsignedIntValueOrDefault(SYSTEMLOCATOR_STATUS_OK);
}

AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener f_contentErrorListener;

void AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener listener)
{
    mock().actualCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener");

    f_contentErrorListener = listener;
}

TEST_GROUP(AVCU_API)
{
    std::string m_asset_id;
    std::string m_token_id;

    void setup()
    {
        avcuApiTestInstance = this;
    }

    void teardown()
    {
        FFF_RESET;

        mock().checkExpectations();
        mock().clear();
    }

    void set_asset_and_token_strings(char * asset_id,
            uint32_t asset_id_len,
            char * token_id,
            uint32_t token_id_len)
    {
        m_asset_id.assign(asset_id, asset_id_len);
        m_token_id.assign(token_id, token_id_len);
    }

};

TEST(AVCU_API, get_next_url_param)
{
    std::string url = BASE_STRING;
    const char *result;
    uint32_t length;

    url += "?query1=how&new_query1=do&query3=you&query4=do";

    CallPrivate_get_next_url_param((char*)url.c_str(), "query1=", &result, &length);

    LONGS_EQUAL(strlen("how"), length);
    STRNCMP_EQUAL("how", result, length);

    CallPrivate_get_next_url_param((char*)url.c_str(), "new_query1=", &result, &length);

    LONGS_EQUAL(strlen("do"), length);
    STRNCMP_EQUAL("do", result, length);

    CallPrivate_get_next_url_param((char*)url.c_str(), "query4=", &result, &length);

    LONGS_EQUAL(strlen("do"), length);
    STRNCMP_EQUAL("do", result, length);

    CallPrivate_get_next_url_param((char*)url.c_str(), "query3=", &result, &length);

    LONGS_EQUAL(strlen("you"), length);
    STRNCMP_EQUAL("you", result, length);

    CallPrivate_get_next_url_param((char*)url.c_str(), "query_not_here_y=", &result, &length);

    LONGS_EQUAL(0, length);
    LONGS_EQUAL(NULL, result);
}

TEST(AVCU_API, get_next_url_param_to_parse_two_strings)
{
    std::string url = BASE_STRING;
    url += "?cisco_vgc_asset_id=12345&cisco_vgc_token_id=987654321";

    const char * asset_id;
    uint32_t asset_id_length;
    const char * token_id;
    uint32_t token_id_length;

    CallPrivate_get_next_url_param((char*)url.c_str(), "cisco_vgc_asset_id=", &asset_id, &asset_id_length);
    CallPrivate_get_next_url_param((char*)url.c_str(), "cisco_vgc_token_id=", &token_id, &token_id_length);

    STRNCMP_EQUAL("12345", asset_id, 5);
    LONGS_EQUAL(5, asset_id_length);
    STRNCMP_EQUAL("987654321", token_id, 9);
    LONGS_EQUAL(9, token_id_length);
}

TEST(AVCU_API, parse_drm_query_strings_from_url_in_first_order)
{
    char url[128];

    sprintf(url, BASE_STRING);
    strcat(url, "?cisco_vgc_asset_id=123456789&cisco_vgc_token_id=987654321");

    CallPrivate_parse_drm_query_strings_from_url(url, strlen(url));

    STRCMP_EQUAL(BASE_STRING, url);
}

TEST(AVCU_API, parse_drm_query_strings_from_url_in_reverse_order)
{
    char url[128];

    sprintf(url, BASE_STRING);
    strcat(url, "?cisco_vgc_token_id=987654321&cisco_vgc_asset_id=123456789");

    CallPrivate_parse_drm_query_strings_from_url(url, strlen(url));

    STRCMP_EQUAL(BASE_STRING, url);
}

TEST(AVCU_API, parse_drm_query_strings_from_url_with_extra_query_strings)
{
    char url[256];

    sprintf(url, BASE_STRING);
    strcat(url, "?extra_query=something");
    strcat(url, "&cisco_vgc_asset_id=123456789&cisco_vgc_token_id=987654321");
    strcat(url, "&another_extra_query=random_question");

    CallPrivate_parse_drm_query_strings_from_url(url, strlen(url));

    std::string expected_result = BASE_STRING;
    expected_result += "?extra_query=something&another_extra_query=random_question";

    STRCMP_EQUAL(expected_result.c_str(), url);
}

TEST(AVCU_API, parse_drm_query_strings_from_url_only_one_query_present)
{
    char url[128];

    sprintf(url, BASE_STRING);
    strcat(url, "?cisco_vgc_token_id=987654321");

    CallPrivate_parse_drm_query_strings_from_url(url, strlen(url));

    STRCMP_EQUAL(BASE_STRING, url);
}

TEST(AVCU_API, parse_drm_query_strings_from_url_with_only_extra_query_strings)
{
    char url[256];

    sprintf(url, BASE_STRING);
    strcat(url, "?extra_query=something");
    strcat(url, "&another_extra_query=random_question");

    CallPrivate_parse_drm_query_strings_from_url(url, strlen(url));

    std::string expected_result = BASE_STRING;
    expected_result += "?extra_query=something&another_extra_query=random_question";

    STRCMP_EQUAL(expected_result.c_str(), url);
}

TEST(AVCU_API, parse_drm_query_strings_without_any_query_strings)
{
    std::string url = BASE_STRING;

    CallPrivate_parse_drm_query_strings_from_url((char*)url.c_str(), url.length());

    std::string expected_result = BASE_STRING;

    CHECK_EQUAL(expected_result, url);
}


TEST(AVCU_API, create_abr_frame_injection_without_drm)
{

    // Check that the ABR session was created
    std::string expected_url = BASE_STRING;

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_URI)
        .withOutputParameterReturning("property_value", expected_url.c_str(), expected_url.size() + 1)
        .ignoreOtherParameters();

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
        .ignoreOtherParameters()
        .andReturnValue(SYSTEMLOCATOR_STATUS_FAILED);

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_CreateSession")
        .withStringParameter("p_manifest_uri", expected_url.c_str())
        .ignoreOtherParameters();

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener");
    // Create context
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(Call_AVCU_CreateFrameInjectionContext(0xdead)));

    // Check that there were no calls to create decrypters.
    CHECK_EQUAL(0, AVCU_CDM_API_CreateDecrypterInstance_fake.call_count);
    CHECK_EQUAL(0, AVCU_CDM_API_GenerateKey_fake.call_count);
    CHECK_EQUAL(0, AVCU_CDM_API_SessionGetDecryptionParams_fake.call_count);

    // Check that decryption CM device and Decrypt handler are not set up
    CHECK_EQUAL(0, AVCU_CDM_API_UpdateDecrypterDeviceInstance_fake.call_count);
    CHECK_EQUAL(0, AVCU_ABR_WRAPPER_API_RegisterDecryptHandler_fake.call_count);

    Call_AVCU_DestroyFrameInjectionContext();
    CHECK_EQUAL(0, AVCU_CDM_API_MediaKeyClose_fake.call_count);
    CHECK_EQUAL(0, AVCU_CDM_API_MediaKeyRemove_fake.call_count);
}

SYSTEM_STATUS supply_decrypter_handle(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                      const uint8_t *mediaKeySystem,
                                      const uint8_t *initData,
                                      uint32_t    initDataLen,
                                      const uint8_t *appData,
                                      uint32_t    appDataLen,
                                      AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle)
{
    //CHECK_EQUAL(mock().getData("avcu_session").getPointerValue(), cdmInstanceHandle);

    avcuApiTestInstance->set_asset_and_token_strings(
            (char*)initData,
            initDataLen,
            (char*)appData,
            appDataLen);
    *pCdmDecrypterHandle = 0xBEEFBEEF;
    return AVCU_CDM_API_STATUS_OK;
}

SYSTEM_STATUS AVCU_CDM_API_SessionGetDecryptionParams_Successfully(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                                   AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryption_params)
{
    decryption_params->inPlaceSupported = 1;
    return AVCU_CDM_API_STATUS_OK;
}

TEST(AVCU_API, create_abr_frame_injection_with_drm)
{
    AVCU_CDM_API_CreateDecrypterInstance_fake.custom_fake = supply_decrypter_handle;
    AVCU_CDM_API_GenerateKey_fake.return_val = AVCU_CDM_API_STATUS_OK;
    AVCU_CDM_API_SessionGetDecryptionParams_fake.custom_fake = AVCU_CDM_API_SessionGetDecryptionParams_Successfully;
    AVCU_CDM_API_UpdateDecrypterDeviceInstance_fake.return_val = AVCU_CDM_API_STATUS_OK;

    // Check that the ABR session was created
    // Check that the DRM tokens were stripped from the URL passed to ABR
    std::string expected_url = BASE_STRING;
    std::string url_with_token = expected_url;
    url_with_token.append("?cisco_vgc_asset_id=12345&cisco_vgc_token_id=987654321");

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_URI)
        .withOutputParameterReturning("property_value", url_with_token.c_str(), url_with_token.size() + 1)
        .ignoreOtherParameters();

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
        .ignoreOtherParameters()
        .andReturnValue(SYSTEMLOCATOR_STATUS_FAILED);

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_CreateSession")
        .withParameter("p_manifest_uri", expected_url.c_str())
        .ignoreOtherParameters();
    mock().expectOneCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener");
    // Create context
    uint32_t handle = 0xFEEDBEEF;
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(Call_AVCU_CreateFrameInjectionContext(handle)));

    // Check that there were calls to create decrypters.
    CHECK_COMPARE(AVCU_CDM_API_GetInstanceHandleForAvcuSession_fake.call_count,>=,1);
    CHECK_EQUAL(handle, AVCU_CDM_API_GetInstanceHandleForAvcuSession_fake.arg0_val);
    CHECK_EQUAL(1, AVCU_CDM_API_CreateDecrypterInstance_fake.call_count);
    // Check the correct strings were passed when creating the decrypter
    STRNCMP_EQUAL("VGCDRM", (char*)AVCU_CDM_API_CreateDecrypterInstance_fake.arg1_val, 5);
    STRNCMP_EQUAL("12345", m_asset_id.c_str(), 5);
    LONGS_EQUAL(5, m_asset_id.length());
    STRNCMP_EQUAL("987654321", m_token_id.c_str(), 9);
    LONGS_EQUAL(9, m_token_id.length());

    CHECK_EQUAL(1, AVCU_CDM_API_GenerateKey_fake.call_count);
    LONGS_EQUAL(0xBEEFBEEF, AVCU_CDM_API_GenerateKey_fake.arg0_val);
    STRNCMP_EQUAL("12345", m_asset_id.c_str(), 5);
    LONGS_EQUAL(5, m_asset_id.length());
    STRNCMP_EQUAL("987654321", m_token_id.c_str(), 9);
    LONGS_EQUAL(9, m_token_id.length());

    CHECK_EQUAL(1, AVCU_CDM_API_SessionGetDecryptionParams_fake.call_count);

    // Check that encrypted CM device is updated and decrypt handler was registered
    CHECK_EQUAL(1, AVCU_CDM_API_UpdateDecrypterDeviceInstance_fake.call_count);
    CHECK_EQUAL(1, AVCU_ABR_WRAPPER_API_RegisterDecryptHandler_fake.call_count);

    Call_AVCU_DestroyFrameInjectionContext();
    CHECK_EQUAL(1, AVCU_CDM_API_MediaKeyClose_fake.call_count);
    CHECK_EQUAL(1, AVCU_CDM_API_MediaKeyRemove_fake.call_count);
}

TEST(AVCU_API, create_abr_frame_injection_handle_failure_to_create_decrypter)
{
    std::string url_with_token = BASE_STRING;
    url_with_token.append("?cisco_vgc_asset_id=12345&cisco_vgc_token_id=987654321");

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_URI)
        .withOutputParameterReturning("property_value", url_with_token.c_str(), url_with_token.size() + 1)
        .ignoreOtherParameters();

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
        .ignoreOtherParameters()
        .andReturnValue(SYSTEMLOCATOR_STATUS_FAILED);

    AVCU_CDM_API_CreateDecrypterInstance_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    // Create context
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(Call_AVCU_CreateFrameInjectionContext(0xdeaf)));

    // Decrypter was not created, so there should be no call to remove it
    CHECK_EQUAL(0, AVCU_CDM_API_MediaKeyRemove_fake.call_count);
}

TEST(AVCU_API, create_abr_frame_injection_handle_failure_run_media_key)
{
    AVCU_CDM_API_CreateDecrypterInstance_fake.custom_fake = supply_decrypter_handle;
    AVCU_CDM_API_GenerateKey_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    std::string url_with_token = BASE_STRING;
    url_with_token.append("?cisco_vgc_asset_id=12345&cisco_vgc_token_id=987654321");

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_URI)
        .withOutputParameterReturning("property_value", url_with_token.c_str(), url_with_token.size() + 1)
        .ignoreOtherParameters();

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
        .ignoreOtherParameters()
        .andReturnValue(SYSTEMLOCATOR_STATUS_FAILED);

    // Create context
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(Call_AVCU_CreateFrameInjectionContext(0xdea1)));

    // Decrypter was created, so there should be no call to remove it
    CHECK_EQUAL(1, AVCU_CDM_API_MediaKeyRemove_fake.call_count);
    CHECK_EQUAL(0xBEEFBEEF, AVCU_CDM_API_MediaKeyRemove_fake.arg0_val);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification)
{
    SYSTEM_STATUS ret_status;
    ret_status = CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify(AVCU_API_STATUS_CONNECTION_ERROR);
    CHECK_EQUAL(ret_status, AVCU_API_STATUS_CONNECTION_ERROR);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification_invalid_error_notify_func)
{
    SYSTEM_STATUS ret_status;
    ret_status = CallPrivate_AVCU_API_ABRContentRetrievalInvalidErrorNotifyFunc(AVCU_API_STATUS_CONNECTION_ERROR);
    CHECK_EQUAL(ret_status, AVCU_API_STATUS_FAILURE);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification_invalid_avcu_session_handle)
{
    SYSTEM_STATUS ret_status;
    ret_status = CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyInvalidSessionHandle(AVCU_API_STATUS_CONNECTION_ERROR);
    CHECK_EQUAL(ret_status, AVCU_API_STATUS_FAILURE);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification_invalid_context)
{
    SYSTEM_STATUS ret_status;
    ret_status = CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify_invalid_context(AVCU_API_STATUS_CONNECTION_ERROR);
    CHECK_EQUAL(ret_status, AVCU_API_STATUS_FAILURE);
}

SYSTEM_STATUS SYSTEMLOCATOR_GetType(SYSTEMLOCATOR_Handle handle,
                                    SYSTEMLOCATOR_Type *locator_type)
{
    return mock().actualCall("SYSTEMLOCATOR_GetType")
        .withParameter("handle", handle)
        .withOutputParameter("locator_type", locator_type)
        .returnUnsignedIntValueOrDefault(SYSTEMLOCATOR_STATUS_OK);
}

SYSTEM_STATUS SYSTEMLOCATOR_Clone(SYSTEMLOCATOR_Handle handle,
        SYSTEMLOCATOR_Handle *clone_handle)
{
    return mock().actualCall("SYSTEMLOCATOR_Clone")
        .withParameter("handle", handle)
        .withOutputParameter("clone_handle", clone_handle)
        .returnUnsignedIntValueOrDefault(SYSTEMLOCATOR_STATUS_OK);
}



void mockDownloadEventCB (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_DOWNLOAD_EVENT_TYPE event, uint32_t status_code)
{
    mock().actualCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", user_data)
        .withParameter("avcu_context", avcu_context)
        .withParameter("event", event);
}

TEST(AVCU_API, get_session_type)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    AVCU_API_SESSION_TYPE sessionType;
    SYSTEMLOCATOR_Handle locatorHandle = 0xD1D1;
    SYSTEMLOCATOR_Type locatorType = SYSTEMLOCATOR_TYPE_VOD_ASSET;

    SYSTEMLOCATOR_Handle cacheLocatorHandle = 0xc2c2;

    AVCU_API_PARAM_BAG parameterBag;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint32_t userData = 0xBEEF;
    AVCU_ABR_WRAPPER_Handle abrHandle = &userData;
    std::string cacheFolder("A:/Folder/Name");
    sessionInfo.url = locatorHandle;
    sessionInfo.download_dir = cacheLocatorHandle;

    AVCU_COMMON_MutexInit_fake.return_val = AVCU_API_STATUS_OK;
    AVCU_COMMON_CondInit_fake.return_val = AVCU_API_STATUS_OK;

    mock().expectOneCall("SYSTEMLOCATOR_GetType")
        .withParameter("handle", locatorHandle )
        .withOutputParameterReturning("locator_type", &locatorType, sizeof(locatorType));

    // Create session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_DOWNLOAD,
            NULL,
            0,
            NULL,
            &sessionInfo)));

    // validate the session type
    CHECK_EQUAL(AVCU_API_STATUS_OK, AVCU_API_GetSessionType(sessionInfo.sessionHandle, &sessionType));
    CHECK_EQUAL(AVCU_API_SESSION_TYPE_DOWNLOAD, sessionType);

    // Destroy the session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroySession(sessionInfo.sessionHandle)));

    // check for failure
    CHECK_EQUAL(AVCU_API_STATUS_ILLEGAL_PARAMETER, AVCU_API_GetSessionType(0xdeadbeef, &sessionType));
    CHECK_EQUAL(AVCU_API_SESSION_TYPE_UNDEF, sessionType);
}

TEST(AVCU_API, dash_download_session_basic_lifecycle)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    SYSTEMLOCATOR_Handle locatorHandle = 0xD1D1;
    SYSTEMLOCATOR_Type locatorType = SYSTEMLOCATOR_TYPE_VOD_ASSET;

    SYSTEMLOCATOR_Handle cacheLocatorHandle = 0xc2c2;

    AVCU_API_PARAM_BAG parameterBag;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint32_t userData = 0xBEEF;
    AVCU_ABR_WRAPPER_Handle abrHandle = &userData;
    std::string cacheFolder("A:/Folder/Name");
    sessionInfo.url = locatorHandle;
    sessionInfo.download_dir = cacheLocatorHandle;

    AVCU_COMMON_MutexInit_fake.return_val = AVCU_API_STATUS_OK;
    AVCU_COMMON_CondInit_fake.return_val = AVCU_API_STATUS_OK;

    mock().expectOneCall("SYSTEMLOCATOR_GetType")
        .withParameter("handle", locatorHandle )
        .withOutputParameterReturning("locator_type", &locatorType, sizeof(locatorType));

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_CreateDownloadSession")
        .withOutputParameterReturning("p_handle", &abrHandle, sizeof(AVCU_ABR_WRAPPER_Handle))
        .withStringParameter("p_cache_folder", cacheFolder.c_str())
        .ignoreOtherParameters();

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener");
    // Create session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_DOWNLOAD,
            NULL,
            0,
            NULL,
            &sessionInfo)));
    // Check that CDM device is not opened
    // Check that ABR session is created with expected parameters

    // Create context linking to the session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_InitParameterBag(&parameterBag)));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_SetParameterBagDownloadEventNotifyFunc(&parameterBag, mockDownloadEventCB)));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_SetParameterBagUserData(&parameterBag, &userData)));

    mock().expectOneCall("AVCU_CONFIG_GetURLMaxLength");

    std::string asset_url = "http://asset.server.com/videos/fun_asset/mpd?query=answer";
    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("handle", locatorHandle)
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_URI)
        .withOutputParameterReturning("property_value", asset_url.c_str(), asset_url.size()+1);

    mock().expectOneCall("SYSTEMLOCATOR_GetStringProperty")
        .withParameter("handle", cacheLocatorHandle)
        .withParameter("property_id", SYSTEMLOCATOR_PROPID_S_FILE)
        .withOutputParameterReturning("property_value", cacheFolder.c_str(), cacheFolder.size()+1);


    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_CreateContext("avcu://download/1000",
            &parameterBag,
            &contextHandle)));

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_SetSpeed")
        .withParameter("handle", abrHandle)
        .withParameter("speed", AVCU_API_SPEED_PLAY);

    // Check that started notification has been notified to callback
    mock().expectOneCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", &userData)
        .withParameter("avcu_context", contextHandle)
        .withParameter("event", AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED);

    // Start context with set speed to "play"
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_SetSpeed(contextHandle, AVCU_API_SPEED_PLAY)));

    // Check the completed notification has been notified to callback.
    mock().expectOneCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", &userData)
        .withParameter("avcu_context", contextHandle)
        .withParameter("event", AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED);

    // Send EOF event from ABR wrapper
    CallPrivate_AVCU_ABRDownloadEofNotify(mock().getData("avcu_session").getUnsignedIntValue());

    // Destroy the context
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroyContext(contextHandle)));

    // Destroy the session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroySession(sessionInfo.sessionHandle)));
}

