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
    #include "avcu_cdm_server_ipc.h"
    #include "ipc_tl_server.h"

    extern SYSTEM_STATUS AVCU_CDM_SVR_StoreClientId(uint8_t clientId);
    extern SYSTEM_STATUS AVCU_CDM_SVR_RemoveClientId(uint8_t clientId);
    extern SYSTEM_STATUS AVCU_CDM_SVR_StoreInstanceHandle(uint8_t clientId, AVCU_CDM_API_INSTANCE_HANDLE instanceHandle);
    extern SYSTEM_STATUS AVCU_CDM_SVR_RemoveInstanceHandle(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle);
    extern SYSTEM_STATUS AVCU_CDM_SVR_GetClientIdByInstanceHandle(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle, uint8_t *clientId);
}

#include "avcu_cdm_decrypter.hpp"

using namespace CDMCPP;

TEST_GROUP(CdmServerIpc)
{
    void setup()
    {
        FFF_RESET;

        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_CDM_SVR_IPC_Init()));
    }

    void teardown()
    {
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_CDM_SVR_IPC_Term()));

        mock().clear();
    }
};

TEST(CdmServerIpc, StoreClientId_FailsToFindFreeEntry)
{
    uint8_t clientId1 = 0x01;
    uint8_t clientId2 = 0x02;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK,    AVCU_CDM_SVR_StoreClientId(clientId1));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_StoreClientId(clientId2));
}

TEST(CdmServerIpc, StoreInstanceHandle_FailsToFindFreeEntry)
{
    uint8_t clientId = 0x01;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreClientId(clientId));

    for (uint32_t i = 0u; i < MAX_NUMBER_OF_CDM_INSTANCES; i++)
    {
        CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, i));
    }

    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_StoreInstanceHandle(clientId, 0xFF));
}

TEST(CdmServerIpc, StoreInstanceHandle_FailsToFindGivenClientId)
{
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;
    uint8_t clientId = 0x04;
    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle));
}

TEST(CdmServerIpc, RemoveInstanceHandle_FailsToFindGivenInstanceHandle)
{
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;
    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_RemoveInstanceHandle(instanceHandle));
}

TEST(CdmServerIpc, RemoveInstanceHandle_RemovesCorrectEntry)
{
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle1 = 0xAA;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle2 = 0xBB;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle3 = 0xCC;
    uint8_t clientId = 0x01;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreClientId(clientId));
    
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle1));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle2));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle3));

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_RemoveInstanceHandle(instanceHandle2));

    uint8_t retirevedClientId = 0;
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK,    AVCU_CDM_SVR_GetClientIdByInstanceHandle(instanceHandle1, &retirevedClientId));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_GetClientIdByInstanceHandle(instanceHandle2, &retirevedClientId));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK,    AVCU_CDM_SVR_GetClientIdByInstanceHandle(instanceHandle3, &retirevedClientId));
}

TEST(CdmServerIpc, GetClientIdByInstanceHandle_FailsToFindGivenInstanceHandle)
{
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;
    uint8_t retirevedClientId = 0x00;
    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_GetClientIdByInstanceHandle(instanceHandle, &retirevedClientId));
}

TEST(CdmServerIpc, GetClientIdByInstanceHandle_ReturnsValidInstanceHandle)
{
    uint8_t clientId = 0x04;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreClientId(clientId));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle));

    uint8_t retirevedClientId = 0x00;
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_GetClientIdByInstanceHandle(instanceHandle, &retirevedClientId));
    CHECK_EQUAL(clientId, retirevedClientId);

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_RemoveInstanceHandle(instanceHandle));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_RemoveClientId(clientId));
}

TEST(CdmServerIpc, GetClientIdByInstanceHandle_FailsToFindInstanceHandleAfterClientRemoval)
{
    uint8_t clientId = 0x04;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreClientId(clientId));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle));

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_RemoveClientId(clientId));

    uint8_t retirevedClientId = 0x00;
    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_GetClientIdByInstanceHandle(instanceHandle, &retirevedClientId));
}

TEST(CdmServerIpc, GetClientIdByInstanceHandle_FailsToFindInstanceHandleAfterInstanceHandleRemoval)
{
    uint8_t clientId = 0x04;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreClientId(clientId));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle));

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_RemoveInstanceHandle(instanceHandle));

    uint8_t retirevedClientId = 0x00;
    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_GetClientIdByInstanceHandle(instanceHandle, &retirevedClientId));
}

TEST(CdmServerIpc, SendInstanceNotification_Success)
{
    AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type = AVCU_CDM_IPC_MSG_TO_CLI_CDM_INSTANCE_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    uint8_t clientId = 0x04;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreClientId(clientId));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle));

    mock().expectOneCall("IPC_TL_SERVER_Send").withParameter("clientNumber", clientId);

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_SendInstanceNotification(instanceHandle, msg_type, &message, sizeof(AVCU_CDM_IPC_MESSAGE)));
}

TEST(CdmServerIpc, SendInstanceNotification_FailsToFindInstanceHandle)
{
    AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type = AVCU_CDM_IPC_MSG_TO_CLI_CDM_INSTANCE_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;

    mock().expectNoCall("IPC_TL_SERVER_Send");

    CHECK_EQUAL(AVCU_CDM_API_STATUS_ERROR, AVCU_CDM_SVR_SendInstanceNotification(instanceHandle, msg_type, &message, sizeof(AVCU_CDM_IPC_MESSAGE)));
}

TEST(CdmServerIpc, SendInstanceNotification_IpcReturnsFailure)
{
    AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type = AVCU_CDM_IPC_MSG_TO_CLI_CDM_INSTANCE_ERROR;
    AVCU_CDM_IPC_MESSAGE message;
    uint8_t clientId = 0x04;
    AVCU_CDM_API_INSTANCE_HANDLE instanceHandle = 0xAA;

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreClientId(clientId));
    CHECK_EQUAL(AVCU_CDM_API_STATUS_OK, AVCU_CDM_SVR_StoreInstanceHandle(clientId, instanceHandle));

    mock().expectOneCall("IPC_TL_SERVER_Send").withParameter("clientNumber", clientId).andReturnValue((int)IPC_TL_STATUS_FAIL);

    CHECK_EQUAL(AVCU_CDM_API_STATUS_OS_FAILURE, AVCU_CDM_SVR_SendInstanceNotification(instanceHandle, msg_type, &message, sizeof(AVCU_CDM_IPC_MESSAGE)));
}
