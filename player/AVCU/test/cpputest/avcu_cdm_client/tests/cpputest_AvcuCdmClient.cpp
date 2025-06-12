#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"
#include <string.h>
#include <stdint.h>

extern "C"
{
    /* Add c only include files here */
    #include "fff.h"
    #include "systemutil_api.fff.h"
    #include "system_common.h"
    #include "avcu_cdm_ipc_common.h"
    #include "avcu_cdm_client_ipc.h"
    #include "avcu_cdm_client_ipc_adapter.h"
}

#define VALID_CDM_INSTANCE_HANDLE 0xAABB

static uint32_t f_instance_cb_n_calls = 0u;
static SYSTEMOBJECT_HANDLE f_instance_cb_obj_hande = 0u;

void cdm_instance_cb(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle, SYSTEM_EXCEPTION_Type exception, SYSTEMOBJECT_HANDLE objectHandle)
{
    LONGS_EQUAL(VALID_CDM_INSTANCE_HANDLE, cdmInstanceHandle);
    LONGS_EQUAL(SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, exception);

    f_instance_cb_obj_hande = objectHandle;
    f_instance_cb_n_calls++;
}



TEST_GROUP(AVCU_CDM_CLIENT)
{
    void send_vgc_notification(AVCU_CDM_API_InstanceCallback cb, bool addSystemObject)
    {
        AVCU_CDM_IPC_MESSAGE msg = { 0 };
        uint8_t data[] = { 0x01, 0x02, 0x0FF };

        msg.type.msgToClient_type = AVCU_CDM_IPC_MSG_TO_CLI_CDM_INSTANCE_ERROR;
        msg.payload.cdmInstanceErrorNotyfication.cdmInstanceHandle = VALID_CDM_INSTANCE_HANDLE;
        msg.payload.cdmInstanceErrorNotyfication.cdmInstanceCallback = cb;
        msg.payload.cdmInstanceErrorNotyfication.exception = SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE;
        msg.payload.cdmInstanceErrorNotyfication.isSystemObjectValid = addSystemObject;
        if (addSystemObject)
        {
            msg.payload.cdmInstanceErrorNotyfication.serialisedSystemObject.szData = sizeof(data);
            msg.payload.cdmInstanceErrorNotyfication.serialisedSystemObject.pBuf = data;
        }
        CHECK_FALSE(CallPrivate_AVCU_CDM_CLIENT_HandleMsg((uint8_t *)&msg, sizeof(AVCU_CDM_IPC_MESSAGE)));
    }

    void setup()
    {
        FFF_RESET;

        SYSTEMUTIL_CTX_Context ctx;

        f_instance_cb_n_calls = 0u;
        f_instance_cb_obj_hande = 0u;

        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_CDM_CLIENT_IPC_Init(ctx)));
    }

    void teardown()
    {
        CHECK_TRUE(SYSTEM_STATUS_IS_OK(AVCU_CDM_CLIENT_IPC_Term()));

        mock().clear();
    }
};

TEST(AVCU_CDM_CLIENT, client_receives_valid_notification)
{
    mock().expectOneCall("SYSTEMOBJECT_Deserialise");

    send_vgc_notification(cdm_instance_cb, true);

    LONGS_EQUAL(1u, f_instance_cb_n_calls);
    CHECK_TRUE(f_instance_cb_obj_hande != SYSTEMOBJECT_HANDLE_INVALID);
}

TEST(AVCU_CDM_CLIENT, client_receives_valid_notification_without_sys_object)
{
    mock().expectNoCall("SYSTEMOBJECT_Deserialise");

    send_vgc_notification(cdm_instance_cb, false);

    LONGS_EQUAL(1u, f_instance_cb_n_calls);
    CHECK_TRUE(f_instance_cb_obj_hande == SYSTEMOBJECT_HANDLE_INVALID);
}


TEST(AVCU_CDM_CLIENT, client_receive_valid_notification_but_object_serialisation_fails)
{
    mock().expectOneCall("SYSTEMOBJECT_Deserialise").andReturnValue((int)SYSTEMOBJECT_STATUS_NOT_OK);;

    send_vgc_notification(cdm_instance_cb, true);

    LONGS_EQUAL(0u, f_instance_cb_n_calls);
}

TEST(AVCU_CDM_CLIENT, client_receives_notification_with_null_cb)
{
    mock().expectNoCall("SYSTEMOBJECT_Deserialise");

    send_vgc_notification(NULL, true);

    LONGS_EQUAL(0u, f_instance_cb_n_calls);
}
