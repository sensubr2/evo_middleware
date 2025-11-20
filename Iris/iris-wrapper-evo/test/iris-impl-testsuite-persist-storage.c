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
*  File Name           :  iris-impl-testsuite-persist-storage.c
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage
    S1 : StoreData
    S2 : RetriveData
*/
/* IRIS_TEST_END */

#include "iris-mpl-storage.h"
#include "iris-impl-types.h"
#include "iris-impl-test-suite.h"
#include "iris-mpl-infra-storage-impl.h"
#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage(void);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for testsuite which verifies IRIS IMPL mem util */
CU_ErrorCode IRIS_IMPL_testsuite_Storage(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_04_Test_01: Allocate & free properly
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage),
            IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                         pTestNameFilter,
                                         suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Tests verifies IRIS-WARPPER MEM utils usecases
 */
static void IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage(void)
{
    IRIS_MPL_STATUS ret_stat;
    uint8_t test_byte_array[512]={1,2,3,4,5,6,7,8};
    uint32_t test_byte_array_size=8;
    uint8_t Retrive_test_byte_array[512]={0};
    uint32_t Retrive_test_byte_array_size=512;
    int loop = 0;
    TEST_LOG_START();

    ret_stat = IRIS_IMPL_UTIL_LOG_Init();
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_MPL_STORAGE_Init();
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(0,
                                                  test_byte_array,
                                                  test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(0,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(Retrive_test_byte_array_size, 8);

    for ( loop=0;loop<Retrive_test_byte_array_size;loop++)
    {
        TEST_LOG_MIL("Retrive[%d]==Stored[%d]\n",Retrive_test_byte_array[loop],test_byte_array[loop]);
        CU_ASSERT_EQUAL(Retrive_test_byte_array[loop], test_byte_array[loop]);
    }

    /* Verify not implemented IRIS property id data */
    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(2,
                                                  test_byte_array,
                                                  test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_NOT_IMPLEMENTED);

    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(2,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_NOT_IMPLEMENTED);

    ret_stat = IRIS_MPL_STORAGE_Term();
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_LOG_Term();
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/* EOF */
