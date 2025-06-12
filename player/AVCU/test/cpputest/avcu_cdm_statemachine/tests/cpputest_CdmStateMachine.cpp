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
    #include "systemstring.h"
}
#include "avcu_cdm_statemachine_adapter.hpp"
#include "avcu_cdm_decrypter.hpp"
#include "avcu_cdm_decrypter.mock.hpp"
#include "ipctl.fff.h"

using namespace CDMCPP;

TEST_GROUP(CdmStateMachine)
{
    void setup()
    {
        FFF_RESET;
    }

    void teardown()
    {
        mock().clear();
    }
};

void Mock_AVCU_CDM_API_SessionCallback(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
        const void *userData,
        AVCU_CDM_API_EventType eventType,
        const uint8_t *eventData,
        uint32_t eventLen)
{
    mock().actualCall("AVCU_CDM_API_SessionCallback");
}



TEST(CdmStateMachine, check_that_generate_key_does_not_reply_if_client_id_is_invalid)
{
    AVCU_CDM_IPC_MESSAGE message;

    message.clientId = IPC_HANDLE_INVALID;
    message.payload.generateKeyInfo.cdmSessionCallback = Mock_AVCU_CDM_API_SessionCallback;

    AVCU_CDM_API_EventType eventType;

    CdmDecrypterSession * cdmDecrypterMockSession = new CdmDecrypterMockSession();

    mock().expectOneCall("CDMCPP::GetCdmDecrypterSessionInstance")
          .withOutputParameterReturning("cdmDecrypterSessionInstance", &cdmDecrypterMockSession, sizeof(void *));

    mock().expectOneCall("AVCU_CDM_API_SessionCallback");

    SYSTEM_STATUS status = CallPrivate_AVCU_CDM_StateMachine_GenerateKey((uint8_t *) &message, sizeof(message), &eventType);

    mock().checkExpectations();

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    // IPC_TL_SERVER_Send is used to send the reply - it should not have been
    // called in this case.
    LONGS_EQUAL(0, IPC_TL_SERVER_Send_fake.call_count);

    delete cdmDecrypterMockSession;
}


TEST(CdmStateMachine, check_that_generate_key_does_reply_if_client_id_is_valid)
{
    AVCU_CDM_IPC_MESSAGE message;

    message.clientId = !IPC_HANDLE_INVALID;
    AVCU_CDM_API_EventType eventType;

    CdmDecrypterSession * cdmDecrypterMockSession = new CdmDecrypterMockSession();

    IPC_TL_SERVER_Send_fake.return_val = IPC_TL_STATUS_OK;

    mock().expectOneCall("CDMCPP::GetCdmDecrypterSessionInstance")
          .withOutputParameterReturning("cdmDecrypterSessionInstance", &cdmDecrypterMockSession, sizeof(void *));

    SYSTEM_STATUS status = CallPrivate_AVCU_CDM_StateMachine_GenerateKey((uint8_t *) &message, sizeof(message), &eventType);

    mock().checkExpectations();

    CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));

    // IPC_TL_SERVER_Send is used to send the reply - it should have been
    // called in this case.
    LONGS_EQUAL(1, IPC_TL_SERVER_Send_fake.call_count);

    delete cdmDecrypterMockSession;
}
