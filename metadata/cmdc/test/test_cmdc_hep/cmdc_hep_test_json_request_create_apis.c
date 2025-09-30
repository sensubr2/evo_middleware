#include "cmdc_hep_test.h"
/* Temporary hack for code coverage */
#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_encoder.h"

extern CMDC_HEP_API_ClientHandle_t       g_cmdc_hep_client_handle;

extern SYSTEM_STATUS CMDC_HEP_CreateRootObj(CMDC_HEP_API_RequestHandle_t  request_handle,
                                         CMDC_HEP_API_ObjectHandle_t   *out_handle);

extern SYSTEM_STATUS CMDC_HEP_CreateObject( CMDC_HEP_API_ObjectHandle_t    parent_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         CMDC_HEP_API_ObjectHandle_t    *out_handle);

extern SYSTEM_STATUS CMDC_HEP_CreateNumber( CMDC_HEP_API_ObjectHandle_t    parent_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const double                   *num_val);

extern SYSTEM_STATUS CMDC_HEP_CreateString( CMDC_HEP_API_ObjectHandle_t    parent_handle,
                                         uint32_t                       prop_id,
                                         uint32_t                       num_elmts,
                                         const SYSTEMSTRING_Handle            *str_handle);

extern SYSTEM_STATUS CMDC_HEP_CreateBoolean( CMDC_HEP_API_ObjectHandle_t   parent_handle,
                                          uint32_t                      prop_id,
                                          uint32_t                      num_elmts,
                                          const uint8_t                 *value);

static void cmdc_hep_test_json_request_create_rootObj_with_invalid_request_handle(void);
static void cmdc_hep_test_json_request_create_rootObj_with_NULL_output_hdl(void);
static void cmdc_hep_test_json_request_create_object_with_invalid_parent_handle(void);
static void cmdc_hep_test_json_request_create_object_with_zero_num_elmts(void);
static void cmdc_hep_test_json_request_create_object_with_NULL_obj_hdl(void);
static void cmdc_hep_test_json_request_create_number_with_invalid_parent_handle(void);
static void cmdc_hep_test_json_request_create_number_with_zero_num_elmts(void);
static void cmdc_hep_test_json_request_create_number_with_NULL_num_val(void);
static void cmdc_hep_test_json_request_create_boolean_with_invalid_parent_handle(void);
static void cmdc_hep_test_json_request_create_boolean_with_zero_num_elmts(void);
static void cmdc_hep_test_json_request_create_boolean_with_NULL_val(void);
static void cmdc_hep_test_json_request_create_string_with_invalid_parent_handle(void);
static void cmdc_hep_test_json_request_create_string_with_zero_num_elmts(void);
static void cmdc_hep_test_json_request_create_string_with_NULL_string_hdl(void);

static void cmdc_hep_test_json_request_create_rootObj_with_invalid_request_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_RequestHandle_t     request_handle = (CMDC_HEP_API_RequestHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t      out_handle;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_rootObj_with_invalid_request_handle"));

    status = CMDC_HEP_CreateRootObj(request_handle,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateRootObj success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateRootObj failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}


static void cmdc_hep_test_json_request_create_rootObj_with_nonexist_request_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_RequestHandle_t     request_handle = 12345U;
    CMDC_HEP_API_ObjectHandle_t      out_handle;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_rootObj_with_nonexist_request_handle"));

    status = CMDC_HEP_CreateRootObj(request_handle,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateRootObj success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateRootObj failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_rootObj_with_NULL_output_hdl(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_RequestHandle_t     request_handle = 20;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_rootObj_with_NULL_output_hdl"));

    status = CMDC_HEP_CreateRootObj(request_handle,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateRootObj success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateRootObj failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_object_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t      out_handle;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_object_with_invalid_parent_handle"));

    status = CMDC_HEP_CreateObject(parent_handle,1,1,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_object_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)10;
    CMDC_HEP_API_ObjectHandle_t      out_handle;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_object_with_zero_num_elmts"));

    status = CMDC_HEP_CreateObject(parent_handle,1,0,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}
static void cmdc_hep_test_json_request_create_object_with_NULL_obj_hdl(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)11;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_object_with_NULL_obj_hdl"));

    status = CMDC_HEP_CreateObject(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}


static void cmdc_hep_test_json_request_create_object_with_invalid_property(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)11;
    CMDC_HEP_API_ObjectHandle_t     out_handle;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_object_with_NULL_obj_hdl"));

    status = CMDC_HEP_CreateObject(parent_handle,0xFFFFFFFF,1,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateObject failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_number_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    double                           num_val;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_number_with_invalid_parent_handle"));

    status = CMDC_HEP_CreateNumber(parent_handle,1,1,&num_val);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_number_with_invalid_property_id(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)1234U;
    double                           num_val;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_number_with_invalid_parent_handle"));

    status = CMDC_HEP_CreateNumber(parent_handle,0xFFFFFFFF,1,&num_val);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}



/* This api is temporary hack to the root handle To improve the code coverage */
static void cmdc_hep_test_json_request_create_number_with_validInput(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    uint32_t                                cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_Request_Data_Instance          *request_data_info = NULL;
    double                                  num_val[] = {10,20};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_number_with_validInput"));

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
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
    }

    if(CMDC_HEP_RCM_GetRequestInfo(request_handle, &request_data_info) == CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_RCM_GetRequestInfo success"));
    }

    status = CMDC_HEP_CreateNumber((CMDC_HEP_API_ObjectHandle_t)request_data_info->rootNode,CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,2,num_val);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber failed"));
    }

    status = CMDC_HEP_CreateNumber((CMDC_HEP_API_ObjectHandle_t)request_data_info->rootNode,CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,1,num_val);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber failed"));
    }
    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_DestroyRequest Success"));
    }

    cmdc_hep_test_mem_check_end();
    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_boolean_with_validInput(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    uint32_t                                cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_Request_Data_Instance          *request_data_info = NULL;
    uint8_t                                 num_val[] = {0,1};

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_boolean_with_validInput"));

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
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
    }

    if(CMDC_HEP_RCM_GetRequestInfo(request_handle, &request_data_info) == CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_RCM_GetRequestInfo success"));
    }

    status = CMDC_HEP_CreateBoolean((CMDC_HEP_API_ObjectHandle_t)request_data_info->rootNode,CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,2,num_val);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean failed"));
    }

    status = CMDC_HEP_CreateBoolean((CMDC_HEP_API_ObjectHandle_t)request_data_info->rootNode,CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,1,num_val);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean failed"));
    }
    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_DestroyRequest Success"));
    }

    cmdc_hep_test_mem_check_end();
    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);
}
static void cmdc_hep_test_json_request_create_number_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)10;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_number_with_zero_num_elmts"));

    status = CMDC_HEP_CreateNumber(parent_handle,1,0,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_number_with_NULL_num_val(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)11;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_number_with_NULL_num_val"));

    status = CMDC_HEP_CreateNumber(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateNumber failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_boolean_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    uint8_t                          value;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_boolean_with_invalid_parent_handle"));

    status = CMDC_HEP_CreateBoolean(parent_handle,1,1,&value);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_boolean_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)10;
    uint8_t                          value;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_boolean_with_zero_num_elmts"));

    status = CMDC_HEP_CreateBoolean(parent_handle,1,0,&value);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_boolean_with_invalid_property(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)10;
    uint8_t                          value;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_boolean_with_zero_num_elmts"));

    status = CMDC_HEP_CreateBoolean(parent_handle,0XFFFFFFFF,1,&value);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_boolean_with_NULL_val(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)11;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_boolean_with_NULL_num_val"));

    status = CMDC_HEP_CreateBoolean(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateBoolean failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_string_with_InvalidInput(void)
{
    SYSTEM_STATUS                           status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t      config_param;
    CMDC_HEP_API_RequestHandle_t            request_handle = 0;
    uint32_t                                cmdc_hep_purchase_offer_Id = 123456;
    CMDC_HEP_Request_Data_Instance          *request_data_info = NULL;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       cmdc_hep_default_lang;
    uint8_t                 strings1[] = "Test1";
    uint8_t                 strings2[] = "Test2";
    SYSTEMSTRING_Handle     str_handle[2];
    SYSTEMSTRING_Handle     str_handle_invalid = 0U;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_string_with_InvalidInput"));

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
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_CreatePurchaseRequest success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_CreatePurchaseRequest failed"));
    }

    if(CMDC_HEP_RCM_GetRequestInfo(request_handle, &request_data_info) == CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_RCM_GetRequestInfo success"));
    }


    if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong(strings1, (uint16_t)strlen((char *)strings1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle[0]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }

    if (SYSTEMSTRING_CreateLong(strings2, (uint16_t)strlen((char *)strings2), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &str_handle[1]) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
        status = CMDC_HEP_API_STATUS_FAILED;
    }
    status = CMDC_HEP_CreateString((CMDC_HEP_API_ObjectHandle_t)request_data_info->rootNode,CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_S_PURCHASE_ID,2,str_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString failed"));
    }

    status = CMDC_HEP_CreateString((CMDC_HEP_API_ObjectHandle_t)request_data_info->rootNode,CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_S_PURCHASE_ID,1,&str_handle_invalid);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString failed"));
    }
    /* Added to improve the code coverage */
    CMDC_HEP_ConvertStringToHandle((uint8_t *)"Test", NULL);
    status = CMDC_HEP_API_DestroyRequest(request_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(status != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_DestroyRequest Failed"));
    }
    else
    {
        CMDC_HEP_TEST_DEBUG(("CMDC_HEP_API_DestroyRequest Success"));
    }
    (void)SYSTEMSTRING_Destroy(str_handle[0]);
    (void)SYSTEMSTRING_Destroy(str_handle[1]);
    cmdc_hep_test_mem_check_end();
    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_string_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    SYSTEMSTRING_Handle              str_hdl;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_string_with_invalid_parent_handle"));

    status = CMDC_HEP_CreateString(parent_handle,1,1,&str_hdl);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_string_with_invalid_property(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)1234U;
    SYSTEMSTRING_Handle              str_hdl;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_string_with_invalid_parent_handle"));

    status = CMDC_HEP_CreateString(parent_handle,0xFFFFFFFF,1,&str_hdl);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_json_request_create_string_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)10;
    SYSTEMSTRING_Handle              str_hdl;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_string_with_zero_num_elmts"));

    status = CMDC_HEP_CreateString(parent_handle,1,0,&str_hdl);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}
static void cmdc_hep_test_json_request_create_string_with_NULL_string_hdl(void)
{
    SYSTEM_STATUS                    status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t      parent_handle = (CMDC_HEP_API_ObjectHandle_t)11;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_json_request_create_string_with_NULL_string_hdl"));

    status = CMDC_HEP_CreateString(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_CreateString failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "CREATE ROOT OBJECT WITH INVALID REQUEST HANDLE",
    "CREATE ROOT OBJECT WITH NULL OBJECT HANDLE",
    "CREATE ROOT OBJECT WITH NONEXISTING OBJECT HANDLE",
    "CREATE OBJECT WITH INVALID PARENT HANDLE",
    "CREATE OBJECT WITH ZERO NUM OF ELMTS",
    "CREATE OBJECT WITH NULL OUPUT PARAM",
    "CREATE OBJECT WITH INVALID PROPERTY",
    "CREATE NUMBER WITH INVALID PARENT HANDLE",
    "CREATE NUMBER WITH ZERO NUM OF ELMTS",
    "CREATE NUMBER WITH NULL OUPUT PARAM",
    "CREATE NUMBER WITH WITH VALID INPUTS",
    "CREATE NUMBER WITH WITH INVALID PROPERTY ID",
    "CREATE BOOLEAN WITH INVALID PARENT HANDLE",
    "CREATE BOOLEAN WITH ZERO NUM OF ELMTS",
    "CREATE BOOLEAN WITH NULL OUPUT PARAM",
    "CREATE BOOLEAN WITH WITH VALID INPUTS",
    "CREATE BOOLEAN WITH WITH INVALID PROPERTY",
    "CREATE STRING WITH INVALID PARENT HANDLE",
    "CREATE STRING WITH ZERO NUM OF ELMTS",
    "CREATE STRING WITH NULL OUPUT PARAM",
    "CREATE STRING WITH INVALID PARAM",
    "CREATE STRING WITH INVALID PROPERTY"
};

static const CU_TestFunc gJsonRequestCreateAPIsTestsArr[] =
{
    cmdc_hep_test_json_request_create_rootObj_with_invalid_request_handle,
    cmdc_hep_test_json_request_create_rootObj_with_NULL_output_hdl,
    cmdc_hep_test_json_request_create_rootObj_with_nonexist_request_handle,
    cmdc_hep_test_json_request_create_object_with_invalid_parent_handle,
    cmdc_hep_test_json_request_create_object_with_zero_num_elmts,
    cmdc_hep_test_json_request_create_object_with_NULL_obj_hdl,
    cmdc_hep_test_json_request_create_object_with_invalid_property,
    cmdc_hep_test_json_request_create_number_with_invalid_parent_handle,
    cmdc_hep_test_json_request_create_number_with_zero_num_elmts,
    cmdc_hep_test_json_request_create_number_with_NULL_num_val,
    cmdc_hep_test_json_request_create_number_with_validInput,
    cmdc_hep_test_json_request_create_number_with_invalid_property_id,
    cmdc_hep_test_json_request_create_boolean_with_invalid_parent_handle,
    cmdc_hep_test_json_request_create_boolean_with_zero_num_elmts,
    cmdc_hep_test_json_request_create_boolean_with_NULL_val,
    cmdc_hep_test_json_request_create_boolean_with_validInput,
    cmdc_hep_test_json_request_create_boolean_with_invalid_property,
    cmdc_hep_test_json_request_create_string_with_invalid_parent_handle,
    cmdc_hep_test_json_request_create_string_with_zero_num_elmts,
    cmdc_hep_test_json_request_create_string_with_NULL_string_hdl,
    cmdc_hep_test_json_request_create_string_with_InvalidInput,
    cmdc_hep_test_json_request_create_string_with_invalid_property
};

CU_ErrorCode cmdc_hep_test_add_test_suite_json_request_create(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_request_create"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gJsonRequestCreateAPIsTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

