#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include <string>
#include <cstring>
#include <iostream>

extern "C"
{
    /* Add c only include files here */
    #include "avcu_api.h"
    #include "fff.h"
    #include "avcu_cdm_server.h"
}

#include "avcu_cdm_server_adapter.hpp"
#include "avcu_cdm_decrypter.hpp"

using namespace CDMCPP;

TEST_GROUP(CdmServer)
{
    void setup()
    {
        FFF_RESET;

        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_CDM_Server_Init()));
    }

    void teardown()
    {
        mock().checkExpectations();

        mock().clear();
    }
};

class CdmDecrypterSessionMock : public CdmDecrypterSession
{
    public:
        SYSTEM_STATUS CreateSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                    const uint8_t* initData,
                                    uint32_t initDataLength,
                                    const SYSTEMSTRING_Handle appDataHandle)
        {
            return AVCU_CDM_API_STATUS_OK;
        }

        SYSTEM_STATUS UpdateProvisioningResponse(
                const uint8_t*                  provisioningResponseData,
                uint32_t                        provisioningResponseLength,
                AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                AVCU_CDM_API_EventType          *pEventType,
                ACVU_CDM_RAW_DATA               *pLicenseRequest,
                uint32_t                        *cdmStatus)
        {
            return AVCU_CDM_API_STATUS_OK;
        }

        SYSTEM_STATUS RequestLicense(
                uint8_t                         ui8LDL,
                const AVCU_CDM_API_SessionCallback cdmSessionCallback,
                AVCU_CDM_API_EventType         *pEventType,
                ACVU_CDM_RAW_DATA              *pLicenseRequest)
        {
            return AVCU_CDM_API_STATUS_OK;
        }

        SYSTEM_STATUS UpdateDecrypter(
                const uint8_t*                  licenseData,
                uint32_t                        licenseLength,
                AVCU_CDM_API_SessionCallback    cdmSessionCallback,
                AVCU_CDM_API_EventType          *pEventType,
                ACVU_CDM_RAW_DATA               *pSessionID,
                uint32_t                        *cdmStatus)
        {
            return AVCU_CDM_API_STATUS_OK;
        }

        bool SessionExists(const uint8_t *iniData,
                           uint32_t initdataLength)
        {
            return true;
        }

        SYSTEM_STATUS CloseDecrypter()
        {
            return AVCU_CDM_API_STATUS_OK;
        }

        SYSTEM_STATUS RemoveDecrypter()
        {
            return AVCU_CDM_API_STATUS_OK;
        }

        void SetCurrentState(CdmDecrypterStateId stateId)
        {
            mock().actualCall("SetCurrentState").onObject(this).withParameter("stateId", stateId);
        }

        CdmDecrypterStateId GetCurrentState(void)
        {
             return static_cast<CdmDecrypterStateId>(mock().actualCall("GetCurrentState")
                 .returnIntValueOrDefault(CdmDecrypterStateId_Ready));
        }
        void handleEvent(CdmDecrypterSessionEvent event, const uint8_t *pEventData, uint32_t eventDataLen)
        {

            mock().actualCall("handleEvent").onObject(this).withParameter("event", event)
                                                           .withParameter("clientId", ((AVCU_CDM_IPC_MESSAGE *)pEventData)->clientId)
                                                           .withParameter("cdmDecrypterHandle", ((AVCU_CDM_IPC_MESSAGE *)pEventData)->payload.generateKeyInfo.cdmDecrypterHandle);

        }

        SYSTEM_STATUS UpdateDecrypterDeviceInstance(uint32_t  deviceInstance)
        {
            mock().actualCall("UpdateDecrypterDeviceInstance").onObject(this).withParameter("deviceInstance", deviceInstance);
            return AVCU_CDM_API_STATUS_OK;
        }

        SYSTEM_STATUS Decrypt(int sectionInfoFlag,
                              uint8_t * buffer,
                              uint32_t bufferLen,
                              const uint8_t * keyId,
                              uint32_t keyIdLen,
                              uint8_t * iv)
        {
            return mock().actualCall("Decrypt")
                         .onObject(this)
                         .withParameter("sectionInfoFlag", sectionInfoFlag)
                         .returnUnsignedIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
        }

        SYSTEM_STATUS GetDecryptionParams(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryptionParams)
        {
            return mock().actualCall("GetDecryptionParams")
                         .onObject(this)
                         .withOutputParameter("decryptionParams", decryptionParams)
                         .returnUnsignedIntValueOrDefault(AVCU_CDM_API_STATUS_OK);
        }


        ~CdmDecrypterSessionMock()
        {

        }
};

TEST(CdmServer, send_instance_notification_with_system_object_for_download)
{
    AVCU_CDM_API_INSTANCE_HANDLE handle = 0u;
    AVCU_API_SESSION_TYPE session_type = AVCU_API_SESSION_TYPE_DOWNLOAD;
    SYSTEMOBJECT_HANDLE sys_object_handle = 1u;
    mock().expectOneCall("CdmInstance::CdmInstance");
    mock().expectOneCall("CdmInstance::CreateVgcDrmObject");
    mock().expectOneCall("CdmInstance::CreateKeyTable");

    mock().expectOneCall("AVCU_API_GetSessionType")
              .withParameter("sessionHandle", 1)
              .withOutputParameterReturning("session_type", &session_type, sizeof(AVCU_API_SESSION_TYPE))
              .andReturnValue(AVCU_API_STATUS_OK);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_CreateInstance(1u, NULL, &handle));

    mock().expectOneCall("SYSTEMOBJECT_GetSize");
    mock().expectOneCall("SYSTEMOBJECT_Serialise");
    mock().expectOneCall("AVCU_CDM_SVR_SendInstanceNotification")
              .withParameter("cdmInstanceHandle", handle)
              .withParameter("exception", SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE)
              .withParameter("isSystemObjectValid", true);

    CdmInstance *cdmInstanceObject = GetCdmInstance(handle);
    CHECK_EQUAL(cdmInstanceObject->GetAvcuSessionType(), AVCU_API_SESSION_TYPE_DOWNLOAD);
    CallPrivate_AVCU_CDM_Server_InstanceCallback(cdmInstanceObject, SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, sys_object_handle, NULL);

    mock().expectOneCall("CdmInstance::DeleteAllCdmDecrypterSessions");
    mock().expectOneCall("CdmInstance::DestroyKeyTable");
    mock().expectOneCall("CdmInstance::DestroyVgcDrmObject");
    mock().expectOneCall("CdmInstance::~CdmInstance");
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_DestroyInstance(handle));
}

TEST(CdmServer, send_instance_notification_without_system_object_for_download)
{
    AVCU_CDM_API_INSTANCE_HANDLE handle = 0u;
    AVCU_API_SESSION_TYPE session_type = AVCU_API_SESSION_TYPE_DOWNLOAD;

    mock().expectOneCall("CdmInstance::CdmInstance");
    mock().expectOneCall("CdmInstance::CreateVgcDrmObject");
    mock().expectOneCall("CdmInstance::CreateKeyTable");

    mock().expectOneCall("AVCU_API_GetSessionType")
              .withParameter("sessionHandle", 1)
              .withOutputParameterReturning("session_type", &session_type, sizeof(AVCU_API_SESSION_TYPE))
              .andReturnValue(AVCU_API_STATUS_OK);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_CreateInstance(1u, NULL, &handle));

    mock().expectOneCall("AVCU_CDM_SVR_SendInstanceNotification")
              .withParameter("cdmInstanceHandle", handle)
              .withParameter("exception", SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE)
              .withParameter("isSystemObjectValid", false);

    CdmInstance *cdmInstanceObject = GetCdmInstance(handle);
    CHECK_EQUAL(cdmInstanceObject->GetAvcuSessionType(), AVCU_API_SESSION_TYPE_DOWNLOAD);
    CallPrivate_AVCU_CDM_Server_InstanceCallback(cdmInstanceObject, SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, SYSTEMOBJECT_HANDLE_INVALID, NULL);

    mock().expectOneCall("CdmInstance::DeleteAllCdmDecrypterSessions");
    mock().expectOneCall("CdmInstance::DestroyKeyTable");
    mock().expectOneCall("CdmInstance::DestroyVgcDrmObject");
    mock().expectOneCall("CdmInstance::~CdmInstance");
    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_DestroyInstance(handle));
}

TEST(CdmServer, send_instance_notification_without_system_object)
{
    AVCU_CDM_API_INSTANCE_HANDLE handle = 0u;
    AVCU_API_SESSION_TYPE session_type = AVCU_API_SESSION_TYPE_ABR_STREAMING;

    mock().expectOneCall("CdmInstance::CdmInstance");
    mock().expectOneCall("CdmInstance::CreateVgcDrmObject");
    mock().expectOneCall("CdmInstance::CreateKeyTable");

    mock().expectOneCall("AVCU_API_GetSessionType")
              .withParameter("sessionHandle", 1)
              .withOutputParameterReturning("session_type", &session_type, sizeof(AVCU_API_SESSION_TYPE))
              .andReturnValue(AVCU_API_STATUS_OK);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_CreateInstance(1u, NULL, &handle));

    mock().expectOneCall("AVCU_CDM_SVR_SendInstanceNotification").withParameter("cdmInstanceHandle", handle)
                                                                 .withParameter("exception", SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE)
                                                                 .withParameter("isSystemObjectValid", false);

    CdmInstance *cdmInstanceObject = GetCdmInstance(handle);
    CHECK_EQUAL(cdmInstanceObject->GetAvcuSessionType(), AVCU_API_SESSION_TYPE_ABR_STREAMING);
    CallPrivate_AVCU_CDM_Server_InstanceCallback(cdmInstanceObject, SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, SYSTEMOBJECT_HANDLE_INVALID, NULL);
}

TEST(CdmServer, send_instance_notification_with_system_object)
{
    AVCU_CDM_API_INSTANCE_HANDLE handle = 0u;
    AVCU_API_SESSION_TYPE session_type = AVCU_API_SESSION_TYPE_ABR_STREAMING;
    SYSTEMOBJECT_HANDLE sys_object_handle = 1u;
    mock().expectOneCall("CdmInstance::CdmInstance");
    mock().expectOneCall("CdmInstance::CreateVgcDrmObject");
    mock().expectOneCall("CdmInstance::CreateKeyTable");

    mock().expectOneCall("AVCU_API_GetSessionType")
              .withParameter("sessionHandle", 1)
              .withOutputParameterReturning("session_type", &session_type, sizeof(AVCU_API_SESSION_TYPE))
              .andReturnValue(AVCU_API_STATUS_OK);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_CreateInstance(1u, NULL, &handle));

    mock().expectOneCall("SYSTEMOBJECT_GetSize");
    mock().expectOneCall("SYSTEMOBJECT_Serialise");
    mock().expectOneCall("AVCU_CDM_SVR_SendInstanceNotification").withParameter("cdmInstanceHandle", handle)
                                                                 .withParameter("exception", SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE)
                                                                 .withParameter("isSystemObjectValid", true);

    CdmInstance *cdmInstanceObject = GetCdmInstance(handle);
    CHECK_EQUAL(cdmInstanceObject->GetAvcuSessionType(), AVCU_API_SESSION_TYPE_ABR_STREAMING);
    CallPrivate_AVCU_CDM_Server_InstanceCallback(cdmInstanceObject, SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, sys_object_handle, NULL);
}

TEST(CdmServer, create_a_session_with_valid_params)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0xFF;

    CdmDecrypterSession *decrypterSession = new CdmDecrypterSessionMock();

    mock().expectOneCall("GetCdmDecrypterSessionInstance").withParameter("cdmDecrypterHandle", handle)
                                                          .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *));

    mock().expectOneCall("handleEvent").onObject(decrypterSession).withParameter("event", CdmDecrypterSessionEvent_RequestLicense)
                                                                  .withParameter("clientId", IPC_HANDLE_INVALID)
                                                                  .withParameter("cdmDecrypterHandle", handle);
    mock().expectOneCall("GetCurrentState");

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_GenerateKeyNonIpc(handle, NULL, NULL));

    delete decrypterSession;

    mock().checkExpectations();
}

TEST(CdmServer, create_a_session_with_invalid_decrypter_handle)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0xFF;
    CdmDecrypterSession *decrypterSession = new CdmDecrypterSessionMock();

    mock().expectOneCall("GetCdmDecrypterSessionInstance").withParameter("cdmDecrypterHandle", handle)
                                                          .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *))
                                                          .andReturnValue((int)AVCU_CDM_API_STATUS_ERROR);
    mock().expectNoCall("handleEvent");
    mock().expectNoCall("GetCurrentState");

    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_Server_GenerateKeyNonIpc(handle, NULL, NULL));

    delete decrypterSession;

    mock().checkExpectations();
}


IGNORE_TEST(CdmServer, media_key_close_non_ipc)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0xff;

    CdmDecrypterSession *decrypterSession = new CdmDecrypterSessionMock();

    mock().expectOneCall("GetCdmDecrypterSessionInstance").withParameter("cdmDecrypterHandle", handle)
                                                                        .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *));

    mock().expectOneCall("handleEvent").onObject(decrypterSession).withParameter("event", CdmDecrypterSessionEvent_Close)
                                                                  .withParameter("clientId", IPC_HANDLE_INVALID)
                                                                  .withParameter("cdmDecrypterHandle", handle);

    SYSTEM_STATUS status = AVCU_CDM_Server_MediaKeyCloseNonIpc(handle);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);

    delete decrypterSession;

    mock().checkExpectations();
}

TEST(CdmServer, media_key_close_non_ipc_with_invalid_decrypter_handle)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0xff;

    CdmDecrypterSession *decrypterSession = new CdmDecrypterSessionMock();

    mock().expectOneCall("GetCdmDecrypterSessionInstance").withParameter("cdmDecrypterHandle", handle)
                                                                        .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *))
                                                                        .andReturnValue((int)AVCU_CDM_API_STATUS_ERROR);

    mock().expectNoCall("handleEvent");

    SYSTEM_STATUS status = AVCU_CDM_Server_MediaKeyCloseNonIpc(handle);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);

    delete decrypterSession;

    mock().checkExpectations();
}

IGNORE_TEST(CdmServer, media_key_remove_non_ipc)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0xff;

    CdmDecrypterSession *decrypterSession = new CdmDecrypterSessionMock();

    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = 1;

    mock().expectOneCall("GetCdmDecrypterSessionInstanceAndCdmInstance").withParameter("cdmDecrypterHandle", handle)
                                                                        .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *))
                                                                        .withOutputParameterReturning("pcdmInstanceHandle", &cdmInstanceHandle, sizeof(cdmInstanceHandle));

    mock().expectOneCall("handleEvent").onObject(decrypterSession).withParameter("event", CdmDecrypterSessionEvent_Remove)
                                                                  .withParameter("clientId", IPC_HANDLE_INVALID)
                                                                  .withParameter("cdmDecrypterHandle", handle);
    mock().expectOneCall("AVCU_CDM_StateMachine_MediaKeyRemove");
    mock().expectOneCall("CdmInstance::DeleteCdmDecrypterSession").withParameter("cdmDecrypterHandle", handle);

    SYSTEM_STATUS status = AVCU_CDM_Server_MediaKeyRemoveNonIpc(handle);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, status);

    delete decrypterSession;

    mock().checkExpectations();
}

TEST(CdmServer, media_key_remove_non_ipc_with_invalid_decrypter_handle)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0xff;

    CdmDecrypterSession *decrypterSession = new CdmDecrypterSessionMock();

    AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle = 0;

    mock().expectOneCall("GetCdmDecrypterSessionInstanceAndCdmInstance").withParameter("cdmDecrypterHandle", handle)
                                                                        .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *))
                                                                        .withOutputParameterReturning("pcdmInstanceHandle", &cdmInstanceHandle, sizeof(cdmInstanceHandle))
                                                                        .andReturnValue((int)AVCU_CDM_API_STATUS_ERROR);

    mock().expectNoCall("handleEvent");
    mock().expectNoCall("AVCU_CDM_StateMachine_MediaKeyRemove");
    mock().expectNoCall("CdmInstance::DeleteCdmDecrypterSession");

    SYSTEM_STATUS status = AVCU_CDM_Server_MediaKeyRemoveNonIpc(handle);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_ERROR, status);

    delete decrypterSession;

    mock().checkExpectations();
}

TEST(CdmServer, update_decrypter_with_valid_device_instance)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 0xFF;

    CdmDecrypterSession *decrypterSession = new CdmDecrypterSessionMock();

    mock().expectOneCall("GetCdmDecrypterSessionInstance").withParameter("cdmDecrypterHandle", handle)
                                                          .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *));

    mock().expectOneCall("UpdateDecrypterDeviceInstance").onObject(decrypterSession).withParameter("deviceInstance", 1u);

    LONGS_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_Server_UpdateDecrypterDeviceInstance(handle, 1u));

    delete decrypterSession;

    mock().checkExpectations();
}

TEST(CdmServer, session_decrypt_success)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;

    CdmDecrypterSession * decrypterSession = new CdmDecrypterSessionMock();

    int sectionInfoFlag = 0xdeadbeef;
    uint8_t buffer[64];
    uint8_t keyId[] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
    uint8_t iv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

    mock().expectOneCall("GetCdmDecrypterSessionInstance")
          .withParameter("cdmDecrypterHandle", handle)
          .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *));

    mock().expectOneCall("Decrypt")
          .onObject(decrypterSession)
          .withParameter("sectionInfoFlag", sectionInfoFlag);

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_CDM_Server_SessionDecrypt(handle,
                                                                  sectionInfoFlag,
                                                                  buffer,
                                                                  sizeof(buffer),
                                                                  keyId,
                                                                  sizeof(keyId),
                                                                  iv)));
    delete decrypterSession;
    mock().checkExpectations();
}

TEST(CdmServer, session_decrypt_failure)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;

    CdmDecrypterSession * decrypterSession = new CdmDecrypterSessionMock();

    int sectionInfoFlag = 0xdeadbeef;
    uint8_t buffer[64];
    uint8_t keyId[] = { 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32 };
    uint8_t iv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

    mock().expectOneCall("GetCdmDecrypterSessionInstance")
          .withParameter("cdmDecrypterHandle", handle)
          .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *));

    mock().expectOneCall("Decrypt")
          .onObject(decrypterSession)
          .withParameter("sectionInfoFlag", sectionInfoFlag)
          .andReturnValue(AVCU_CDM_API_STATUS_ERROR);

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(AVCU_CDM_Server_SessionDecrypt(handle,
                                                                   sectionInfoFlag,
                                                                   buffer,
                                                                   sizeof(buffer),
                                                                   keyId,
                                                                   sizeof(keyId),
                                                                   iv)));

    delete decrypterSession;
    mock().checkExpectations();
}

TEST(CdmServer, get_decryption_params)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;

    CdmDecrypterSession * decrypterSession = new CdmDecrypterSessionMock();

    mock().expectOneCall("GetCdmDecrypterSessionInstance")
          .withParameter("cdmDecrypterHandle", handle)
          .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *));

    AVCU_CDM_API_SESSION_DECRYPTION_PARAMS sessionDecryptionParams;
    sessionDecryptionParams.inPlaceSupported = 1;
    sessionDecryptionParams.blockSizeMin = 10;
    sessionDecryptionParams.blockSizeMax = 20;
    sessionDecryptionParams.blockSizeStep = 5;
    sessionDecryptionParams.blockAddressAlignment = 6;

    mock().expectOneCall("GetDecryptionParams")
          .onObject(decrypterSession)
          .withOutputParameterReturning("decryptionParams", &sessionDecryptionParams, sizeof(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS))
          .andReturnValue(AVCU_CDM_API_STATUS_OK);

    AVCU_CDM_API_SESSION_DECRYPTION_PARAMS decryptionParams;

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_CDM_Server_SessionGetDecryptionParams(handle,
                                                                              &decryptionParams)));

    MEMCMP_EQUAL(&sessionDecryptionParams, &decryptionParams, sizeof(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS));

    delete decrypterSession;
    mock().checkExpectations();
}

TEST(CdmServer, get_decryption_params_failure)
{
    AVCU_CDM_API_DECRYPTER_HANDLE handle = 1;

    CdmDecrypterSession * decrypterSession = new CdmDecrypterSessionMock();

    mock().expectOneCall("GetCdmDecrypterSessionInstance")
          .withParameter("cdmDecrypterHandle", handle)
          .withOutputParameterReturning("cdmDecrypterSessionInstance", &decrypterSession, sizeof(void *));

    AVCU_CDM_API_SESSION_DECRYPTION_PARAMS sessionDecryptionParams;
    sessionDecryptionParams.inPlaceSupported = 1;
    sessionDecryptionParams.blockSizeMin = 10;
    sessionDecryptionParams.blockSizeMax = 20;
    sessionDecryptionParams.blockSizeStep = 5;
    sessionDecryptionParams.blockAddressAlignment = 6;

    mock().expectOneCall("GetDecryptionParams")
          .onObject(decrypterSession)
          .withOutputParameterReturning("decryptionParams", &sessionDecryptionParams, sizeof(AVCU_CDM_API_SESSION_DECRYPTION_PARAMS))
          .andReturnValue(AVCU_CDM_API_STATUS_ERROR);

    AVCU_CDM_API_SESSION_DECRYPTION_PARAMS decryptionParams;

    CHECK_FALSE(SYSTEM_STATUS_IS_OK(AVCU_CDM_Server_SessionGetDecryptionParams(handle,
                                                                               &decryptionParams)));

    delete decrypterSession;
    mock().checkExpectations();
}
