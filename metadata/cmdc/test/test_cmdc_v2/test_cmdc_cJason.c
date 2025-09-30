/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "test_cmdc_v2.h"
#include "test_cmdc_bb_common.h"
#include "cmdc_api_common.h"

#include "cJSON_wrapper.h"

typedef struct test_cJSON {
    struct test_cJSON *next,*prev;
    struct test_cJSON *child;

    int type;

    char *valuestring;
    int valueint;
    double valuedouble;

    char *string;
} test_cJSON;

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

extern void *cJSON_wrapperParse(const char *string);
extern parserValueType_t cJSON_wrapperGetObjectType(void *object, const char *string);
extern char* cJSON_wrapperGetString(void *object, const char *string);
extern int cJSON_wrapperGetInteger (void *object, const char *string);
extern double cJSON_wrapperGetReal (void *object, const char *string);
extern void* cJSON_wrapperGetObject (void *object, const char *string);
extern void* cJSON_wrapperGetArray (void *object, const char *string);
extern parserBool_t cJSON_wrapperGetBoolean (void *object, const char *string);
extern int cJSON_wrapperGetArraySize (void *object);
extern void* cJSON_wrapperGetArrayItem (void *array, int item);
extern int cJSON_wrapperGetNumberChildNodes(void *object);
extern void * cJSON_wrapperGetChildNodeAtIndex(void *object, int index);

static void Test_cJSON_wrapperGetObjectType_with_null_child(void);
static void Test_cJSON_wrapperGetObjectType_with_null_obj_and_string(void);
static void Test_cJSON_wrapperParse_with_null_string(void);
static void Test_cJSON_wrapperGetString_with_null_object(void);
static void Test_cJSON_wrapperGetInteger(void);
static void Test_cJSON_wrapperGetInteger_with_null_object(void);
static void Test_cJSON_wrapperGetObject(void);
static void Test_cJSON_wrapperGetObject_with_null_object(void);
static void Test_cJSON_wrapperGetArray(void);
static void Test_cJSON_wrapperGetBoolean(void);
static void Test_cJSON_wrapperGetArray_with_null_object(void);
static void Test_cJSON_wrapperGetBoolean_with_null_object(void);
static void Test_cJSON_wrapperGetArraySize_with_null_object(void);
static void Test_cJSON_wrapperGetArrayItem_with_null_array(void);
static void Test_cJSON_wrapperGetReal(void);
static void Test_cJSON_wrapperGetReal_with_null_object(void);
static void Test_cJSON_wrapperGetNumberChildNodes(void);
static void Test_cJSON_wrapperGetChildNodeAtIndex(void);

static void Test_cJSON_wrapperGetObjectType_with_null_child(void)
{
    const char *string = "Test string";
    parserValueType_t PV_Type;
    test_cJSON object;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetObjectType_with_null_child"));

    object.string = "Test string";
    object.child = NULL;
 
    PV_Type = cJSON_wrapperGetObjectType((void *)&object, string);
    CU_ASSERT_EQUAL(PV_TYPE_UNDEF, PV_Type);

    CMDC_TEST_FUNC_EXIT(0);

}

static void Test_cJSON_wrapperGetObjectType_with_null_obj_and_string(void)
{
    void *object = NULL;
    const char *string = NULL;
    parserValueType_t PV_Type;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetObjectType_with_null_obj_and_string"));

    PV_Type = cJSON_wrapperGetObjectType(object, string);
    CU_ASSERT_EQUAL(PV_TYPE_UNDEF, PV_Type);

    CMDC_TEST_FUNC_EXIT(0);

}

static void Test_cJSON_wrapperParse_with_null_string(void)
{
    const char *string = NULL;
    void *ret_val = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperParse_with_null_string"));

    ret_val = cJSON_wrapperParse(string);
    CU_ASSERT_EQUAL(NULL, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetString_with_null_object(void)
{
    void * object = NULL;
    const char *string = "Test String";
    char *ret_val = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetString_with_null_object"));

    ret_val = cJSON_wrapperGetString(object, string);
    CU_ASSERT_EQUAL(NULL, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetInteger(void)
{
    test_cJSON object;
    const char *string = "Test String";
    int ret_val;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetInteger"));

    object.string = "Test string";
    object.child = NULL;

    ret_val = cJSON_wrapperGetInteger((void *)&object, string);
    CU_ASSERT_EQUAL(-1, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetInteger_with_null_object(void)
{
    void * object = NULL;
    const char *string = "Test String";
    int ret_val;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetInteger_with_null_object"));

    ret_val = cJSON_wrapperGetInteger(object, string);
    CU_ASSERT_EQUAL(0, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetObject(void)
{
    test_cJSON object;
    const char *string = "Test String";
    void *ret_val = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetObject"));

    object.string = "Test string";
    object.child = NULL;

    ret_val = cJSON_wrapperGetObject((void *)&object, string);
    CU_ASSERT_EQUAL(NULL, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetObject_with_null_object(void)
{
    void * object = NULL;
    const char *string = "Test String";
    void *ret_val = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetObject_with_null_object"));

    ret_val = cJSON_wrapperGetObject(object, string);
    CU_ASSERT_EQUAL(NULL, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetArray(void)
{
    test_cJSON object;
    const char *string = "Test String";
    void *ret_val = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetArray"));

    object.child = NULL;

    ret_val = cJSON_wrapperGetArray((void *)&object, string);
    CU_ASSERT_EQUAL(NULL, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetArray_with_null_object(void)
{
    void * object = NULL;
    const char *string = "Test String";
    void *ret_val = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetArray_with_null_object"));

    ret_val = cJSON_wrapperGetArray(object, string);
    CU_ASSERT_EQUAL(NULL, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetBoolean(void)
{
    test_cJSON object;
    const char *string = "Test String";
    parserBool_t ret_Bool= PB_FALSE;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetBoolean"));
    object.child = NULL;

    ret_Bool = cJSON_wrapperGetBoolean((void *)&object, string);
    CU_ASSERT_EQUAL(PB_BOOL_UNDEF, ret_Bool);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetBoolean_with_null_object(void)
{
    void * object = NULL;
    const char *string = "Test String";
    parserBool_t ret_Bool= PB_FALSE;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetBoolean_with_null_object"));

    ret_Bool = cJSON_wrapperGetBoolean(object, string);
    CU_ASSERT_EQUAL(PB_BOOL_UNDEF, ret_Bool);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetArraySize_with_null_object(void)
{
    void * object = NULL;
    int ret_val;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetArraySize_with_null_object"));

    ret_val = cJSON_wrapperGetArraySize(object);
    CU_ASSERT_EQUAL(0, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetArrayItem_with_null_array(void)
{
    void * array = NULL;
    int item = 0;
    void *ret_val = NULL;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetArrayItem_with_null_array"));

    ret_val = cJSON_wrapperGetArrayItem(array, item);
    CU_ASSERT_EQUAL(NULL, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetReal(void)
{
    test_cJSON object;
    const char *string = "Test String";
    double ret_val;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetReal"));

    object.string = "Test string";
    object.child = NULL;

    ret_val = cJSON_wrapperGetReal((void *)&object, string);
    CU_ASSERT_EQUAL(-1.0, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetReal_with_null_object(void)
{
    void *object = NULL;
    const char *string = "Test String";
    double ret_val;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetReal_with_null_object"));

    ret_val = cJSON_wrapperGetReal(object, string);
    CU_ASSERT_EQUAL(0.0, ret_val);

    CMDC_TEST_FUNC_EXIT(0);
}


static void Test_cJSON_wrapperGetNumberChildNodes(void)
{
    int childCount = 0;
    test_cJSON object;
    test_cJSON l_child;

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetNumberChildNodes"));

    l_child.next = NULL;
    object.child = &l_child;

    childCount = cJSON_wrapperGetNumberChildNodes((void *)&object);
    CU_ASSERT_EQUAL(1, childCount);

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cJSON_wrapperGetChildNodeAtIndex(void)
{
    void *childNode = NULL;
    test_cJSON object;
    test_cJSON l_child;
    int l_index = 0;/*get the first child node*/

    CMDC_TEST_DECLARE_FUNC(("Test_cJSON_wrapperGetChildNodeAtIndex"));

    l_child.next = NULL;
    object.child = &l_child;

    childNode = cJSON_wrapperGetChildNodeAtIndex((void *)&object, l_index);
    CU_ASSERT_NOT_EQUAL(NULL, childNode);

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "Test_cJSON_wrapperGetObjectType_with_null_child",
    "Test_cJSON_wrapperGetObjectType_with_null_obj_and_string",
    "Test_cJSON_wrapperParse_with_null_string",
    "Test_cJSON_wrapperGetString_with_null_object",
    "Test_cJSON_wrapperGetInteger",
    "Test_cJSON_wrapperGetInteger_with_null_object",
    "Test_cJSON_wrapperGetObject",
    "Test_cJSON_wrapperGetObject_with_null_object",
    "Test_cJSON_wrapperGetArray",
    "Test_cJSON_wrapperGetArray_with_null_object",
    "Test_cJSON_wrapperGetBoolean",
    "Test_cJSON_wrapperGetBoolean_with_null_object",
    "Test_cJSON_wrapperGetArraySize_with_null_object",
    "Test_cJSON_wrapperGetArrayItem_with_null_array",
    "Test_cJSON_wrapperGetReal",
    "Test_cJSON_wrapperGetReal_with_null_object",
    "Test_cJSON_wrapperGetNumberChildNodes",
    "Test_cJSON_wrapperGetChildNodeAtIndex"

};

static const CU_TestFunc gTestsArr[] =
{
    Test_cJSON_wrapperGetObjectType_with_null_child,
    Test_cJSON_wrapperGetObjectType_with_null_obj_and_string,
    Test_cJSON_wrapperParse_with_null_string,
    Test_cJSON_wrapperGetString_with_null_object,
    Test_cJSON_wrapperGetInteger,
    Test_cJSON_wrapperGetInteger_with_null_object,
    Test_cJSON_wrapperGetObject,
    Test_cJSON_wrapperGetObject_with_null_object,
    Test_cJSON_wrapperGetArray,
    Test_cJSON_wrapperGetArray_with_null_object,
    Test_cJSON_wrapperGetBoolean,
    Test_cJSON_wrapperGetBoolean_with_null_object,
    Test_cJSON_wrapperGetArraySize_with_null_object,
    Test_cJSON_wrapperGetArrayItem_with_null_array,
    Test_cJSON_wrapperGetReal,
    Test_cJSON_wrapperGetReal_with_null_object,
    Test_cJSON_wrapperGetNumberChildNodes,
    Test_cJSON_wrapperGetChildNodeAtIndex

};

CU_ErrorCode test_v2_cmdc_add_test_suite_cJSON_wrapper_tests(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_cJSON_wrapper_tests"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

