/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

FILE:          systemmutex_test.c

DESCRIPTION:   Main entry point for the CUnit tests for the SYSTEMMUTEX library
*/



/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "stdint.h"
#include "stdbool.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "coredbg.h"
#include "Automated.h"

/* Intermodule includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemutil_thread.h"

static uint8_t f_mutex_test_log_id;

void SYSTEMMUTEX_ValidateFreePool(void);
CU_ErrorCode add_system_mutex_tests(CU_pSuite pSuite_system_mutex);
int CMCF_MutexTest_Init_Suite( void );
int CMCF_MutexTest_Clean_Suite( void );
int32_t systemmutex_test_main(void);


#define LOG_RESULT(X, Y, Z) \
    if((X) != SYSTEMUTIL_STATUS_OK) \
    DIAG_LOG_ERROR(f_mutex_test_log_id, ("Operation[%d]Failed", (Z))); \
    else \
    DIAG_LOG_ERROR(f_mutex_test_log_id, ("Operation[%d]Passed os_event[0x%X]", (Z), (Y)))


/*===========================================================================*/
/**
 * \brief Validates the functions MUTEX_PUSH_FreeList()& MUTEX_POP_FreeList()
 *  TEST CMCF_N0001,CMCF_N0002,CMCF_N0009
 */
/*===========================================================================*/
void SYSTEMMUTEX_ValidateFreePool(void)
{
    uint8_t Step_Count = 0;
    uint8_t repeat_count = 0;
    SYSTEM_STATUS ret_value = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_THR_Mutex_t TestMutex1 = {0, 0, 0};
    SYSTEMUTIL_THR_Mutex_t TestMutex2 = {0, 0, 0};
    SYSTEMUTIL_THR_Mutex_t TestMutex3 = {0, 0, 0};
    SYSTEMUTIL_THR_Mutex_t TestMutex4 = {0, 0, 0};
    SYSTEMUTIL_THR_Mutex_t TestMutex5 = {0, 0, 0};
    SYSTEMUTIL_THR_Mutex_t TestMutex6 = {0, 0, 0};
    SYSTEMUTIL_THR_Mutex_t TestMutex7 = {0, 0, 0};
    DIAG_DECLARE_FUNCTION("SYSTEMMUTEX_ValidateFreePool");

    Step_Count = 0;

    /* Creat approx 4 Mutex */
    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex1, NULL, NULL); /* Get From OS */
    LOG_RESULT(ret_value, TestMutex1.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex2, NULL, NULL); /* Get From OS */
    LOG_RESULT(ret_value, TestMutex2.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex3, NULL, NULL); /* Get From OS */
    LOG_RESULT(ret_value, TestMutex3.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex4, NULL, NULL); /* Get From OS */
    LOG_RESULT(ret_value, TestMutex4.os_event, ++Step_Count);

    MUTEX_FreeList_Statitics();

    /* Destroy All Mutex Created */
    ret_value = SYSTEMUTIL_THR_MutexDestroy(&TestMutex1); /* Push 2 FreeList */
    LOG_RESULT(ret_value, TestMutex1.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexDestroy(&TestMutex2); /* Push 2 FreeList */
    LOG_RESULT(ret_value, TestMutex2.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexDestroy(&TestMutex3); /* Push 2 FreeList */
    LOG_RESULT(ret_value, TestMutex3.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexDestroy(&TestMutex4); /* Push 2 FreeList */
    LOG_RESULT(ret_value, TestMutex4.os_event, ++Step_Count);

    MUTEX_FreeList_Statitics();

    /* Do memset */
    memset(&TestMutex1, 0, sizeof(SYSTEMUTIL_THR_Mutex_t));
    memset(&TestMutex2, 0, sizeof(SYSTEMUTIL_THR_Mutex_t));
    memset(&TestMutex3, 0, sizeof(SYSTEMUTIL_THR_Mutex_t));
    memset(&TestMutex4, 0, sizeof(SYSTEMUTIL_THR_Mutex_t));

    /* Creat approx 5 Mutex */
    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex1, NULL, NULL); /* Pop 4m FreeList */
    LOG_RESULT(ret_value, TestMutex1.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex2, NULL, NULL); /* Pop 4m FreeList */
    LOG_RESULT(ret_value, TestMutex2.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex3, NULL, NULL); /* Pop 4m FreeList */
    LOG_RESULT(ret_value, TestMutex3.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex4, NULL, NULL); /* Pop 4m FreeList */
    LOG_RESULT(ret_value, TestMutex4.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex5, NULL, NULL); /* Get From OS */
    LOG_RESULT(ret_value, TestMutex5.os_event, ++Step_Count);


    /* Check Locking Works Fine */
    ret_value = SYSTEMUTIL_THR_MutexLock(&TestMutex1); /* Lock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex1.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexLock(&TestMutex2); /* Lock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex2.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexLock(&TestMutex3); /* Lock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex3.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexLock(&TestMutex4); /* Lock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex4.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexLock(&TestMutex5); /* Lock 4 OS Mutex */
    LOG_RESULT(ret_value, TestMutex5.os_event, ++Step_Count);

    /* Check UnLocking Works Fine */
    ret_value = SYSTEMUTIL_THR_MutexUnlock(&TestMutex1); /* UnLock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex1.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexUnlock(&TestMutex2); /* UnLock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex2.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexUnlock(&TestMutex3); /* UnLock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex3.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexUnlock(&TestMutex4); /* UnLock 4 FreeList Mutex */
    LOG_RESULT(ret_value, TestMutex4.os_event, ++Step_Count);

    ret_value = SYSTEMUTIL_THR_MutexUnlock(&TestMutex5); /* UnLock 4 OS Mutex */
    LOG_RESULT(ret_value, TestMutex5.os_event, ++Step_Count);

    /* Create 6th Mutex (Init & Destory Rapidly) */
    for(repeat_count = 0; repeat_count < 10; ++repeat_count)
    {
        ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex6, NULL, NULL);
        if(ret_value == SYSTEMUTIL_STATUS_OK)
        {
            ret_value = SYSTEMUTIL_THR_MutexDestroy(&TestMutex6);
        }
    }

    /* Just consume 6th mutex to proceed further */
    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex6, NULL, NULL);

    /* Create 7th Mutex */
    /* Fails since FreeList Size == No of Mutex Created */
    ret_value = SYSTEMUTIL_THR_MutexInit(&TestMutex7, NULL, NULL);
    ret_value = (ret_value != SYSTEMUTIL_STATUS_OK)? SYSTEMUTIL_STATUS_OK: SYSTEMUTIL_STATUS_FAILED;
    LOG_RESULT(ret_value, TestMutex7.os_event, ++Step_Count);

    MUTEX_FreeList_Statitics();

}

/* ========================================================================= */
/*                           TEST CASE REGISTRATION                          */

/**
 * @Brief  Add the tests to the System Mutex Test Suite
 * @if REQPRO
 *     \xmlonly
 *  <TestDescription name="SYSTEMMUTEX_ValidateFreePool"
 *                       function="SYSTEMMUTEX_ValidateFreePool"/>
 *     \endxmlonly
 * @endif
 */
/*===========================================================================*/
CU_ErrorCode add_system_mutex_tests(CU_pSuite pSuite_system_mutex)
{
    CU_ErrorCode status = CUE_SUCCESS;
    CU_pTest cupTest = NULL;
    DIAG_DECLARE_FUNCTION("add_system_mutex_tests");

    cupTest = CU_add_test(pSuite_system_mutex
                            , "SYSTEMMUTEX_ValidateFreePool"
                            , SYSTEMMUTEX_ValidateFreePool);
    if(cupTest == NULL)
    {
        DIAG_LOG_ERROR(f_mutex_test_log_id,
            ("add_system_mutex_tests::CU_add_test::SYSTEMMUTEX_ValidateFreePool Failed"));
        status = CUE_NOMEMORY;
    }

    return (status);
}

int CMCF_MutexTest_Init_Suite( void )
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;
    DIAG_LOG_uiSegmentId_t      mutex_logging_id = 230; /* some random value */

    status = DIAG_LOG_RegisterTraceSegment(
                                    (const char*)"CMCF_MutexTest",
                                    0U,
                                    NULL,
                                    &mutex_logging_id );
    if( status == DIAG_LOG_STATUS_SUCCESS )
    {
        f_mutex_test_log_id = (uint8_t)mutex_logging_id;
    }
    else
    {
        /* printf("CMCF_MutexTest_Init_Suite Failed status[0x%X]\n", status); */;
    }

    return (0);
}

int CMCF_MutexTest_Clean_Suite( void )
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;

    status = DIAG_LOG_UnregisterTraceSegment(f_mutex_test_log_id);
    if( status != DIAG_LOG_STATUS_SUCCESS )
    {
        /* printf("CMCF_MutexTest_Clean_Suite Failed status[0x%X]\n", status); */;
    }

    return (0);
}

/******************************************************************************
 Function:      systemmutex_test_main
 Description:   Kicks off the CUnit tests.
                Calls the appropriate tests to run.
                Either one or multiple tests may be run.
 ******************************************************************************/


int32_t systemmutex_test_main()
{
    CU_pSuite pSuite_systemmutex_tests = NULL;
    int32_t ret = 0;

    /* initialize the CUnit test registry */
    if (CU_initialize_registry() == CUE_SUCCESS)
    {

        pSuite_systemmutex_tests = CU_add_suite(
                                    "Tests for the SYSTEMMUTEX library",
                                    CMCF_MutexTest_Init_Suite,
                                    CMCF_MutexTest_Clean_Suite);

        if (pSuite_systemmutex_tests != NULL)
        {
            /* Add tests to the test suites */
            if((add_system_mutex_tests(
                        pSuite_systemmutex_tests) == CUE_SUCCESS))
            {
#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
#else /* CUNIT_USE_BASIC */
                /* Run all tests using the automated interface */
                CU_automated_run_tests();
                (void)CU_list_tests_to_file();
#endif
                CU_cleanup_registry();
            }
            else
            {
                CU_cleanup_registry();
            }
        }
        else
        {
           CU_cleanup_registry();
        }
    }

    ret = (int32_t)CU_get_number_of_failures();

    return ret;
}


