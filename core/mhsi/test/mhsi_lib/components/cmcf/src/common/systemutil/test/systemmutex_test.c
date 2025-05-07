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


#ifndef ENABLE_CD_SUPPORT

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


#else /* ENABLE_CD_SUPPORT: Posix Compliant API Testing */

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
#include <stdio.h>
#include <errno.h>
#include <assert.h>
#include <string.h>
#include <sys/time.h>
#include <pthread.h>

#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "diag_log.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

#include <CUnit.h>
#ifdef CUNIT_USE_BASIC
#include "Basic.h"
#else   /* CUNIT_USE_BASIC */
#include "Automated.h"
#endif  /* CUNIT_USE_BASIC */


/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/
#define PMUTEX_TRACE_SEGMENT_NAME "TEST_POSIX_MUTEX"

#define PMUTEX_SYSTEM_STATUS_SUCCESS    0x0U
#define PMUTEX_SYSTEM_STATUS_FAILURE    (-1)

SYSTEMUTIL_THR_Mutex_t g_normal_mutex ;    /* PTHREAD_MUTEX_NORMAL or PTHREAD_MUTEX_DEFAULT */
SYSTEMUTIL_THR_Mutex_t g_recursive_mutex ; /* PTHREAD_MUTEX_RECURSIVE */
SYSTEMUTIL_THR_Mutex_t g_errorcheck_mutex ; /* PTHREAD_MUTEX_ERRORCHECK */

/* Initialized with DIAG_LOG_RegisterTraceSegment() */
static  DIAG_LOG_uiSegmentId_t       pmutex_segment_id;

static  MEMMAN_API_MemoryPoolHandle *pmutex_mempool_handle;
static  SYSTEMUTIL_CTX_Context       pmutex_context_handle;

/******************************************************************************/
/***********************Local Function Declarations ***************************/
/******************************************************************************/



/******************************************************************************/
/************************* Function Definitions *******************************/
/******************************************************************************/
void* pmutexTest_Malloc(uint32_t size)
{
    uint32_t i = 0U;
    if (size > 4096U)
    {
        size /= i;  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_AllocStaticP(pmutex_mempool_handle, size);
}


SYSTEM_STATUS pmutexTest_Free(void *ptr)
{
    int i = 0;
    if (ptr == NULL)
    {
        ptr =(void *)(i/ i);  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_FreeStaticP(pmutex_mempool_handle, ptr);
}


int pmutexTest_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("pmutexTest_PrintMsg");
    DIAG_LOG_INFO(pmutex_segment_id, ("%s", msg));
    return 0;
}


int pmutexTest_PrintErr(char *msg)
{
    DIAG_DECLARE_FUNCTION("pmutexTest_PrintErr");
    DIAG_LOG_ERROR(pmutex_segment_id, ("%s", msg));
    return 0;
}

int initPosixMutexSuite(void)
{
    SYSTEM_STATUS status;
    uint32_t traceSettings;
    
    DIAG_DECLARE_FUNCTION("initPosixMutexSuite");

    /* Init DIAG and create client segment */
    DIAG_LOG_Init();
    DIAG_LOG_RegisterTraceSegment(PMUTEX_TRACE_SEGMENT_NAME, strlen(PMUTEX_TRACE_SEGMENT_NAME), NULL, &pmutex_segment_id);
    DIAG_LOG_FormatTraceSegment(pmutex_segment_id, "", "", " %f@%l");
    
    traceSettings =  (uint32_t) DIAG_CMN_TRACE_FN_ENTRY | 
                     (uint32_t) DIAG_CMN_TRACE_FN_EXIT  | 
                     (uint32_t) DIAG_CMN_TRACE_RETURN   |
                     (uint32_t) DIAG_CMN_TRACE_PARAMS   | 
                     (uint32_t) DIAG_CMN_TRACE_INFO     | 
                     (uint32_t) DIAG_CMN_TRACE_WARN     | 
                     (uint32_t) DIAG_CMN_TRACE_ERROR    | 
                     (uint32_t) DIAG_CMN_TRACE_FATAL;

    status = DIAG_LOG_SetTraceSettings(pmutex_segment_id, traceSettings);
    if(PMUTEX_SYSTEM_STATUS_SUCCESS == status)
    {
        DIAG_LOG_INFO(pmutex_segment_id, ("Log diagnostics initialized successfully... [Trace Segment ID: %d]", pmutex_segment_id));
    }
    else
    {
        DIAG_LOG_ERROR(pmutex_segment_id, ("Failed to initialize Log diagnostics...[status:%d]", status));
    }


    /* Init MEMMAN and create client pool */
    MEMMAN_API_Init();
    status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&pmutex_mempool_handle, "SysPMutex", NULL, 4096U);
    if(MEMMAN_API_STATUS_OK == status)
    {
        DIAG_LOG_INFO(pmutex_segment_id, ("Memory Pool Created successfully... [Memory pool handle: %d]", pmutex_mempool_handle));
    }
    else
    {
        DIAG_LOG_ERROR(pmutex_segment_id, ("Failed to create PMutex Memory Pool... [status:%d]", status));
    }


    /* Create SYSTEMUTIL context */
    status = SYSTEMUTIL_CTX_ContextCreate(&pmutex_context_handle, pmutexTest_Malloc, pmutexTest_Free, pmutexTest_PrintMsg, pmutexTest_PrintErr);
    if(SYSTEMUTIL_STATUS_OK == status)
    {
        DIAG_LOG_INFO(pmutex_segment_id, ("Created System Context successfully... [Context handle: %d]", pmutex_context_handle));
    }
    else
    {
        DIAG_LOG_ERROR(pmutex_segment_id, ("Failed to create PMutex's System Context...[status:%d]", status));
    }    

    return PMUTEX_SYSTEM_STATUS_SUCCESS;
}


int termPosixMutexSuite(void)
{
     /* Stop Log diagnostics settings */
     DIAG_LOG_Term();

     /* Stop Memory pool settings */     
     MEMMAN_API_Term();

     return PMUTEX_SYSTEM_STATUS_SUCCESS;
}


void TestArgOfPosixMutexInit(void)
{
    SYSTEMUTIL_THR_Mutex_t l_mutex1, l_mutex2;
    SYSTEMUTIL_THR_MutexAttr_t mattr;   /* Mutex Attribute */
    
    DIAG_DECLARE_FUNCTION("TestArgOfPosixMutexInit");

    /* Test with 'pmutex' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_MutexInit(NULL, NULL, NULL));    

    /* Test with 'pmutex_attr' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexInit(&l_mutex1, NULL, NULL));    

    /* Test with mutex attribute param, initialized */
    assert(0 == pthread_mutexattr_init(&mattr));
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexInit(&l_mutex2, &mattr, NULL));    
    assert(0 == pthread_mutexattr_destroy(&mattr));
    
    /* Third argument of SYSTEMUTIL_THR_MutexInit() i.e. CTX is not required for Posix Comp API. Hence, ignored */
#if 0
{
    int mutextype = 9999;

    if(0 == pthread_mutexattr_gettype(&mattr, &mutextype))
        {
            printf("\r\n\r\nSuccessfully got Mutex Type: %d\r\n", mutextype);
        }
    else
        {
            printf("\r\n\r\nFailed to Get Mutex type...\r\n");
        }

    mutextype = PTHREAD_MUTEX_RECURSIVE_NP;
    if(0 == pthread_mutexattr_settype(&mattr, mutextype))
        {
            printf("\r\nSuccessfully set mutex type\r\n");
        }
    else
        {
            printf("\r\n\r\nFailed to set mutex type....%d : %s\r\n", errno, strerror(errno));
        }

        if(0 == pthread_mutexattr_gettype(&mattr, &mutextype))
        {
            printf("\r\n\r\nSuccessfully got Mutex Type: %d\r\n", mutextype);
        }
    else
        {
            printf("\r\n\r\nFailed to Get Mutex type...\r\n");
        }


    mutextype = PTHREAD_MUTEX_ERRORCHECK;
    if(0 == pthread_mutexattr_settype(&mattr, mutextype))
        {
            printf("\r\nSuccessfully set mutex type\r\n");
        }
    else
        {
            printf("\r\n\r\nFailed to set mutex type....%d : %s\r\n", errno, strerror(errno));
        }

        if(0 == pthread_mutexattr_gettype(&mattr, &mutextype))
        {
            printf("\r\n\r\nSuccessfully got Mutex Type: %d\r\n", mutextype);
        }
    else
        {
            printf("\r\n\r\nFailed to Get Mutex type...\r\n");
        }
}
#endif    
    /* Clean up operations */
    SYSTEMUTIL_THR_MutexDestroy(&l_mutex1);
    SYSTEMUTIL_THR_MutexDestroy(&l_mutex2);
}


void TestArgOfPosixMutexDestroy(void)
{
     DIAG_DECLARE_FUNCTION("TestArgOfPosixMutexDestroy");

    /* Test with 'pmutex' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_MutexDestroy(NULL));    
}


void TestArgOfPosixMutexLock(void)
{
    DIAG_DECLARE_FUNCTION("TestArgOfPosixMutexLock");

    /* Test with 'pmutex' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_MutexLock(NULL));    
}


void TestArgOfPosixMutexUnLock(void)
{
    DIAG_DECLARE_FUNCTION("TestArgOfPosixMutexUnLock");

    /* Test with 'pmutex' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_MutexUnlock(NULL));    
}

void TestArgOfPosixMutexTryLock(void)
{
    DIAG_DECLARE_FUNCTION("TestArgOfPosixMutexTryLock");

    /* Test with 'pmutex' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_MutexTrylock(NULL));    
}

/********************************************* FAST MUTEX Operations *******************************************/
void NormalMutexCriticalSection(void)
{
    static int sleep_flag = 0 ; /* Only the first thread entering the Critic Section can go to sleep */
    DIAG_DECLARE_FUNCTION("NormalMutexCriticalSection");    

    DIAG_LOG_INFO(pmutex_segment_id,("==>NormalMutexCriticalSection(): Locking Mutex...[TID:%lu]", OSPosixThreadSelf()));
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexLock(&g_normal_mutex));    

    if(0 == sleep_flag)
    {   
        sleep_flag = 1;
        DIAG_LOG_INFO(pmutex_segment_id,
        ("-->NormalMutexCriticalSection(): Holding the Critical Section for 5 sec...[TID:%lu]\n", OSPosixThreadSelf()));
            
        sleep(5);
    }
    else
    {   
        sleep_flag = 0;
        DIAG_LOG_INFO(pmutex_segment_id,
        ("-->NormalMutexCriticalSection(): Entered Critical Section after Thread1's Un-lock...[TID:%lu]", OSPosixThreadSelf()));

    }
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexUnlock(&g_normal_mutex));        
    DIAG_LOG_INFO(pmutex_segment_id,("==>NormalMutexCriticalSection(): Un-Locked Mutex...[TID:%lu]", OSPosixThreadSelf()));
}

void * NormalMutexThrd1Hndlr(void * targ)
{
    DIAG_DECLARE_FUNCTION("NormalMutexThrd1Hndlr");
    
    DIAG_LOG_INFO(pmutex_segment_id,(" Inside NormalMutexThrd1Hndlr() handler: ThreadID:%lu", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Entering the Critical Section...", OSPosixThreadSelf()));

    /* Critical Section Function */
    NormalMutexCriticalSection();
    
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returned from the Critical Section...", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returning from NormalMutexThrd1Hndlr() handler", OSPosixThreadSelf()));  

    pthread_exit((void *)NULL);
}


void * NormalMutexThrd2Hndlr(void * targ)
{
    DIAG_DECLARE_FUNCTION("NormalMutexThrd2Hndlr");
    
    DIAG_LOG_INFO(pmutex_segment_id,(" Inside NormalMutexThrd2Hndlr() handler: ThreadID:%lu", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Entering the Critical Section...", OSPosixThreadSelf()));

    /* Critical Section Function */
    NormalMutexCriticalSection();
    
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returned from the Critical Section...", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returning from NormalMutexThrd2Hndlr() handler", OSPosixThreadSelf()));  

    pthread_exit((void *)NULL);
}


void TestNormalMutexFunc(void)
{      
    pthread_t   tid[2];
    
    DIAG_DECLARE_FUNCTION("TestNormalMutexFunc");

    DIAG_LOG_INFO(pmutex_segment_id,("\r\n--Functional Test: Test Normal Mutex functionality--\r\n"));
    
    /* Initialize the mutex object */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexInit(&g_normal_mutex, NULL, NULL));  

    /* Create Thread handlers */
    assert(0 == pthread_create(&tid[0], NULL, (void *)NormalMutexThrd1Hndlr, NULL));
    assert(0 == pthread_create(&tid[1], NULL, (void *)NormalMutexThrd2Hndlr, NULL));    

    /* Block the calling thread till child threads terminate */
    assert(0 == OSPosixThreadJoin(tid[0], NULL));
    assert(0 == OSPosixThreadJoin(tid[1], NULL));

    /* Destroy the mutex object */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexDestroy(&g_normal_mutex));
}

/********************************************* Recursive MUTEX Operations *******************************************/
void RecursiveMutexOperationDemo(void)
{
    static int rec_count = 0;   
    DIAG_DECLARE_FUNCTION("RecursiveMutexOperationDemo");    

    if(rec_count < 5)
    {   
        CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexLock(&g_recursive_mutex));           
        DIAG_LOG_INFO(pmutex_segment_id,("==>RecursiveMutexOperationDemo(): Locked on Mutex %d...[TID:%lu]", 
            rec_count, OSPosixThreadSelf()));

        rec_count ++;
        
        RecursiveMutexOperationDemo();
    }
    else if(rec_count == 5)    
    {   
        rec_count--;
        return;
    }
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexUnlock(&g_recursive_mutex));  
        
    DIAG_LOG_INFO(pmutex_segment_id,("==>RecursiveMutexOperationDemo(): Un-Locked Mutex %d...[TID:%lu]", 
            rec_count--, OSPosixThreadSelf()));
}

void * RecursiveMutexThrdHndlr(void * targ)
{
    DIAG_DECLARE_FUNCTION("RecursiveMutexThrdHndlr");
    
    DIAG_LOG_INFO(pmutex_segment_id,(" Inside RecursiveMutexThrdHndlr() handler: ThreadID:%lu", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Entering the Critical Section...", OSPosixThreadSelf()));

    /* Critical Section Function */
    RecursiveMutexOperationDemo();
    
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returned from the Critical Section...", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returning from RecursiveMutexThrdHndlr()", OSPosixThreadSelf()));  

    pthread_exit((void *)NULL);
}


void TestRecursiveMutexFunc(void)
{
    pthread_t   tid[1];
    SYSTEMUTIL_THR_MutexAttr_t mattr;   /* Mutex Attribute */
    int mutextype;
    
    DIAG_DECLARE_FUNCTION("TestRecursiveMutexFunc");

    DIAG_LOG_INFO(pmutex_segment_id,("\r\n--Functional Test:[Recursive Mutex]- Multiple Locking test--\r\n"));
        
    /* Initialize mutex attribute */
    assert(0 == pthread_mutexattr_init(&mattr));

    /* Initialize the mutex type to - Recursive */
    mutextype = PTHREAD_MUTEX_RECURSIVE;
    assert(0 == pthread_mutexattr_settype(&mattr, mutextype));

    /* Initialize the mutex object */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexInit(&g_recursive_mutex, &mattr, NULL));    

    /* Create Thread handlers */
    assert(0 == pthread_create(&tid[0], NULL, (void *)RecursiveMutexThrdHndlr, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == OSPosixThreadJoin(tid[0], NULL));

    /* Clean up operation */
    assert(0 == pthread_mutexattr_destroy(&mattr));
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexDestroy(&g_recursive_mutex));
}


/********************************************* Errorcheck MUTEX Operations *******************************************/
void ErrorCheckMutexMultipleLocking(void)
{   
    SYSTEM_STATUS retStatus = SYSTEMUTIL_STATUS_FAILED;
    
    DIAG_DECLARE_FUNCTION("ErrorCheckMutexMultipleLocking");    

    DIAG_LOG_INFO(pmutex_segment_id,("\r\n--Functional Test:[ErrorCheck Mutex]- Multiple Locking test--\r\n"));
    
    DIAG_LOG_INFO(pmutex_segment_id,("ErrorCheckMutexMultipleLocking(): Locking Mutex 1...[TID:%lu]", OSPosixThreadSelf()));
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexLock(&g_errorcheck_mutex));    

    DIAG_LOG_INFO(pmutex_segment_id,("ErrorCheckMutexMultipleLocking(): Locking Mutex 2...[TID:%lu]", OSPosixThreadSelf()));
    retStatus = SYSTEMUTIL_THR_MutexLock(&g_errorcheck_mutex);

    if(SYSTEMUTIL_STATUS_FAILED == retStatus)
    {   
        /*Reference: PTHREAD Library interface returns errno EOPNOTSUPP : 45 */
        DIAG_LOG_INFO(pmutex_segment_id,
            ("ErrorCheckMutexMultipleLocking(): SUCCESSFUL: Thread attempting to relock this mutex without first unlocking resulted error"));
    }
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_FAILED, retStatus);    
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexUnlock(&g_errorcheck_mutex));        
    DIAG_LOG_INFO(pmutex_segment_id,("ErrorCheckMutexMultipleLocking(): Un-Locked Mutex 1...[TID:%lu]", OSPosixThreadSelf()));
}

void ErrorCheckMutexDoubleUnlock(void)
{
    SYSTEM_STATUS retStatus = SYSTEMUTIL_STATUS_FAILED;
    
    DIAG_DECLARE_FUNCTION("ErrorCheckMutexDoubleUnlock");    

    DIAG_LOG_INFO(pmutex_segment_id,("\r\n--Functional Test:[ErrorCheck Mutex]- Unlock an unlocked mutex--\r\n"));
    
    DIAG_LOG_INFO(pmutex_segment_id,("ErrorCheckMutexDoubleUnlock(): Locking Mutex 1...[TID:%lu]", OSPosixThreadSelf()));
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexLock(&g_errorcheck_mutex));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexUnlock(&g_errorcheck_mutex));        
    DIAG_LOG_INFO(pmutex_segment_id,("ErrorCheckMutexDoubleUnlock(): Un-Locked Mutex 1...[TID:%lu]", OSPosixThreadSelf()));

    DIAG_LOG_INFO(pmutex_segment_id,("ErrorCheckMutexDoubleUnlock(): UnLocking an Unlocked mutex...[TID:%lu]", OSPosixThreadSelf()));
    retStatus = SYSTEMUTIL_THR_MutexUnlock(&g_errorcheck_mutex);
    if(SYSTEMUTIL_STATUS_FAILED == retStatus)
    {   
        /*Reference: PTHREAD Library interface returns errno EPERM : 1 */
        DIAG_LOG_INFO(pmutex_segment_id,
            ("ErrorCheckMutexDoubleUnlock(): SUCCESSFUL: Thread attempting to unlock an unlocked mutex returned with an error"));
    }
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_FAILED, retStatus);    
    
}

void * ErrorCheckMutexThrdHndlr(void * targ)
{
    static int testtype = 1;
    DIAG_DECLARE_FUNCTION("ErrorCheckMutexThrdHndlr");
    
    DIAG_LOG_INFO(pmutex_segment_id,(" Inside ErrorCheckMutexThrdHndlr() handler: ThreadID:%lu", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Entering the Critical Section...", OSPosixThreadSelf()));

    /* Critical Section Function */
    if(1 == testtype)
    {
        ErrorCheckMutexMultipleLocking();

        testtype = 2; /* For next CUnit testing */
    }
    else if(2 == testtype)
    {
        ErrorCheckMutexDoubleUnlock();

        testtype = 1; /* For next CUnit testing */
    }
    
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returned from the Critical Section...", OSPosixThreadSelf()));
    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returning from RecursiveMutexThrdHndlr()", OSPosixThreadSelf()));  

    pthread_exit((void *)NULL);
}


void TestErrorCheckMutexFunc(void)
{
    pthread_t   tid[1];
    SYSTEMUTIL_THR_MutexAttr_t mattr;   /* Mutex Attribute */
    int mutextype;
   
    DIAG_DECLARE_FUNCTION("TestErrorCheckMutexFunc");
    
    /* Initialize mutex attribute */
    assert(0 == pthread_mutexattr_init(&mattr));

    /* Initialize the mutex type to - Errorcheck */
    mutextype = PTHREAD_MUTEX_ERRORCHECK;
    assert(0 == pthread_mutexattr_settype(&mattr, mutextype));

    /* Initialize the mutex object */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexInit(&g_errorcheck_mutex, &mattr, NULL));    

    /* Create Thread handlers */
    assert(0 == pthread_create(&tid[0], NULL, (void *)ErrorCheckMutexThrdHndlr, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == OSPosixThreadJoin(tid[0], NULL));

    /* Clean up operation */
    assert(0 == pthread_mutexattr_destroy(&mattr));
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexDestroy(&g_errorcheck_mutex));
}


/********************************************* TryLock Interface Functionality *******************************************/
void TryLockMultipleLocking(void)
{
    SYSTEM_STATUS retStatus = SYSTEMUTIL_STATUS_FAILED;
    
    DIAG_DECLARE_FUNCTION("TryLockMultipleLocking");    

    DIAG_LOG_INFO(pmutex_segment_id,("TryLockMultipleLocking(): Locking Mutex 1...[TID:%lu]", OSPosixThreadSelf()));
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexLock(&g_normal_mutex));    

    DIAG_LOG_INFO(pmutex_segment_id,("TryLockMultipleLocking(): Locking Mutex 2...[TID:%lu]", OSPosixThreadSelf()));

    retStatus = SYSTEMUTIL_THR_MutexTrylock(&g_normal_mutex);
    if(SYSTEMUTIL_STATUS_FAILED == retStatus)
    {   
        /*Reference: PTHREAD Library interface returns errno EBUSY : 16 */
        DIAG_LOG_INFO(pmutex_segment_id,
            ("TryLockMultipleLocking(): SUCCESSFUL: Mutex object referenced by pmutex is currently locked (by any thread, including the current thread)"));
    }
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_FAILED, retStatus);    
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexUnlock(&g_normal_mutex));        
    DIAG_LOG_INFO(pmutex_segment_id,("TryLockMultipleLocking(): Un-Locked Mutex 1...[TID:%lu]", OSPosixThreadSelf()));
}


void * TryLockThrdHndlr(void * targ)
{
    DIAG_DECLARE_FUNCTION("TryLockThrdHndlr");
    
    DIAG_LOG_INFO(pmutex_segment_id,(" Inside TryLockThrdHndlr() handler: ThreadID:%lu", OSPosixThreadSelf()));

    TryLockMultipleLocking();

    DIAG_LOG_INFO(pmutex_segment_id,(" [ThreadID:%lu] Returning from TryLockThrdHndlr()", OSPosixThreadSelf()));  

    pthread_exit((void *)NULL);
}


void TestTryLockIntfFunc(void)
{
    pthread_t   tid[1];
    
    DIAG_DECLARE_FUNCTION("TestTryLockIntfFunc");

    DIAG_LOG_INFO(pmutex_segment_id,("\r\n--Functional Test: Test TryLock Mutex interface functionality--\r\n"));
    
    /* Initialize the mutex object */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexInit(&g_normal_mutex, NULL, NULL));  

    /* Create Thread handlers */
    assert(0 == pthread_create(&tid[0], NULL, (void *)TryLockThrdHndlr, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == OSPosixThreadJoin(tid[0], NULL));

    /* Destroy the mutex object */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_MutexDestroy(&g_normal_mutex));
}

int32_t Add_Systemutil_PosixMutex_TestCases(CU_pSuite pSuite)
{
    int test_status = PMUTEX_SYSTEM_STATUS_FAILURE;

    do 
    {    
        /* API argument validation test */
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_MutexInit()", TestArgOfPosixMutexInit))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_MutexDestroy()", TestArgOfPosixMutexDestroy))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_MutexLock()", TestArgOfPosixMutexLock))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_MutexUnlock()", TestArgOfPosixMutexUnLock))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_MutexTrylock()", TestArgOfPosixMutexTryLock))
        {
            break;
        }

        /* Functional Testing of Posix Pthread Mutex APIs */
        if (NULL == CU_add_test(pSuite, "Functional Test: Test Normal Mutex functionality", TestNormalMutexFunc))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Functional Test:[Recursive Mutex]- Multiple Locking test", TestRecursiveMutexFunc))
        {
            break;
        }    
        if (NULL == CU_add_test(pSuite, "Functional Test:[ErrorCheck Mutex]- Multiple Locking test", TestErrorCheckMutexFunc))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Functional Test:[ErrorCheck Mutex]- Unlock an unlocked mutex", TestErrorCheckMutexFunc))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Functional Test:Test TryLock interface functionality", TestTryLockIntfFunc))
        {
            break;
        }
        
        test_status = PMUTEX_SYSTEM_STATUS_SUCCESS;
        
    }while(0);


    if(PMUTEX_SYSTEM_STATUS_FAILURE == test_status)
    {
        CU_cleanup_registry();
    }

    return (int32_t) CU_get_error(); 
}

/* Systemutil Mutex Test: Main Function */
int system_mutex_test_main(void)
{
    int cu_error_status = -1;
    CU_pSuite pSuite = NULL;

    DIAG_DECLARE_FUNCTION("system_mutex_test_main");  
    
    do
    {
        /* initialize the CUnit test registry */
        if (CUE_SUCCESS != CU_initialize_registry())
        {                    
            cu_error_status = CU_get_error();          

            DIAG_LOG_ERROR(pmutex_segment_id, ("Failed at CU_initialize_registry() [error: %d]", cu_error_status));    
            break;
        }

        /* add a suite to the registry */
        pSuite = CU_add_suite("SYSTEMUTIL POSIX Compliant Mutex Test Suite", initPosixMutexSuite, termPosixMutexSuite);
        if (NULL == pSuite)
        {        
            CU_cleanup_registry();
            cu_error_status = CU_get_error();

            DIAG_LOG_ERROR(pmutex_segment_id, ("Failed at CU_add_suite() [error: %d]", cu_error_status));                
            break;
        }
      
        /* add dlist tests to the suite */
        if (CUE_SUCCESS != Add_Systemutil_PosixMutex_TestCases(pSuite))
        {
            cu_error_status = CU_get_error();

            DIAG_LOG_ERROR(pmutex_segment_id, ("Failed at Add_Systemutil_PosixMutex_TestCases() [error: %d]", cu_error_status));    
            break;
        }

        DIAG_LOG_INFO(pmutex_segment_id, ("Successfully initialized CUnit settings..."));        
        
#ifdef CUNIT_USE_BASIC
        CU_basic_run_tests();
#else   /* CUNIT_USE_BASIC */

        CU_automated_run_tests();
        CU_list_tests_to_file();
        CU_cleanup_registry();

#endif  /* CUNIT_USE_BASIC */

        cu_error_status = CU_get_error();

    } while(0);

    return cu_error_status ;
}

#endif
