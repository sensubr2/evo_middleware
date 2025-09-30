/*****************************************************************************
* Copyright (c) NDS Limited 2005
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
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemitc_test.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Test cases related to ALARM.
*
******************************************************************************/
/* Test SYSTEMITC */

/* General includes */
#include "type.h"
#include "stdint.h"
#include "stdbool.h"
/* Intramodule includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include <CUnit.h>
#include <Automated.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <semaphore.h>


#define SYSTEMITC_API_MAX_PAYLOAD_SIZE 4
#define EV_KILL_THR 0xFFFFU

#define TEST_DUMMY_QUEUE_ID         (0x12345678U)
#define TEST_BUF_SIZE               (30U)
#define TEST_THREAD_STACK_SIZE      8192
#define TEST_TIMEOUT                -1

static char testPayload[SYSTEMITC_API_MAX_PAYLOAD_SIZE+2U] = "";
static char testString[11]="abcdef";
static char stringVersionNumber[256] = {0};

static ULONG TaskTestStack[TEST_THREAD_STACK_SIZE];
static ULONG bounceThread1Stack[TEST_THREAD_STACK_SIZE];
static ULONG bounceThread2Stack[TEST_THREAD_STACK_SIZE];
static ULONG bounceThread3Stack[TEST_THREAD_STACK_SIZE];
static ULONG bounceThread4Stack[TEST_THREAD_STACK_SIZE];

static uint32_t g_systemitc_test_segment = 0 ;
static SYSTEMUTIL_THR_Thread_t main_thread;
static SYSTEMUTIL_THR_Thread_t thread1;
static SYSTEMUTIL_THR_Thread_t thread2;
static SYSTEMUTIL_THR_Thread_t thread3;
static SYSTEMUTIL_THR_Thread_t thread4;

void bounceTest1(void);
void SmallBufferTest(void);
void FailureTest(void);
void versionStringTest(void);
void initTest(void);
void termTest(void);

void * test_main(void * args);

static int itcTestSuite_init_func(void);
static void sendtest(uint32_t n,char *testBuffer);

SYSTEM_STATUS SYSITC_TEST_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                               const char *             thread_name,
                               void *(*start_routine)(void* args),
                               void                     *arg,
                               void*                 stackaddr);


static void *bounceThread1(void *nuffin);
static void *bounceThread2(void *nuffin);
static void *bounceThread3(void *nuffin);
static void *bounceThread4(void *nuffin);

static SYSTEMITC_API_QUEUE queue_testTo1;
static SYSTEMITC_API_QUEUE queue_1To2;
static SYSTEMITC_API_QUEUE queue_2To3;
static SYSTEMITC_API_QUEUE queue_3To4;
static SYSTEMITC_API_QUEUE queue_4ToTest;

/*===========================================================================*/
/**
  * \brief bounceTest1
  * TEST  CMCF_N0031,CMCF_P0032,CMCF_N0033,CMCF_P0034,CMCF_P0035,CMCF_N0036,
  *       CMCF_N0037,CMCF_N0038
  *
 **/
/*===========================================================================*/
void bounceTest1(void)
{
    SYSTEM_STATUS status;
    static char testBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE+5U];
    uint32_t i = 0;

    DIAG_DECLARE_FUNCTION("bounceTest1");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);

    CU_ASSERT_EQUAL(SYSTEMITC_API_CreateEventQueue(&queue_testTo1),SYSTEMITC_OK);
    CU_ASSERT_EQUAL(SYSTEMITC_API_CreateEventQueue(&queue_1To2),SYSTEMITC_OK);
    CU_ASSERT_EQUAL(SYSTEMITC_API_CreateEventQueue(&queue_2To3),SYSTEMITC_OK);
    CU_ASSERT_EQUAL(SYSTEMITC_API_CreateEventQueue(&queue_3To4),SYSTEMITC_OK);
    CU_ASSERT_EQUAL(SYSTEMITC_API_CreateEventQueue(&queue_4ToTest),SYSTEMITC_OK);

    status = SYSITC_TEST_ThreadCreate(&thread1, "BOUNCETHREAD1", bounceThread1, NULL, bounceThread1Stack);
    CU_ASSERT_EQUAL(status, SYSTEMITC_OK);
    status = SYSITC_TEST_ThreadCreate(&thread2, "BOUNCETHREAD2", bounceThread2, NULL, bounceThread2Stack);
    CU_ASSERT_EQUAL(status, SYSTEMITC_OK);
    status = SYSITC_TEST_ThreadCreate(&thread3, "BOUNCETHREAD3", bounceThread3, NULL, bounceThread3Stack);
    CU_ASSERT_EQUAL(status, SYSTEMITC_OK);
    status = SYSITC_TEST_ThreadCreate(&thread4, "BOUNCETHREAD4", bounceThread4, NULL, bounceThread4Stack);
    CU_ASSERT_EQUAL(status, SYSTEMITC_OK);

    for(i = 0U; i < (SYSTEMITC_API_MAX_PAYLOAD_SIZE - 2U); i++)/*knock of null terminator, and array starts at 0*/
    {
        sendtest(i, testBuffer);
    }
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
}

/*===========================================================================*/
/**
  * \brief sendtest help function to test following test cases
  * TEST  CMCF_N0031,CMCF_P0032,CMCF_N0033,CMCF_P0034,CMCF_P0035,CMCF_N0036,
  *       CMCF_N0037,CMCF_N0038
  *
 **/
/*===========================================================================*/
static void sendtest(uint32_t n,char *testBuffer)
{
    SYSTEM_STATUS status;
    uint32_t event=(uint32_t)n;
    uint32_t payloadSize;

    testPayload[n] = testString[n % 10U];
    testPayload[n + 1U] = '\0';
    payloadSize = (uint32_t)strlen(testPayload) + 1U;

    DIAG_DECLARE_FUNCTION("sendtest");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);

    CU_ASSERT_EQUAL((status=SYSTEMITC_API_PostEvent(&queue_testTo1, event, testPayload, payloadSize)),SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Error posting event."));
    }
    CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue_4ToTest, TEST_TIMEOUT)),SYSTEMITC_OK);
    if( status == SYSTEMITC_OK )
    {
        CU_ASSERT_EQUAL((status = SYSTEMITC_API_ReadEvent(&queue_4ToTest, &event, testBuffer, &payloadSize)),SYSTEMITC_OK);
        if(status == SYSTEMITC_OK)
        {
            CU_ASSERT_EQUAL(strcmp(testBuffer,testPayload),0);
        }
    }
}

/*===========================================================================*/
/**
  * \brief bounceThread1
  * TEST  CMCF_N0031,CMCF_P0032,CMCF_N0033,CMCF_P0034,CMCF_P0035,CMCF_N0036,
  *       CMCF_N0037,CMCF_N0038
  *
 **/
/*===========================================================================*/
static void *bounceThread1(void *nuffin)
{
    SYSTEM_STATUS status;
    uint32_t event = 0U;
    uint32_t payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    static char testBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE];

    DIAG_DECLARE_FUNCTION("bounceThread1");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);

    nuffin = nuffin;

    while(event != EV_KILL_THR)
    {
        payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue_testTo1, TEST_TIMEOUT)),SYSTEMITC_OK);
        if( status == SYSTEMITC_OK )
        {
            CU_ASSERT_EQUAL((status = SYSTEMITC_API_ReadEvent(&queue_testTo1, &event, testBuffer, &payloadSize)),SYSTEMITC_OK);

            if(status == SYSTEMITC_OK)
            {

                CU_ASSERT_EQUAL((status = SYSTEMITC_API_PostEvent(&queue_1To2, event, testBuffer, payloadSize)),SYSTEMITC_OK);
                if(status != SYSTEMITC_OK)
                {
                    DIAG_LOG_ERROR(g_systemitc_test_segment,
                                  ("Error posting event.2"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_systemitc_test_segment,
                              ("Error reading event.2\n"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_systemitc_test_segment,
                      ("Something went wrong pending for the event.2\n"));
        }
    }
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
    return NULL;
}

/*===========================================================================*/
/**
  * \brief bounceThread2
  * TEST  CMCF_N0031,CMCF_P0032,CMCF_N0033,CMCF_P0034,CMCF_P0035,CMCF_N0036,
  *       CMCF_N0037,CMCF_N0038
  *
 **/
/*===========================================================================*/
static void *bounceThread2(void *nuffin)
{
    SYSTEM_STATUS status;
    uint32_t event = 0U;
    uint32_t payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    static char testBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    DIAG_DECLARE_FUNCTION("bounceThread2");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);

    nuffin = nuffin;

    while(event != EV_KILL_THR)
    {
        payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue_1To2, TEST_TIMEOUT)),SYSTEMITC_OK);
        if( status == SYSTEMITC_OK )
        {
            CU_ASSERT_EQUAL((status = SYSTEMITC_API_ReadEvent(&queue_1To2, &event, testBuffer, &payloadSize)),SYSTEMITC_OK);

            if(status == SYSTEMITC_OK)
            {
                CU_ASSERT_EQUAL((status = SYSTEMITC_API_PostEvent(&queue_2To3, event, testBuffer, payloadSize)),SYSTEMITC_OK);
                if(status != SYSTEMITC_OK)
                {
                    DIAG_LOG_ERROR(g_systemitc_test_segment,
                                  ("Error posting event.3\n"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_systemitc_test_segment,
                              ("Error reading event.3\n"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_systemitc_test_segment,
                      ("Something went wrong pending for the event.3\n"));
        }
    }
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
    return NULL;
}

/*===========================================================================*/
/**
  * \brief bounceThread3
  * TEST  CMCF_N0031,CMCF_P0032,CMCF_N0033,CMCF_P0034,CMCF_P0035,CMCF_N0036,
  *       CMCF_N0037,CMCF_N0038
  *
 **/
/*===========================================================================*/
static void *bounceThread3(void *nuffin)
{
    SYSTEM_STATUS status;
    uint32_t event = 0U;
    uint32_t payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    static char testBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    DIAG_DECLARE_FUNCTION("bounceThread3");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);

    nuffin = nuffin;

    while(event != EV_KILL_THR)
    {
        payloadSize=SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue_2To3, TEST_TIMEOUT)),SYSTEMITC_OK);
        if( status == SYSTEMITC_OK )
        {
            CU_ASSERT_EQUAL((status = SYSTEMITC_API_ReadEvent(&queue_2To3, &event, testBuffer, &payloadSize)),SYSTEMITC_OK);

            if(status == SYSTEMITC_OK)
            {
                CU_ASSERT_EQUAL((status = SYSTEMITC_API_PostEvent(&queue_3To4, event, testBuffer, payloadSize)),SYSTEMITC_OK);
                if(status != SYSTEMITC_OK)
                {
                    DIAG_LOG_ERROR(g_systemitc_test_segment,
                                  ("Error posting event.4\n"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_systemitc_test_segment,
                              ("Error reading event.4\n"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_systemitc_test_segment,
                      ("Something went wrong pending for the event.4\n"));
        }
    }
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
    return NULL;
}

/*===========================================================================*/
/**
  * \brief bounceThread4
  * TEST  CMCF_N0031,CMCF_P0032,CMCF_N0033,CMCF_P0034,CMCF_P0035,CMCF_N0036,
  *       CMCF_N0037,CMCF_N0038
  *
 **/
/*===========================================================================*/
static void *bounceThread4(void *nuffin)
{
    SYSTEM_STATUS status;
    uint32_t event = 0U;
    uint32_t payloadSize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    static char testBuffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE];

    DIAG_DECLARE_FUNCTION("bounceThread4");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);

    nuffin = nuffin;

    while(event != EV_KILL_THR)
    {
        payloadSize=SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue_3To4, TEST_TIMEOUT)),SYSTEMITC_OK);
        if( status == SYSTEMITC_OK )
        {
            CU_ASSERT_EQUAL((status = SYSTEMITC_API_ReadEvent(&queue_3To4, &event, testBuffer, &payloadSize)),SYSTEMITC_OK);
            if(status == SYSTEMITC_OK)
            {
                CU_ASSERT_EQUAL((status = SYSTEMITC_API_PostEvent(&queue_4ToTest, event, testBuffer, payloadSize)),SYSTEMITC_OK);
                if(status != SYSTEMITC_OK)
                {
                    DIAG_LOG_ERROR(g_systemitc_test_segment,
                              ("Error posting event.5\n"));
                }
            }
            else
            {
                DIAG_LOG_ERROR(g_systemitc_test_segment,
                          ("Error reading event.5\n"));
            }
        }
        else
        {
            DIAG_LOG_ERROR(g_systemitc_test_segment,
                      ("Something went wrong pending for the event.5\n"));
        }
    }
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
    return NULL;
}


/*===========================================================================*/
/**
  * \brief SmallBufferTest
  * TEST  CMCF_N0031,CMCF_P0032,CMCF_N0033,CMCF_P0034,CMCF_P0035,CMCF_N0036,
  *       CMCF_N0037,CMCF_N0038
  *
 **/
/*===========================================================================*/
void SmallBufferTest(void)
{
    SYSTEMITC_API_QUEUE queue;
    SYSTEM_STATUS status;
    uint8_t outBuffer1[] = "012345678901234567890123456789";
    uint8_t outBuffer2[] = "fhjdskfjds'vkfsgm;udasfkjdasfh";
    uint8_t inBuffer[31];
    uint32_t event;
    uint32_t payloadSize;
    int result;

    DIAG_DECLARE_FUNCTION("SmallBufferTest");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);


    CU_ASSERT_EQUAL((status = SYSTEMITC_API_CreateEventQueue(&queue)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Unable to create queue."));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL((status = SYSTEMITC_API_PostEvent(&queue, TEST_DUMMY_QUEUE_ID, (void*)outBuffer1, 31U)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Unable to post event."));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    /* Post a zero payload event */
    CU_ASSERT_EQUAL((status = SYSTEMITC_API_PostEvent(&queue, 0x87654321U, (void*)NULL, 0U)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Unable to post event."));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL((status = SYSTEMITC_API_PostEvent(&queue, 0xdeadbeefU, (void*)outBuffer2, 31U)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Unable to post event."));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue, 500)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Error pending for message.\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    payloadSize = 30U;
    status = SYSTEMITC_API_ReadEvent(&queue, &event, inBuffer, &payloadSize);
    /*This is expected as payload size is less than actual size */
    CU_ASSERT_EQUAL(status, SYSTEMITC_ERR_PARAMETER);

    CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue, 500)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Error pending for message.\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    payloadSize = 0U;
    CU_ASSERT_EQUAL((status = SYSTEMITC_API_ReadEvent(&queue, &event, inBuffer, &payloadSize)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Unable to read zero payload event"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL(event, 0x87654321U);
    if(event != 0x87654321U)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Event type does not match!\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL(payloadSize, 0U);
    if(payloadSize != 0U)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Should be zero payload size!\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL((status = SYSTEMITC_API_PendEvent(&queue, 500)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Error pending for message.\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    payloadSize = 31U;
    CU_ASSERT_EQUAL((status = SYSTEMITC_API_ReadEvent(&queue, &event, inBuffer, &payloadSize)), SYSTEMITC_OK);
    if(status != SYSTEMITC_OK)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Unable to read message.\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL(payloadSize, 31U);
    if(payloadSize != 31U)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment,
                      ("Message read was wrong size.\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL((result = strncmp((const char*)inBuffer, (const char*)outBuffer2, 31U)), 0);
    if(result != 0)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment, ("Message does not match!\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    CU_ASSERT_EQUAL(event, 0xdeadbeefU);
    if(event != 0xdeadbeefU)
    {
        DIAG_LOG_ERROR(g_systemitc_test_segment,("Event type does not match!\n"));
        DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
        return;
    }

    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
    return;
}

/*===========================================================================*/
/**
  * \brief versionStringTest
  * TEST  CMCF_P0028
  *
  *
 **/
/*===========================================================================*/
void versionStringTest(void)
{
    DIAG_DECLARE_FUNCTION("versionStringTest");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);
    if(SYSTEMITC_OK == SYSTEMITC_GetVersionString(stringVersionNumber))
    {
        DIAG_LOG_INFO(g_systemitc_test_segment,("SYSTEMITC Version String %s\n",stringVersionNumber));
    }
    else
    {
        CU_FAIL("Could not get version string for SYSTEMITC\n");

    }
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
}

/*===========================================================================*/
/**
  * \brief initTest
  * TEST  CMCF_P0029
  *
  *
 **/
/*===========================================================================*/
void initTest(void)
{
    DIAG_DECLARE_FUNCTION("initTest");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);
    CU_ASSERT_EQUAL((SYSTEMITC_API_Init()),SYSTEMITC_OK);
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
}

/*===========================================================================*/
/**
  * \brief termTest
  * TEST  CMCF_P0030
  *
  *
 **/
/*===========================================================================*/
void termTest(void)
{
    DIAG_DECLARE_FUNCTION("termTest");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);
    /* CU_ASSERT_EQUAL((SYSTEMITC_API_Term()),SYSTEMITC_OK); */
    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
}

/*===========================================================================*/
/**
  * \brief FailureTest
  * TEST  CMCF_N0031,CMCF_N0033,CMCF_N0036,CMCF_N0037,CMCF_N0038
  *
  *
 **/
/*===========================================================================*/
void FailureTest(void)
{
    SYSTEMITC_API_QUEUE queue;
    uint8_t outBuffer1[TEST_BUF_SIZE] = "012345678901234567890123456789";
    uint8_t inBuffer[TEST_BUF_SIZE];
    uint32_t event;
    uint32_t payloadSize,i=0U;
    int fd, lReadFd, lWriteFd;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("FailureTest");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);

    /* Create event queue with NULL pointer */
    CU_ASSERT_EQUAL(SYSTEMITC_API_CreateEventQueue(NULL), SYSTEMITC_ERR_PARAMETER);

    /* Post event to non existent queue */
    CU_ASSERT_EQUAL(SYSTEMITC_API_PostEvent(NULL, TEST_DUMMY_QUEUE_ID, (void*)outBuffer1, sizeof(outBuffer1)), SYSTEMITC_ERR_PARAMETER);

    /* Read event from non existent queue */
    CU_ASSERT_EQUAL(SYSTEMITC_API_ReadEvent(NULL, &event, inBuffer, &payloadSize), SYSTEMITC_ERR_PARAMETER);

    /* Couple of more tests to cover parameter errors */
    status = SYSTEMITC_API_ReadEvent(&queue, NULL, inBuffer, &payloadSize);
    CU_ASSERT_EQUAL(status, SYSTEMITC_ERR_PARAMETER);

    /* Couple of more tests to cover parameter errors */
    status = SYSTEMITC_API_ReadEvent(&queue, &event, inBuffer, NULL);
    CU_ASSERT_EQUAL(status, SYSTEMITC_ERR_PARAMETER);

    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);
}

/*===========================================================================*/
/**
 * @Brief
 * @if REQPRO
 *     \xmlonly
 *  <TestDescription name="SYSTEMITC_GetVersionString" function="versionStringTest"/>
 *  <TestDescription name="SYSTEMITC_API_Init" function="initTest"/>
 *  <TestDescription name="SYSTEMITC_API_PendEvent" function="bounceTest1"/>
 *  <TestDescription name="SYSTEMITC_API_PostEvent" function="SmallBufferTest"/>
 *  <TestDescription name="SYSTEMITC_API_ReadEvent" function="FailureTest"/>
 *  <TestDescription name="SYSTEMITC_API_Term" function="termTest"/>
 *     \endxmlonly
 * @endif
 */
/*===========================================================================*/
void * test_main(void * args)
{
    CU_pSuite pSuite_use_cases_system_itc = NULL;

    DIAG_DECLARE_FUNCTION("test_main");
    DIAG_LOG_FN_ENTRY(g_systemitc_test_segment);
    args = args;

    (void) CU_initialize_registry();

    pSuite_use_cases_system_itc = CU_add_suite("Tests for System ITC", itcTestSuite_init_func, NULL);
    if (NULL == pSuite_use_cases_system_itc)
    {
        CU_cleanup_registry();
        return NULL;
    }
    if (NULL == CU_add_test(pSuite_use_cases_system_itc, "0.1 versionStringTest", versionStringTest))
    {
        CU_cleanup_registry();
        return NULL;
    }
    if (NULL == CU_add_test(pSuite_use_cases_system_itc, "1.0 InitTest", initTest))
    {
        CU_cleanup_registry();
        return NULL;
    }
    if (NULL == CU_add_test(pSuite_use_cases_system_itc, "1.1 bounceTest1", bounceTest1))
    {
        CU_cleanup_registry();
        return NULL;
    }

    if (NULL == CU_add_test(pSuite_use_cases_system_itc, "1.2 smallBufferTest", SmallBufferTest))
    {
        CU_cleanup_registry();
        return NULL;
    }

    if (NULL == CU_add_test(pSuite_use_cases_system_itc, "1.3 failureTest", FailureTest))
    {
        CU_cleanup_registry();
        return NULL;
    }

    if (NULL == CU_add_test(pSuite_use_cases_system_itc, "1.4 TermTest", termTest))
    {
        CU_cleanup_registry();
        return NULL;
    }

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();   /* Run all tests using the automated interface */
#else /* CUNIT_USE_BASIC */
    CU_automated_run_tests();
    (void)CU_list_tests_to_file();
#endif


    CU_cleanup_registry();

    DIAG_LOG_FN_EXIT(g_systemitc_test_segment,0);

    return NULL;
}

/*===========================================================================*/
/**  \brief Creates a thread using SYSTEMUTIL routines
 *   \param[in] thread        thread identifier
 *   \param[in] thread_name   thread name
 *   \param[in] start_routine thread routine
 *   \param[in] *arg          Arguments to be passed to thread routine
 *   \param[in] stackaddr     stack addr

 *   \return returns #SYSTEMITC_OK or #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSITC_TEST_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                               const char *             thread_name,
                               void *(*start_routine)(void* args),
                               void                     *arg,
                               void*                 stackaddr)

{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;
    uint32_t thread_prio[5] = {132,232,233,250,251};
    static uint8_t i = 0;

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetPriority(thread,thread_prio[i++]))
    {

    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetStack(thread,TEST_THREAD_STACK_SIZE,stackaddr ))
    {

    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(thread, thread_name, start_routine, arg, NULL))
    {

    }
    else
    {
        status = SYSTEMITC_OK;
    }
    return (status);
}

/*===========================================================================*/
/**  \brief Creates main thread to initiate ITC
 *
 */
/*===========================================================================*/
int systemitc_test_main()
{
    SYSITC_TEST_ThreadCreate(&main_thread, "TEST_MAIN", test_main, NULL, TaskTestStack);

    return 0;
}

/*===========================================================================*/
/**  \brief itcTestSuite_init_func initialises diag
 *
 */
/*===========================================================================*/
static int itcTestSuite_init_func(void)
{
    (void) DIAG_LOG_RegisterTraceSegment((char *)"systemitc_test", 15U, NULL, &g_systemitc_test_segment);

    return 0;
}

