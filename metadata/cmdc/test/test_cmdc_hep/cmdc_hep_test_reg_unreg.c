#include "cmdc_hep_test.h"

static void cmdc_hep_test_reg_unreg(void);
static void cmdc_hep_test_reg_twice(void);
static void cmdc_hep_test_reg_before_init(void);
static void cmdc_hep_test_reg_once_unreg_twice(void);
static void cmdc_hep_test_reg_with_NULL_client_handle(void);
static void cmdc_hep_test_unreg_with_invalid_client_handle(void);
static void cmdc_hep_test_unreg_before_init(void);
static void cmdc_hep_test_unreg_without_reg(void);
static void cmdc_hep_test_unreg_after_term(void);
static void cmdc_hep_test_multiple_reg_unreg(void);

static void cmdc_hep_test_reg_unreg(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_reg_unreg"));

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

    status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,&client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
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

static void cmdc_hep_test_reg_twice(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_reg_twice"));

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

    status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,&client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,&client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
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

static void cmdc_hep_test_reg_once_unreg_twice(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_reg_once_unreg_twice"));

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

    status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,&client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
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

static void cmdc_hep_test_reg_before_init(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_cmdc_hep_test_reg_before_init"));

    status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,&client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_reg_with_NULL_client_handle(void)
{
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_reg_with_NULL_client_handle"));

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

    status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }
    
    status = CMDC_HEP_API_RegisterClient(NULL,NULL);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }
    status = CMDC_HEP_API_Terminate();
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

static void cmdc_hep_test_unreg_with_invalid_client_handle(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle = (CMDC_HEP_API_ClientHandle_t)CMDC_HEP_API_INVALID_HANDLE;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_unreg_with_invalid_client_handle"));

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

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_INVALID_PARAMETER);
    if(CMDC_HEP_API_STATUS_INVALID_PARAMETER == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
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

static void cmdc_hep_test_unreg_before_init(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle = 100;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_cmdc_hep_test_reg_before_init"));

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_unreg_without_reg(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle = 200;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_unreg_without_reg"));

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

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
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

static void cmdc_hep_test_unreg_after_term(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle;
    SYSTEM_STATUS  status;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_unreg_after_term"));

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

    status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,&client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
    }

    status = CMDC_HEP_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
    if(CMDC_HEP_API_STATUS_OK == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_Terminate failed"));
    }

    status = CMDC_HEP_API_UnRegisterClient(client_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_FAILED);
    if(CMDC_HEP_API_STATUS_FAILED == status)
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
    }
    else
    {
        CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
}

static void cmdc_hep_test_multiple_reg_unreg(void)
{
    CMDC_HEP_API_ClientHandle_t client_handle;
    SYSTEM_STATUS  status;
    uint32_t repeat_count = 3;
    uint32_t i;

    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_reg_unreg"));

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

    for(i = 0;i < repeat_count;i++)
    {
        status = CMDC_HEP_API_RegisterClient((char*)CMDC_HEP_TEST_COMPONENT_NAME,&client_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_RegisterClient failed"));
        }

        status = CMDC_HEP_API_UnRegisterClient(client_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
        if(CMDC_HEP_API_STATUS_OK == status)
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient success"));
        }
        else
        {
            CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_UnRegisterClient failed"));
        }
    }

    status = CMDC_HEP_API_Terminate();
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

static const char *gTestCaseNames[] =
{
    "CMDC_HEP REGISTER AND UNREGISTER",
    "REGISTER CMDC_HEP TWICE",
    "REGISTER BEFORE INIT",
    "REGISTER CMDC_HEP ONCE AND UNREGISTER TWICE",
    "REGISTER WITH NULL CLIENT HANDLE",
    "UNREGISTER WITH INVALID CLIENT HANDLE",
    "UNREGISTER BEFORE INIT",
    "UNREGISTER WITHOUT REGISTER",
    "UREGISTER AFTER TERM",
    "MULTIPLE REGISTER AND UNREGISTER"
};

static const CU_TestFunc gRegUnregTestsArr[] =
{
    cmdc_hep_test_reg_unreg,
    cmdc_hep_test_reg_twice,
    cmdc_hep_test_reg_before_init,
    cmdc_hep_test_reg_once_unreg_twice,
    cmdc_hep_test_reg_with_NULL_client_handle,
    cmdc_hep_test_unreg_with_invalid_client_handle,
    cmdc_hep_test_unreg_before_init,
    cmdc_hep_test_unreg_without_reg,
    cmdc_hep_test_unreg_after_term,
    cmdc_hep_test_multiple_reg_unreg
};

CU_ErrorCode cmdc_hep_test_add_test_suite_reg_unreg(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_HEP_TEST_DECLARE_FUNC(("cmdc_hep_test_add_test_suite_reg_unreg"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gRegUnregTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_HEP_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

