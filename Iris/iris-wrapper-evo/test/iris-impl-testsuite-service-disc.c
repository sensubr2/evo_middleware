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
#include "storageutil-mock.h"
#include "iris-impl-test-irisapi-mock.h"
#include "iris-mpl-storage.h"
#include "iris-mpl-live-impl.h"
#include "cmcf-systemconfig-mock.h"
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
#ifndef ENABLE_IRIS_MPL_IP_SUPPORT
static void IRIS_IMPL_TEST_T02_VerifyisIrisLiveService(void);
static void IRIS_IMPL_TEST_T03_VerifyisIrisLiveServiceforDefDisabledCase(void);
#endif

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
#ifndef ENABLE_IRIS_MPL_IP_SUPPORT
        {
            STRINGIZER(IRIS_IMPL_TEST_T02_VerifyisIrisLiveService),
            IRIS_IMPL_TEST_T02_VerifyisIrisLiveService
        },
        {
            STRINGIZER(IRIS_IMPL_TEST_T03_VerifyisIrisLiveServiceforDefDisabledCase),
            IRIS_IMPL_TEST_T03_VerifyisIrisLiveServiceforDefDisabledCase
        },
#endif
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

#ifndef ENABLE_IRIS_MPL_IP_SUPPORT
static void IRIS_IMPL_TEST_T02_VerifyisIrisLiveService(void)
{
    IRIS_MPL_STATUS ret_stat;
    uint8_t test_byte_array[512]={1,2,3,4,5,6,7,8};
    uint32_t prop_value = 0;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (1);

    /*Case 1: bootup channel PAM is valid,D1 is not available,IRIS channel has to be false*/
    /* Set some valid value */
    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 0x100;
    memcpy (test_byte_array, &prop_value, 4);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(1,
                                                test_byte_array,
                                                4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    /*Set the status to UNKNOWN*/
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_UNKNOWN);

    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(1,2,3));

    /*Case 2: PAM is valid,D1 is available,IRIS channel has to be true*/
    ReterieveD1Descriptor(TRUE);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);
    CU_ASSERT_EQUAL_FATAL(true,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    /*Case 3: PAM is valid,CWT status is cwt not found for this case also D1 should be referred 
      and decision is taken*/
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_CWT_NOT_FOUND);
    CU_ASSERT_EQUAL_FATAL(true,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    /*Case 4: PAM is valid,CWT status is cwt found for this case because of D1 is not there
     *iris channel status should be false
     */
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND);
    ReterieveD1Descriptor(FALSE);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);

    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    /*Case 5: PAM is valid,CWT status is channel status not found 
    for this case iris enabled should be false*/
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_NOT_FOUND);
    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    /*Case 6: PAM is valid,CWT status is empty channel list
    for this case iris enabled should be false*/
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_EMPTY_CHANNEL_LIST);
    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    /*Case 7: PAM is valid,CWT status is channel list not found
    for this case iris enabled should be false*/
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_CH_LIST_NOT_FOUND);
    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    /*Case 8: PAM is set to 0x2FFF default value*/
    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 0x2FFF;
    memcpy (test_byte_array, &prop_value, 4);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(1,
                                                test_byte_array,
                                                4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND);
    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    /*Case 9: PAM is set to 8189 delete value*/
    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 8189;
    memcpy (test_byte_array, &prop_value, 4);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(1,
                                                test_byte_array,
                                                4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND);
    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    f_nit_update = FALSE;

    IRIS_MPL_DATA_UnRegister_NIT_UpdateListener();

    CU_ASSERT_EQUAL(f_nit_update, FALSE);
    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (0);
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_LAST);

    /*Case 10: PAM is set to 8191 disable value*/
    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 8191;
    memcpy (test_byte_array, &prop_value, 4);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(1,
                                                test_byte_array,
                                                4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND);
    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));

    f_nit_update = FALSE;

    IRIS_MPL_DATA_UnRegister_NIT_UpdateListener();

    CU_ASSERT_EQUAL(f_nit_update, FALSE);
    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (0);
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_LAST);

}

static void IRIS_IMPL_TEST_T03_VerifyisIrisLiveServiceforDefDisabledCase(void)
{
    /*PAM is valid,CWT status is cwt not found and default disable service as iris is true
     *for this case iris service should be returned as false.
     */
    IRIS_MPL_STATUS ret_stat;
    uint8_t test_byte_array[512]={1,2,3,4,5,6,7,8};
    uint32_t prop_value = 0;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultDisableIrisService(true);

    /*Calling term and init to read config again*/
    IRIS_MPL_LIVE_IMPL_Term();

    IRIS_MPL_LIVE_IMPL_Init();

    IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_IMPL_TEST_NITUpdateVerifyCallback);

    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (1);

    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 0x100;
    memcpy (test_byte_array, &prop_value, 4);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(1,
                                                test_byte_array,
                                                4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    /*Set the status to UNKNOWN*/
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_UNKNOWN);

    ReterieveD1Descriptor(TRUE);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);

    CU_ASSERT_EQUAL_FATAL(false,VerifyIsIrisEnabledLiveService(2176,101,0xB1));
    IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultDisableIrisService(false);

    ReterieveD1Descriptor(FALSE);

    status = TriggerNITUpdateNotificationCallback();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    sleep(3);

    CU_ASSERT_EQUAL(f_nit_update, TRUE);

    f_nit_update = FALSE;

    IRIS_MPL_DATA_UnRegister_NIT_UpdateListener();

    CU_ASSERT_EQUAL(f_nit_update, FALSE);
    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (0);
    IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS_LAST);

    /*Calling term and init to readload proper config again*/
    IRIS_MPL_LIVE_IMPL_Term();

    IRIS_MPL_LIVE_IMPL_Init();

}
#endif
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
