/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           :
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_T01_VerifyNITUpdateAndServiceDiscovery
S1 : Verifes IRIS Data Service (SCD Service) discovery and NIT update handling
*/
/* IRIS_TEST_END */

/* Unit under test */

#include "iris-impl-api.h"
#include "iris-impl-test-suite.h"
#include "systemitc_api.h"      /* For SYSTEMITC_* */
#include "iris-mpl-data-serv-api.h"
#include "iris-mpl-data-serv-disc.h"
#include "apidbm.h"

#include "api_4_0_mock.h"
#include "iris-mpl-sysinfo.h"
#include "cmcf-systemconfig-mock.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const char *f_p_suite_name;
static bool f_nit_update=FALSE;
static bool f_tenantid_update = FALSE;
/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_T01_VerifyDefaultTenantID(void);
static void IRIS_IMPL_TEST_T02_VerifyTenantID_NIT(void);
static void IRIS_IMPL_TEST_T03_VerifyTenantID_NIT_Dynamic_Change(void);
static void IRIS_IMPL_TEST_T04_VerifyTenantID_NIT_BeforeTimerTimeout(void);
static void IRIS_IMPL_TEST_T05_VerifyUserAgent(void);
static void IRIS_IMPL_TEST_NITUpdateVerifyCallback(void);
static void IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback(
                                        _in_ E_IRIS_MPL_SYSINFO_PROPID propid,void *value);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

static int SuiteSetUp(void)
{
    int ret = -1;

    TEST_LOG_SUITE_START(f_p_suite_name);

    {
        ret = 0;
    }

    return ret;
}

static int SuiteTearDown(void)
{
    int ret = -1;

    {
        ret = 0;
    }

    TEST_LOG_SUITE_END(f_p_suite_name);

    return ret;
}

static void TestSetUp(void)
{
    IRIS_IMPL_STATUS iris_stat;

    iris_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL_FATAL(iris_stat, IRIS_IMPL_STATUS_OK);
}

static void TestTearDown(void)
{
    IRIS_IMPL_STATUS iris_stat;

    iris_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);
}

/* Function to add all tests for Suite08 which verifies iris-mpl-data-serv-disc.c */
CU_ErrorCode IRIS_IMPL_Suite_TenantIdVerification(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Test_01: Verify Default config based tenantid
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_T01_VerifyDefaultTenantID),
            IRIS_IMPL_TEST_T01_VerifyDefaultTenantID
        },
        {
            STRINGIZER(IRIS_IMPL_TEST_T02_VerifyTenantID_NIT),
            IRIS_IMPL_TEST_T02_VerifyTenantID_NIT
        },
        {
            STRINGIZER(IRIS_IMPL_TEST_T03_VerifyTenantID_NIT_Dynamic_Change),
            IRIS_IMPL_TEST_T03_VerifyTenantID_NIT_Dynamic_Change
        },
        {
            STRINGIZER(IRIS_IMPL_TEST_T04_VerifyTenantID_NIT_BeforeTimerTimeout),
            IRIS_IMPL_TEST_T04_VerifyTenantID_NIT_BeforeTimerTimeout
        },
        {
            STRINGIZER(IRIS_IMPL_TEST_T05_VerifyUserAgent),
            IRIS_IMPL_TEST_T05_VerifyUserAgent
        },
    };

    /* Store suite name for future reference */
    f_p_suite_name = p_suite_info->pName;

    p_suite_info->pInitFunc = SuiteSetUp;
    p_suite_info->pCleanupFunc = SuiteTearDown;

    p_suite_info->pSetUpFunc = TestSetUp;
    p_suite_info->pTearDownFunc = TestTearDown;

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                        pTestNameFilter,
                                        suite_tests, ARRAY_SIZE(suite_tests));
}


/* ========================================================================= */
/*                          TEST ENTRY FUNCTIONS                             */
/* ========================================================================= */
/**
 * @brief Set default tenantid flag as true and ensure NIT parsing for Tenantid not happened and only
 * default tenant id is used.
 */
static void IRIS_IMPL_TEST_T01_VerifyDefaultTenantID(void)
{
    IRIS_MPL_STATUS ret_stat;
    char tenant_str[IRIS_IMPL_MAX_TENANT_NAME_LEN];
    uint32_t tenant_str_len=IRIS_IMPL_MAX_TENANT_NAME_LEN;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    char endpoint_url[IRIS_IMPL_MAX_ENDPOINT_URL_LEN];
    uint32_t endpoint_str_len=IRIS_IMPL_MAX_ENDPOINT_URL_LEN;

    /*While registering listener if valid tenantid is available then should get update*/
    IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback);
    sleep(10);
    CU_ASSERT_EQUAL(f_tenantid_update, TRUE);
    f_tenantid_update = FALSE;

    /*Reset the previous used NIT*/
    SetNitSectionInfo(NULL);

    /*retrieve tenant id */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("osmwqc5f"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"osmwqc5f"));

    /*retrieve endpoint URL */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));

    /*Now post NIT with valid Tenantid*/
    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    ReterieveD1Descriptor(3);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("osmwqc5f"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"osmwqc5f"));

    /*retrieve endpoint URL */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));

    IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultTenantId(false,"osmwqc5f");
    f_nit_update = FALSE;
    f_tenantid_update = FALSE;
    IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback);
}

/*Set Default Tenantid as FALSE and ensure Tenant Id from NIT is parsed and used*/
static void IRIS_IMPL_TEST_T02_VerifyTenantID_NIT(void)
{
    IRIS_MPL_STATUS ret_stat;
    char tenant_str[IRIS_IMPL_MAX_TENANT_NAME_LEN];
    uint32_t tenant_str_len=IRIS_IMPL_MAX_TENANT_NAME_LEN;
    char endpoint_url[IRIS_IMPL_MAX_ENDPOINT_URL_LEN];
    uint32_t endpoint_str_len=IRIS_IMPL_MAX_ENDPOINT_URL_LEN;

    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    /*retrieve tenant id */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    /*since by default config is false, and NIT is not having tenantid
     *config production value should return
     */
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("osmwqc5f"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"osmwqc5f"));

    /*retrieve endpoint URL */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));

    /*Now post NIT with valid Tenantid*/

    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    ReterieveD1Descriptor(TRUE);
    f_nit_update = FALSE;
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    CU_ASSERT_EQUAL(f_tenantid_update, FALSE);

    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("osmwqc5f"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"osmwqc5f"));

    /*retrieve endpoint URL */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));

}

/*Set Default Tenantid as FALSE and ensure Tenant Id from NIT is parsed and also
 * dynamic change of tenantid is found and notified if tenantid changed*/
static void IRIS_IMPL_TEST_T03_VerifyTenantID_NIT_Dynamic_Change(void)
{
    IRIS_MPL_STATUS ret_stat;
    char tenant_str[IRIS_IMPL_MAX_TENANT_NAME_LEN];
    uint32_t tenant_str_len=IRIS_IMPL_MAX_TENANT_NAME_LEN;
    char endpoint_url[IRIS_IMPL_MAX_ENDPOINT_URL_LEN];
    uint32_t endpoint_str_len=IRIS_IMPL_MAX_ENDPOINT_URL_LEN;

    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback);

    /*Since NIT wont be available at this time
     *tenant id update will be called with config value.
     */
    sleep(10);
    CU_ASSERT_EQUAL(f_tenantid_update, TRUE);
    f_tenantid_update = FALSE;

    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    ReterieveD1Descriptor(TRUE);
    f_nit_update = FALSE;
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("osmwqc5f"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"osmwqc5f"));

    /*retrieve endpoint URL since above tenant wont match with any valid tenant 
     *production endpoint url should be returned
     */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));

    ReterieveD1Descriptor(FALSE);
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    /*When tenantid is removed we should not get update notification*/
    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL(f_tenantid_update, FALSE);

    /*retrieve tenant id Since current NIT is not having tenant old tenantid should be returned*/
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("osmwqc5f"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"osmwqc5f"));

    /*retrieve endpoint URL since above tenant wont match with any valid tenant 
     *production endpoint url should be returned
     */
    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));

    ReterieveD1Descriptor(TRUE);
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);
    /*Now tenantid is added again but old and new tenantid is same so update should not be received*/
    CU_ASSERT_EQUAL(f_tenantid_update, FALSE);
    f_tenantid_update = FALSE;

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("osmwqc5f"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"osmwqc5f"));

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));


    /*Now send NIT with diff tenantid*/
    ReterieveD1Descriptor(3);
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    /*Now tenantid is changed update should be received*/
    CU_ASSERT_EQUAL(f_tenantid_update, TRUE);

    f_tenantid_update = FALSE;

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, 5);
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"ffghi"));

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json"));

    /*Now send NIT with diff tenantid*/
    ReterieveD1Descriptor(4);
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    /*Now tenantid is changed update should be received*/
    CU_ASSERT_EQUAL(f_tenantid_update, TRUE);

    f_tenantid_update = FALSE;

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("kxddtl5a"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"kxddtl5a"));

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));

    /*Now send NIT with diff tenantid*/
    ReterieveD1Descriptor(5);
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    /*Now tenantid is changed update should be received*/
    CU_ASSERT_EQUAL(f_tenantid_update, TRUE);

    f_tenantid_update = FALSE;

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("ora90src"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"ora90src"));

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));


    /*Now send NIT with out tenantid*/
    ReterieveD1Descriptor(FALSE);
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    /*Now tenantid is changed update should not be received*/
    CU_ASSERT_EQUAL(f_tenantid_update, FALSE);

    f_tenantid_update = FALSE;

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);
    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("ora90src"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"ora90src"));

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));

    IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback);
    IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultTenantId(false,"osmwqc5f");

}

/*Set Default Tenantid as FALSE and ensure Tenant Id Notification didnt go till timer gets timedout*/
static void IRIS_IMPL_TEST_T04_VerifyTenantID_NIT_BeforeTimerTimeout(void)
{
    IRIS_MPL_STATUS ret_stat;
    char tenant_str[IRIS_IMPL_MAX_TENANT_NAME_LEN];
    uint32_t tenant_str_len=IRIS_IMPL_MAX_TENANT_NAME_LEN;
    char endpoint_url[IRIS_IMPL_MAX_ENDPOINT_URL_LEN];
    uint32_t endpoint_str_len=IRIS_IMPL_MAX_ENDPOINT_URL_LEN;

    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback);

    /*Send NIT immediately after registering listener
     *tenant id update should not be called with NIT value.
     */

    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    ReterieveD1Descriptor(4);
    f_nit_update = FALSE;
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_tenantid_update, FALSE);

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    f_nit_update = FALSE;
    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("kxddtl5a"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"kxddtl5a"));

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));

    sleep(5);

    /*Timer should have expired and tenant update should be received*/
    CU_ASSERT_EQUAL(f_tenantid_update, TRUE);

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,
                                                 tenant_str,
                                                 &tenant_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("TenantId:%s Len:%u",tenant_str,tenant_str_len);

    CU_ASSERT_EQUAL_FATAL(tenant_str_len, strlen("kxddtl5a"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(tenant_str,"kxddtl5a"));

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_ENDPOINT_ID,
                                                 endpoint_url,
                                                 &endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_INFO("endpoint_url:%s Len:%u",endpoint_url,endpoint_str_len);
    CU_ASSERT_EQUAL_FATAL(endpoint_str_len, strlen("https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(endpoint_url,"https://client-discovery-eu3.infinite-insights-net.com/<tenantId>/discovery.json"));


    IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID,IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback);
    IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultTenantId(true,"osmwqc5f");

}

/*After iris-wrapper-evo is up just verify user agent is queryable*/
static void IRIS_IMPL_TEST_T05_VerifyUserAgent(void)
{
    IRIS_MPL_STATUS ret_stat;
    char useragent_str[IRIS_IMPL_MAX_TENANT_NAME_LEN];
    uint32_t useragent_str_len=IRIS_IMPL_MAX_TENANT_NAME_LEN;

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyString(E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_USER_AGENT_ID,
                                                 useragent_str,
                                                 &useragent_str_len);
    CU_ASSERT_EQUAL_FATAL(ret_stat, IRIS_MPL_STATUS_OK);

    /*since by default config is enabled, string should return from config value*/
    TEST_LOG_INFO("UserAgentId:%s Len:%u",useragent_str,useragent_str_len);

    CU_ASSERT_EQUAL_FATAL(useragent_str_len, strlen("OSNIRIS/2.0 (NEWCO; HUMAXHDR1002S; BCM7356)"));
    CU_ASSERT_EQUAL_FATAL(0,strcmp(useragent_str,"OSNIRIS/2.0 (NEWCO; HUMAXHDR1002S; BCM7356)"));
}
/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

static void IRIS_IMPL_TEST_NITUpdateVerifyCallback(void)
{
    f_nit_update = TRUE;
    TEST_LOG_INFO("NIT Update available callback called");
}

static void IRIS_IMPL_TEST_TenantIdUpdateVerifyCallback(
                                        _in_ E_IRIS_MPL_SYSINFO_PROPID propid,void *value)
{
    if(propid == E_IRIS_MPL_SYSINFO_PROID_STR_IRIS_TENANT_ID)
    {
        f_tenantid_update = TRUE;
        TEST_LOG_INFO("Tenantid Update callback called");
    }
}
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/


/* EOF */
