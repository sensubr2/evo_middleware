#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

static void test_create_request_when_cmdc_disabled(void);
static void test_perform_request_when_cmdc_disabled(void);
static void test_set_availability_status_twice(void);
static void test_register_multiple_clients(void);
static void test_set_avail_status_with_invalid_params(void);
static void test_register_availibilty_listener_for_unregistered_client(void);
static void test_register_availability_listener_before_cmdc_init(void);

static void test_cmdc_status_callback (CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag);
static void cmdc_multiple_clients_test_CB_client1(CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag);
static void cmdc_multiple_clients_test_CB_client2(CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag);
static void cmdc_multiple_clients_test_CB_client3(CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag);

static void test_cmdc_status_callback (CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_status_callback"));

    CMDC_TEST_ERROR(("new availableStatus is %d, and user_tag is %d", availableStatus, userTag));

    test_cmdc_sem_unlock();

    CMDC_TEST_FUNC_EXIT(0);

}

static void cmdc_multiple_clients_test_CB_client1(CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag)
{
    CMDC_TEST_DECLARE_FUNC(("cmdc_multiple_clients_test_CB_client1"));

    CMDC_TEST_ERROR(("new availableStatus is %d, and user_tag is %d", availableStatus, userTag));

    CU_ASSERT_EQUAL(10U, userTag);
    if(10U != userTag)
        CMDC_TEST_ERROR(("cmdc_multiple_clients_test_CB_client1 : Failed"));
    else
        CMDC_TEST_ERROR(("cmdc_multiple_clients_test_CB_client1 : Success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_multiple_clients_test_CB_client2(CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag)
{
    CMDC_TEST_DECLARE_FUNC(("cmdc_multiple_clients_test_CB_client2"));

    CMDC_TEST_ERROR(("new availableStatus is %d, and user_tag is %d", availableStatus, userTag));

    CU_ASSERT_EQUAL(20U, userTag);
    if(20U != userTag)
        CMDC_TEST_ERROR(("cmdc_multiple_clients_test_CB_client2 : Failed"));
    else
        CMDC_TEST_ERROR(("cmdc_multiple_clients_test_CB_client2 : Success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_multiple_clients_test_CB_client3(CMDC_API_AvailabilityStatus_t  availableStatus, uint32_t userTag)
{
    CMDC_TEST_DECLARE_FUNC(("cmdc_multiple_clients_test_CB_client3"));

    CMDC_TEST_ERROR(("new availableStatus is %d, and user_tag is %d", availableStatus, userTag));

    CU_ASSERT_EQUAL(30U, userTag);
    if(30U != userTag)
        CMDC_TEST_ERROR(("cmdc_multiple_clients_test_CB_client3 : Failed"));
    else
        CMDC_TEST_ERROR(("cmdc_multiple_clients_test_CB_client3 : Success"));

    test_cmdc_sem_unlock();

    CMDC_TEST_FUNC_EXIT(0);

}


static void test_create_request_when_cmdc_disabled(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    SYSTEMLANG_ISO639                        default_lang;
    CMDC_API_AvailabilityStatus_t            availableStatus = CMDC_API_UNAVAILABLE;
    CMDC_API_AvailabilityStatus_t            currentStatus = CMDC_API_UNDEF;

    CMDC_TEST_DECLARE_FUNC(("test_create_request_when_cmdc_disabled"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_RegisterAvailabilityListener(client_handle, test_cmdc_status_callback, &currentStatus, 0U);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Success"));

    CMDC_TEST_ERROR(("current availability Status is %d", currentStatus));

    status = CMDC_API_SetAvailability(availableStatus);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Success"));

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_UNAVAILABLE, status);
    if(status != CMDC_API_STATUS_UNAVAILABLE)
        CMDC_TEST_ERROR(("status is NOT CMDC_API_STATUS_UNAVAILABLE"));
    else
        CMDC_TEST_ERROR(("status is CMDC_API_STATUS_UNAVAILABLE"));

    test_cmdc_sem_lock(0);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_perform_request_when_cmdc_disabled(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    SYSTEMLANG_ISO639                        default_lang;
    CMDC_API_AvailabilityStatus_t            availableStatus = CMDC_API_UNAVAILABLE;
    CMDC_API_AvailabilityStatus_t            currentStatus = CMDC_API_UNDEF;

    CMDC_TEST_DECLARE_FUNC(("test_perform_request_when_cmdc_disabled"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_RegisterAvailabilityListener(client_handle, test_cmdc_status_callback, &currentStatus, 0U);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Success"));

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Success"));

    status = CMDC_API_SetAvailability(availableStatus);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Success"));

    CMDC_TEST_ERROR(("current availability Status is %d", currentStatus));    
    
    status = CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_UNAVAILABLE, status);
    if(status != CMDC_API_STATUS_UNAVAILABLE)
        CMDC_TEST_ERROR(("status is NOT CMDC_API_STATUS_UNAVAILABLE"));
    else
        CMDC_TEST_ERROR(("status is CMDC_API_STATUS_UNAVAILABLE"));

    test_cmdc_sem_lock(0);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_set_availability_status_twice(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    SYSTEMLANG_ISO639                        default_lang;
    CMDC_API_AvailabilityStatus_t            availableStatus = CMDC_API_UNAVAILABLE;
    CMDC_API_AvailabilityStatus_t            currentStatus = CMDC_API_UNDEF;

    CMDC_TEST_DECLARE_FUNC(("test_set_availability_status_twice"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_RegisterAvailabilityListener(client_handle, test_cmdc_status_callback, &currentStatus, 0U);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Success"));

    status = CMDC_API_SetAvailability(availableStatus);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Success"));

    status = CMDC_API_SetAvailability(availableStatus);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Success"));

    test_cmdc_sem_lock(0);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_register_multiple_clients(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   clientHandle1 = 1U;
    CMDC_API_Client_Handle                   clientHandle2 = 2U;
    CMDC_API_Client_Handle                   clientHandle3 = 3U;
    uint8_t                                  componentName1[] = "TestApp_1";
    uint8_t                                  componentName2[] = "TestApp_2";
    CMDC_API_AvailabilityStatus_t            availableStatus = CMDC_API_UNAVAILABLE;
    CMDC_API_AvailabilityStatus_t            currentStatus = CMDC_API_UNDEF;
    uint32_t                                 userTag1 = 10U;
    uint32_t                                 userTag2 = 20U;
    uint32_t                                 userTag3 = 30U;
    SYSTEMLANG_ISO639                        default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_register_multiple_clients"));

    cmdc_pb_test_init_all(&clientHandle3, &default_lang, "1234", "101");

    status = CMDC_API_Register_Client((char *)componentName1, &clientHandle1);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_Register_Client success"));

    status = CMDC_API_Register_Client((char *)componentName2, &clientHandle2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_Register_Client success"));

    status = CMDC_API_RegisterAvailabilityListener(clientHandle1, cmdc_multiple_clients_test_CB_client1, &currentStatus, userTag1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Success"));

    status = CMDC_API_RegisterAvailabilityListener(clientHandle2, cmdc_multiple_clients_test_CB_client2, &currentStatus, userTag2);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Success"));

    status = CMDC_API_RegisterAvailabilityListener(clientHandle3, cmdc_multiple_clients_test_CB_client3, &currentStatus, userTag3);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_RegisterAvailabilityListener : Success"));

    status = CMDC_API_SetAvailability(availableStatus);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Failed"));
    else
        CMDC_TEST_ERROR(("CMDC_API_SetAvailability : Success"));

    test_cmdc_sem_lock(0);

    status =  CMDC_API_UnRegister_Client(clientHandle1);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status =  CMDC_API_UnRegister_Client(clientHandle2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    cmdc_pb_test_destroy_all(clientHandle3);

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_register_availibilty_listener_for_unregistered_client(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   clientHandle1 = 1U;
    CMDC_API_Client_Handle                   clientHandle2 = 2U;
    CMDC_API_AvailabilityStatus_t            currentStatus = CMDC_API_UNDEF;
    uint32_t                                 userTag1 = 10U;
    SYSTEMLANG_ISO639                        default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_register_availibilty_listener_for_unregistered_client"));

    cmdc_pb_test_init_all(&clientHandle1, &default_lang, "1234", "101");

    /*We have not registered the client clientHandle2*/
    status = CMDC_API_RegisterAvailabilityListener(clientHandle2, cmdc_multiple_clients_test_CB_client1, &currentStatus, userTag1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    cmdc_pb_test_destroy_all(clientHandle1);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_set_avail_status_with_invalid_params(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   clientHandle1 = 1U;
    CMDC_API_AvailabilityStatus_t            currentStatus = CMDC_API_UNDEF;
    uint32_t                                 userTag1 = 10U;
    SYSTEMLANG_ISO639                        default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_set_avail_status_with_invalid_params"));

    cmdc_pb_test_init_all(&clientHandle1, &default_lang, "1234", "101");

    status = CMDC_API_RegisterAvailabilityListener(clientHandle1, NULL, &currentStatus, userTag1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    status = CMDC_API_RegisterAvailabilityListener(0U, cmdc_multiple_clients_test_CB_client1, &currentStatus, userTag1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    status = CMDC_API_RegisterAvailabilityListener(clientHandle1, cmdc_multiple_clients_test_CB_client1, NULL, userTag1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    cmdc_pb_test_destroy_all(clientHandle1);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_register_availability_listener_before_cmdc_init(void)
{
    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   clientHandle1 = 1U;
    CMDC_API_AvailabilityStatus_t            currentStatus = CMDC_API_UNDEF;
    uint32_t                                 userTag1 = 10U;

    CMDC_TEST_DECLARE_FUNC(("test_register_availability_listener_before_cmdc_init"));

    status = CMDC_API_RegisterAvailabilityListener(clientHandle1, cmdc_multiple_clients_test_CB_client1, &currentStatus, userTag1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "test_create_request_when_cmdc_disabled",
    "test_perform_request_when_cmdc_disabled",
    "test_set_availability_status_twice",
    "test_register_multiple_clients",
    "test_register_availibilty_listener_for_unregistered_client",
    "test_set_avail_status_with_invalid_params",
    "test_register_availability_listener_before_cmdc_init"
};

static const CU_TestFunc gPsetTestsArr[] =
{
    test_create_request_when_cmdc_disabled,
    test_perform_request_when_cmdc_disabled,
    test_set_availability_status_twice,
    test_register_multiple_clients,
    test_register_availibilty_listener_for_unregistered_client,
    test_set_avail_status_with_invalid_params,
    test_register_availability_listener_before_cmdc_init
};

CU_ErrorCode test_v2_cmdc_add_test_suite_cmdc_availability_status(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_cmdc_availability_status"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gPsetTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


