#include "cmdc_hep_test.h"

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern SYSTEM_STATUS               cmdc_hep_response_status_flag;

static void cmdc_hep_test_create_viewed_event_success(void);
static void cmdc_hep_test_parallel_create_viewed_event_request(void);
static void cmdc_hep_test_create_viewed_event_with_invalid_client_handle(void);
static void cmdc_hep_test_create_viewed_event_with_NULL_config_params(void);
static void cmdc_hep_test_create_viewed_event_with_NULL_request_handle(void);
static void cmdc_hep_test_create_viewed_event_with_invalid_purchase_id(void);
static void cmdc_hep_test_create_viewed_event_without_setting_deviceinfo(void);
static void cmdc_hep_test_create_viewed_event_before_cmdc_hep_init(void);

static void cmdc_hep_test_create_viewed_event_success(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t         config_param;
    CMDC_HEP_API_RequestHandle_t                  request_handle = 0;
    SYSTEMLOCATOR_Handle                    cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_success"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(g_cmdc_hep_client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
        }

        SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);

        status = CMDC_HEP_API_DestroyRequest(request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest  failed"));
        }

    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_success : Exit");
}

static void cmdc_hep_test_parallel_create_viewed_event_request(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t         config_param1;
    CMDC_HEP_API_RequestConfigParams_t         config_param2;
    CMDC_HEP_API_RequestHandle_t                  request_handle1 = 0;
    CMDC_HEP_API_RequestHandle_t                  request_handle2 = 0;
    SYSTEMLOCATOR_Handle                    cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_success"));

    cmdc_hep_test_init_all();

    config_param1.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param1.callback = cmdc_hep_response_listener_Cb;
    config_param1.user_tag = 10;

    config_param2.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param2.callback = cmdc_hep_response_listener_Cb;
    config_param2.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(g_cmdc_hep_client_handle,&config_param1,cmdc_hep_purchase_id,&request_handle1);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest for req_hdl1 success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest req_hdl1 failed"));
        }

        status = CMDC_HEP_API_CreateViewedEventRequest(g_cmdc_hep_client_handle,&config_param2,cmdc_hep_purchase_id,&request_handle2);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest req_hdl2 success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest req_hdl2 failed"));
        }

        SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);

        status = CMDC_HEP_API_DestroyRequest(request_handle1);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest req_hdl1 success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest req_hdl1 failed"));
        }

        status = CMDC_HEP_API_DestroyRequest(request_handle2);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest req_hdl2 success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest req_hdl2 failed"));
        }
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_parallel_create_viewed_event_request : Exit");
}

static void cmdc_hep_test_create_viewed_event_with_invalid_client_handle(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_with_invalid_client_handle"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
        if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
        }
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_with_invalid_client_handle : Exit");
}

static void cmdc_hep_test_create_viewed_event_with_invalid_client_handle1(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = 123456;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id = 1234U;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_with_invalid_client_handle"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
        if(CMDC_HEP_API_STATUS_FAILED == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
        }
    }

    SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }
    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_with_invalid_client_handle : Exit");
}

static void cmdc_hep_test_create_viewed_event_with_NULL_config_params(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_with_NULL_config_params"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }
    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }
    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,NULL,cmdc_hep_purchase_id,&request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
        if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
        }
        SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_with_NULL_config_params : Exit");
}

static void cmdc_hep_test_create_viewed_event_with_NULL_request_handle(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_with_NULL_request_handle"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }
    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,&config_param,cmdc_hep_purchase_id,NULL);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
        if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
        }
        SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_with_NULL_request_handle : Exit");
}

static void cmdc_hep_test_create_viewed_event_with_invalid_purchase_id(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_with_invalid_purchase_id"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }
    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
    }

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_with_invalid_purchase_id : Exit");
}

static void cmdc_hep_test_create_viewed_event_without_setting_deviceinfo(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_without_setting_deviceinfo"));

    status = CMDC_HEP_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Init failed"));
    }
    status = CMDC_HEP_API_RegisterClient((char *)CMDC_HEP_TEST_COMPONENT_NAME, &client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC, SYSTEMLOCATOR_TYPE_HEP_PURCHASE, &cmdc_hep_purchase_id) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(cmdc_hep_purchase_id, SYSTEMLOCATOR_PROPID_S_PURCHASE_ID, (uint8_t *)"32225") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
        if(CMDC_HEP_API_STATUS_FAILED == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
        }
        SYSTEMLOCATOR_Delete(cmdc_hep_purchase_id);
    }
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_with_NULL_request_handle : Exit");
}


static void cmdc_hep_test_create_viewed_event_before_cmdc_hep_init(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ClientHandle_t           client_handle = 2;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    SYSTEMLOCATOR_Handle            cmdc_hep_purchase_id = 123;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_create_viewed_event_before_cmdc_hep_init"));

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreateViewedEventRequest(client_handle,&config_param,cmdc_hep_purchase_id,&request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreateViewedEventRequest failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT("cmdc_hep_test_create_viewed_event_before_hep_init : Exit");
}
static const char *gTestCaseNames[] =
{
    "SUCCESSFUL EXECUTION OF CREATE VIEWED EVENT",
    "PARALLEL CREATE VIEWED EVENT REQUEST",
    "CREATE VIEWED EVENT REQUEST WITH INVALID CLIENT HANDLE",
    "CREATE VIEWED EVENT REQUEST WITH NULL CONFIG PARAMS",
    "CREATE VIEWED EVENT REQUEST WITH NULL REQUEST HANDLE",
    "CREATE VIEWED EVENT REQUEST WITH INVALID PURCHASE ID",
    "CREATE VIEWED EVENT REQUEST WITHOUT SETTING DEVICE INFO",
    "CREATE VIEWED EVENT REQUEST BEFORE CMDC_HEP INIT",
    "CREATE VIEWED EVENT REQUEST WITH NON EXIST CLIENT HANDLE"
};

static const CU_TestFunc gViewedEventTestsArr[] =
{
    cmdc_hep_test_create_viewed_event_success,
    cmdc_hep_test_parallel_create_viewed_event_request,
    cmdc_hep_test_create_viewed_event_with_invalid_client_handle,
    cmdc_hep_test_create_viewed_event_with_NULL_config_params,
    cmdc_hep_test_create_viewed_event_with_NULL_request_handle,
    cmdc_hep_test_create_viewed_event_with_invalid_purchase_id,
    cmdc_hep_test_create_viewed_event_without_setting_deviceinfo,
    cmdc_hep_test_create_viewed_event_before_cmdc_hep_init,
    cmdc_hep_test_create_viewed_event_with_invalid_client_handle1
};

CU_ErrorCode cmdc_hep_test_add_test_suite_create_viewed_event(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_create_viewed_event"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gViewedEventTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

