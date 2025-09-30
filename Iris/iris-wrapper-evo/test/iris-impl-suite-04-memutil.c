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
*  Project Name        :  dai-sdk
*  Task/Module Name    :  dai-sdk-player/test
*  File Name           :  player-suite-01-runlevel.c
*  Author              :  Pravin Chenthilkumar
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_S04_T01_MemUtilPositiveCase
    S1 : Creates a MemPool of 50MB
    S2 : Alloctes 10MB, 10MB, 5MB to 3 pointers respectively and checks the status is OK
    S3 : Free the pointers and destroys Mempool
IRIS_IMPL_TEST_S04_T02_MemUtilAllocMoreThanFreeSpace
    S1 : Creates a MemPool of 50MB
    S2 : Alloctes 25MB and 26MB to ptr1 and ptr2 respectively and checks the status is not OK
    S3 : Reallocates 25MB to ptr2 and verifies status is OK
    S4 : Free the pointers and destroys Mempool
*/
/* IRIS_TEST_END */

#include "iris-impl-util-mem.h"

#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_S04_T01_MemUtilPositiveCase(void);
static void IRIS_IMPL_TEST_S04_T02_MemUtilAllocMoreThanFreeSpace(void);

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for Suite04 which verifies IRIS IMPL mem util */
CU_ErrorCode IRIS_IMPL_Suite04_MemUtil(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_04_Test_01: Allocate & free properly
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_S04_T01_MemUtilPositiveCase),
            IRIS_IMPL_TEST_S04_T01_MemUtilPositiveCase
        },
        /**
         * Suite_04_Test_02: Allocate more than free space
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_S04_T02_MemUtilAllocMoreThanFreeSpace),
            IRIS_IMPL_TEST_S04_T02_MemUtilAllocMoreThanFreeSpace
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                         pTestNameFilter,
                                         suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Tests verifies IRIS-WARPPER MEM utils usecases
 */
static void IRIS_IMPL_TEST_S04_T01_MemUtilPositiveCase(void)
{
    IRIS_IMPL_STATUS ret_stat;
    IRIS_IMPL_MEM_POOLHANDLE poolHandle;
    char *ptr1,*ptr2,*ptr3;

    TEST_LOG_START();

    ret_stat = IRIS_IMPL_UTIL_MEM_CreatePool(&poolHandle,50*1024*1024);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    /*TEST:01 Allocate & free properly*/
    ret_stat = IRIS_IMPL_UTIL_MEM_AllocateStaticP(poolHandle,10*1024*1024,(void*)&ptr1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_AllocateStaticP(poolHandle,10*1024*1024,(void*)&ptr2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_AllocateStaticP(poolHandle,5*1024*1024,(void*)&ptr3);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_FreeStaticP(poolHandle,(void*)ptr1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_FreeStaticP(poolHandle,(void*)ptr2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_FreeStaticP(poolHandle,(void*)ptr3);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_DestroyPool(poolHandle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

/*TEST:02 Allocate more than free space*/
static void IRIS_IMPL_TEST_S04_T02_MemUtilAllocMoreThanFreeSpace(void)
{
    IRIS_IMPL_STATUS ret_stat;
    IRIS_IMPL_MEM_POOLHANDLE poolHandle;
    char *ptr2,*ptr4;

    TEST_LOG_START();

    ret_stat = IRIS_IMPL_UTIL_MEM_CreatePool(&poolHandle,50*1024*1024);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_AllocateStaticP(poolHandle,25*1024*1024,(void*)&ptr4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_AllocateStaticP(poolHandle,26*1024*1024,(void*)&ptr2);
    CU_ASSERT_NOT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_AllocateStaticP(poolHandle,25*1024*1024,(void*)&ptr2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_FreeStaticP(poolHandle,(void*)ptr4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_FreeStaticP(poolHandle,(void*)ptr2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    ret_stat = IRIS_IMPL_UTIL_MEM_DestroyPool(poolHandle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}
/* EOF */
