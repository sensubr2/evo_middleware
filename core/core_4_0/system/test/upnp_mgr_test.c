/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name        :  MH CORE
*  Task/Module Name    :  UPNP Manager
*  File Name           :  upnp_mgr_test.c
*  Author              :  T. Keerthi Kumar
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
#include <stdio.h>
#include <stdint.h>
#include <pthread.h>

#include "CUError.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"

#include "upnp_mgr.h"
#include "api_upnp.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */
#define  TEST_DBG  1
#ifdef TEST_DBG
#define UPNP_MGR_TEST_FN_ENTRY(X)    printf("\r\nTEST_DBG: <M: %s F: %s L: %u> Entry", __FILE__, __FUNCTION__, __LINE__); printf X; printf(" ");
#define UPNP_MGR_TEST_FN_EXIT(X)     printf("\r\nTEST_DBG: <M: %s F: %s L: %u> Exit\n", __FILE__, __FUNCTION__, __LINE__); printf X; printf("\r\n");
#define UPNP_MGR_TEST_DBG_INFO(X)    printf("\r\nTEST_DBG: <M: %s F: %s L: %u> ", __FILE__, __FUNCTION__, __LINE__); printf X; printf("\r\n");
#define UPNP_MGR_TEST_DBG_ERROR(X)   printf("\r\nTEST_DBG: <M: %s F: %s L: %u> ", __FILE__, __FUNCTION__, __LINE__); printf("-----ERR:"); printf X; printf("\r\n");
#else
#define UPNP_MGR_TEST_FN_ENTRY(X)
#define UPNP_MGR_TEST_FN_EXIT(X)
#define UPNP_MGR_TEST_DBG_INFO(X)
#define UPNP_MGR_TEST_DBG_ERROR(X)
#endif

#define UPNP_MGR_TEST_ASSERT_EQUAL(actual,expected)       \
    do{                                         \
        if(actual != expected)                  \
        {                                       \
            printf("UPNP_MGR_TEST_ASSERT_EQUAL: %s:%u\n\tCU_ASSERT_EQUAL(%s(0x%x), %s(0x%x))\n", __FILE__, __LINE__, #actual, actual, #expected, expected);\
        }                                       \
        CU_ASSERT_EQUAL(actual, expected);      \
    }while(0);

#define UPNP_MGR_TEST_ASSERT_PTR_EQUAL(actual,expected)   \
    do{                                         \
        if(actual != expected)                  \
        {                                       \
            printf("UPNP_MGR_TEST_ASSERT_PTR_EQUAL: %s:%u\n\tCU_ASSERT_PTR_EQUAL(%s, %s)\n", __FILE__, __LINE__, #actual, #expected);\
        }                                       \
        CU_ASSERT_PTR_EQUAL(actual, expected);  \
    }while(0);

#define UPNP_MGR_TEST_ASSERT_NOT_EQUAL(actual, expected)  \
    do{                                         \
        if(actual == expected)                  \
        {                                       \
            printf("UPNP_MGR_TEST_ASSERT_NOT_EQUAL: %s:%u\n\tCU_ASSERT_NOT_EQUAL(%s, %s)\n", __FILE__, __LINE__, #actual, #expected);\
        }                                       \
        CU_ASSERT_NOT_EQUAL(actual, expected);  \
    }while(0);

#define UPNP_MGR_TEST_ASSERT_STRING_EQUAL(actual, expected)   \
    do{                                             \
        if(strcmp((const unsigned char*)actual, (const unsigned char*)expected) != 0)           \
        {                                           \
            printf("UPNP_MGR_TEST_ASSERT_STRING_EQUAL: %s:%u\n\tCU_ASSERT_STRING_EQUAL(%s(%s), %s(%s))\n", __FILE__, __LINE__, #actual, actual, #expected, expected);\
        }                                           \
        CU_ASSERT_STRING_EQUAL(actual, expected);   \
    }while(0);

#define UPNP_MGR_TEST_PASS(msg)       \
    do                      \
    {                       \
        printf("UPNP_MGR_TEST_PASS: %s:%u\n\t\tCU_PASS(%s)\n", __FILE__, __LINE__, msg);\
        CU_PASS(msg);       \
    }while(0);

#define UPNP_MGR_TEST_FAIL(msg)       \
    do                      \
    {                       \
        printf("UPNP_MGR_TEST_FAIL: %s:%u\n\t\tCU_FAIL(%s)\n", __FILE__, __LINE__, msg);\
        CU_FAIL(msg);       \
    }while(0);


#define UPNP_MGR_TEST_INVALID_HANDLE (0xFFFFFFFF)

#define UPNP_MGR_TEST_NUM_SUITES     3

#define UPNP_MGR_TEST_SUITE_START    1

#define UPNP_MGR_TEST_SUITE_END      3

typedef CU_ErrorCode (* TestSuiteHandlers)(void);

CU_ErrorCode UPNPMgr_APIScenarioTests(void);

CU_ErrorCode UPNPMgr_APIArgumentValidationTests(void);

CU_ErrorCode UPNPMgr_UnitFuncTests(void);

static TestSuiteHandlers UPNPMgr_FP_TestSuiteHdlr[UPNP_MGR_TEST_NUM_SUITES] =
            {
                UPNPMgr_APIScenarioTests,
                UPNPMgr_APIArgumentValidationTests,
                UPNPMgr_UnitFuncTests,
            };

/******************************************************************************
 * @function name   :
 *
 * @brief           :
 *
 ******************************************************************************/
void UPNPMgr_SetSuiteResultFormat(NAV_BYTE * p_suite_info)
{
    NAV_BYTE result_file[100];
    snprintf(result_file, sizeof(result_file), "./%s", p_suite_info);
    CU_set_output_filename(result_file);
}

/******************************************************************************
 * @function name   :
 *
 * @brief           :
 *
 ******************************************************************************/
NAV_INT32 UPNPMgr_TestSuiteInitFunc(void)
{
    UPNP_MGR_TEST_FN_ENTRY((" "));
    UPNP_MGR_TEST_DBG_INFO(("returning 0"));
    UPNP_MGR_TEST_FN_EXIT((" "));

    return (0);
}

/******************************************************************************
 * @function name   :
 *
 * @brief           :
 *
 ******************************************************************************/
NAV_INT32 UPNPMgr_TestSuiteCleanUpFunc(void)
{
    UPNP_MGR_TEST_FN_ENTRY((" "));
    UPNP_MGR_TEST_DBG_INFO(("returning 0"));
    UPNP_MGR_TEST_FN_EXIT((" "));

    return (0);
}


/*****************************_SUITE1_*****************************************/

#define UPNP_MGR_DISCOVERY_PARAM_CNT  4

UPNP_CP_OPERATION_DATA f_mrdvr_discovery_start_opr_data[UPNP_MGR_DISCOVERY_PARAM_CNT] =
    {
        {UPNP_CP_OPR_DATA_DEVICE_TYPE,      DLNA_DMP},
        {UPNP_CP_OPR_DATA_DISCOVERY_TYPE,   DLNA_DISCOVER_DMS},
        {UPNP_CP_OPR_DATA_TIMEOUT,          5},
        {UPNP_CP_OPR_DATA_DEVICE_FILTER,    NULL}
    };

UPNP_CP_OPERATION_DATA f_mediashare_discovery_start_opr_data[UPNP_MGR_DISCOVERY_PARAM_CNT] =
    {
        {UPNP_CP_OPR_DATA_DEVICE_TYPE,      DLNA_DMP},
        {UPNP_CP_OPR_DATA_DISCOVERY_TYPE,   DLNA_DISCOVER_DMS},
        {UPNP_CP_OPR_DATA_TIMEOUT,          5},
        {UPNP_CP_OPR_DATA_DEVICE_FILTER,    NULL}
    };

UPNP_CP_OPERATION_DATA f_hybrid_discovery_start_opr_data[UPNP_MGR_DISCOVERY_PARAM_CNT] =
    {
        {UPNP_CP_OPR_DATA_DEVICE_TYPE,      DLNA_DMP},
        {UPNP_CP_OPR_DATA_DISCOVERY_TYPE,   DLNA_DISCOVER_DMS},
        {UPNP_CP_OPR_DATA_TIMEOUT,          5},
        {UPNP_CP_OPR_DATA_DEVICE_FILTER,    NULL}
    };

UPNP_CP_OPERATION f_scenario_test_configuration[] =
{
    {UPNP_CP_CMD_BG_DISCOVERY_START, &(f_mrdvr_discovery_start_opr_data[0]), UPNP_MGR_DISCOVERY_PARAM_CNT},
    {UPNP_CP_CMD_BG_DISCOVERY_STOP, NULL, 0},
    {UPNP_CP_CMD_BG_DISCOVERY_START, &(f_mediashare_discovery_start_opr_data[0]), UPNP_MGR_DISCOVERY_PARAM_CNT},
    {UPNP_CP_CMD_BG_DISCOVERY_STOP, NULL, 0},
    {UPNP_CP_CMD_BG_DISCOVERY_START, &(f_hybrid_discovery_start_opr_data[0]), UPNP_MGR_DISCOVERY_PARAM_CNT},
    {UPNP_CP_CMD_BG_DISCOVERY_STOP, NULL, 0}
};
/*Start Background MRDVR Discovery*/
void S1_TestCase_01(void)
{
    STATUS api_status = NOT_OK;
    UPNP_CP_OPERATION * upnp_cp_opr = &f_scenario_test_configuration[0];
    NAV_DEVICE_FILTER device_filter;

    memset(&device_filter, 0, sizeof(NAV_DEVICE_FILTER));
    device_filter.number_of_device_filters = 1;
    strcpy(device_filter.device_filters[0].string,"NDS");
    device_filter.device_filters[0].string_len = 3;

    upnp_cp_opr->operation_data[3].data.aggr_data.data = &device_filter;
    upnp_cp_opr->operation_data[3].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);

    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    if(OK == api_status)
    {
        UPNP_MGR_TEST_PASS("MRDVR Device Discovery Start");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("MRDVR Device Discovery Start");
    }
    /*Sleep for 20 sec before executing next test case*/
    sleep(20);
}

/*Stop Background MRDVR Discovery*/
void S1_TestCase_02(void)
{
    STATUS api_status = NOT_OK;
    UPNP_CP_OPERATION * upnp_cp_opr = &f_scenario_test_configuration[1];

    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    if(OK == api_status)
    {
        UPNP_MGR_TEST_PASS("MRDVR Device Discovery Stop");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("MRDVR Device Discovery Stop");
    }
}

/*Start Background Mediashare Discovery*/
void S1_TestCase_03(void)
{
    STATUS api_status = NOT_OK;
    UPNP_CP_OPERATION * upnp_cp_opr = &f_scenario_test_configuration[2];
    NAV_DEVICE_FILTER device_filter;

    memset(&device_filter, 0, sizeof(NAV_DEVICE_FILTER));
    device_filter.number_of_device_filters = 1;
    strcpy(device_filter.device_filters[0].string, "Yes");
    device_filter.device_filters[0].string_len = 3;

    upnp_cp_opr->operation_data[3].data.aggr_data.data = &device_filter;
    upnp_cp_opr->operation_data[3].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);

    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    if(OK == api_status)
    {
        UPNP_MGR_TEST_PASS("Mediashare Device Discovery Start");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Mediashare Device Discovery Start");
    }
    /*Sleep for 20 sec before executing next test case*/
    sleep(20);
}

/*Stop Background Mediashare Discovery*/
void S1_TestCase_04(void)
{
    STATUS api_status = NOT_OK;
    UPNP_CP_OPERATION * upnp_cp_opr = &f_scenario_test_configuration[3];

    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    if(OK == api_status)
    {
        UPNP_MGR_TEST_PASS("Mediashare Device Discovery Stop");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Mediashare Device Discovery Stop");
    }
}

/*Start Hybrid Background Device Discovery*/
void S1_TestCase_05(void)
{
    STATUS api_status = NOT_OK;
    UPNP_CP_OPERATION * upnp_cp_opr = &f_scenario_test_configuration[4];
    NAV_DEVICE_FILTER device_filter;

    memset(&device_filter, 0, sizeof(NAV_DEVICE_FILTER));
    device_filter.number_of_device_filters = 2;
    strcpy(device_filter.device_filters[0].string,"Yes");
    device_filter.device_filters[0].string_len = 3;
    strcpy(device_filter.device_filters[1].string,"NDS");
    device_filter.device_filters[1].string_len = 3;

    upnp_cp_opr->operation_data[3].data.aggr_data.data = &device_filter;
    upnp_cp_opr->operation_data[3].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);
    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    if(OK == api_status)
    {
        UPNP_MGR_TEST_PASS("Hybrid Device Discovery Start");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Hybrid Device Discovery Start");
    }
    /*Sleep for 20 sec before executing next test case*/
    sleep(20);
}

/*Stop Hybrid Background Device Discovery*/
void S1_TestCase_06(void)
{
    STATUS api_status = NOT_OK;
    UPNP_CP_OPERATION * upnp_cp_opr = &f_scenario_test_configuration[5];

    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    if(OK == api_status)
    {
        UPNP_MGR_TEST_PASS("Hybrid Device Discovery Stop");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Hybrid Device Discovery Stop");
    }
}

/*Multiple instances of Discovery Start Operation*/
void S1_TestCase_07(void)
{
    STATUS api_status = NOT_OK;
    UPNP_CP_OPERATION * upnp_cp_opr = &f_scenario_test_configuration[0];
    NAV_DEVICE_FILTER device_filter;

    memset(&device_filter, 0, sizeof(NAV_DEVICE_FILTER));
    device_filter.number_of_device_filters = 1;
    strcpy(device_filter.device_filters[0].string,"NDS");
    device_filter.device_filters[0].string_len = 3;

    upnp_cp_opr->operation_data[3].data.aggr_data.data = &device_filter;
    upnp_cp_opr->operation_data[3].data.aggr_data.data_len = sizeof(NAV_DEVICE_FILTER);

    UPNP_MGR_TEST_DBG_INFO(("==>Starting Discovery Start Operation 1..."));
    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    UPNP_MGR_TEST_ASSERT_EQUAL(api_status, OK);
    /*Sleep for 20 sec before executing next test case*/
    sleep(20);

    UPNP_MGR_TEST_DBG_INFO(("==>Starting Discovery Start Operation 2..."));
    api_status = APIControlUpnpCPOperation(upnp_cp_opr);
    if(OK == api_status)
    {
        UPNP_MGR_TEST_PASS("Multiple instances of Discovery Start Operation");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Multiple instances of Discovery Start Operation");
    }
    /*Sleep for 20 sec before executing next test case*/
    sleep(20);

}

/******************************************************************************
 * @function name   :   UPNPMgr_APIScenarioTests
 *
 * @brief           :
 *
 ******************************************************************************/
CU_ErrorCode UPNPMgr_APIScenarioTests(void)
{
    CU_ErrorCode error_code = CUE_SUCCESS;
    CU_TestInfo test_cases[] =
        {
          { "[S1_TestCase_01]: Start Background MRDVR Discovery", S1_TestCase_01},
          { "[S1_TestCase_02]: Stop Background MRDVR Discovery", S1_TestCase_02},
          { "[S1_TestCase_03]: Start Background Mediashare Discovery", S1_TestCase_03},
          { "[S1_TestCase_04]: Stop Background Mediashare Discovery", S1_TestCase_04},
          { "[S1_TestCase_05]: Start Hybrid Background Device Discovery", S1_TestCase_05},
          { "[S1_TestCase_06]: Stop Hybrid Background Device Discovery", S1_TestCase_06},
          { "[S1_TestCase_07]: Multiple instances of Discovery Start Operation", S1_TestCase_07},
          CU_TEST_INFO_NULL
        };
    CU_SuiteInfo suite_info[] =
        {
          {"UPNPMgr Scenario TestSuite", UPNPMgr_TestSuiteInitFunc, UPNPMgr_TestSuiteCleanUpFunc, test_cases},
          CU_SUITE_INFO_NULL
        };

    UPNP_MGR_TEST_FN_ENTRY((" "));

    error_code = CU_register_suites(suite_info);
    UPNPMgr_SetSuiteResultFormat("UPNPManagerTestSuite");

    UPNP_MGR_TEST_FN_EXIT((" "));

    return (error_code);
}

/*****************************_SUITE2_*****************************************/
/* Discovery Start with NULL argument */
void S2_TestCase_01(void)
{
    STATUS api_status = ILLEGAL_PARAMETER;

    api_status = APIControlUpnpCPOperation(NULL);
    if(ILLEGAL_PARAMETER == api_status)
    {
        UPNP_MGR_TEST_PASS("Discovery Start with NULL argument");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Discovery Start with NULL argument ");
    }
}

/*API Call with invalid Operation Command*/
void S2_TestCase_02(void)
{
    STATUS api_status = ILLEGAL_PARAMETER;
    UPNP_CP_OPERATION upnp_cp_opr;

    memset(&upnp_cp_opr, 0, sizeof(UPNP_CP_OPERATION));
    upnp_cp_opr.operation_cmd = UPNP_CP_CMD_MAX;

    api_status = APIControlUpnpCPOperation(&upnp_cp_opr);
    if(ILLEGAL_PARAMETER == api_status)
    {
        UPNP_MGR_TEST_PASS("API Call with invalid Operation Command");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("API Call with invalid Operation Command");
    }
}

/*Discovery Start with Operation Data Ptr as NULL*/
void S2_TestCase_03(void)
{
    STATUS api_status = ILLEGAL_PARAMETER;
    UPNP_CP_OPERATION upnp_cp_opr;

    memset(&upnp_cp_opr, 0, sizeof(UPNP_CP_OPERATION));
    upnp_cp_opr.operation_cmd = UPNP_CP_CMD_BG_DISCOVERY_START;
    upnp_cp_opr.operation_data = NULL;
    upnp_cp_opr.dataparam_count = 5;

    api_status = APIControlUpnpCPOperation(&upnp_cp_opr);
    if(ILLEGAL_PARAMETER == api_status)
    {
        UPNP_MGR_TEST_PASS("Discovery Start with Operation Data Ptr as NULL");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Discovery Start with Operation Data Ptr as NULL");
    }
}

/*Discovery Start with Operation Data param count as ZERO*/
void S2_TestCase_04(void)
{
    STATUS api_status = ILLEGAL_PARAMETER;
    UPNP_CP_OPERATION upnp_cp_opr;
    UPNP_CP_OPERATION_DATA opr_data;

    memset(&upnp_cp_opr, 0, sizeof(UPNP_CP_OPERATION));
    upnp_cp_opr.operation_cmd = UPNP_CP_CMD_BG_DISCOVERY_START;
    upnp_cp_opr.operation_data = &opr_data;
    upnp_cp_opr.dataparam_count = 0;

    api_status = APIControlUpnpCPOperation(&upnp_cp_opr);
    if(ILLEGAL_PARAMETER == api_status)
    {
        UPNP_MGR_TEST_PASS("Discovery Start with Operation Data param count as ZERO");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Discovery Start with Operation Data param count as ZERO");
    }
}

/*Discovery Start with invalid Operation DataType*/
void S2_TestCase_05(void)
{
    STATUS api_status = ILLEGAL_PARAMETER;
    UPNP_CP_OPERATION upnp_cp_opr;
    UPNP_CP_OPERATION_DATA opr_data;

    memset(&upnp_cp_opr, 0, sizeof(UPNP_CP_OPERATION));
    opr_data.datatype = UPNP_CP_OPR_DATA_MAX;

    upnp_cp_opr.operation_cmd = UPNP_CP_CMD_BG_DISCOVERY_START;
    upnp_cp_opr.operation_data = &opr_data;
    upnp_cp_opr.dataparam_count = 1;

    api_status = APIControlUpnpCPOperation(&upnp_cp_opr);
    if(ILLEGAL_PARAMETER == api_status)
    {
        UPNP_MGR_TEST_PASS("Discovery Start with invalid Operation DataType");
    }
    else
    {
        UPNP_MGR_TEST_FAIL("Discovery Start with invalid Operation DataType");
    }
}

/******************************************************************************
 * @function name   :   UPNPMgr_APIScenarioTests
 *
 * @brief           :
 *
 ******************************************************************************/
CU_ErrorCode UPNPMgr_APIArgumentValidationTests(void)
{
    CU_ErrorCode error_code = CUE_SUCCESS;
    CU_TestInfo test_cases[] =
        {
          { "[S2_TestCase_01]: Discovery Start with NULL argument", S2_TestCase_01},
          { "[S2_TestCase_02]: API Call with invalid Operation Command", S2_TestCase_02},
          { "[S2_TestCase_03]: Discovery Start with Operation Data Ptr as NULL", S2_TestCase_03},
          { "[S2_TestCase_04]: Discovery Start with Operation Data param count as ZERO", S2_TestCase_04},
          { "[S2_TestCase_05]: Discovery Start with invalid Operation DataType", S2_TestCase_05},
          CU_TEST_INFO_NULL
        };
    CU_SuiteInfo suite_info[] =
        {
          {"UPNPMgr Argument Validation TestSuite", UPNPMgr_TestSuiteInitFunc, UPNPMgr_TestSuiteCleanUpFunc, test_cases},
          CU_SUITE_INFO_NULL
        };

    UPNP_MGR_TEST_FN_ENTRY((" "));

    error_code = CU_register_suites(suite_info);
    UPNPMgr_SetSuiteResultFormat("UPNPManagerTestSuite");

    UPNP_MGR_TEST_FN_EXIT((" "));

    return (error_code);
}

CU_ErrorCode UPNPMgr_UnitFuncTests(void)
{
    return CUE_SUCCESS;
}

NAV_BOOL UPNPMgr_AddTestSuites(USHORT n_suites,USHORT suite_start,USHORT suite_end)
{
    NAV_BOOL return_status = TRUE;
    USHORT suite_loop = 0;
    CU_ErrorCode cu_status = CUE_SUCCESS;

    UPNP_MGR_TEST_FN_ENTRY((" "));
    UPNP_MGR_TEST_DBG_INFO(("[n_suites:%d, suite_start:%d, suite_end:%d]", n_suites, suite_start, suite_end));

    for(suite_loop = suite_start; suite_loop <= suite_end; suite_loop++)
    {
        cu_status = UPNPMgr_FP_TestSuiteHdlr[suite_loop-1]();
        if(CUE_SUCCESS != cu_status)
        {
            UPNP_MGR_TEST_DBG_ERROR(("UPNPMgr Test Suite [%d] addition failed [status:%d]", suite_loop, cu_status));
            return_status = FALSE;
            break;
        }
    }

    UPNP_MGR_TEST_DBG_INFO(("UPNPMgr_AddTestSuites(): Return Status:[%d]", return_status));
    UPNP_MGR_TEST_FN_EXIT((" "));

    return (return_status);
}

void UPNPMgr_RunTestSuites(void)
{
    CU_automated_run_tests();
    CU_list_tests_to_file();
}

void UPNPMgr_TestFrameworkInit(USHORT n_suites, USHORT suite_start, USHORT suite_end)
{
    UPNP_MGR_TEST_FN_ENTRY((" "));

    if(CUE_SUCCESS != CU_initialize_registry())
    {
        UPNP_MGR_TEST_DBG_ERROR(("Failed to initialise CUnit registry"));
    }
    else if(TRUE != UPNPMgr_AddTestSuites(n_suites, suite_start, suite_end))
    {
        UPNP_MGR_TEST_DBG_ERROR(("Failed to initialise CUnit Test Suites"));
    }
    else
    {
        UPNPMgr_RunTestSuites();

        UPNP_MGR_TEST_DBG_INFO(("\n"));
        UPNP_MGR_TEST_DBG_INFO(("------------------------------- CUNIT RESULTS ---------------------------------"));
        UPNP_MGR_TEST_DBG_INFO(("        Number of suites run:-------[ %d ]", CU_get_number_of_suites_run()));
        UPNP_MGR_TEST_DBG_INFO(("        Number of suites failed:----[ %d ]", CU_get_number_of_suites_failed()));
        UPNP_MGR_TEST_DBG_INFO(("        Number of tests run:--------[ %d ]", CU_get_number_of_tests_run()));
        UPNP_MGR_TEST_DBG_INFO(("        Number of tests failed:-----[ %d ]", CU_get_number_of_tests_failed()));
        UPNP_MGR_TEST_DBG_INFO(("        Number of Asserts:----------[ %d ]", CU_get_number_of_asserts()));
        UPNP_MGR_TEST_DBG_INFO(("        Number of AssertsFailed:----[ %d ]", CU_get_number_of_failures()));
        UPNP_MGR_TEST_DBG_INFO(("        Number of FailureRecords:---[ %d ]", CU_get_number_of_failure_records()));
        UPNP_MGR_TEST_DBG_INFO(("-------------------------------------------------------------------------------\n"));

        CU_cleanup_registry();
    }

    UPNP_MGR_TEST_FN_EXIT((" "));
}

void upnpmgr_test_main(void)
{
    printf("\r\n Starting UPNP Manager Test Suites...\r\n");
    /* CUnit Framework Initialization */
    UPNPMgr_TestFrameworkInit(UPNP_MGR_TEST_NUM_SUITES,UPNP_MGR_TEST_SUITE_START,UPNP_MGR_TEST_SUITE_END);
}



