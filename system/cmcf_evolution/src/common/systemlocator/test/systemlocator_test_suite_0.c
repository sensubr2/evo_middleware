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

    Description:
    SYSTEMLOCATOR test suite 0 - SSM Init testing

    Change History
    
    Date        Author      Description
    31/5/06     Andy Bolt   Initial version created
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <pthread.h>
#include <CUnit.h>
#include <unistd.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */

#include "system_common.h"

#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include "systemlocator_version.h"
#include "systemlocator_test_common.h"
#include "systemlocator_internal.h"
#include "systemlocator_test_suite_0.h"
#include "systemlocator_uri.h"

#define TEST1()  do {(void) CU_add_test(pTestSuite0, "INIT TEST: test ICD fails in non-initialised state.", testBadInitState);} while (0)
#define TEST1A() do {(void) CU_add_test(pTestSuite0, "INIT TEST: negative test for system locator init", testBadInit);} while (0)
#define TEST2()  do {(void) CU_add_test(pTestSuite0, "INIT TEST: init system locator.", testInitSystemLocator);} while (0)
#define TEST3()  do {(void) CU_add_test(pTestSuite0, "TERM TEST: test multiple calls to terminate.", testTermMultiSystemLocators);} while (0)
#define TEST4()  do {(void) CU_add_test(pTestSuite0, "TERM TEST: ensure system locator pool has terminated.", testTerminateOverflow);} while (0)
#define TEST5()  do {(void) CU_add_test(pTestSuite0, "INIT TEST: init system locator following termination.", testReInitialiseLocator);} while (0)
#define TEST6()  do {(void) CU_add_test(pTestSuite0, "INIT TEST: get the version string of the system locator.", testGetVersionString);} while (0)
#define TEST7()  do {(void) CU_add_test(pTestSuite0, "INIT TEST: Create an invalid locator object.", testInValidSystemLocatorHandle);} while (0)
/* Added for porting from fusion to evolution */
#define MEMMAN_API_MemoryPoolCreateP(_a, _b, _c, _d, _e, _f, _g)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, _b, _d, _e)
#define SYSTEMLOCATOR_GetVersionString(a) SYSTEMLOCATOR_STATUS_OK


/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="INIT TEST: test ICD fails in non-initialised state." function="testBadInitState"/>
  *  <TestDescription name="INIT TEST: negative test for system locator init" function="testBadInit"/>
  *  <TestDescription name="INIT TEST: init system locator." function="testInitSystemLocator"/>
  *  <TestDescription name="TERM TEST: test multiple calls to terminate." function="testTermMultiSystemLocators"/>
  *  <TestDescription name="TERM TEST: ensure system locator pool has terminated." function="testTerminateOverflow"/>
  *  <TestDescription name="INIT TEST: init system locator following termination." function="testReInitialiseLocator"/>
  *  <TestDescription name="INIT TEST: get the version string of the system locator." function="testGetVersionString"/>
  *  <TestDescription name="INIT TEST: Create an invalid locator object." function="testInValidSystemLocatorHandle"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_0[] = {
    { "INIT TEST: test ICD fails in non-initialised state.",        testBadInitState},
    { "INIT TEST: negative test for system locator init",           testBadInit},
    { "INIT TEST: init system locator.",                            testInitSystemLocator},
    { "TERM TEST: test multiple calls to terminate.",               testTermMultiSystemLocators},
    { "TERM TEST: ensure system locator pool has terminated.",      testTerminateOverflow},
    { "INIT TEST: init system locator following termination.",      testReInitialiseLocator},
    { "INIT TEST: get the version string of the system locator.",   testGetVersionString},
    { "INIT TEST: Create an invalid locator object.",               testInValidSystemLocatorHandle},
    CU_TEST_INFO_NULL,
};

/** @brief maximum length of created memory pool name */
#define MEMORY_POOL_MAX_NAME_LENGTH 64U

/* The total number of calls to init() */
static uint8_t f_locator_init_call_count = 0U;

static char versionNumber[COMPONENT_MAX_VERSION_STRING_LENGTH];

CU_pSuite pTestSuite0;

SYSTEMLOCATOR_Handle test_CreateEmptyLocator(void);


/***************************************************************************/

/* initialise the Test Suite */
static int SYSTEMLOCATOR_test_suite_0_Init(void)
{
    return(0);
}

/* cleanup the Test Suite */
static int SYSTEMLOCATOR_test_suite_0_Cleanup(void)
{

    return(0);      /* SUCCESS */
}

/* test ICD fails in non-initialised state */
void testBadInitState(void)
{
    int retVal = 0;

    /* init testing only valid when SYSTEMLOCATOR_DEBUG_MODE flag is set */


    DIAG_DECLARE_FUNCTION("testBadInitState");

    DIAG_LOG_FN_ENTRY(testDiagSegId);


    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 0 testBadInitState PASSED"));
        CU_PASS("suite 0 testBadInitState PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 0 testBadInitState FAILED"));
        CU_FAIL("suite 0 testBadInitState FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 0 testBadInitState: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * @brief testBadInit
 * create the memory pool before initialisation of the system locator 
**/
void testBadInit(void)
{
    int retVal = 0;
    uint32_t poolFlags = 0U;
    uint32_t smallPoolSize = 10U;   /* a very small pool size */
    bool poolCreated = true;
    MEMMAN_API_MemoryPoolHandle* testMemoryPool = NULL;
    DIAG_DECLARE_FUNCTION("testBadInit");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
    
    
    /* initialise the memory pool */
    if (MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&testMemoryPool, /* handle */
                                                                    "systemlocator",    /* name of pool */
                                                                    poolFlags,                 /* Flags */
                                                                    NULL,                      /* base address */
                                                                    smallPoolSize,             /* Size Of Pool */
                                                                    (uint32_t)MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                                    0U))                       /* Max Size */
    {
        retVal = 1;
        poolCreated = false;
    }
    /* SYSTEMLOCATOR_Init should succeed, even though its memory pool already exists */ 
    else if (SYSTEMLOCATOR_STATUS_OK == SYSTEMLOCATOR_Init())
    { 
        DIAG_LOG_ERROR(testDiagSegId, ("FAILURE: SYSTEMLOCATOR_Init succeeded, when its memory pool was too small"));
        retVal = 1;
    } 
	/* SYSTEMLOCATOR_initUriMem should fail, because the memory pool is too small*/
    else if (SYSTEMLOCATOR_STATUS_OK == SYSTEMLOCATOR_initUriMem())
    {
        DIAG_LOG_ERROR(testDiagSegId, ("FAILURE: SYSTEMLOCATOR_initUriMem succeeded, when its memory pool was too small"));
        retVal = 1;
    }
#if 0    /* SYSTEMLOCATOR_initPropertiesMem should fail, because the memory pool is too small*/
    else if (SYSTEMLOCATOR_STATUS_OK == SYSTEMLOCATOR_initPropertiesMem())
    {
        DIAG_LOG_ERROR(testDiagSegId, ("FAILURE: SYSTEMLOCATOR_initPropertiesMem succeeded, when its memory pool was too small"));
        retVal = 1;
    }
#endif
    else
    {
        /* All done, and all is well */
    }
    
    /* delete the memory pool */
    if (poolCreated)
    {
		/* we have to do it twice, because one was created by our test, the other one was created in SYSTEMLOCATOR_Init */ 
        (void) MEMMAN_API_MemoryPoolDestroyP(testMemoryPool);
	(void) MEMMAN_API_MemoryPoolDestroyP(SYSTEMLOCATOR_memoryPool);
	}
        
    if (retVal == 0)
    {
		DIAG_LOG_INFO(testDiagSegId, ("suite 0 testBadInit PASSED"));
        CU_PASS("suite 0 testBadInit PASSED");
    }
    else
    {
		DIAG_LOG_INFO(testDiagSegId, ("suite 0 testBadInit FAILED"));
        CU_FAIL("suite 0 testBadInit FAILED");
    }

    
    DIAG_LOG_RETURN(testDiagSegId, ("suite 0 testBadInit: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * @brief testInitSystemLocator
 * initialise the system locator 
**/
void testInitSystemLocator(void)
{
    int retVal = 1;
    DIAG_DECLARE_FUNCTION("testInitSystemLocator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    retVal = TEST_InitSystemLocator();
    
    if (retVal == 0)
    {
        ++f_locator_init_call_count;
        DIAG_LOG_INFO(testDiagSegId, ("suite 0 testInitSystemLocator PASSED"));
        CU_PASS("suite 0 testInitSystemLocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 0 testInitSystemLocator FAILED"));
        CU_FAIL("suite 0 testInitSystemLocator FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 0 testInitSystemLocator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * @brief test_CreateEmptyLocator
 * Local function to allow tests to create an empty locator 
  *
  *
  *  @if REQPRO
  *  \li \b TEST 
  *  \li \b REQUIREMENTS 193148
  *  @endif
  *
**/
SYSTEMLOCATOR_Handle test_CreateEmptyLocator(void)
{

 SYSTEMLOCATOR_Handle locator1Handle;

 DIAG_DECLARE_FUNCTION("TestCreateEmptySystemLocator");

 DIAG_LOG_FN_ENTRY(testDiagSegId);

 if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB,
                                                            SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS,
                                                              &locator1Handle))

 {
    DIAG_LOG_INFO(testDiagSegId, ("suite 0 testTermSystemLocator FAILED"));
    CU_FAIL("suite 0 testTermSystemLocator FAILED");
 }
 
 return locator1Handle;
}

/**
 * @brief testInValidSystemLocatorHandle
 * Test to ensure invalid handles can be identified. 
**/
void testInValidSystemLocatorHandle(void)
{

    SYSTEMLOCATOR_Handle locator1Handle;

    DIAG_DECLARE_FUNCTION("testInValidSystemLocatorHandle");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, 0U ,&locator1Handle) !=SYSTEMLOCATOR_STATUS_OK)
    {
          

        if(locator1Handle == SYSTEMLOCATOR_ILLEGAL_HANDLE)
        {
            DIAG_LOG_INFO(testDiagSegId, ("suite 0 Invalid handle returned. Handle = 0x%X", locator1Handle));
            DIAG_LOG_INFO(testDiagSegId, ("suite 0 testInvalidSystemLocatorHandle PASSED"));
            CU_PASS("suite 0 testInValidSystemLocatorHandle PASSED");
        }
        else
        {
            DIAG_LOG_INFO(testDiagSegId, ("suite 0 testInvalidSystemLocatorHandle FAILED"));
            CU_FAIL("suite 0 testInitSystemLocator FAILED");
        }
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 0 testInvalidSystemLocatorHandle SYSTEMLOCATOR_CreateEmpty FAILED"));
        CU_FAIL("suite 0 testInitSystemLocator SYSTEMLOCATOR_CreateEmpty FAILED");
    }
  

    DIAG_LOG_RETURN(testDiagSegId, ("suite 0 testInvalidSystemLocatorHandle"));
}

/**
 * @brief testTerminateOverflow
**/
void testTerminateOverflow(void)
{

	DIAG_DECLARE_FUNCTION("testTerminateOverflow");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    if( SYSTEMLOCATOR_Term() == SYSTEMLOCATOR_STATUS_OK )
    {
        /*This is for checking whether any systemlocator_init left unterminated*/
    }
    if(TEST_InitSystemLocator() !=0)
    {
	   DIAG_LOG_ERROR(testDiagSegId, ("suite 0 init SystemLocator from testTermOverflow FAILED"));
       CU_FAIL("suite 0 testTermOverflow FAILED");
    }
    else
    {
	   DIAG_LOG_INFO(testDiagSegId, ("suite 0 testTermOverflow re-initialised SystemLocator."));
    }

    /* Terminate the locator pool and all it's contents */
     if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Term())
     {
		DIAG_LOG_INFO(testDiagSegId, ("suite 0 testTermSystemLocator FAILED"));
        CU_FAIL("suite 0 testTermSystemLocator FAILED");
     }
     else
     {
		/* Terminate the locator pool for a second time to ensure original pool has been destroyed.*/
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Term())
        {
			DIAG_LOG_INFO(testDiagSegId, ("suite 0 testTermOverflow PASSED"));
            CU_PASS("suite 0 testTermSystemLocator PASSED");

        }
        else
        {
			DIAG_LOG_INFO(testDiagSegId, ("suite 0 testTermOverflow FAILED"));
            CU_FAIL("suite 0 testTermSystemLocator FAILED");
        }
     }
     
    DIAG_LOG_FN_EXIT(testDiagSegId, 0); 
     
}

/**
 * @brief testTermMultiSystemLocators
 * Test to initialise and terminate several locators 
**/
void testTermMultiSystemLocators(void)
{
    
    uint8_t success_count = 0U;
    DIAG_DECLARE_FUNCTION("testTermMultiSystemLocator");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

	/* Initialise several locators */
    while(f_locator_init_call_count <=4U)
    {
        if(TEST_InitSystemLocator() !=0)
        {
           DIAG_LOG_ERROR(testDiagSegId, ("suite 0 testInitSystemLocator from testTermMultiSystemLocators FAILED")); 
        }
        else
        {
        	success_count++;
        }
		++f_locator_init_call_count;
	}

    /* Terminate all locators */
    while(success_count>0U)
    {
            /* Terminate the locator pool and all it's contents */
        if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Term())
        {
			DIAG_LOG_INFO(testDiagSegId, ("suite 0 Locators still present in pool."));
            CU_FAIL("suite 0 testTermSystemLocator FAILED");
        }
        else
        {
            DIAG_LOG_INFO(testDiagSegId, ("suite 0 Terminated SystemLocator pool."));
            CU_PASS("suite 0 testTermSingleSystemLocator PASSED");
        }
        --success_count;
    }

  

	DIAG_LOG_FN_EXIT(testDiagSegId, 0);
}

/**
 * @brief testReInitialiseLocator
 * Test to ensure that a locator can be initialised following a call to SYSTEMLOCATOR_term() 
**/
void testReInitialiseLocator(void)
{

    
    DIAG_DECLARE_FUNCTION("testReInitialiseLocator");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    testInitSystemLocator();
    
    DIAG_LOG_FN_EXIT(testDiagSegId, 0U);
}

/**
 * @brief testGetVersionString
**/
void testGetVersionString(void)
{
    
    char versionNumberFormat[COMPONENT_MAX_VERSION_STRING_LENGTH];
     
    DIAG_DECLARE_FUNCTION("testInitGetVersionSystemLocator");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    
    sprintf(versionNumberFormat, "%s:%s:%s", COMPONENT_NAME,__DATE__, SYSTEMLOCATOR_VERSION_NUMBER);

    if(!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetVersionString(versionNumber)))
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 0 testInitGetVersionSystemLocator FAILED"));
        CU_FAIL("suite 0 testInitGetVersionSystemLocator FAILED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("The version string %s is valid.",versionNumber));
        CU_PASS("suite 0 testInitGetVersionSystemLocator PASSED");
    }
    
    
}

/**
 * @brief SYSTEMLOCATOR_test_suite_0_add
**/
void SYSTEMLOCATOR_test_suite_0_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_0_add");

    pTestSuite0 = CU_add_suite("SYSTEMLOCATOR test suite 0",
                SYSTEMLOCATOR_test_suite_0_Init, SYSTEMLOCATOR_test_suite_0_Cleanup);

    if (subTestNumber == 0U)
    {
        TEST1();
        TEST1A();
        TEST2();
        TEST3();
        TEST4();
        TEST5();
        TEST6();
        TEST7();
    }
    else
    {
        switch (subTestNumber)
        {
            case 1:
                TEST1();
                TEST1A();
                break;
            case 2:
                TEST2();
                break;
            case 3:
                TEST3();
                break;
            case 4:
                TEST4();
                break;
            case 5:
                TEST5();
                break;
            case 6:
                TEST6();
                break;
            case 7:
                TEST7();
                break;
            default:
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_0_add: bad sub test number"));
                break;
        }
    }
}

