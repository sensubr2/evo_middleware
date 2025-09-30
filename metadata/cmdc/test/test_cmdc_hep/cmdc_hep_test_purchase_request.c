#include "cmdc_hep_test.h"

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern SYSTEMLANG_ISO639                 cmdc_hep_default_lang;

//extern for retriving Response
extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;
extern CMDC_HEP_API_ObjectHandle_t       g_cmdc_hep_response_handle;
extern SYSTEM_STATUS                    cmdc_hep_response_status_flag;

static void cmdc_hep_test_purchase_req_with_invalid_client_handle(void);
static void cmdc_hep_test_purchase_req_with_NULL_config_params(void);
static void cmdc_hep_test_purchase_req_with_NULL_req_hdl(void);
static void cmdc_hep_test_purchase_req_with_only_device_id(void);
static void cmdc_hep_test_purchase_req_with_only_household_id(void);
static void cmdc_hep_test_purchase_req_without_setting_device_info(void);
static void cmdc_hep_test_purchase_req_before_cmdc_hep_init(void);
static void cmdc_hep_test_req_terminate_without_destroying_req_hdl(void);
static void cmdc_hep_test_req_unreg_terminate_without_destroying_req_hdl(void);
static void cmdc_hep_test_purchase_response_using_GetPurchaseResponse(void);
static void cmdc_hep_test_purchaseTransaction_using_encoding_apis(void);
static void cmdc_hep_test_purchase_request_using_encoding_apis_for_purchaseTransaction(void);
static void cmdc_hep_test_purchaseTransaction_TryToRecreateObject(void);
static void cmdc_hep_test_purchaseTransaction_TryToReinsertProperty(void);
static void cmdc_hep_test_createArrayTwice(void);
static void cmdc_hep_test_createObjectTwice(void);

static void cmdc_hep_test_purchase_req_with_invalid_client_handle(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    uint32_t                        cmdc_hep_purchase_offer_Id = 10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_req_with_invalid_client_handle"));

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

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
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

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_purchase_req_with_NULL_config_params(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    uint32_t                        cmdc_hep_purchase_offer_Id = 10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_req_with_NULL_config_params"));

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

    status = CMDC_HEP_API_CreatePurchaseRequest(client_handle,
                                                NULL,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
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

    CMDC_HEP_TEST_FUNC_EXIT(0);
}
static void cmdc_hep_test_purchase_req_with_NULL_req_hdl(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    uint32_t                        cmdc_hep_purchase_offer_Id = 10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_req_with_NULL_req_hdl"));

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

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(client_handle,
                                                &config_param,
                                                NULL,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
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
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_purchase_req_with_only_device_id(void)
{
    SYSTEM_STATUS                        status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t   config_param;
    CMDC_HEP_API_RequestHandle_t         request_handle = 0;
    CMDC_HEP_API_ClientHandle_t          client_handle;
    uint32_t                             cmdc_hep_purchase_offer_Id = 10;
    CMDC_HEP_API_DeviceInfo_t            *device_info = NULL;
    uint32_t                             num_dev_prop;
    char                                 deviceIdStr[] = "12345";

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_req_with_only_device_id"));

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

    test_cmdc_hep_server_set();

    num_dev_prop = 1;

    device_info = malloc(num_dev_prop * sizeof(CMDC_HEP_API_DeviceInfo_t));

    device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
    device_info[0].num_of_device_values = 1;
    device_info[0].device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((const uint8_t *)deviceIdStr, (uint16_t)strlen((char *)deviceIdStr), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, device_info[0].device_property_value.str_handles) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_HEP_API_SetDeviceInfo(num_dev_prop, device_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
        }
        SYSTEMSTRING_Destroy(device_info[0].device_property_value.str_handles[0]);
        free(device_info[0].device_property_value.str_handles);
        free(device_info);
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

    test_cmdc_hep_sem_init();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv failed"));
    }

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest failed"));
    }

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_UnRegisterClient Success"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_Terminate Success"));
    }

    test_cmdc_hep_sem_destroy();

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_purchase_req_with_only_household_id(void)
{
    SYSTEM_STATUS                        status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t   config_param;
    CMDC_HEP_API_RequestHandle_t         request_handle = 0;
    CMDC_HEP_API_ClientHandle_t          client_handle;
    uint32_t                             cmdc_hep_purchase_offer_Id = 10;
    CMDC_HEP_API_DeviceInfo_t            *device_info = NULL;
    uint32_t                             num_dev_prop;
    char                                 householdIdStr[] = "12345";

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_req_with_only_household_id"));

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

    test_cmdc_hep_server_set();

    num_dev_prop = 1;

    device_info = malloc(num_dev_prop * sizeof(CMDC_HEP_API_DeviceInfo_t));

    device_info[0].device_property_id = CMDC_HEP_API_DEVICE_PROPERTY_S_HOUSEHOLD_ID;
    device_info[0].num_of_device_values = 1;
    device_info[0].device_property_value.str_handles = malloc(sizeof(SYSTEMSTRING_Handle));

    if (SYSTEMSTRING_CreateLong((const uint8_t *)householdIdStr, (uint16_t)strlen((char *)householdIdStr), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, device_info[0].device_property_value.str_handles) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_HEP_API_SetDeviceInfo(num_dev_prop, device_info);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetDeviceInfo failed"));
        }
        SYSTEMSTRING_Destroy(device_info[0].device_property_value.str_handles[0]);
        free(device_info[0].device_property_value.str_handles);
        free(device_info);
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

    test_cmdc_hep_sem_init();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv failed"));
    }

    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest failed"));
    }

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_UnRegisterClient Success"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_Terminate Success"));
    }

    test_cmdc_hep_sem_destroy();

    CMDC_HEP_TEST_FUNC_EXIT(0);
}


static void cmdc_hep_test_purchase_req_without_setting_device_info(void)
{
    SYSTEM_STATUS                        status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t   config_param;
    CMDC_HEP_API_RequestHandle_t         request_handle = 0;
    CMDC_HEP_API_ClientHandle_t          client_handle;
    uint32_t                             cmdc_hep_purchase_offer_Id = 10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_req_without_setting_device_info"));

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

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv failed"));
    }

    status =  CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_UnRegisterClient Success"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_Terminate Success"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_purchase_req_before_cmdc_hep_init(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_ClientHandle_t           client_handle = 2;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    uint32_t                        cmdc_hep_purchase_offer_Id = 10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_req_before_cmdc_hep_init"));

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);

}

static void cmdc_hep_test_req_terminate_without_destroying_req_hdl(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    uint32_t                        cmdc_hep_purchase_offer_Id = 10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_req_terminate_without_destroying_req_hdl"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(g_cmdc_hep_client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv failed"));
    }

    /*commenting mem leak check, as destroy request is not called */
    //cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_req_unreg_terminate_without_destroying_req_hdl(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    uint32_t                        cmdc_hep_purchase_offer_Id = 10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_req_unreg_terminate_without_destroying_req_hdl"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    status = CMDC_HEP_API_CreatePurchaseRequest(g_cmdc_hep_client_handle,
                                                &config_param,
                                                &request_handle,
                                                cmdc_hep_purchase_offer_Id);

    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UTIL_CreatePurchaseRequest for ppv failed"));
    }

    /*commenting mem leak check, as destroy request is not called */
     //cmdc_hep_test_mem_check_end();

    cmdc_hep_test_destroy_all();

    CMDC_HEP_TEST_FUNC_EXIT(0);
}
static void cmdc_hep_test_purchase_response_using_GetPurchaseResponse()
{
    SYSTEM_STATUS status ;
    uint8_t cmdc_hep_purchase_id_string[TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE] = {0};
    CMDC_HEP_API_PurchaseTransactionResponse_t *purchase_response = NULL;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_response_using_GetPurchaseResponse"));

    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        purchase_response = (CMDC_HEP_API_PurchaseTransactionResponse_t *)malloc(sizeof(CMDC_HEP_API_PurchaseTransactionResponse_t));

        status = CMDC_HEP_API_GetPurchaseResponse(g_cmdc_hep_response_handle, purchase_response);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            status = SYSTEMLOCATOR_GetStringProperty(purchase_response->cmdc_hep_purchase_id,SYSTEMLOCATOR_PROPID_S_PURCHASE_ID,TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE,cmdc_hep_purchase_id_string);
            CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
            if(SYSTEMLOCATOR_STATUS_OK != status)
            {
                CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
            }
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_purchase_id   : %s\n",cmdc_hep_purchase_id_string));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_offer_id      : %d\n",purchase_response->cmdc_hep_offer_id));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_rental_period : %d\n",purchase_response->cmdc_hep_rental_period));
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse failed"));
        }
    }
    else if(CMDC_HEP_API_STATUS_FAILED== cmdc_hep_response_status_flag)
    {
        cmdc_hep_test_print_error_response();
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP Server Error"));
    }

    if(NULL != purchase_response)
    {
        free(purchase_response);
    }


}
static void cmdc_hep_test_purchase_request_using_encoding_apis_for_purchaseTransaction()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle_replica;
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle[2]={0};
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle_replica[2]={0};
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;

    char* string = "123456";
    char string1[] = "1234";
    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle sysStrHandle_1[2];
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    uint8_t                 str[256] = "";
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    xuint64_t                  num_value = 1234974;
    xuint64_t                  num_value_replica = 102301;
    xuint64_t                  num_array[] = {1,3,4,5};
    xuint64_t                  num_array_replica[] = {5,4,3,10};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchase_request_using_encoding_apis_for_purchaseTransaction"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    test_get_cmdc_hep_server_with_drm(str);
        if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
    }

    if (SYSTEMSTRING_CreateLong(str, strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }
    else
    {
        status = CMDC_HEP_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
        }
        SYSTEMSTRING_Destroy(handle);
    }
    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle_1[0]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle_1[1]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }


    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Create_Object(request_handle,
                                        purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Set_String(lOffer_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                        1,

                                        &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,
                                        &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Set_Integer64(lPurchaseOption_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                     1,
                                     &num_value);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //setting listed price twice.
    status = CMDC_HEP_API_Set_Integer64(lPurchaseOption_handle,
                                 CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                 1,
                                 &num_value_replica);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //creating purchaseOption object twice.
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,
                                        &lPurchaseOption_handle_replica);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //setting listed price for lPurchaseOption_handle_replica
    status = CMDC_HEP_API_Set_Integer64(lPurchaseOption_handle_replica,
                                 CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
                                 1,
                                 &num_value);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //creating 2 monetary object
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lPurchaseOption_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                        2,
                                        lmonetory_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //creating monetary object[0] property type
    status = CMDC_HEP_API_Set_String(lmonetory_handle[0],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                        1,
                                        &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //creating monetary object replica
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lPurchaseOption_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                        1,
                                        lmonetory_handle_replica);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Set_Integer64(lmonetory_handle_replica[0],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                        1,
                                        &num_value_replica);

    //creating monetary object[1] property promotion
   status = CMDC_HEP_API_Set_Integer64(lmonetory_handle[1],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                        1,
                                        &num_value);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

   status = CMDC_HEP_API_Set_Integer64(lmonetory_handle[0],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                        4,
                                        num_array);

   status = CMDC_HEP_API_Set_Integer64(lmonetory_handle[0],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                        4,
                                        num_array_replica);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Set_String(lmonetory_handle[1],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                        2,
                                        sysStrHandle_1);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);



      (void)SYSTEMSTRING_Destroy(sysStrHandle);
      (void)SYSTEMSTRING_Destroy(sysStrHandle_1);
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    cmdc_hep_test_purchase_response_using_GetPurchaseResponse();
    cmdc_hep_test_destroy_request_response(g_cmdc_hep_client_handle,request_handle);
    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);



}
static void  cmdc_hep_test_purchaseTransaction_using_encoding_apis()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle[2]={0};
    char* string = "123456";
    char string1[] = "1234";
    char* description = "Sports Channel pack 1";
    char* currecy =  "EURO";
    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle sysStrHandle_1[2];
    SYSTEMSTRING_Handle description_sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle currecy_sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle     handle;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint8_t                 str[256] = "";
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    bool                    clonable = true;
    uint32_t                  num_value = 1234974;
    uint32_t                  num_array[] = {1,3,4,5};
    uint32_t                  messageRef = 1234;
    uint32_t                  listedPrice = 1234;
//response
    uint8_t cmdc_hep_purchase_id_string[TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE] = {0};
    CMDC_HEP_API_PurchaseTransactionResponse_t *purchase_response = NULL;



    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchaseTransaction_using_encoding_apis"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    test_get_cmdc_hep_server_with_drm(str);
        if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
    }

    if (SYSTEMSTRING_CreateLong((uint8_t*)str, strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }
    else
    {
        status = CMDC_HEP_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
        }
        SYSTEMSTRING_Destroy(handle);
    }
    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle_1[0]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle_1[1]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)description, (uint16_t)strlen((char *)description), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &description_sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)currecy, (uint16_t)strlen((char *)currecy), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &currecy_sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /*Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Purchase Option Object and its Properties for the request
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,
                                        &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property listerPrice
    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                     1,
                                     &listedPrice);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property messageRef
    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
                                     1,
                                     &messageRef);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property description
    status = CMDC_HEP_API_Set_String(lPurchaseOption_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION,
                                     1,
                                     &description_sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property currency
    status = CMDC_HEP_API_Set_String(lPurchaseOption_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_CURRENCY,
                                     1,
                                     &currecy_sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Offer Object and its Properties for the request
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Offer object's property offerId
    status = CMDC_HEP_API_Set_String(lOffer_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                        1,

                                        &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property monetary object
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lPurchaseOption_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                        2,
                                        lmonetory_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode monetary[0] object's property type
    status = CMDC_HEP_API_Set_String(lmonetory_handle[0],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                        1,
                                        &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode monetary[1] object's property promotion
   status = CMDC_HEP_API_Set_Integer(lmonetory_handle[1],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                        1,
                                        &num_value);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode monetary[0] object's property promotion
   status = CMDC_HEP_API_Set_Integer(lmonetory_handle[0],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                        4,
                                        num_array);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode monetary[1] object's property type
    status = CMDC_HEP_API_Set_String(lmonetory_handle[1],
                                        CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                        2,
                                        sysStrHandle_1);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);




    (void)SYSTEMSTRING_Destroy(sysStrHandle);
    (void)SYSTEMSTRING_Destroy(sysStrHandle_1);
    (void)SYSTEMSTRING_Destroy(currecy_sysStrHandle);
    (void)SYSTEMSTRING_Destroy(description_sysStrHandle);
    /*Performing the Request*/
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Response*/
    status = TEST_WaitForHEPResponse(CMDC_HEP_RESPONSE_WAIT_TIME);
    CU_ASSERT_EQUAL(TEST_CMDC_HEP_STATUS_OK, status);

    CU_ASSERT_EQUAL(CMDC_HEP_API_STATUS_OK, cmdc_hep_response_status_flag);

    if(CMDC_HEP_API_STATUS_OK == cmdc_hep_response_status_flag)
    {
        purchase_response = (CMDC_HEP_API_PurchaseTransactionResponse_t *)malloc(sizeof(CMDC_HEP_API_PurchaseTransactionResponse_t));

        status = CMDC_HEP_API_GetPurchaseResponse(g_cmdc_hep_response_handle, purchase_response);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            status = SYSTEMLOCATOR_GetStringProperty(purchase_response->cmdc_hep_purchase_id,SYSTEMLOCATOR_PROPID_S_PURCHASE_ID,TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE,cmdc_hep_purchase_id_string);
            CU_ASSERT_EQUAL(status,SYSTEMLOCATOR_STATUS_OK);
            if(SYSTEMLOCATOR_STATUS_OK != status)
            {
                CMDC_HEP_TEST_ERROR(("SYSTEMLOCATOR_GetStringProperty Failed"));
            }
            CMDC_HEP_TEST_ERROR(("****************************SUPER MAN************************************"));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_purchase_id   : %s\n",cmdc_hep_purchase_id_string));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_offer_id      : %d\n",purchase_response->cmdc_hep_offer_id));
            CMDC_HEP_TEST_ERROR(("cmdc_hep_rental_period : %d\n",purchase_response->cmdc_hep_rental_period));
            CMDC_HEP_TEST_ERROR(("****************************************************************"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_GetPurchaseResponse failed"));
        }
    }
    else if(CMDC_HEP_API_STATUS_FAILED== cmdc_hep_response_status_flag)
    {
        cmdc_hep_test_print_error_response();
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP Server Error"));
    }

    if(NULL != purchase_response)
    {
        free(purchase_response);
    }
    cmdc_hep_test_destroy_request_response(g_cmdc_hep_client_handle,request_handle);
//    cmdc_hep_test_mem_check_end();
    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);

}
/*Function checks if the client is trying to recreated child object handle, for existing object
 Behaviour of HEP should be to give back the object handle of the existing object*/
static void cmdc_hep_test_purchaseTransaction_TryToRecreateObject()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t    request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t     lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t     lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t     lOffer_handle_replica;
    CMDC_HEP_API_ObjectHandle_t     lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;


    char* string        = "123456";

    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint8_t                 str[256] = "";
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    bool                    clonable = true;

    uint32_t                  messageRef = 1234;
    uint32_t                  listedPrice = 1234;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchaseTransaction_TryToRecreateObject"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    test_get_cmdc_hep_server_with_drm(str);
        if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
    }

    if (SYSTEMSTRING_CreateLong(str, strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }
    else
    {
        status = CMDC_HEP_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
        }
        SYSTEMSTRING_Destroy(handle);
    }
    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /*Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option Object and its Properties for the request
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,
                                        &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property listerPrice
    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                     1,
                                     &listedPrice);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property messageRef
    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
                                     1,
                                     &messageRef);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Offer Object and its Properties for the request
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


    //Encode Offer Object and its Properties for the request, it should give previously created object handle
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle_replica);
    CU_ASSERT_EQUAL(lOffer_handle, lOffer_handle_replica);
    //Encode Offer object's property offerId
    status = CMDC_HEP_API_Set_String(lOffer_handle_replica,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                        1,

                                        &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    (void)SYSTEMSTRING_Destroy(sysStrHandle);
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    cmdc_hep_test_purchase_response_using_GetPurchaseResponse();
    cmdc_hep_test_destroy_request_response(g_cmdc_hep_client_handle,request_handle);
    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);

}
static void cmdc_hep_test_purchaseTransaction_TryToReinsertProperty()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t    request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t     lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t     lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t     lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t purchase_parent_handle;

    char* string        = "123456";
    char* currecy       = "123456";

    SYSTEMSTRING_Handle currecy_sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle     handle;

    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint8_t                 str[256] = "";
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    bool                    clonable = true;

    uint32_t                  messageRef = 1234;
    uint32_t                  listedPrice_ = 4321;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_purchaseTransaction_TryToRecreateObject"));

    cmdc_hep_test_init_all();

    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    test_get_cmdc_hep_server_with_drm(str);
        if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
    }

    if (SYSTEMSTRING_CreateLong(str, strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, l_cmdc_hep_default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
    }
    else
    {
        status = CMDC_HEP_API_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
        }
        SYSTEMSTRING_Destroy(handle);
    }
    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)currecy, (uint16_t)strlen((char *)currecy), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &currecy_sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    /*Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1,
                                        &purchase_parent_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    /*Encode Object and Properties for the request*/
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)purchase_parent_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1,
                                        &lObject_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option Object and its Properties for the request
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,
                                        &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property listerPrice
    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                      CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                      1,
                                      &listedPrice_);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Purchase Option object's property messageRef
    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                      CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE,
                                      1,
                                      &messageRef);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    //Encode Purchase Option object's property with Invalid Parameters
    status = CMDC_HEP_API_Set_Boolean(CMDC_HEP_API_INVALID_HANDLE,
                                      0xFFFFFFFF,
                                      1,
                                      NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);

    //Encode Offer Object and its Properties for the request
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //Encode Offer object's property offerId
    status = CMDC_HEP_API_Set_String(lOffer_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                     1,

                                     &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    //reTry to Encode Offer object's property offerId
    status = CMDC_HEP_API_Set_String(lOffer_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                     1,

                                     &currecy_sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);


      (void)SYSTEMSTRING_Destroy(sysStrHandle);
      (void)SYSTEMSTRING_Destroy(currecy_sysStrHandle);
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    cmdc_hep_test_purchase_response_using_GetPurchaseResponse();
    cmdc_hep_test_destroy_request_response(g_cmdc_hep_client_handle,request_handle);
    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);

}

static void cmdc_hep_test_CreatRootObject(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t    request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t     lroot_handle ,lroot_handle_1;
    CMDC_HEP_API_ObjectHandle_t     lOffer_handle;

    CMDC_HEP_API_ObjectHandle_t     lPurchase_handle;
    char* string        = "123456";
    char* currecy       = "Rupee";
    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE,currecy_sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_CreatRootObject"));

    cmdc_hep_test_init_all();
    
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)currecy, (uint16_t)strlen((char *)currecy), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &currecy_sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /*Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    status = CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1U,
                                        &lroot_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lroot_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1U,
                                        &lPurchase_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Set_String(lroot_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_S_HOUSEHOLD_ID,
                                     1,
                                     &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status =CMDC_HEP_API_Create_Object(request_handle,
                                        lroot_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                        1U,
                                        &lPurchase_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status =CMDC_HEP_API_Create_Object(request_handle,
                                        lPurchase_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1U,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status =CMDC_HEP_API_Set_String(lOffer_handle,
                                     CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                     1,
                                     &sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    /*Twice create Root object*/
    status |= CMDC_HEP_API_Create_Object(request_handle,
                                        (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                        1U,
                                        &lroot_handle_1);
    /*Create String property in Root object*/
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status =  CMDC_HEP_API_Set_String(lroot_handle,
                                       CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_S_HOUSEHOLD_ID,
                                       1,
                                       &currecy_sysStrHandle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    (void)SYSTEMSTRING_Destroy(sysStrHandle);
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_createObjectTwice(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t    request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t     lroot_handle ;
    CMDC_HEP_API_ObjectHandle_t     lOffer_handle,lOffer_handle1;
    CMDC_HEP_API_ObjectHandle_t     lPurchase_handle,lPurchase_handle1;
    char* string        = "123456";
    char* string1        = "Avatar";
    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle sysStrHandle1 = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_createObjectTwice"));

    cmdc_hep_test_init_all();
    
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /*Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    /*Create Root object*/
    if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                            (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                                            CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                                            1U,
                                                            &lroot_handle))
    {
        CMDC_HEP_TEST_ERROR(("Root Object(CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE) Building Failed"));
    }   /*Create String property in Root object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Set_String(lroot_handle,
                                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_S_HOUSEHOLD_ID,
                                                         1,
                                                         &sysStrHandle))
    {
        CMDC_HEP_TEST_ERROR(("Set String failed"));
    }   /*Create purchase object Root object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                                lroot_handle,
                                                                CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                                                1U,
                                                                &lPurchase_handle))
    {
        CMDC_HEP_TEST_ERROR(("Object(CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT) Building Failed"));
    }   /*Create offer object purchase object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                                lPurchase_handle,
                                                                CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_OFFER,
                                                                1U,
                                                                &lOffer_handle))

    {
        CMDC_HEP_TEST_ERROR(("Object(CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT) Building Failed"));
    }   /*Create string property in offer object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Set_String(lOffer_handle,
                                                         CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                                         1,
                                                         &sysStrHandle))
    {
        CMDC_HEP_TEST_ERROR(("Set String failed"));
    }   /*Twice Create purchase object in root object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                                lroot_handle,
                                                                CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                                                1U,
                                                                &lPurchase_handle1))
    {
        CMDC_HEP_TEST_ERROR(("Object(CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT) Building Failed"));
    }   /*Twice Create offer object purchase object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                                 lPurchase_handle1,
                                                                 CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_OFFER,
                                                                 1U,
                                                                &lOffer_handle1))

    {
        CMDC_HEP_TEST_ERROR(("Object(CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT) Building Failed"));
    }   /*Twice Create string property in offer object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Set_String(lOffer_handle1,
                                                              CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                                              1,
                                                              &sysStrHandle1))
    {
        CMDC_HEP_TEST_ERROR(("Set String failed"));
    }

    CU_ASSERT_EQUAL(lOffer_handle, lOffer_handle1);
    CU_ASSERT_EQUAL(lPurchase_handle, lPurchase_handle1);


    (void)SYSTEMSTRING_Destroy(sysStrHandle);
    (void)SYSTEMSTRING_Destroy(sysStrHandle);
    (void)SYSTEMSTRING_Destroy(sysStrHandle1);
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_createArrayTwice(void)
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t    request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t     lroot_handle ;
    CMDC_HEP_API_ObjectHandle_t     lOffer_handle,lOffer_handle2;
    CMDC_HEP_API_ObjectHandle_t     lPurchase_handle1[2];
    char* string        = "123456";
    char* string1        = "Avatar";
    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle sysStrHandle1 = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       l_cmdc_hep_default_lang;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_createArrayTwice"));

    cmdc_hep_test_init_all();
    
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

    if (SYSTEMLANG_MapIso639(lang_buf, &l_cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    
    if (SYSTEMSTRING_CreateLong((uint8_t*)string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    if (SYSTEMSTRING_CreateLong((uint8_t*)string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle1) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    /*Create and configure request handle for the request*/
    status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    status = CMDC_HEP_API_Configure_Request(request_handle,
                                            CMDC_HEP_API_REQUEST_CONFIG_PARAMS ,
                                            (void *)&config_param);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    /*Create Root object*/
    if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                            (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_ROOT_OBJECT_HANDLE,
                                                            CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT,
                                                            1U,
                                                            &lroot_handle))
    {
        CMDC_HEP_TEST_ERROR(("Root Object(CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE) Building Failed"));
    }   /*Create String property in Root object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Set_String(lroot_handle,
                                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_S_HOUSEHOLD_ID,
                                                         1,
                                                         &sysStrHandle))
    {
        CMDC_HEP_TEST_ERROR(("Set String failed"));
    }   /*Create array purchase object Root object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                                lroot_handle,
                                                                CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                                                2U,
                                                                lPurchase_handle1))
    {
        CMDC_HEP_TEST_ERROR(("Object(CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT) Building Failed"));
    }   /*Create offer object purchase[0] object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                                 lPurchase_handle1[0],
                                                                 CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                                                 1U,
                                                                 &lOffer_handle))

    {
        CMDC_HEP_TEST_ERROR(("Object(CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT) Building Failed"));
    }   /*Twice Create string property in offer object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Set_String(lOffer_handle,
                                                             CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                                             1,
                                                             &sysStrHandle))
    {
        CMDC_HEP_TEST_ERROR(("Set String failed"));
    }/*Create offer object in purchase[1] object*/
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Create_Object(request_handle,
                                                            lPurchase_handle1[1],
                                                            CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                                            1U,
                                                            &lOffer_handle2))

    {
        CMDC_HEP_TEST_ERROR(("Object(CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT) Building Failed"));
    }
    else if(CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_Set_String(lOffer_handle2,
                                                         CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                                         1,
                                                         &sysStrHandle1))
    {
        CMDC_HEP_TEST_ERROR(("Set String failed"));
    }

    (void)SYSTEMSTRING_Destroy(sysStrHandle);
    (void)SYSTEMSTRING_Destroy(sysStrHandle1);
    status = CMDC_HEP_API_PerformRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "PURCHASE REQUEST WITH INVALID CLIENT HANDLE",
    "PURCHASE REQUEST WITH NULL CONFIG PARAMS",
    "PURCHASE REQUEST WITH NULL REQUEST HANDLE",
    "PURCHASE REQUEST WITH ONLY DEVICE ID",
    "PURCHASE REQUEST WITH ONLY HOUSEHOLD ID",
    "PURCHASE REQUEST WITHOUT SETTING DEVICE INFO",
    "PURCHASE REQUEST BEFORE CMDC_HEP INIT",
    "AFTER REQUEST TERMINATE HEP WITHOUT DESTROYING REQ HDL AND UNREGISTERING HEP",
    "AFTER REQUEST UNREGISTER CLIENT AND TERMINATE HEP WITHOUT DESTROYING REQ HDL",
    "PURCHASE TRANSACTION REQUEST WITH CMDC_HEP_ENCODE APIS WITH DESCRIPTION",
    "PURCHASE TRANSACTION REQUEST WITH CMDC_HEP_ENCODE APIS WITH DUPLICATE OBJECT AND PROPERTIES",
    "PURCHASE TRANSACTION REQUEST TRY TO RECREATE OBJECT",
    "PURCHASE TRANSACTION REQUEST TRY TO REINSERT PROPERTY",
    "PURCHASE TRANSACTION REQUEST CREATE ROOT OBJECT",
    "PURCHASE TRANSACTION REQUEST CREATE OBJECT TWICE",
    "PURCHASE TRANSACTION REQUEST TRY CREATE ARRAY OF OBJECT TWICE"

};

static const CU_TestFunc gPurchaseReqPPVTestsArr[] =
{

    cmdc_hep_test_purchase_req_with_invalid_client_handle,
    cmdc_hep_test_purchase_req_with_NULL_config_params,
    cmdc_hep_test_purchase_req_with_NULL_req_hdl,
    cmdc_hep_test_purchase_req_with_only_device_id,
    cmdc_hep_test_purchase_req_with_only_household_id,
    cmdc_hep_test_purchase_req_without_setting_device_info,
    cmdc_hep_test_purchase_req_before_cmdc_hep_init,
    cmdc_hep_test_req_terminate_without_destroying_req_hdl,
    cmdc_hep_test_req_unreg_terminate_without_destroying_req_hdl,
    cmdc_hep_test_purchaseTransaction_using_encoding_apis,/*Response is not proper for the request, simulator issue reques body is correct*/
    cmdc_hep_test_purchase_request_using_encoding_apis_for_purchaseTransaction,
    cmdc_hep_test_purchaseTransaction_TryToRecreateObject,
    cmdc_hep_test_purchaseTransaction_TryToReinsertProperty,
    cmdc_hep_test_CreatRootObject,
    cmdc_hep_test_createObjectTwice,
    cmdc_hep_test_createArrayTwice

};

CU_ErrorCode cmdc_hep_test_add_test_suite_purchase_request(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_purchase_request"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gPurchaseReqPPVTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

