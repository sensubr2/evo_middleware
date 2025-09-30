#include "cmdc_api_pb.h"
#include "cmdc_test.h"
#include "cmdc_encoder_api.h"
#include "test_cmdc_v2.h"


extern SYSTEM_STATUS CMDC_CreateRootObj(CMDC_API_Request_Handle  request_handle,
                                        CMDC_API_Encode_Object_Handle   *out_handle);

extern SYSTEM_STATUS CMDC_CreateObject(CMDC_API_Encode_Object_Handle    parent_handle,
                                       uint32_t                       prop_id,
                                       uint32_t                       num_elmts,
                                       CMDC_API_Encode_Object_Handle    *out_handle);

extern SYSTEM_STATUS CMDC_CreateNumber(CMDC_API_Encode_Object_Handle    parent_handle,
                                       uint32_t                       prop_id,
                                       uint32_t                       num_elmts,
                                       const double                   *num_val);

extern SYSTEM_STATUS CMDC_CreateString(CMDC_API_Encode_Object_Handle    parent_handle,
                                       uint32_t                       prop_id,
                                       uint32_t                       num_elmts,
                                       const SYSTEMSTRING_Handle            *str_handle);

extern SYSTEM_STATUS CMDC_CreateBoolean(CMDC_API_Encode_Object_Handle   parent_handle,
                                        uint32_t                      prop_id,
                                        uint32_t                      num_elmts,
                                        const uint8_t                 *value);

static void cmdc_test_json_request_create_rootObj_with_invalid_request_handle(void);
static void cmdc_test_json_request_create_rootObj_with_NULL_output_hdl(void);
static void cmdc_test_json_request_create_object_with_invalid_parent_handle(void);
static void cmdc_test_json_request_create_object_with_zero_num_elmts(void);
static void cmdc_test_json_request_create_object_with_NULL_obj_hdl(void);
static void cmdc_test_json_request_create_number_with_invalid_parent_handle(void);
static void cmdc_test_json_request_create_number_with_zero_num_elmts(void);
static void cmdc_test_json_request_create_number_with_NULL_num_val(void);
static void cmdc_test_json_request_create_boolean_with_invalid_parent_handle(void);
static void cmdc_test_json_request_create_boolean_with_zero_num_elmts(void);
static void cmdc_test_json_request_create_boolean_with_NULL_val(void);
static void cmdc_test_json_request_create_string_with_invalid_parent_handle(void);
static void cmdc_test_json_request_create_string_with_zero_num_elmts(void);
static void cmdc_test_json_request_create_string_with_NULL_string_hdl(void);

static void cmdc_test_json_request_create_rootObj_with_invalid_request_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Request_Handle     request_handle = (CMDC_API_Request_Handle)CMDC_API_INVALID_HANDLE;
    CMDC_API_Encode_Object_Handle      out_handle;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_rootObj_with_invalid_request_handle"));

    status = CMDC_CreateRootObj(request_handle,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateRootObj success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateRootObj failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}


static void cmdc_test_json_request_create_rootObj_with_nonexist_request_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Request_Handle     request_handle = 12345U;
    CMDC_API_Encode_Object_Handle      out_handle;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_rootObj_with_nonexist_request_handle"));

    status = CMDC_CreateRootObj(request_handle,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateRootObj success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateRootObj failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_rootObj_with_NULL_output_hdl(void)
{
    SYSTEM_STATUS           status = CMDC_API_STATUS_OK;
    CMDC_API_Request_Handle request_handle = 20;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_rootObj_with_NULL_output_hdl"));

    status = CMDC_CreateRootObj(request_handle,NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateRootObj success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateRootObj failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_object_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                 status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle parent_handle = (CMDC_API_Encode_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE;
    CMDC_API_Encode_Object_Handle out_handle;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_object_with_invalid_parent_handle"));

    status = CMDC_CreateObject(parent_handle,1,1,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_object_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                 status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle parent_handle = (CMDC_API_Encode_Object_Handle)10;
    CMDC_API_Encode_Object_Handle out_handle;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_object_with_zero_num_elmts"));

    status = CMDC_CreateObject(parent_handle,1,0,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}
static void cmdc_test_json_request_create_object_with_NULL_obj_hdl(void)
{
    SYSTEM_STATUS                 status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle parent_handle = (CMDC_API_Encode_Object_Handle)11;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_object_with_NULL_obj_hdl"));

    status = CMDC_CreateObject(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}


static void cmdc_test_json_request_create_object_with_invalid_property(void)
{
    SYSTEM_STATUS                 status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle parent_handle = (CMDC_API_Encode_Object_Handle)11;
    CMDC_API_Encode_Object_Handle out_handle;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_object_with_NULL_obj_hdl"));

    status = CMDC_CreateObject(parent_handle,0xFFFFFFFF,1,&out_handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    if(CMDC_API_STATUS_FAILED == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateObject failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_number_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                 status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle parent_handle = (CMDC_API_Encode_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE;
    double                        num_val;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_number_with_invalid_parent_handle"));

    status = CMDC_CreateNumber(parent_handle,1,1,&num_val);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_number_with_invalid_property_id(void)
{
    SYSTEM_STATUS                 status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle parent_handle = (CMDC_API_Encode_Object_Handle)1234U;
    double                        num_val;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_number_with_invalid_parent_handle"));

    status = CMDC_CreateNumber(parent_handle,0xFFFFFFFF,1,&num_val);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    if(CMDC_API_STATUS_FAILED == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}


static void cmdc_test_json_request_create_number_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)10;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_number_with_zero_num_elmts"));

    status = CMDC_CreateNumber(parent_handle,1,0,NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_number_with_NULL_num_val(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)11;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_number_with_NULL_num_val"));

    status = CMDC_CreateNumber(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateNumber failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_boolean_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE;
    uint8_t                          value;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_boolean_with_invalid_parent_handle"));

    status = CMDC_CreateBoolean(parent_handle,1,1,&value);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_boolean_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)10;
    uint8_t                          value;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_boolean_with_zero_num_elmts"));

    status = CMDC_CreateBoolean(parent_handle,1,0,&value);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_boolean_with_invalid_property(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)10;
    uint8_t                          value;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_boolean_with_zero_num_elmts"));

    status = CMDC_CreateBoolean(parent_handle,0XFFFFFFFF,1,&value);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    if(CMDC_API_STATUS_FAILED == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_boolean_with_NULL_val(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)11;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_boolean_with_NULL_num_val"));

    status = CMDC_CreateBoolean(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateBoolean failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_string_with_invalid_parent_handle(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)CMDC_API_INVALID_OBJECT_HANDLE;
    SYSTEMSTRING_Handle              str_hdl;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_string_with_invalid_parent_handle"));

    status = CMDC_CreateString(parent_handle,1,1,&str_hdl);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateString success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateString failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_string_with_invalid_property(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)1234U;
    SYSTEMSTRING_Handle              str_hdl;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_string_with_invalid_parent_handle"));

    status = CMDC_CreateString(parent_handle,0xFFFFFFFF,1,&str_hdl);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    if(CMDC_API_STATUS_FAILED == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateString success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateString failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void cmdc_test_json_request_create_string_with_zero_num_elmts(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)10;
    SYSTEMSTRING_Handle              str_hdl;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_string_with_zero_num_elmts"));

    status = CMDC_CreateString(parent_handle,1,0,&str_hdl);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateString success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateString failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
}
static void cmdc_test_json_request_create_string_with_NULL_string_hdl(void)
{
    SYSTEM_STATUS                    status = CMDC_API_STATUS_OK;
    CMDC_API_Encode_Object_Handle      parent_handle = (CMDC_API_Encode_Object_Handle)11;

    CMDC_TEST_DECLARE_FUNC(("cmdc_test_json_request_create_string_with_NULL_string_hdl"));

    status = CMDC_CreateString(parent_handle,1,1,NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_TEST_ERROR(("CMDC_CreateString success"));
    }
    else
    {
        CMDC_TEST_ERROR(("CMDC_CreateString failed"));
    }

    CMDC_TEST_FUNC_EXIT(0);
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
    "CREATE NUMBER WITH WITH INVALID PROPERTY ID",
    "CREATE BOOLEAN WITH INVALID PARENT HANDLE",
    "CREATE BOOLEAN WITH ZERO NUM OF ELMTS",
    "CREATE BOOLEAN WITH NULL OUPUT PARAM",
    "CREATE BOOLEAN WITH WITH INVALID PROPERTY",
    "CREATE STRING WITH INVALID PARENT HANDLE",
    "CREATE STRING WITH ZERO NUM OF ELMTS",
    "CREATE STRING WITH NULL OUPUT PARAM",
    "CREATE STRING WITH INVALID PROPERTY"
};

static const CU_TestFunc gJsonRequestCreateAPIsTestsArr[] =
{
    cmdc_test_json_request_create_rootObj_with_invalid_request_handle,
    cmdc_test_json_request_create_rootObj_with_NULL_output_hdl,
    cmdc_test_json_request_create_rootObj_with_nonexist_request_handle,
    cmdc_test_json_request_create_object_with_invalid_parent_handle,
    cmdc_test_json_request_create_object_with_zero_num_elmts,
    cmdc_test_json_request_create_object_with_NULL_obj_hdl,
    cmdc_test_json_request_create_object_with_invalid_property,
    cmdc_test_json_request_create_number_with_invalid_parent_handle,
    cmdc_test_json_request_create_number_with_zero_num_elmts,
    cmdc_test_json_request_create_number_with_NULL_num_val,
    cmdc_test_json_request_create_number_with_invalid_property_id,
    cmdc_test_json_request_create_boolean_with_invalid_parent_handle,
    cmdc_test_json_request_create_boolean_with_zero_num_elmts,
    cmdc_test_json_request_create_boolean_with_NULL_val,
    cmdc_test_json_request_create_boolean_with_invalid_property,
    cmdc_test_json_request_create_string_with_invalid_parent_handle,
    cmdc_test_json_request_create_string_with_zero_num_elmts,
    cmdc_test_json_request_create_string_with_NULL_string_hdl,
    cmdc_test_json_request_create_string_with_invalid_property
};

CU_ErrorCode cmdc_test_add_test_suite_json_request_create(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("cmdc_test_add_test_suite_request_create"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gJsonRequestCreateAPIsTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

