/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iris-sdk
*  Task/Module Name    :  iris-wrapper-evo/test
*  File Name           :  iris-impl-testsuite-sysinfo.c
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_TESTSUITE_T01_SysInfo
    S1 : RegisterCallback
    S2 : RetriveCAData
    S3 : UnRegisterCallback
*/
/* IRIS_TEST_END */

#include "type.h"
#include "apitype.h"

/*CA Includes*/
#include "apicagen.h"
#include "apicaprv.h"

#include "iris-mpl-sysinfo.h"
#include "iris-impl-types.h"
#include "iris-impl-test-suite.h"
#include "iris-mpl-infra-sysinfo-impl.h"
#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_TESTSUITE_T01_SysInfo(void);
static void Iris_Test_CaMsgCb_C1(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value);
static void Iris_Test_CaMsgCb_C2(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value);
static void Iris_Test_CaMsgCb_C3(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value);
static void Iris_Test_CaMsgCb_C4(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value);
void test_trigger_ca_callback(void);
extern CA_EVENT_CALLBACK test_ca_callback; 
/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for testsuite which verifies IRIS IMPL mem util */
CU_ErrorCode IRIS_IMPL_testsuite_SysInfo(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_01_Test_01: Init , register and un register callback & Term properly
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_TESTSUITE_T01_SysInfo),
            IRIS_IMPL_TEST_TESTSUITE_T01_SysInfo
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                         pTestNameFilter,
                                         suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Tests verifies MPL CA init,RegisterCallback,RetriveCAData,UnRegisterCallback & term
 */
static void IRIS_IMPL_TEST_TESTSUITE_T01_SysInfo(void)
{
    IRIS_MPL_STATUS ret_stat;
    IRIS_IMPL_STATUS Impl_ret_stat;
    uint32_t unchecked_card_id = 0;
    uint32_t checksum_card_id = 0;
    uint32_t Serial_no = 0;

    TEST_LOG_START();

    Impl_ret_stat = IRIS_IMPL_UTIL_LOG_Init();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);

    Impl_ret_stat = IRIS_MPL_SYSINFO_Init();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);

    /* Test Start Valid PropID Positive case verification for client 1*/
    ret_stat = IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener (E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                              Iris_Test_CaMsgCb_C1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyUi32(E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                 &unchecked_card_id);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    /* Value 75002010 is assinged api_ca_mock.c api  */
    CU_ASSERT_EQUAL(unchecked_card_id, 75002010);
    TEST_LOG_MIL("System Prope UNIQUE_ID retive verication [%u]==[75002010]",unchecked_card_id);

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyUi32(E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID_1,
                                                 &checksum_card_id);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    /* Value 750020108 is assinged api_ca_mock.c api  */
    CU_ASSERT_EQUAL(checksum_card_id, 750020108);
    TEST_LOG_MIL("System Prope UNIQUE_ID_1 retive verication [%u]==[750020108]",checksum_card_id);


    test_trigger_ca_callback();

    /* Test Start Valid PropID Positive case verification for client 2*/
    ret_stat = IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener (E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                              Iris_Test_CaMsgCb_C2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    test_trigger_ca_callback();

    /* Test Start Valid PropID Positive case verification for client 3*/
    ret_stat = IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener (E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                              Iris_Test_CaMsgCb_C3);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    test_trigger_ca_callback();

    /* Test Start Negative case verification for client Max*/
    ret_stat = IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener (E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                              Iris_Test_CaMsgCb_C4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_FAILURE);

    ret_stat = IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                              Iris_Test_CaMsgCb_C4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_FAILURE);
    TEST_LOG_MIL("Valid PropertyID Negative case client Max verified");
   /* Test End */


    ret_stat = IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                                    Iris_Test_CaMsgCb_C1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);


    ret_stat = IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                                    Iris_Test_CaMsgCb_C2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);


    ret_stat = IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID,
                                                                    Iris_Test_CaMsgCb_C3);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    TEST_LOG_MIL("Valid PropertyID Positive case verified");

   /* Pasitive case Test End */

    /* Test Start  InValid PropID Negative case verification */
    ret_stat = IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener (E_IRIS_MPL_SYSINFO_PROPID_UNDEF,
                                                              Iris_Test_CaMsgCb_C1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyUi32(E_IRIS_MPL_SYSINFO_PROPID_UNDEF,
                                                 &unchecked_card_id);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    ret_stat = IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROPID_UNDEF,
                                                                    Iris_Test_CaMsgCb_C1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_INVALID_PARAM);
    TEST_LOG_MIL("Un defined PropertyID Negative case verified");
   /* Test End */


    /* In Valid PropID  probe Last value Negative case verification */
    ret_stat = IRIS_MPL_SYSINFO_RegisterPropertyUpdateListener (E_IRIS_MPL_SYSINFO_PROPID_LAST,
                                                              Iris_Test_CaMsgCb_C1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyUi32(E_IRIS_MPL_SYSINFO_PROPID_LAST,
                                                 &unchecked_card_id);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    ret_stat = IRIS_MPL_SYSINFO_UnRegisterPropertyUpdateListener(E_IRIS_MPL_SYSINFO_PROPID_LAST,
                                                                    Iris_Test_CaMsgCb_C1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_INVALID_PARAM);
    TEST_LOG_MIL(" PropertyID Last value Negative case verified");
   /* Test End */

   /* Serial Numner retrive test */

    ret_stat = IRIS_MPL_SYSINFO_GetPropertyUi32(E_IRIS_MPL_SYSINFO_PROID_UI32_IRIS_UNIQUE_ID_2,
                                                 &Serial_no);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    /* Value 339723748 is assinged api_4_0_mock.c api  */
    CU_ASSERT_EQUAL(Serial_no, 339723748);
    TEST_LOG_MIL("System Prope UNIQUE_ID_2 retive verication [%u]==[339723748]",Serial_no);

    Impl_ret_stat = IRIS_MPL_SYSINFO_Term();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);

    Impl_ret_stat = IRIS_IMPL_UTIL_LOG_Term();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}
/* Test Callback*/
static void Iris_Test_CaMsgCb_C1(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value)
{
    TEST_LOG_MIL(" PropertyID [%d] Iris_Test_CaMsgCb_C1",prop_id);
}

/* Test Callback*/
static void Iris_Test_CaMsgCb_C2(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value)
{
    TEST_LOG_MIL(" PropertyID [%d] Iris_Test_CaMsgCb_C2",prop_id);
}

/* Test Callback*/
static void Iris_Test_CaMsgCb_C3(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value)
{
    TEST_LOG_MIL(" PropertyID [%d] Iris_Test_CaMsgCb_C3",prop_id);
}

/* Test Callback*/
static void Iris_Test_CaMsgCb_C4(E_IRIS_MPL_SYSINFO_PROPID prop_id,void *value)
{
    TEST_LOG_MIL(" PropertyID [%d] Iris_Test_CaMsgCb_C4",prop_id);
}


void test_trigger_ca_callback(void)
{
    if ( test_ca_callback != NULL)
    {
        CA_EVENT_INFO event_info ={0};

        event_info.event = CA_EVENT_CARD_VIEWING_CONFIG;
        event_info.config.viewing_config.unchecked_card_id=751759968;
        test_ca_callback(&event_info);

        event_info.event = CA_EVENT_EVENT_CARD_STATUS;
        event_info.config.card_status.card_status=0;
        test_ca_callback(&event_info);
    }
}
/* EOF */
