#include "cmdc_test.h"
#include "test_cmdc_v2.h"

#define CMDC_V2_TEST_COMPONENT_NAME        "CMDC_V2_TestApp"

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void Test_CMDC_API_Get_PropertyCount_without_CMDC_Init(void);
static void Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL(void);

static void Test_CMDC_API_Get_PropertyObject_without_CMDC_Init(void);
static void Test_CMDC_API_Get_PropertyObject_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Get_PropertyObject_with_numElmts_NULL(void);

static void Test_CMDC_API_Get_PropertyBool_without_CMDC_Init(void);
static void Test_CMDC_API_Get_PropertyBool_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Get_PropertyBool_with_numElmts_NULL(void);

static void Test_CMDC_API_Create_PropertyString_without_CMDC_Init(void);
static void Test_CMDC_API_Create_PropertyString_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Create_PropertyString_with_numElmts_NULL(void);

static void Test_CMDC_API_Create_PropertyLocator_without_CMDC_Init(void);
static void Test_CMDC_API_Create_PropertyLocator_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Create_PropertyLocator_with_numElmts_NULL(void);

static void Test_CMDC_API_Create_PropertyLang_without_CMDC_Init(void);
static void Test_CMDC_API_Create_PropertyLang_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Create_PropertyLang_with_numElmts_NULL(void);

static void Test_CMDC_API_Create_PropertyTime_without_CMDC_Init(void);
static void Test_CMDC_API_Create_PropertyTime_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Create_PropertyTime_with_numElmts_NULL(void);

static void Test_CMDC_API_Get_PropertyInt_without_CMDC_Init(void);
static void Test_CMDC_API_Get_PropertyInt_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Get_PropertyInt_with_numElmts_NULL(void);

static void Test_CMDC_API_Get_PropertyInt64_without_CMDC_Init(void);
static void Test_CMDC_API_Get_PropertyInt64_with_ObjHandle_NULL(void);
static void Test_CMDC_API_Get_PropertyInt64_with_numElmts_NULL(void);

static void Test_CMDC_API_Destroy_Response_without_CMDC_Init(void);
static void Test_CMDC_API_Destroy_Response_with_NULL_Params(void);

static void Test_CMDC_API_Clone_Request_without_CMDC_Init(void);
static void Test_CMDC_API_Clone_Request_with_NULL_Params(void);

static void Test_CMDC_API_Clone_Object_without_CMDC_Init(void);
static void Test_CMDC_API_Clone_Object_with_NULL_Params(void);

static void Test_CMDC_API_Destroy_Object_without_CMDC_Init(void);
static void Test_CMDC_API_Destroy_Object_with_ObjHandle_NULL(void);


static void Test_CMDC_API_Get_PropertyCount_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;    
    uint32_t numElmts = 2;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyCount_without_CMDC_Init"));
    
    status = CMDC_API_Get_PropertyCount(obj_hdl,CMDC_API_PROPERTY_CONTENT_I_TYPE,&numElmts);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyCount(0U,CMDC_API_PROPERTY_CONTENT_I_TYPE,&numElmts);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyCount(obj_hdl,CMDC_API_PROPERTY_CONTENT_I_TYPE,NULL);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyObject_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100,obj_hdl1;
    uint32_t numElmts = 1;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyObject_without_CMDC_Init"));
    
    status = CMDC_API_Get_PropertyObject(obj_hdl,CMDC_API_PROPERTY_CONTENT_I_TYPE,0,&numElmts,&obj_hdl1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyObject_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyObject_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyObject_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    CMDC_API_Object_Handle obj_hdl = 0;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyObject(0U,CMDC_API_PROPERTY_CONTENT_I_TYPE,0,&numElmts,&obj_hdl);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyObject_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100,obj_hdl1 =0;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyObject(obj_hdl,CMDC_API_PROPERTY_CONTENT_I_TYPE,0,NULL,&obj_hdl1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyBool_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;
    uint32_t numElmts = 1;
    CMDC_API_Boolean_Type_t boolVal = CMDC_API_BOOLEAN_UNDEF;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyBool_without_CMDC_Init"));
    
    status = CMDC_API_Get_PropertyBool(obj_hdl,CMDC_API_PROPERTY_CONTENT_B_ADULT,0,&numElmts,&boolVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyBool_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyBool_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyBool_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    CMDC_API_Boolean_Type_t boolVal = CMDC_API_BOOLEAN_UNDEF;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyBool_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyBool(0U,CMDC_API_PROPERTY_CONTENT_B_ADULT,0,&numElmts,&boolVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyBool_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyBool_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyBool_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;    
    CMDC_API_Boolean_Type_t boolVal = CMDC_API_BOOLEAN_UNDEF;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyBool_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyBool(obj_hdl,CMDC_API_PROPERTY_CONTENT_B_ADULT,0,NULL,&boolVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyBool_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyBool_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyString_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;
    uint32_t numElmts = 1;
    SYSTEMSTRING_Handle strVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyString_without_CMDC_Init"));
    
    status = CMDC_API_Create_PropertyString(obj_hdl,CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,0,&numElmts,&strVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyString_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyString_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyString_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    SYSTEMSTRING_Handle strVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyString_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyString(0U,CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,0,&numElmts,&strVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyString_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyString_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyString_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;    
    SYSTEMSTRING_Handle strVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyString_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyString(obj_hdl,CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS,0,NULL,&strVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyString_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyString_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyLocator_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;
    uint32_t numElmts = 1;
    SYSTEMLOCATOR_Handle locatorVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyLocator_without_CMDC_Init"));
    
    status = CMDC_API_Create_PropertyLocator(obj_hdl,CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,0,&numElmts,&locatorVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLocator_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLocator_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyLocator_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    SYSTEMLOCATOR_Handle locatorVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyLocator_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyLocator(0U,CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,0,&numElmts,&locatorVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLocator_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLocator_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyLocator_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;    
    SYSTEMLOCATOR_Handle locatorVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyLocator_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyLocator(obj_hdl,CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,0,NULL,&locatorVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLocator_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLocator_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyLang_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;
    uint32_t numElmts = 1;
    SYSTEMLANG_ISO639 langVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyLang_without_CMDC_Init"));
    
    status = CMDC_API_Create_PropertyLang(obj_hdl,CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE,0,&numElmts,&langVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLang_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLang_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyLang_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    SYSTEMLANG_ISO639 langVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyLang_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyLang(0U,CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE,0,&numElmts,&langVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLang_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLang_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyLang_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;    
    SYSTEMLANG_ISO639 langVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyLang_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyLang(obj_hdl,CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE,0,NULL,&langVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLang_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyLang_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyTime_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;
    uint32_t numElmts = 1;
    SYSTEMTIME_TIMEDATE timeVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyTime_without_CMDC_Init"));
    
    status = CMDC_API_Create_PropertyTime(obj_hdl,CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,0,&numElmts,&timeVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyTime_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyTime_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyTime_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    SYSTEMTIME_TIMEDATE timeVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyTime_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyTime(0U,CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,0,&numElmts,&timeVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyTime_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyTime_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Create_PropertyTime_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;    
    SYSTEMTIME_TIMEDATE timeVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Create_PropertyTime_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Create_PropertyTime(obj_hdl,CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,0,NULL,&timeVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyTime_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Create_PropertyTime_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyInt_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;
    uint32_t numElmts = 1;
    uint32_t intVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyInt_without_CMDC_Init"));
    
    status = CMDC_API_Get_PropertyInt(obj_hdl,CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO,0,&numElmts,&intVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyInt_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    uint32_t intVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyInt_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyInt(0U,CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO,0,&numElmts,&intVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyInt_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;    
    uint32_t intVal;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyInt_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyInt(obj_hdl,CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO,0,NULL,&intVal);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyInt64_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 100;
    uint32_t numElmts = 1;
    xuint64_t int64Val = 0;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyInt64_without_CMDC_Init"));
    
    status = CMDC_API_Get_PropertyInt64(obj_hdl,CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE,0,&numElmts,&int64Val);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt64_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt64_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyInt64_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    uint32_t numElmts = 1;
    xuint64_t int64Val = 0;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyInt64_with_ObjHandle_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyInt64(0U,CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE,0,&numElmts,&int64Val);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt64_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt64_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Get_PropertyInt64_with_numElmts_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle obj_hdl = 100;    
    xuint64_t int64Val = 0;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Get_PropertyInt64_with_numElmts_NULL"));

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Get_PropertyInt64(obj_hdl,CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE,0,NULL,&int64Val);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt64_with_numElmts_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Get_PropertyInt64_with_numElmts_NULL SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Destroy_Response_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Destroy_Response_without_CMDC_Init"));
    
    status = CMDC_API_Destroy_Response(1,1);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Response_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Response_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Destroy_Response_with_NULL_Params(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Destroy_Response_with_NULL_Params"));
    
    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Destroy_Response(0U,0U);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Response_with_NULL_Params FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Response_with_NULL_Params SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_CMDC_API_Clone_Request_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Request_Handle req_hdl = 1;
    CMDC_API_Request_Handle cloned_req_hdl = 1;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Clone_Request_without_CMDC_Init"));
    
    status = CMDC_API_Clone_Request(req_hdl,&cloned_req_hdl);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Request_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Request_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Clone_Request_with_NULL_Params(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Clone_Request_with_NULL_Params"));
    
    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Clone_Request(0U,NULL);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Request_with_NULL_Params FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Request_with_NULL_Params SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Clone_Object_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Object_Handle obj_hdl = 1;
    CMDC_API_Object_Handle cloned_obj_hdl = 1;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Clone_Object_without_CMDC_Init"));
    
    status = CMDC_API_Clone_Object(obj_hdl,&cloned_obj_hdl);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    CU_ASSERT_EQUAL(0U, cloned_obj_hdl);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Object_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Object_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Clone_Object_with_NULL_Params(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Clone_Object_with_NULL_Params"));
    
    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Clone_Object(0U,NULL);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Object_with_NULL_Params FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Clone_Object_with_NULL_Params SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Destroy_Object_without_CMDC_Init(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;
    CMDC_API_Client_Handle client_hdl = 1;
    CMDC_API_Object_Handle obj_hdl = 1;
    
    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Destroy_Object_without_CMDC_Init"));
    
    status = CMDC_API_Destroy_Object(client_hdl,obj_hdl);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Object_without_CMDC_Init FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Object_without_CMDC_Init SUCCESS"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Destroy_Object_with_ObjHandle_NULL(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;    
    CMDC_API_Client_Handle client_hdl = 1;

    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Destroy_Object_with_ObjHandle_NULL"));
    
    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
    
    status = CMDC_API_Register_Client((char *)CMDC_V2_TEST_COMPONENT_NAME, &client_hdl);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));
    
    status = CMDC_API_Destroy_Object(client_hdl,0U);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_INVALID_PARAMETER, status);

    if(status != CMDC_API_STATUS_INVALID_PARAMETER)
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Object_with_ObjHandle_NULL FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Object_with_ObjHandle_NULL SUCCESS"));
    
    status = CMDC_API_UnRegister_Client(client_hdl);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_UnRegister_Client success"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_CMDC_API_Destroy_Object_with_Invalid_ClientHandle(void)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_OK;    
    CMDC_API_Client_Handle client_hdl =11111;    
    CMDC_API_Object_Handle obj_hdl = 1;

    CMDC_TEST_DECLARE_FUNC(("Test_CMDC_API_Destroy_Object_with_Invalid_ClientHandle"));
    
    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_ERROR(("CMDC_API_PB_Init success"));
        
    status = CMDC_API_Destroy_Object(client_hdl,obj_hdl);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_FAILED, status);

    if(status != CMDC_API_STATUS_FAILED)
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Object_with_Invalid_ClientHandle FAILED"));
    else
        CMDC_TEST_ERROR(("Test_CMDC_API_Destroy_Object_with_Invalid_ClientHandle SUCCESS"));
    
    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_PB_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "Test_CMDC_API_Get_PropertyCount_without_CMDC_Init",
    "Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL",
    "Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL", 
    
    "Test_CMDC_API_Get_PropertyObject_without_CMDC_Init",
    "Test_CMDC_API_Get_PropertyObject_with_ObjHandle_NULL",
    "Test_CMDC_API_Get_PropertyObject_with_numElmts_NULL",

    "Test_CMDC_API_Get_PropertyBool_without_CMDC_Init",
    "Test_CMDC_API_Get_PropertyBool_with_ObjHandle_NULL",
    "Test_CMDC_API_Get_PropertyBool_with_numElmts_NULL",

    "Test_CMDC_API_Create_PropertyString_without_CMDC_Init",
    "Test_CMDC_API_Create_PropertyString_with_ObjHandle_NULL",
    "Test_CMDC_API_Create_PropertyString_with_numElmts_NULL",
    
    "Test_CMDC_API_Create_PropertyLocator_without_CMDC_Init",
    "Test_CMDC_API_Create_PropertyLocator_with_ObjHandle_NULL",
    "Test_CMDC_API_Create_PropertyLocator_with_numElmts_NULL",
    
    "Test_CMDC_API_Create_PropertyLang_without_CMDC_Init",
    "Test_CMDC_API_Create_PropertyLang_with_ObjHandle_NULL",
    "Test_CMDC_API_Create_PropertyLang_with_numElmts_NULL",
    
    "Test_CMDC_API_Create_PropertyTime_without_CMDC_Init",
    "Test_CMDC_API_Create_PropertyTime_with_ObjHandle_NULL",
    "Test_CMDC_API_Create_PropertyTime_with_numElmts_NULL",
    
    "Test_CMDC_API_Get_PropertyInt_without_CMDC_Init",
    "Test_CMDC_API_Get_PropertyInt_with_ObjHandle_NULL",
    "Test_CMDC_API_Get_PropertyInt_with_numElmts_NULL",
    
    "Test_CMDC_API_Get_PropertyInt64_without_CMDC_Init",
    "Test_CMDC_API_Get_PropertyInt64_with_ObjHandle_NULL",
    "Test_CMDC_API_Get_PropertyInt64_with_numElmts_NULL",

    "Test_CMDC_API_Destroy_Response_without_CMDC_Init",
    "Test_CMDC_API_Destroy_Response_with_NULL_Params",

    "Test_CMDC_API_Clone_Request_without_CMDC_Init",
    "Test_CMDC_API_Clone_Request_with_NULL_Params",
    
    "Test_CMDC_API_Clone_Object_without_CMDC_Init",
    "Test_CMDC_API_Clone_Object_with_NULL_Params",
    
    "Test_CMDC_API_Destroy_Object_without_CMDC_Init",
    "Test_CMDC_API_Destroy_Object_with_ObjHandle_NULL",
    "Test_CMDC_API_Destroy_Object_with_Invalid_ClientHandle"
};

static const CU_TestFunc gTestsArr[] =
{
    Test_CMDC_API_Get_PropertyCount_without_CMDC_Init,
    Test_CMDC_API_Get_PropertyCount_with_ObjHandle_NULL,
    Test_CMDC_API_Get_PropertyCount_with_numElmts_NULL,  
    
    Test_CMDC_API_Get_PropertyObject_without_CMDC_Init,
    Test_CMDC_API_Get_PropertyObject_with_ObjHandle_NULL,
    Test_CMDC_API_Get_PropertyObject_with_numElmts_NULL,
    
    Test_CMDC_API_Get_PropertyBool_without_CMDC_Init,
    Test_CMDC_API_Get_PropertyBool_with_ObjHandle_NULL,
    Test_CMDC_API_Get_PropertyBool_with_numElmts_NULL,
    
    Test_CMDC_API_Create_PropertyString_without_CMDC_Init,
    Test_CMDC_API_Create_PropertyString_with_ObjHandle_NULL,
    Test_CMDC_API_Create_PropertyString_with_numElmts_NULL,
    
    Test_CMDC_API_Create_PropertyLocator_without_CMDC_Init,
    Test_CMDC_API_Create_PropertyLocator_with_ObjHandle_NULL,
    Test_CMDC_API_Create_PropertyLocator_with_numElmts_NULL,
    
    Test_CMDC_API_Create_PropertyLang_without_CMDC_Init,
    Test_CMDC_API_Create_PropertyLang_with_ObjHandle_NULL,
    Test_CMDC_API_Create_PropertyLang_with_numElmts_NULL,
    
    Test_CMDC_API_Create_PropertyTime_without_CMDC_Init,
    Test_CMDC_API_Create_PropertyTime_with_ObjHandle_NULL,
    Test_CMDC_API_Create_PropertyTime_with_numElmts_NULL,
    
    Test_CMDC_API_Get_PropertyInt_without_CMDC_Init,
    Test_CMDC_API_Get_PropertyInt_with_ObjHandle_NULL,
    Test_CMDC_API_Get_PropertyInt_with_numElmts_NULL,
    
    Test_CMDC_API_Get_PropertyInt64_without_CMDC_Init,
    Test_CMDC_API_Get_PropertyInt64_with_ObjHandle_NULL,
    Test_CMDC_API_Get_PropertyInt64_with_numElmts_NULL,

    Test_CMDC_API_Destroy_Response_without_CMDC_Init,
    Test_CMDC_API_Destroy_Response_with_NULL_Params,
    
    Test_CMDC_API_Clone_Request_without_CMDC_Init,
    Test_CMDC_API_Clone_Request_with_NULL_Params,
    
    Test_CMDC_API_Clone_Object_without_CMDC_Init,
    Test_CMDC_API_Clone_Object_with_NULL_Params,
    
    Test_CMDC_API_Destroy_Object_without_CMDC_Init,
    Test_CMDC_API_Destroy_Object_with_ObjHandle_NULL,
    Test_CMDC_API_Destroy_Object_with_Invalid_ClientHandle
};

CU_ErrorCode test_v2_cmdc_add_test_suite_ResponseAPIs_NegativeCases(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_ResponseAPIs_NegativeCases"));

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


