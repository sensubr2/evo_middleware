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

SYSTEM_STATUS supply_decrypter_handle(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                      const uint8_t *mediaKeySystem,
                                      const uint8_t *initData,
                                      uint32_t    initDataLen,
                                      const uint8_t *appData,
                                      uint32_t    appDataLen,
                                      AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle);

SYSTEM_STATUS AVCU_CDM_API_SessionGetDecryptionParams_Successfully(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                                   AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryption_params);

void mockDownloadEventCB (void *user_data, AVCU_API_CONTEXT_HANDLE avcu_context, AVCU_API_DOWNLOAD_EVENT_TYPE event, uint32_t status_code)
{
    mock().actualCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", user_data)
        .withParameter("avcu_context", avcu_context)
        .withParameter("event", event);
}



TEST_GROUP(AVCU_API)
{
    std::string m_asset_id;
    std::string m_token_id;

    void setup()
    {
        avcuApiTestInstance = this;

        AVCU_CDM_API_CreateDecrypterInstance_fake.custom_fake = supply_decrypter_handle;
        AVCU_CDM_API_SetCacheDirectory_fake.return_val = AVCU_CDM_API_STATUS_OK;
        AVCU_CDM_API_GenerateKey_fake.return_val = AVCU_CDM_API_STATUS_OK;
        AVCU_CDM_API_SessionGetDecryptionParams_fake.custom_fake = AVCU_CDM_API_SessionGetDecryptionParams_Successfully;
        AVCU_CDM_API_UpdateDecrypterDeviceInstance_fake.return_val = AVCU_CDM_API_STATUS_OK;

        AVCU_COMMON_MutexTryLock_fake.return_val = AVCU_API_STATUS_OK;
        AVCU_COMMON_MutexLock_fake.return_val = AVCU_API_STATUS_OK;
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

    void expectDashDownloadSessionCreate(AVCU_API_SESSION_CREATION_INFO &sessionInfo,
                                         AVCU_ABR_WRAPPER_Handle &abrHandle,
                                         AVCU_API_CONTEXT_HANDLE & contextHandle)
    {
        SYSTEMLOCATOR_Handle locatorHandle = 0xD1D1;
        SYSTEMLOCATOR_Type locatorType = SYSTEMLOCATOR_TYPE_VOD_ASSET;

        SYSTEMLOCATOR_Handle cacheLocatorHandle = 0xc2c2;

        AVCU_API_PARAM_BAG parameterBag;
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
        // Create session
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_DOWNLOAD,
                        NULL,
                        0,
                        NULL,
                        &sessionInfo)));
        // Check that ABR session is created with expected parameters
        CHECK_EQUAL(1, AVCU_COMMON_MutexLock_fake.call_count);
        CHECK_EQUAL(1, AVCU_COMMON_MutexUnlock_fake.call_count);


        // Create context linking to the session
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_InitParameterBag(&parameterBag)));
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_SetParameterBagDownloadEventNotifyFunc(&parameterBag, mockDownloadEventCB)));
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_SetParameterBagUserData(&parameterBag, &sessionInfo)));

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

        mock().expectOneCall("AVCU_ABR_WRAPPER_API_RegisterLicenseHandler");
        mock().expectOneCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener");

        // Use the fact that there is only one SYSTEMLOCATOR_SetStringProperty call as part of the
        // session creation to get the url string of the session in order to bind the context to it.
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_CreateContext((const char *)SYSTEMLOCATOR_SetStringProperty_fake.arg2_val,
                        &parameterBag,
                        &contextHandle)));

        CHECK_EQUAL(2, AVCU_COMMON_MutexLock_fake.call_count);
        CHECK_EQUAL(AVCU_COMMON_MutexLock_fake.call_count + AVCU_COMMON_MutexTryLock_fake.call_count, AVCU_COMMON_MutexUnlock_fake.call_count);

    }
};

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


void AVCU_ABR_WRAPPER_API_RegisterLicenseHandler(
                                                AVCU_ABR_WRAPPER_Handle                            handle,
                                                AVCU_ABR_WRAPPER_API_LicenseHandler license_handler)
{
    mock().actualCall("AVCU_ABR_WRAPPER_API_RegisterLicenseHandler");

    // Call the callback immediately so the test can check the proper CDM calls were made
    (void)license_handler(mock().getData("avcu_session").getUnsignedIntValue(),
            (const uint8_t *)"widevine",
            (const uint8_t *)"56789",
            5,
            (const uint8_t *)"ABCDEF",
            6);
}

AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener f_contentErrorListener;

AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx f_contentErrorListenerEx;


void AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener listener)
{
    mock().actualCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener");

    f_contentErrorListener = listener;
}

void AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx listener)
{
    mock().actualCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx");

    f_contentErrorListenerEx = listener;
}


TEST(AVCU_API, create_abr_frame_injection_with_drm)
{
    // Check that the ABR session was created
    // WIDEVINE version does not strip  DRM tokens from the URL passed to ABR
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

    AVCU_ABR_WRAPPER_Handle abrWrapperHandle = &expected_url;

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_CreateSession")
        .withParameter("p_manifest_uri", url_with_token.c_str())
        .withOutputParameterReturning("p_handle", &abrWrapperHandle, sizeof(AVCU_ABR_WRAPPER_Handle))
        .ignoreOtherParameters();

    mock().expectOneCall("AVCU_ABR_WRAPPER_API_RegisterLicenseHandler");
    mock().expectOneCall("AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx");


    // Create context
    uint32_t handle = 0xFEEDBEEF;
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(Call_AVCU_CreateFrameInjectionContext(handle)));

    // Check that there were calls to create decrypters.
    CHECK_COMPARE(AVCU_CDM_API_GetInstanceHandleForAvcuSession_fake.call_count,>=,1);
    CHECK_EQUAL(handle, AVCU_CDM_API_GetInstanceHandleForAvcuSession_fake.arg0_val);
    CHECK_EQUAL(0, AVCU_CDM_API_SetCacheDirectory_fake.call_count);
    CHECK_EQUAL(1, AVCU_CDM_API_CreateDecrypterInstance_fake.call_count);
    // Check the correct strings were passed when creating the decrypter
    STRNCMP_EQUAL("widevine", (char*)AVCU_CDM_API_CreateDecrypterInstance_fake.arg1_val, 8);
    STRNCMP_EQUAL("56789", m_asset_id.c_str(), 5);
    LONGS_EQUAL(5, m_asset_id.length());
    STRNCMP_EQUAL("ABCDEF", m_token_id.c_str(), 9);
    LONGS_EQUAL(6, m_token_id.length());

    CHECK_EQUAL(1, AVCU_CDM_API_GenerateKey_fake.call_count);
    LONGS_EQUAL(0xBEEFBEEF, AVCU_CDM_API_GenerateKey_fake.arg0_val);

    Call_AVCU_DestroyFrameInjectionContext();
    CHECK_EQUAL(1, AVCU_CDM_API_MediaKeyClose_fake.call_count);
    CHECK_EQUAL(1, AVCU_CDM_API_MediaKeyRemove_fake.call_count);

    CHECK_EQUAL(0, AVCU_COMMON_MutexLock_fake.call_count);
    CHECK_EQUAL(AVCU_COMMON_MutexLock_fake.call_count + AVCU_COMMON_MutexTryLock_fake.call_count, AVCU_COMMON_MutexUnlock_fake.call_count);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification_ex)
{
    AVCU_API_ERROR_STATUS error_status;
    error_status.status = AVCU_API_STATUS_ACCESS_FORBIDDEN;
    error_status.error_code = 403;
    error_status = CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyEx(&error_status);
    CHECK_EQUAL(error_status.status, AVCU_API_STATUS_ACCESS_FORBIDDEN);
    CHECK_EQUAL(error_status.error_code, 403);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification_invalid_error_notify_func_ex)
{
    AVCU_API_ERROR_STATUS error_status;
    error_status.status = AVCU_API_STATUS_CONNECTION_ERROR;
    error_status.error_code = 503;

    error_status = CallPrivate_AVCU_API_ABRContentRetrievalInvalidErrorNotifyFuncEx(&error_status);
    CHECK_EQUAL(error_status.status, AVCU_API_STATUS_FAILURE);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification_invalid_avcu_session_handle_ex)
{
    AVCU_API_ERROR_STATUS error_status;
    error_status.status = AVCU_API_STATUS_CONNECTION_ERROR;
    error_status.error_code = 503;

    error_status = CallPrivate_AVCU_API_ABRContentRetrievalErrorNotifyInvalidSessionHandleEx(&error_status);
    CHECK_EQUAL(error_status.status, AVCU_API_STATUS_FAILURE);
}

TEST(AVCU_API, test_abr_content_retrieve_err_notification_invalid_context_ex)
{
    AVCU_API_ERROR_STATUS error_status;
    error_status.status = AVCU_API_STATUS_CONNECTION_ERROR;
    error_status.error_code = 503;

    error_status = CallPrivate_AVCU_API_ABRContentRetrievalErrorNotify_invalid_contextEx(&error_status);
    CHECK_EQUAL(error_status.status, AVCU_API_STATUS_FAILURE);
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
    AVCU_ABR_WRAPPER_Handle abrHandle;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint32_t userData = 0xBEEF;
    abrHandle = &userData;

    expectDashDownloadSessionCreate(sessionInfo, abrHandle, contextHandle);

    // Check that there were calls to create decrypters.
    CHECK_COMPARE(AVCU_CDM_API_GetInstanceHandleForAvcuSession_fake.call_count,>=,1);
    CHECK_EQUAL(sessionInfo.sessionHandle, AVCU_CDM_API_GetInstanceHandleForAvcuSession_fake.arg0_val);
    CHECK_EQUAL(1, AVCU_CDM_API_SetCacheDirectory_fake.call_count);
    CHECK_EQUAL(1, AVCU_CDM_API_CreateDecrypterInstance_fake.call_count);
    // Check the correct strings were passed when creating the decrypter
    STRNCMP_EQUAL("widevine", (char*)AVCU_CDM_API_CreateDecrypterInstance_fake.arg1_val, 8);
    STRNCMP_EQUAL("56789", m_asset_id.c_str(), 5);
    LONGS_EQUAL(5, m_asset_id.length());
    STRNCMP_EQUAL("ABCDEF", m_token_id.c_str(), 9);
    LONGS_EQUAL(6, m_token_id.length());

    CHECK_EQUAL(1, AVCU_CDM_API_GenerateKey_fake.call_count);
    LONGS_EQUAL(0xBEEFBEEF, AVCU_CDM_API_GenerateKey_fake.arg0_val);


    mock().expectOneCall("AVCU_ABR_WRAPPER_API_SetSpeed")
        .withParameter("handle", abrHandle)
        .withParameter("speed", AVCU_API_SPEED_PLAY);

    // Check that started notification has been notified to callback
    mock().expectOneCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", &sessionInfo)
        .withParameter("avcu_context", contextHandle)
        .withParameter("event", AVCU_API_DOWNLOAD_EVENT_TYPE_STARTED);

    // Start context with set speed to "play"
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_SetSpeed(contextHandle, AVCU_API_SPEED_PLAY)));

    // Check the completed notification has been notified to callback.
    mock().expectOneCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", &sessionInfo)
        .withParameter("avcu_context", contextHandle)
        .withParameter("event", AVCU_API_DOWNLOAD_EVENT_TYPE_COMPLETED);

    // Send EOF event from ABR wrapper
    CallPrivate_AVCU_ABRDownloadEofNotify(mock().getData("avcu_session").getUnsignedIntValue());

    // Destroy the context
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroyContext(contextHandle)));

    CHECK_EQUAL(1, AVCU_CDM_API_MediaKeyClose_fake.call_count);
    CHECK_EQUAL(1, AVCU_CDM_API_MediaKeyRemove_fake.call_count);

    // Destroy the session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroySession(sessionInfo.sessionHandle)));
}

TEST(AVCU_API, dash_download_content_retrieval_error)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    AVCU_ABR_WRAPPER_Handle abrHandle;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint32_t userData = 0xBEEF;
    abrHandle = &userData;

    expectDashDownloadSessionCreate(sessionInfo, abrHandle, contextHandle);

    // Expect a content retrieval error to be raised
    mock().expectOneCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", &sessionInfo)
        .withParameter("avcu_context", contextHandle)
        .withParameter("event", AVCU_API_DOWNLOAD_EVENT_TYPE_CONTENT_RETRIEVAL_ERROR);

    // Trigger a content retrieval error
    f_contentErrorListener(sessionInfo.sessionHandle, AVCU_API_STATUS_CONNECTION_ERROR);

    // Destroy the context
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroyContext(contextHandle)));
    CHECK_EQUAL(3, AVCU_COMMON_MutexLock_fake.call_count);
    CHECK_EQUAL(AVCU_COMMON_MutexLock_fake.call_count + AVCU_COMMON_MutexTryLock_fake.call_count, AVCU_COMMON_MutexUnlock_fake.call_count);
    // Destroy the session
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroySession(sessionInfo.sessionHandle)));
    // Session mutex itself is locked as part of the session destroy, along with the API mutex
    CHECK_EQUAL(5, AVCU_COMMON_MutexLock_fake.call_count);
    CHECK_EQUAL(AVCU_COMMON_MutexLock_fake.call_count + AVCU_COMMON_MutexTryLock_fake.call_count, AVCU_COMMON_MutexUnlock_fake.call_count);
}

TEST(AVCU_API, decrypter_creation_error)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    AVCU_ABR_WRAPPER_Handle abrHandle;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint32_t userData = 0xBEEF;
    abrHandle = &userData;

    // Reconfigure fake to return an error.
    RESET_FAKE(AVCU_CDM_API_CreateDecrypterInstance);
    AVCU_CDM_API_CreateDecrypterInstance_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    mock().expectOneCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", &sessionInfo)
        .withParameter("event", AVCU_API_DOWNLOAD_EVENT_TYPE_DECRYPTER_CREATION_FAILED)
        .ignoreOtherParameters();

    expectDashDownloadSessionCreate(sessionInfo, abrHandle, contextHandle);

    // Clean up
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroyContext(contextHandle)));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroySession(sessionInfo.sessionHandle)));
}

TEST(AVCU_API, key_generation_error)
{
    AVCU_API_SESSION_CREATION_INFO sessionInfo;
    AVCU_ABR_WRAPPER_Handle abrHandle;
    AVCU_API_CONTEXT_HANDLE contextHandle;
    uint32_t userData = 0xBEEF;
    abrHandle = &userData;

    // Reconfigure fake to return an error.
    RESET_FAKE(AVCU_CDM_API_GenerateKey);
    AVCU_CDM_API_GenerateKey_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    mock().expectOneCall("DownloadEventNotifyCB")
        .withPointerParameter("user_data", &sessionInfo)
        .withParameter("event", AVCU_API_DOWNLOAD_EVENT_TYPE_KEY_GENERATION_FAILED)
        .ignoreOtherParameters();

    expectDashDownloadSessionCreate(sessionInfo, abrHandle, contextHandle);

    // Clean up
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroyContext(contextHandle)));
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_API_DestroySession(sessionInfo.sessionHandle)));
}
