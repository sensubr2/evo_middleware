/**
 * 
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 *************************************************************************
 *
 *  Project Name         : CMCF
 *  Task/Module Name     : Systemutil Conditional Variables 
 *  File Name            : system_cnvariable_test.c
 *  Author               : T. Keerthi Kumar
 *  Originated           : 
 *
 *  Description          : 
 *
 *************************************************************************/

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
#define CNVAR_TRACE_SEGMENT_NAME "TEST_CONDITIONAL_VARIABLE"

#define CNVAR_SYSTEM_STATUS_SUCCESS    0x0U
#define CNVAR_SYSTEM_STATUS_FAILURE    (-1)

/******************************************************************************/
/*** T Y P E   D E F I N I T I O N S ******************************************/
/******************************************************************************/


/******************************************************************************/
/*** G L O B A L  V A R I A B L E S *******************************************/
/******************************************************************************/
int shared_resource = 10;

SYSTEMUTIL_THR_Cond_t stcond;    
SYSTEMUTIL_THR_Mutex_t stmutex;

/* Initialized with DIAG_LOG_RegisterTraceSegment() */
static  DIAG_LOG_uiSegmentId_t       cnvar_segment_id;

static  MEMMAN_API_MemoryPoolHandle *cnvar_mempool_handle;
static  SYSTEMUTIL_CTX_Context       cnvar_context_handle;

/******************************************************************************/
/***********************Local Function Declarations ***************************/
/******************************************************************************/
void * CondWaitThrdHndlr(void *);
void * TimedCondWaitThrdHndlr(void *);
void * TimedCondWaitThrdHndlr_WithNULLTime(void *);
void * TimedCondWaitThrdHndlr_WithZEROTime(void *);
void * CondSignalThrdHndlrSlowStart(void *);
void * CondSignalThrdHndlrImd(void *);
void * CondBcastThrdHndlr(void *);

static void TestArgOfCondVarInit(void);
static void TestArgOfCondVarDestroy(void);
static void TestArgOfCondWait(void);
static void TestArgOfTimedCondWait(void);
static void TestArgOfCondSignal(void);
static void TestArgOfCondBCast(void);
static void TestCNWaitAndSignal(void);
static void TestCNWaitAndSignal(void);
static void TestCNTimedWaitExpiry(void);
static void TestCNTimedWaitWithNullValue(void);
static void TestCNTimedWaitWithZeroValue(void);
static void TestCNTimedWaitAndSignal(void);
static void TestCNWaitAndBCast(void);

int32_t Add_Systemutil_CNVariable_TestCases(CU_pSuite pSuite);

/******************************************************************************/
/************************* Function Definitions *******************************/
/******************************************************************************/
void * CondWaitThrdHndlr(void * targ)
{
    int ret = 0;

    DIAG_DECLARE_FUNCTION("CondWaitThrdHndlr");  

    DIAG_LOG_INFO(cnvar_segment_id,("In Thread function CondWaitThrdHndlr()\n"));
    DIAG_LOG_INFO(cnvar_segment_id,("CondWaitThrdHndlr(): Locking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexLock(&stmutex);
    assert (ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondWaitThrdHndlr(): Waiting on condition...\n"));

    while(shared_resource != 0)
        ret = SYSTEMUTIL_THR_CondWait(&stcond, &stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondWaitThrdHndlr(): Unlocking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexUnlock(&stmutex);
    assert (ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondWaitThrdHndlr(): Returning from thread function\n\n"));
    pthread_exit(NULL);
}

void * CondSignalThrdHndlrSlowStart(void * targ)
{
    int ret = 0;

    DIAG_DECLARE_FUNCTION("CondSignalThrdHndlrSlowStart");  
    
    DIAG_LOG_INFO(cnvar_segment_id,("In function Thread function CondSignalThrdHndlrSlowStart()\n"));

    DIAG_LOG_INFO(cnvar_segment_id,("Waiting for 3 sec...\n"));
    sleep(3);
    
    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrSlowStart(): Locking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexLock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrSlowStart(): Raising signal...\n"));
    shared_resource = 0;
    ret = SYSTEMUTIL_THR_CondSignal(&stcond);
    assert (ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrSlowStart(): Unlocking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexUnlock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);
    
    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrSlowStart(): Returning from thread function\n\n"));
    pthread_exit(NULL);
}

void * CondSignalThrdHndlrImd(void * targ)
{
    int ret = 0;
    
    DIAG_DECLARE_FUNCTION("CondSignalThrdHndlrImd");  
    
    DIAG_LOG_INFO(cnvar_segment_id,("\n\nIn function Thread function CondSignalThrdHndlrImd()\n"));
    
    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrImd(): Locking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexLock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrImd(): Raising signal...\n"));
    shared_resource = 0;
    ret = SYSTEMUTIL_THR_CondSignal(&stcond);
    assert (ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrImd(): Unlocking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexUnlock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);
    
    DIAG_LOG_INFO(cnvar_segment_id,("CondSignalThrdHndlrImd(): Returning from thread function\n\n"));
    pthread_exit(NULL);
}

void * TimedCondWaitThrdHndlr_WithNULLTime(void * targ)
{
    int ret = 0, retstat = 5;
    struct timeval gettime;
    
    DIAG_DECLARE_FUNCTION("TimedCondWaitThrdHndlr_WithNULLTime");  
    
    DIAG_LOG_INFO(cnvar_segment_id,("\n\nIn thread function TimedCondWaitThrdHndlr_WithNULLTime()\n"));
    if(gettimeofday(&gettime, NULL))    
    {
        DIAG_LOG_INFO(cnvar_segment_id,("gettimeofday(): errno: %d - %s\n", errno, strerror(errno)));
        pthread_exit((void *)&retstat);
    }
    else
    {
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithNULLTime(): Current Time: %ld sec , %ld micro sec\n",
                gettime.tv_sec, gettime.tv_usec));
    }

    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithNULLTime(): Locking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexLock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);
    
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithNULLTime(): Waiting on timed conditional value for 5 sec...\n"));

    if(shared_resource != 0)
        ret = SYSTEMUTIL_THR_CondTimedWait(&stcond, &stmutex, NULL);
    assert(ret == SYSTEMUTIL_STATUS_NULL_POINTER);

    if(ret == SYSTEMUTIL_STATUS_NULL_POINTER)
        DIAG_LOG_INFO(cnvar_segment_id,("\r\nTimedCondWaitThrdHndlr_WithNULLTime(): Failed to perform Timed wait using CN Variable\n"));     
    
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithNULLTime(): Unlocking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexUnlock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    if(gettimeofday(&gettime, NULL))    
    {
        DIAG_LOG_INFO(cnvar_segment_id,("gettimeofday(): errno: %d - %s\n", errno, strerror(errno)));
        pthread_exit((void *)&retstat);
    }
    else
    {
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithNULLTime(): Current Time: %ld sec , %ld micro sec\n",
                gettime.tv_sec, gettime.tv_usec));
    }
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithNULLTime(): Returning from thread handler\n\n"));
    pthread_exit(NULL);
}

void * TimedCondWaitThrdHndlr_WithZEROTime(void * targ)
{
    int ret = 0, retstat = 5;
    struct timeval gettime;
    struct timespec settime;
    
    DIAG_DECLARE_FUNCTION("TimedCondWaitThrdHndlr_WithZEROTime");  
    
    DIAG_LOG_INFO(cnvar_segment_id,("\n\nIn thread function TimedCondWaitThrdHndlr_WithZEROTime()\n"));
    if(gettimeofday(&gettime, NULL))    
    {
        DIAG_LOG_INFO(cnvar_segment_id,("gettimeofday(): errno: %d - %s\n", errno, strerror(errno)));
        pthread_exit((void *)&retstat);
    }
    else
    {
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Current Time: %ld sec , %ld micro sec\n",
                gettime.tv_sec, gettime.tv_usec));
    }

    settime.tv_sec = 0;
    settime.tv_nsec = 0;

    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Locking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexLock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);
    
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Waiting on timed conditional value for 5 sec...\n"));

    if(shared_resource != 0)
        ret = SYSTEMUTIL_THR_CondTimedWait(&stcond, &stmutex, &settime);

    if(ret == SYSTEMUTIL_STATUS_TIMEDOUT)
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Condition Timed out\n"));
    else if(ret == SYSTEMUTIL_STATUS_OK)
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): X value is %d\n", shared_resource));
    else
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Failed to perform TimedCondWait...\r\n"));

    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Unlocking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexUnlock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    if(gettimeofday(&gettime, NULL))    
    {
        DIAG_LOG_INFO(cnvar_segment_id,("gettimeofday(): errno: %d - %s\n", errno, strerror(errno)));
        pthread_exit((void *)&retstat);
    }
    else
    {
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Current Time: %ld sec , %ld micro sec\n",
                gettime.tv_sec, gettime.tv_usec));
    }
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr_WithZEROTime(): Returning from thread handler\n\n"));
    pthread_exit(NULL);
}


void * TimedCondWaitThrdHndlr(void * targ)
{
    int ret = 0, retstat = 5;
    struct timeval gettime;
    struct timespec settime;
    
    DIAG_DECLARE_FUNCTION("TimedCondWaitThrdHndlr");  
    
    DIAG_LOG_INFO(cnvar_segment_id,("In thread function TimedCondWaitThrdHndlr()\n"));
    if(gettimeofday(&gettime, NULL))    
    {
        DIAG_LOG_INFO(cnvar_segment_id,("gettimeofday(): errno: %d - %s\n", errno, strerror(errno)));
        pthread_exit((void *)&retstat);
    }
    else
    {
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): Current Time: %ld sec , %ld micro sec\n",
                gettime.tv_sec, gettime.tv_usec));
    }

    settime.tv_sec = gettime.tv_sec + 5;
    settime.tv_nsec = gettime.tv_usec * 1000;

    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): Locking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexLock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);
    
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): Waiting on timed conditional value for 5 sec...\n"));

    while((shared_resource != 0) && (ret != SYSTEMUTIL_STATUS_TIMEDOUT))
        ret = SYSTEMUTIL_THR_CondTimedWait(&stcond, &stmutex, &settime);

    if(ret == SYSTEMUTIL_STATUS_TIMEDOUT)
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): Condition Timed out\n"));
    else
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): X value is %d\n", shared_resource));

    
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): Unlocking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexUnlock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    if(gettimeofday(&gettime, NULL))    
    {
        DIAG_LOG_INFO(cnvar_segment_id,("gettimeofday(): errno: %d - %s\n", errno, strerror(errno)));
        pthread_exit((void *)&retstat);
    }
    else
    {
        DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): Current Time: %ld sec , %ld micro sec\n",
                gettime.tv_sec, gettime.tv_usec));
    }
    DIAG_LOG_INFO(cnvar_segment_id,("TimedCondWaitThrdHndlr(): Returning from thread handler\n\n"));
    pthread_exit(NULL);
}

void * CondBcastThrdHndlr(void * targ)
{
    int ret = 0;
        
    DIAG_DECLARE_FUNCTION("CondBcastThrdHndlr");  
    
    DIAG_LOG_INFO(cnvar_segment_id,("\n\nIn thread function CondBcastThrdHndlr()\n"));

    DIAG_LOG_INFO(cnvar_segment_id,("\r\n Waiting for 3 sec...\n"));
    sleep(3);

    DIAG_LOG_INFO(cnvar_segment_id,("CondBcastThrdHndlr(): Locking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexLock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondBcastThrdHndlr(): Sending broadcast signal\n"));
    shared_resource = 0;
    ret = SYSTEMUTIL_THR_CondBroadcast(&stcond);
    assert (ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondBcastThrdHndlr(): Unlocking mutex...\n"));
    ret = SYSTEMUTIL_THR_MutexUnlock(&stmutex);
    assert(ret == SYSTEMUTIL_STATUS_OK);

    DIAG_LOG_INFO(cnvar_segment_id,("CondBcastThrdHndlr(): Returning from Thread function\n\n"));
    pthread_exit(NULL);
}

void* cnvarTest_Malloc(uint32_t size)
{
    uint32_t i = 0U;
    if (size > 4096U)
    {
        size /= i;  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_AllocStaticP(cnvar_mempool_handle, size);
}


SYSTEM_STATUS cnvarTest_Free(void *ptr)
{
    int i = 0;
    if (ptr == NULL)
    {
        ptr =(void *)(i/ i);  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_FreeStaticP(cnvar_mempool_handle, ptr);
}


int cnvarTest_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("cnvarTest_PrintMsg");
    DIAG_LOG_INFO(cnvar_segment_id, ("%s", msg));
    return 0;
}


int cnvarTest_PrintErr(char *msg)
{
    DIAG_DECLARE_FUNCTION("cnvarTest_PrintErr");
    DIAG_LOG_ERROR(cnvar_segment_id, ("%s", msg));
    return 0;
}

int initCNVarSuite(void)
{
    SYSTEM_STATUS status;
    uint32_t traceSettings;
    
    DIAG_DECLARE_FUNCTION("initCNVarSuite");

    /* Init DIAG and create client segment */
    DIAG_LOG_Init();
    DIAG_LOG_RegisterTraceSegment(CNVAR_TRACE_SEGMENT_NAME, strlen(CNVAR_TRACE_SEGMENT_NAME), NULL, &cnvar_segment_id);
    DIAG_LOG_FormatTraceSegment(cnvar_segment_id, "", "", " %f@%l");
    
    traceSettings =  (uint32_t) DIAG_CMN_TRACE_FN_ENTRY | 
                     (uint32_t) DIAG_CMN_TRACE_FN_EXIT  | 
                     (uint32_t) DIAG_CMN_TRACE_RETURN   |
                     (uint32_t) DIAG_CMN_TRACE_PARAMS   | 
                     (uint32_t) DIAG_CMN_TRACE_INFO     | 
                     (uint32_t) DIAG_CMN_TRACE_WARN     | 
                     (uint32_t) DIAG_CMN_TRACE_ERROR    | 
                     (uint32_t) DIAG_CMN_TRACE_FATAL;

    status = DIAG_LOG_SetTraceSettings(cnvar_segment_id, traceSettings);
    if(CNVAR_SYSTEM_STATUS_SUCCESS == status)
    {
        DIAG_LOG_INFO(cnvar_segment_id, ("Log diagnostics initialized successfully... [CNVar Trace Segment ID: %d]", cnvar_segment_id));
    }
    else
    {
        DIAG_LOG_ERROR(cnvar_segment_id, ("Failed to initialize Log diagnostics...[status:%d]", status));
    }


    /* Init MEMMAN and create client pool */
    MEMMAN_API_Init();
    status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&cnvar_mempool_handle, "SysCNVariable", NULL, 4096U);
    if(MEMMAN_API_STATUS_OK == status)
    {
        DIAG_LOG_INFO(cnvar_segment_id, ("Memory Pool Created successfully... [CNVar Memory pool handle: %d]", cnvar_mempool_handle));
    }
    else
    {
        DIAG_LOG_ERROR(cnvar_segment_id, ("Failed to create CNVar Memory Pool... [status:%d]", status));
    }


    /* Create SYSTEMUTIL context */
    status = SYSTEMUTIL_CTX_ContextCreate(&cnvar_context_handle, cnvarTest_Malloc, cnvarTest_Free, cnvarTest_PrintMsg, cnvarTest_PrintErr);
    if(SYSTEMUTIL_STATUS_OK == status)
    {
        DIAG_LOG_INFO(cnvar_segment_id, ("Created System Context successfully... [CNVar Context handle: %d]", cnvar_context_handle));
    }
    else
    {
        DIAG_LOG_ERROR(cnvar_segment_id, ("Failed to create CNVar's System Context...[status:%d]", status));
    }    

    return CNVAR_SYSTEM_STATUS_SUCCESS;
}


int termCNVarSuite(void)
{
     /* Stop Log diagnostics settings */
     DIAG_LOG_Term();

     /* Stop Memory pool settings */     
     MEMMAN_API_Term();

     return CNVAR_SYSTEM_STATUS_SUCCESS;
}

int32_t Add_Systemutil_CNVariable_TestCases(CU_pSuite pSuite)
{
    int test_status = CNVAR_SYSTEM_STATUS_FAILURE;

    do 
    {    
        /* API argument validation test */
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_CondInit()", TestArgOfCondVarInit))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_CondDestroy()", TestArgOfCondVarDestroy))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_CondWait()", TestArgOfCondWait))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_CondTimedWait()", TestArgOfTimedCondWait))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_CondSignal()", TestArgOfCondSignal))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Argument validation for API SYSTEMUTIL_THR_CondBroadcast()", TestArgOfCondBCast))
        {
            break;
        }

        /* API Functional testing */
        if (NULL == CU_add_test(pSuite, "Functional Test: Conditional Wait and Signal operation", TestCNWaitAndSignal))
        {
            break;
        }        
        if (NULL == CU_add_test(pSuite, "Functional Test: Timed Conditional Wait - timeout ", TestCNTimedWaitExpiry))
        {
            break;
        }        
        if (NULL == CU_add_test(pSuite, "Functional Test: Timed Conditional Wait - Timer value as NULL", TestCNTimedWaitWithNullValue))
        {
            break;
        }        
        if (NULL == CU_add_test(pSuite, "Functional Test: Timed Conditional Wait - Timer value as ZERO", TestCNTimedWaitWithZeroValue))
        {
            break;
        }        
        if (NULL == CU_add_test(pSuite, "Functional Test: Timed Conditional Wait and Signal operation", TestCNTimedWaitAndSignal))
        {
            break;
        }     
        if (NULL == CU_add_test(pSuite, "Functional Test: Conditional Wait and Broadcast operation", TestCNWaitAndBCast))
        {
            break;
        }     
        
        test_status = CNVAR_SYSTEM_STATUS_SUCCESS;
        
    }while(0);


    if(CNVAR_SYSTEM_STATUS_FAILURE == test_status)
    {
        CU_cleanup_registry();
    }

    return (int32_t) CU_get_error(); 
}

static void TestArgOfCondVarInit(void)
{
    
    SYSTEMUTIL_THR_COND_ATTR_OPAQUE_TYPE cond_attr;

    DIAG_DECLARE_FUNCTION("TestArgOfCondVarInit");

    /* Test with 'pcond' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondInit(NULL, &cond_attr));

    /* Test with 'pcond_attr' param as NULL : This is allowed from caller */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_THR_CondInit(&stcond, NULL));

    /* Cleanup activity */
    SYSTEMUTIL_THR_CondDestroy(&stcond);
}

static void TestArgOfCondVarDestroy(void)
{
    DIAG_DECLARE_FUNCTION("TestArgOfCondVarDestroy");

    /* Test with 'pcond' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondDestroy(NULL));
}

static void TestArgOfCondWait(void)
{
    DIAG_DECLARE_FUNCTION("TestArgOfCondWait");

    /* Test with 'pcond' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondWait(NULL, &stmutex));    

    /* Test with 'pmutex' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondWait(&stcond, NULL));    
}

static void TestArgOfTimedCondWait(void)
{
    const struct timespec abstime;
    
    DIAG_DECLARE_FUNCTION("TestArgOfTimedCondWait");

    /* Test with 'pcond' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondTimedWait(NULL, &stmutex, &abstime));    

    /* Test with 'pmutex' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondTimedWait(&stcond, NULL, &abstime));    

    /* Test with 'abstime ptr' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondTimedWait(&stcond, &stmutex, NULL));    
}

static void TestArgOfCondSignal(void)
{
    DIAG_DECLARE_FUNCTION("TestArgOfCondSignal");

    /* Test with 'pcond' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondSignal(NULL));    
}

static void TestArgOfCondBCast(void)
{
    DIAG_DECLARE_FUNCTION("TestArgOfCondBCast");

    /* Test with 'pcond' param as NULL */
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_THR_CondBroadcast(NULL));    
}

static void TestCNWaitAndSignal(void)
{
    pthread_t   tid[2];
        
    DIAG_DECLARE_FUNCTION("TestCNWaitAndSignal");  
    
    /* Initialize mutex variable to use w.r.t condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexInit(&stmutex, NULL, NULL));

    /* Initialize condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondInit(&stcond, NULL));

    DIAG_LOG_INFO(cnvar_segment_id,("\r\n----Functional Test: Conditional Wait and Signal operation----\r\n"));
    
    /* Create a THREAD, which waits/blocks on a Conditional Variable */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread 1 ...\n"));
    assert(0 == pthread_create(&tid[0], NULL, (void *)CondWaitThrdHndlr, NULL));

    /* Create a THREAD, which raises a signal to free the blocked (on CN Variable) thread */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread 2...\n"));
    assert(0 == pthread_create(&tid[1], NULL, (void *)CondSignalThrdHndlrSlowStart, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == pthread_join(tid[0], NULL));
    assert(0 == pthread_join(tid[1], NULL));

    /* Cleanup activity : Destroy mutex and conditional variables */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondDestroy(&stcond));
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexDestroy(&stmutex));

    /* To support next test case */
    shared_resource = 10;
}

static void TestCNTimedWaitExpiry(void)
{
    pthread_t   tid[1];
        
    DIAG_DECLARE_FUNCTION("TestCNTimedWaitExpiry");  
    
    /* Initialize mutex variable to use w.r.t condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexInit(&stmutex, NULL, NULL));

    /* Initialize condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondInit(&stcond, NULL));

    DIAG_LOG_INFO(cnvar_segment_id,("\r\n----Functional Test: Timed Conditional Wait - timeout----\r\n"));
    
    /* Create a THREAD, which waits/blocks on a Conditional Variable */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread...\n"));
    assert(0 == pthread_create(&tid[0], NULL, (void *)TimedCondWaitThrdHndlr, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == pthread_join(tid[0], NULL));

    /* Cleanup activity : Destroy mutex and conditional variables */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondDestroy(&stcond));
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexDestroy(&stmutex));

    /* To support next test case */
    shared_resource = 10;    
}

static void TestCNTimedWaitWithNullValue(void) 
{
    pthread_t   tid[1];
        
    DIAG_DECLARE_FUNCTION("TestCNTimedWaitWithNullValue");  
    
    /* Initialize mutex variable to use w.r.t condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexInit(&stmutex, NULL, NULL));

    /* Initialize condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondInit(&stcond, NULL));

    DIAG_LOG_INFO(cnvar_segment_id,("\r\n----Functional Test: Timed Conditional Wait - Timer value as NULL----\r\n"));
    
    /* Create a THREAD, which waits/blocks on a Conditional Variable */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread...\n"));
    assert(0 == pthread_create(&tid[0], NULL, (void *)TimedCondWaitThrdHndlr_WithNULLTime, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == pthread_join(tid[0], NULL));

    /* Cleanup activity : Destroy mutex and conditional variables */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondDestroy(&stcond));
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexDestroy(&stmutex));

    /* To support next test case */
    shared_resource = 10;    
}

static void TestCNTimedWaitWithZeroValue(void)
{
    pthread_t   tid[1];
        
    DIAG_DECLARE_FUNCTION("TestCNTimedWaitWithZeroValue");  
    
    /* Initialize mutex variable to use w.r.t condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexInit(&stmutex, NULL, NULL));

    /* Initialize condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondInit(&stcond, NULL));

    DIAG_LOG_INFO(cnvar_segment_id,("\r\n----Functional Test: Timed Conditional Wait - Timer value as ZERO----\r\n"));
    
    /* Create a THREAD, which waits/blocks on a Conditional Variable */
    DIAG_LOG_INFO(cnvar_segment_id,("main(): Creating Thread...\n"));
    assert(0 == pthread_create(&tid[0], NULL, (void *)TimedCondWaitThrdHndlr_WithZEROTime, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == pthread_join(tid[0], NULL));

    /* Cleanup activity : Destroy mutex and conditional variables */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondDestroy(&stcond));
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexDestroy(&stmutex));

    /* To support next test case */
    shared_resource = 10;    
}


static void TestCNTimedWaitAndSignal(void)
{
    pthread_t   tid[2];
        
    DIAG_DECLARE_FUNCTION("TestCNTimedWaitAndSignal");  
    
    /* Initialize mutex variable to use w.r.t condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexInit(&stmutex, NULL, NULL));

    /* Initialize condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondInit(&stcond, NULL));

    DIAG_LOG_INFO(cnvar_segment_id,("\r\n----Functional Test: Timed Conditional Wait and Signal operation----\r\n"));
    
    /* Create a THREAD, which waits/blocks on a Conditional Variable */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread 1 ...\n"));
    assert(0 == pthread_create(&tid[0], NULL, (void *)TimedCondWaitThrdHndlr, NULL));

    /* Create a THREAD, which raises a signal to free the blocked (on CN Variable) thread */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread 2...\n"));
    assert(0 == pthread_create(&tid[1], NULL, (void *)CondSignalThrdHndlrImd, NULL));

    /* Block the calling thread till child threads terminate */
    assert(0 == pthread_join(tid[0], NULL));
    assert(0 == pthread_join(tid[1], NULL));

    /* Cleanup activity : Destroy mutex and conditional variables */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondDestroy(&stcond));
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexDestroy(&stmutex));

    /* To support next test case */
    shared_resource = 10;
}

static void TestCNWaitAndBCast(void)
{
    pthread_t   tid[3];
    int floop;
            
    DIAG_DECLARE_FUNCTION("TestCNWaitAndBCast");  
    
    /* Initialize mutex variable to use w.r.t condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexInit(&stmutex, NULL, NULL));

    /* Initialize condition variable */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondInit(&stcond, NULL));

    DIAG_LOG_INFO(cnvar_segment_id,("\r\n----Functional Test: Conditional Wait and Broadcast operation----\r\n"));
    
    /* Create a THREAD, which waits/blocks on a Conditional Variable */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread 1..."));
    assert(0 == pthread_create(&tid[0], NULL, (void *)CondWaitThrdHndlr, NULL));

    /* Create a THREAD, which waits/blocks on a Conditional Variable */    
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread 2..."));
    assert(0 == pthread_create(&tid[1], NULL, (void *)CondWaitThrdHndlr, NULL));

    /* Create a THREAD, which broadcasts a signal to free all the blocked threads, waiting on CN Variable */
    DIAG_LOG_INFO(cnvar_segment_id,("Creating Thread 3..."));
    assert(0 == pthread_create(&tid[2], NULL, (void *)CondBcastThrdHndlr, NULL));

    for(floop = 0; floop < 3; floop++)
    {
        assert(0 == pthread_join(tid[floop], NULL));
    }

    /* Cleanup activity : Destroy mutex and conditional variables */
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_CondDestroy(&stcond));
    assert(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexDestroy(&stmutex));

    shared_resource = 10; 
}




/* Systemutil CNVar Test: Main Function */
int system_cnvariable_test_main(void)
{
    int cu_error_status = -1;
    CU_pSuite pSuite = NULL;

    DIAG_DECLARE_FUNCTION("system_cnvariable_test_main");  
    
    do
    {
        /* initialize the CUnit test registry */
        if (CUE_SUCCESS != CU_initialize_registry())
        {                    
            cu_error_status = CU_get_error();          

            DIAG_LOG_ERROR(cnvar_segment_id, ("Failed at CU_initialize_registry() [error: %d]", cu_error_status));    
            break;
        }

        /* add a suite to the registry */
        pSuite = CU_add_suite("SYSTEMUTIL Conditional Variable Test Suite", initCNVarSuite, termCNVarSuite);
        if (NULL == pSuite)
        {        
            CU_cleanup_registry();
            cu_error_status = CU_get_error();

            DIAG_LOG_ERROR(cnvar_segment_id, ("Failed at CU_add_suite() [error: %d]", cu_error_status));                
            break;
        }
      
        /* add dlist tests to the suite */
        if (CUE_SUCCESS != Add_Systemutil_CNVariable_TestCases(pSuite))
        {
            cu_error_status = CU_get_error();

            DIAG_LOG_ERROR(cnvar_segment_id, ("Failed at Add_Systemutil_CNVariable_TestCases() [error: %d]", cu_error_status));    
            break;
        }

        DIAG_LOG_INFO(cnvar_segment_id, ("Successfully initialized CUnit settings..."));        
        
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



