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
#include "iris-impl-test-suite.h"
#include "iris-mpl-data-serv-api.h"
#include "iris-mpl-data-serv-disc.h"
#include "apidbm.h"

#include "api_4_0_mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static const char *f_p_suite_name;

static bool f_nit_update=FALSE;
/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_T01_VerifyNITUpdateAndServiceDiscovery(void);
static void IRIS_IMPL_TEST_NITUpdateVerifyCallback(void);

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
CU_ErrorCode IRIS_IMPL_Suite_NITUpdate(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Test_01: Verify E_IRIS_IMPL_EVENT_CLASS_NEW_NIT_UPDATE
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_T01_VerifyNITUpdateAndServiceDiscovery),
            IRIS_IMPL_TEST_T01_VerifyNITUpdateAndServiceDiscovery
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
 * @brief Verify NIT Update Validation using E_IRIS_IMPL_EVENT_CLASS_NEW_NIT_UPDATE.
 */
static void IRIS_IMPL_TEST_T01_VerifyNITUpdateAndServiceDiscovery(void)
{
    uint16_t transport_stream_id = 101;
    uint16_t original_network_id = 2176;
    uint16_t *scd_service_ids_list = NULL;
    uint16_t scd_service_ids_list_count = 0;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    ReterieveD1Descriptor(TRUE);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);

    status = IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(original_network_id, transport_stream_id, &scd_service_ids_list_count);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    TEST_LOG_INFO("scd_service_ids_list_count %d",scd_service_ids_list_count);

    CU_ASSERT_EQUAL(scd_service_ids_list_count, 1);

    if ( 0 != scd_service_ids_list_count)
    {
        IRIS_MPL_SI_MALLOC((sizeof(uint16_t) * scd_service_ids_list_count), (void*)&scd_service_ids_list);

        status = IRIS_MPL_DATA_API_GetSCDServiceIdsList(original_network_id, transport_stream_id, scd_service_ids_list);
        CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

        TEST_LOG_INFO("scd_service_ids_list[0] %d",scd_service_ids_list[0]);

        CU_ASSERT_EQUAL(scd_service_ids_list[0], 0xB1);

        IRIS_MPL_SI_FREE(scd_service_ids_list);
        scd_service_ids_list = NULL;
        f_nit_update = FALSE;
    }

    /*Verify if D1 is not available*/
    ReterieveD1Descriptor(FALSE);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);

    status = IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(original_network_id, transport_stream_id, &scd_service_ids_list_count);
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_SCD_NOTFOUND);

    TEST_LOG_INFO("scd_service_ids_list_count %d",scd_service_ids_list_count);

    CU_ASSERT_EQUAL(scd_service_ids_list_count, 0);

    f_nit_update = FALSE;

    IRIS_MPL_DATA_UnRegister_NIT_UpdateListener();

    /*Verify IRIS_MPL_DATA_UnRegister_NIT_UpdateListener is not called*/
    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_nit_update, FALSE);
}

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

static void IRIS_IMPL_TEST_NITUpdateVerifyCallback(void)
{
    f_nit_update = TRUE;
    TEST_LOG_INFO("NIT Update available callback called");
}

/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/


/* EOF */
