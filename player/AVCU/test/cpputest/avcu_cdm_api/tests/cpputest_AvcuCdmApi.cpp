#include "CppUTest/TestHarness.h"
#include <string.h>
#include <stdint.h>

#include "avcu_cdm_server.fff.h"

extern "C"
{
    /* Add c only include files here */
    #include "system_common.h"
    #include "avcu_cdm_api.h"
}

#define VALID_INSTANCE_HANDLE  0x1122
#define VALID_DECRYPTER_HANDLE 0xAABB

static void session_cb(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                       const void *userData,
                       AVCU_CDM_API_EventType eventType,
                       const uint8_t *eventData,
                       uint32_t eventLen)
{
    return;
}

static SYSTEM_STATUS custom_AVCU_CDM_Server_CreateDecrypterInstance(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                                    const uint8_t* pEventData,
                                                                    uint16_t msg_size,
                                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle)
{
    LONGS_EQUAL(VALID_INSTANCE_HANDLE, cdmInstanceHandle);

    *pCdmDecrypterHandle = VALID_DECRYPTER_HANDLE;

    return AVCU_CDM_API_STATUS_OK;
}

TEST_GROUP(AVCU_CDM_API)
{
    void setup()
    {
        FFF_RESET;
    }

    void teardown()
    {
    }
};


TEST(AVCU_CDM_API, set_cache_directory)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_INSTANCE_HANDLE handle = 0xAA;
    SYSTEMLOCATOR_Handle locator = 0xBB;

    AVCU_CDM_Server_SetCacheDirectory_fake.return_val = AVCU_CDM_API_STATUS_OK;

    status = AVCU_CDM_API_SetCacheDirectory(handle, locator);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);

    CHECK_EQUAL(1, AVCU_CDM_Server_SetCacheDirectory_fake.call_count);
    CHECK_EQUAL(handle, AVCU_CDM_Server_SetCacheDirectory_fake.arg0_history[0]);
    CHECK_EQUAL(locator, AVCU_CDM_Server_SetCacheDirectory_fake.arg1_history[0]);

    /* Test for failure */
    AVCU_CDM_Server_SetCacheDirectory_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    status = AVCU_CDM_API_SetCacheDirectory(handle, locator);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);
}

TEST(AVCU_CDM_API, create_decryptor_instance_invalid_params)
{
    SYSTEM_STATUS status;
    uint8_t mediaKeySystem[] = "Media key";
    uint8_t initData[] = "Init data";
    uint8_t appData[] = "App data";
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_CreateDecrypterInstance_fake.return_val = AVCU_CDM_API_STATUS_OK;

    status = AVCU_CDM_API_CreateDecrypterInstance(1u, NULL, initData, sizeof(initData), appData, sizeof(appData), &handle);
    LONGS_EQUAL(status, AVCU_CDM_API_STATUS_ERROR);

    status = AVCU_CDM_API_CreateDecrypterInstance(1u, mediaKeySystem, NULL, sizeof(initData), appData, sizeof(appData), &handle);
    LONGS_EQUAL(status, AVCU_CDM_API_STATUS_ERROR);

    status = AVCU_CDM_API_CreateDecrypterInstance(1u, mediaKeySystem, initData, 0u, appData, sizeof(appData), &handle);
    LONGS_EQUAL(status, AVCU_CDM_API_STATUS_ERROR);

    status = AVCU_CDM_API_CreateDecrypterInstance(1u, mediaKeySystem, initData, sizeof(initData), NULL, sizeof(appData), &handle);
    LONGS_EQUAL(status, AVCU_CDM_API_STATUS_ERROR);

    status = AVCU_CDM_API_CreateDecrypterInstance(1u, mediaKeySystem, initData, sizeof(initData), appData, 0u, &handle);
    LONGS_EQUAL(status, AVCU_CDM_API_STATUS_ERROR);

    status = AVCU_CDM_API_CreateDecrypterInstance(1u, mediaKeySystem, initData, sizeof(initData), appData, sizeof(appData), NULL);
    LONGS_EQUAL(status, AVCU_CDM_API_STATUS_ERROR);
}


TEST(AVCU_CDM_API, create_decryptor_instance_valid_params)
{
    SYSTEM_STATUS status;
    uint8_t mediaKeySystem[] = "Media key";
    uint8_t initData[] = "Init data";
    uint8_t appData[] = "App data";
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_CreateDecrypterInstance_fake.custom_fake = custom_AVCU_CDM_Server_CreateDecrypterInstance;

    status = AVCU_CDM_API_CreateDecrypterInstance(VALID_INSTANCE_HANDLE, mediaKeySystem, initData, sizeof(initData), appData, sizeof(appData), &handle);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);
    LONGS_EQUAL(VALID_DECRYPTER_HANDLE, handle);
}

TEST(AVCU_CDM_API, create_decryptor_instance_server_failure)
{
    SYSTEM_STATUS status;
    uint8_t mediaKeySystem[] = "Media key";
    uint8_t initData[] = "Init data";
    uint8_t appData[] = "App data";
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_CreateDecrypterInstance_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    status = AVCU_CDM_API_CreateDecrypterInstance(VALID_INSTANCE_HANDLE, mediaKeySystem, initData, sizeof(initData), appData, sizeof(appData), &handle);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);
    LONGS_EQUAL(0u, handle);
}

TEST(AVCU_CDM_API, generate_key_invalid_params)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_GenerateKeyNonIpc_fake.return_val = AVCU_CDM_API_STATUS_OK;

    status = AVCU_CDM_API_GenerateKey(handle, 0, NULL, session_cb);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);
}

TEST(AVCU_CDM_API, generate_key_valid_params)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_GenerateKeyNonIpc_fake.return_val = AVCU_CDM_API_STATUS_OK;

    status = AVCU_CDM_API_GenerateKey(handle, 0, NULL, NULL);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);
}

TEST(AVCU_CDM_API, generate_key_server_failure)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_GenerateKeyNonIpc_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    status = AVCU_CDM_API_GenerateKey(handle, 0, NULL, session_cb);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);
}

TEST(AVCU_CDM_API, media_key_close_success)
{
    SYSTEM_STATUS status;

    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_MediaKeyCloseNonIpc_fake.return_val = AVCU_CDM_API_STATUS_OK;

    status = AVCU_CDM_API_MediaKeyClose(handle);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);
}

TEST(AVCU_CDM_API, media_key_close_error)
{
    SYSTEM_STATUS status;

    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_MediaKeyCloseNonIpc_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    status = AVCU_CDM_API_MediaKeyClose(handle);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);
}

TEST(AVCU_CDM_API, media_key_remove_success)
{
    SYSTEM_STATUS status;

    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_MediaKeyRemoveNonIpc_fake.return_val = AVCU_CDM_API_STATUS_OK;

    status = AVCU_CDM_API_MediaKeyRemove(handle, NULL, NULL);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);
}

TEST(AVCU_CDM_API, media_key_remove_error)
{
    SYSTEM_STATUS status;

    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0u;

    AVCU_CDM_Server_MediaKeyRemoveNonIpc_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    status = AVCU_CDM_API_MediaKeyRemove(handle, NULL, NULL);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);
}

TEST(AVCU_CDM_API, update_decrypter_device_instance_success)
{
    SYSTEM_STATUS status;
    uint32_t deviceInstance = 5u;

    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1u;

    AVCU_CDM_Server_UpdateDecrypterDeviceInstance_fake.return_val = AVCU_CDM_API_STATUS_OK;

    status = AVCU_CDM_API_UpdateDecrypterDeviceInstance(handle, deviceInstance);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);
}

TEST(AVCU_CDM_API, update_decrypter_device_instance_failure)
{
    SYSTEM_STATUS status;
    uint32_t deviceInstance = 5u;

    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1u;

    AVCU_CDM_Server_UpdateDecrypterDeviceInstance_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    status = AVCU_CDM_API_UpdateDecrypterDeviceInstance(handle, deviceInstance);
    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);
}

TEST(AVCU_CDM_API, session_decrypt_success)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;
    uint32_t chunk_flags = 0xdeadbeef;
    uint8_t buffer[64];
    uint8_t keyId[] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
    uint8_t iv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

    AVCU_CDM_Server_SessionDecrypt_fake.return_val = AVCU_CDM_API_STATUS_OK;

    SYSTEM_STATUS status = AVCU_CDM_API_SessionDecrypt(handle,
                                                       chunk_flags,
                                                       buffer,
                                                       sizeof(buffer),
                                                       keyId,
                                                       sizeof(keyId),
                                                       iv);
    CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    CHECK_EQUAL(1, AVCU_CDM_Server_SessionDecrypt_fake.call_count);
    CHECK_EQUAL(handle, AVCU_CDM_Server_SessionDecrypt_fake.arg0_history[0]);
    CHECK_EQUAL(chunk_flags, AVCU_CDM_Server_SessionDecrypt_fake.arg1_history[0]);
    CHECK_EQUAL(buffer, AVCU_CDM_Server_SessionDecrypt_fake.arg2_history[0]);
    CHECK_EQUAL(sizeof(buffer), AVCU_CDM_Server_SessionDecrypt_fake.arg3_history[0]);
    CHECK_EQUAL(keyId, AVCU_CDM_Server_SessionDecrypt_fake.arg4_history[0]);
    CHECK_EQUAL(sizeof(keyId), AVCU_CDM_Server_SessionDecrypt_fake.arg5_history[0]);
    CHECK_EQUAL(iv, AVCU_CDM_Server_SessionDecrypt_fake.arg6_history[0]);
}

TEST(AVCU_CDM_API, session_decrypt_failure)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;
    uint32_t chunk_flags = 0xdeadbeef;
    uint8_t buffer[64];
    uint8_t keyId[] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
    uint8_t iv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

    AVCU_CDM_Server_SessionDecrypt_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    SYSTEM_STATUS status = AVCU_CDM_API_SessionDecrypt(handle,
                                                       chunk_flags,
                                                       buffer,
                                                       sizeof(buffer),
                                                       keyId,
                                                       sizeof(keyId),
                                                       iv);
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(status));
}

TEST(AVCU_CDM_API, session_get_decryption_params_ok)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;
    AVCU_CDM_API_SESSION_DECRYPTION_PARAMS decryption_params;

    AVCU_CDM_Server_SessionGetDecryptionParams_fake.return_val = AVCU_CDM_API_STATUS_OK;

    SYSTEM_STATUS status = AVCU_CDM_API_SessionGetDecryptionParams(handle,
                                                                   &decryption_params);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
    CHECK_EQUAL(1, AVCU_CDM_Server_SessionGetDecryptionParams_fake.call_count);
    CHECK_EQUAL(handle, AVCU_CDM_Server_SessionGetDecryptionParams_fake.arg0_history[0]);
    POINTERS_EQUAL(&decryption_params, AVCU_CDM_Server_SessionGetDecryptionParams_fake.arg1_history[0]);
}

TEST(AVCU_CDM_API, session_get_decryption_params_failure)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;
    AVCU_CDM_API_SESSION_DECRYPTION_PARAMS decryption_params;

    AVCU_CDM_Server_SessionGetDecryptionParams_fake.return_val = AVCU_CDM_API_STATUS_ERROR;

    SYSTEM_STATUS status = AVCU_CDM_API_SessionGetDecryptionParams(handle,
                                                                   &decryption_params);
    CHECK_FALSE(SYSTEM_STATUS_IS_OK(status));
    CHECK_EQUAL(1, AVCU_CDM_Server_SessionGetDecryptionParams_fake.call_count);
    CHECK_EQUAL(handle, AVCU_CDM_Server_SessionGetDecryptionParams_fake.arg0_history[0]);
    POINTERS_EQUAL(&decryption_params, AVCU_CDM_Server_SessionGetDecryptionParams_fake.arg1_history[0]);
}
