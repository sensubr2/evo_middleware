#include <stdlib.h>

#include "cmdc_test.h"
#include "cmdc_test_register_unregister.h"
#include "cmdc_api.h"
#include "CUnit.h"


extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;


static void test_cmdc_reg_nullClientHdl(void);
static void test_cmdc_reg_before_init(void);
static void test_cmdc_unreg_after_term(void);
static void test_cmdc_unReg_noInit(void);
static void test_cmdc_unreg_noreg(void);
static void test_cmdc_reg_unreg(void);
static void test_cmdc_reg_twice(void);
static void test_cmdc_reg_unregTwice(void);
static void test_cmdc_multiple_reg_unreg(void);
static void test_cmdc_reg_unreg_multi(void);
static void test_cmdc_reg_twice_multi(void);
static void test_cmdc_unreg_noreg_multi(void);
static void test_cmdc_reg_unregTwice_multi(void);
static void test_cmdc_multiple_reg_unreg_multi(void);
static void test_cmdc_reg_before_init_multi(void);
static void test_cmdc_unreg_after_term_multi(void);


void test_cmdc_reg_nullClientHdl_cunit(void)
{
    test_cmdc_reg_nullClientHdl();
}

void test_cmdc_reg_before_init_cunit(void)
{
    test_cmdc_reg_before_init();
}

void test_cmdc_reg_unreg_cunit(void)
{
    test_cmdc_reg_unreg();
}

void test_cmdc_reg_twice_cunit(void)
{
    test_cmdc_reg_twice();
}

void test_cmdc_unreg_noInit_cunit(void)
{
    test_cmdc_unReg_noInit();
}

void test_cmdc_unreg_noreg_cunit(void)
{
    test_cmdc_unreg_noreg();
}

void test_cmdc_reg_unregTwice_cunit(void)
{
    test_cmdc_reg_unregTwice();
}

void test_cmdc_multiple_reg_unreg_cunit(void)
{
    test_cmdc_multiple_reg_unreg();
}

void test_cmdc_unreg_after_term_cunit(void)
{
    test_cmdc_unreg_after_term();
}

void test_cmdc_reg_unreg_multi_cunit(void)
{
    test_cmdc_reg_unreg_multi();
}

void test_cmdc_reg_twice_multi_cunit(void)
{
    test_cmdc_reg_twice_multi();
}

void test_cmdc_unreg_noreg_multi_cunit(void)
{
    test_cmdc_unreg_noreg_multi();
}

void test_cmdc_reg_unregTwice_multi_cunit(void)
{
    test_cmdc_reg_unregTwice_multi();
}

void test_cmdc_multiple_reg_multi_unreg_cunit(void)
{
    test_cmdc_multiple_reg_unreg_multi();
}

void test_cmdc_reg_before_init_multi_cunit(void)
{
    test_cmdc_reg_before_init_multi();
}

void test_cmdc_unreg_after_term_multi_cunit(void)
{
    test_cmdc_unreg_after_term_multi();
}



static void test_cmdc_reg_nullClientHdl(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_nullClientHdl"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, NULL, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("NULL client handle passed"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_reg_before_init(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_before_init"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL );
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_reg_unreg(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unreg"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_reg_twice(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle1,clientHandle2;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_twice"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle1, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success 1st"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle2, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success 2nd"));

    CU_ASSERT_NOT_EQUAL(clientHandle1, clientHandle2);

    status = CMDC_UnRegisterClientComponent(clientHandle1);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success 1st"));

    status = CMDC_UnRegisterClientComponent(clientHandle2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success 2nd"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unReg_noInit(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 1;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unReg_noInit"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unreg_noreg(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 10;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unreg_noreg"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Client not registered"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unreg_after_term(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unreg"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL );
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_reg_unregTwice(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unregTwice"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL );
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_multiple_reg_unreg(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_multiple_reg_unreg"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL );
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success 1st"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success 1st"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL );
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success2nd"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success2nd"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL );
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success3rd"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success3rd"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL );
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success4th"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success4th"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

/************* MULTI CONTEXT *************/
static void test_cmdc_reg_unreg_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Client_Config_Data_t *configDataArr;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unreg_multi"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    configDataArr = (CMDC_API_Client_Config_Data_t*)malloc(sizeof(CMDC_API_Client_Config_Data_t));
    configDataArr[0].configType = CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT;

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_reg_twice_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle1,clientHandle2;
    CMDC_API_Client_Config_Data_t *configDataArr;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_twice_multi"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    configDataArr = (CMDC_API_Client_Config_Data_t*)malloc(sizeof(CMDC_API_Client_Config_Data_t));
    configDataArr[0].configType = CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT;

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle1, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success 1st"));  

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle2, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success 2nd"));  

    CU_ASSERT_NOT_EQUAL(clientHandle1, clientHandle2);

    status = CMDC_UnRegisterClientComponent(clientHandle1);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success 1st"));

    status = CMDC_UnRegisterClientComponent(clientHandle2);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success 2nd"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unreg_noreg_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle = 10;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unreg_noreg_multi"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_reg_unregTwice_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Client_Config_Data_t *configDataArr;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_unregTwice_multi"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    configDataArr = (CMDC_API_Client_Config_Data_t*)malloc(sizeof(CMDC_API_Client_Config_Data_t));
    configDataArr[0].configType = CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT;

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME,&clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_multiple_reg_unreg_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Client_Config_Data_t *configDataArr;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_multiple_reg_unreg_multi"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    configDataArr = (CMDC_API_Client_Config_Data_t*)malloc(sizeof(CMDC_API_Client_Config_Data_t));
    configDataArr[0].configType = CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT;

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success 1st"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success 1st"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success2nd"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success2nd"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success3rd"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success3rd"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success4th"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success4th"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_reg_before_init_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Client_Config_Data_t *configDataArr;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_before_init_multi"));

    configDataArr = (CMDC_API_Client_Config_Data_t*)malloc(sizeof(CMDC_API_Client_Config_Data_t));
    configDataArr[0].configType = CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT;

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unreg_after_term_multi(void)
{
    SYSTEM_STATUS  status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Client_Config_Data_t *configDataArr;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unreg_after_term_multi"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    configDataArr = (CMDC_API_Client_Config_Data_t *)malloc(sizeof(CMDC_API_Client_Config_Data_t));
    configDataArr[0].configType = CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT;

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    CMDC_TEST_FUNC_EXIT(0);
}

