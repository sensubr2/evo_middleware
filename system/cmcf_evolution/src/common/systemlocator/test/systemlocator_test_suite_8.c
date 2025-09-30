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
    SYSTEMLOCATOR test suite 8 - GENERIC API function testing

    Change History
    
    Date        Author      Description
    4/5/06      Andy Bolt   Initial version created
    8/5/06      Andy Bolt   Moved test3, verifyLocator(), to test suite 0
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <CUnit.h>
#include <unistd.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */

#include "system_common.h"

#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include "systemlocator_test_common.h"
#include "systemlocator_internal.h"
#include "systemlocator_test_suite_8.h"

#define TEST1() do {(void) CU_add_test(pTestSuite8, "GENERIC: try to delete an invalid handle", GENERIC_test1);} while(0)
#define TEST2() do {(void) CU_add_test(pTestSuite8, "GENERIC: try to get/set from an invalid handle", GENERIC_test2);} while(0)
#define TEST4() do {(void) CU_add_test(pTestSuite8, "GENERIC: test SYSTEMLOCATOR_GetType()", GENERIC_test4);} while(0)
#define TEST5() do {(void) CU_add_test(pTestSuite8, "GENERIC: test SYSTEMLOCATOR_GetProtocol()", GENERIC_test5);} while(0)
#define TEST6() do {(void) CU_add_test(pTestSuite8, "GENERIC: test null parameters", GENERIC_nullParamTests);} while(0)

/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="GENERIC: try to delete an invalid handle" function="GENERIC_test1"/>
  *  <TestDescription name="GENERIC: try to get/set from an invalid handle" function="GENERIC_test2"/>
  *  <TestDescription name="GENERIC: test SYSTEMLOCATOR_GetType()" function="GENERIC_test4"/>
  *  <TestDescription name="GENERIC: test SYSTEMLOCATOR_GetProtocol()" function="GENERIC_test5"/>
  *  <TestDescription name="GENERIC: test null parameters" function="GENERIC_nullParamTests"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_8[] = {
    { "GENERIC: try to delete an invalid handle", GENERIC_test1},
    { "GENERIC: try to get/set from an invalid handle", GENERIC_test2},
    { "GENERIC: test SYSTEMLOCATOR_GetType()", GENERIC_test4},
    { "GENERIC: test SYSTEMLOCATOR_GetProtocol()", GENERIC_test5},
    { "GENERIC: test null parameters", GENERIC_nullParamTests},
    CU_TEST_INFO_NULL,
};

CU_pSuite pTestSuite8;

/* initialise the Test Suite */
static int SYSTEMLOCATOR_test_suite_8_Init(void)
{
    return(0);
}

/* cleanup the Test Suite */
static int SYSTEMLOCATOR_test_suite_8_Cleanup(void)
{
    return(0);      /* SUCCESS */
}

/**
 * test1: try to delete an invalid handle
 *
 * @brief GENERIC_test1
**/
void GENERIC_test1(void)
{
    SYSTEMLOCATOR_Handle handle = 0U;
    DIAG_DECLARE_FUNCTION("test1");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
        
    if (SYSTEMLOCATOR_Delete(handle) == SYSTEMLOCATOR_STATUS_OK) 
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 1 FAILED should not be able to delete a NULL handle"));
        CU_FAIL("suite 8 test 1 FAILED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 1 PASSED could not delete invalid handle"));
        CU_PASS("suite 8 test 1 PASSED");
    }
    
    DIAG_LOG_FN_EXIT(testDiagSegId, 0);
}

/**
 * test2: try to get/set from an invalid handle
 *
 * @brief GENERIC_test2
**/
void GENERIC_test2(void)
{
    uint32_t retVal = 1U;
    SYSTEMLOCATOR_Handle handle = 0U;
    SYSTEMLOCATOR_Protocol protocol;
    SYSTEMLOCATOR_Type type;
    DIAG_DECLARE_FUNCTION("test2");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        if (SYSTEMLOCATOR_GetProtocol(handle, &protocol) == SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_INFO(testDiagSegId, ("ERROR: should not be able to get protocol for null locator"));
            break;
        }

        if (SYSTEMLOCATOR_GetType(handle, &type) == SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_INFO(testDiagSegId, ("ERROR: should not be able to get type for null locator"));
            break;
        }

        /* all tests passed */
        retVal = 0U;
        break;
    }
    while (0);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 2 PASSED"));
        CU_PASS("suite 8 test 2 PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 2 FAILED"));
        CU_FAIL("suite 8 test 2 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("Suite 8 Test 2: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * test4: test SYSTEMLOCATOR_GetType()
 *
 * @brief GENERIC_test4
**/
void GENERIC_test4(void)
{
    uint32_t retVal = 1U;
    SYSTEMLOCATOR_Handle handle;
    SYSTEMLOCATOR_Type   type; 
    DIAG_DECLARE_FUNCTION("test4");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        handle = 0U;
        if (SYSTEMLOCATOR_GetType(handle, &type) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("ERROR: should not be able get type for NULL handle"));
            break;
        }
    
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB,
                                      SYSTEMLOCATOR_TYPE_NETWORK,
                                      &handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("ERROR: can not create empty locator"));
            break;
        }
        
        if (SYSTEMLOCATOR_GetType(handle, NULL) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("ERROR: should not be able get type for NULL type"));
            break;
        }

        /* now delete the locator */

        if (SYSTEMLOCATOR_Delete(handle) != SYSTEMLOCATOR_STATUS_OK)

        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ERROR: CAN NOT DELETE locator handle 0x%x", 
                           (int)handle));
            break;
        }

        /* all tests passed */
        retVal = 0U;
        break;
    }
    while (0);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 4 PASSED"));
        CU_PASS("suite 8 test 4 PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 4 FAILED"));
        CU_FAIL("suite 8 test 4 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("Suite 8 Test 4: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * test5: test SYSTEMLOCATOR_GetProtocol()
 *
 * @brief GENERIC_test5
**/
void GENERIC_test5(void)
{
    uint32_t retVal = 1U;
    SYSTEMLOCATOR_Handle handle;
    SYSTEMLOCATOR_Protocol protocol;
    DIAG_DECLARE_FUNCTION("test5");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        handle = 0U;
        if (SYSTEMLOCATOR_GetProtocol(handle, &protocol) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("ERROR: should not be able get type for NULL handle"));
            break;
        }
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB,
                                      SYSTEMLOCATOR_TYPE_NETWORK,
                                      &handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("ERROR: can not create empty locator"));
            break;
        }
        
        if (SYSTEMLOCATOR_GetProtocol(handle, NULL) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("ERROR: should not be able get type for NULL protocol"));
            break;
        }

        /* now delete the locator */
        if (SYSTEMLOCATOR_Delete(handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ERROR: CAN NOT DELETE locator handle 0x%x", 
                           (int)handle));
            break;
        }

        /* all tests passed */
        retVal = 0U;
        break;
    }
    while (0);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 5 PASSED"));
        CU_PASS("suite 8 test 5 PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 test 5 FAILED"));
        CU_FAIL("suite 8 test 5 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("Suite 8 Test 5: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * test nullParamTests()
 *
 * @brief GENERIC_nullParamTests
**/
void GENERIC_nullParamTests(void)
{
    int retVal = 0;
    SYSTEMLOCATOR_Handle handle = 0U;
    DIAG_DECLARE_FUNCTION("nullParamTests");

    do
    {
        if (SYSTEMLOCATOR_Create(NULL, NULL) 
                                != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_Create() should have failed"));
            retVal = 1;
            break;
        }

        if (SYSTEMLOCATOR_GetSize(handle, NULL) 
                                != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_GetSize() should have failed"));
            retVal = 1;
            break;
        }

        if (SYSTEMLOCATOR_GetURI(handle, 0U, NULL) 
                                != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_GetURI() should have failed"));
            retVal = 1;
            break;
        }

    }
    while (0);

    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 nullParamTests PASSED"));
        CU_PASS("suite 8 nullParamTests PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 8 nullParamTests FAILED"));
        CU_FAIL("suite 8 nullParamTests FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 8 nullParamTests: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, ("suite 8 nullParamTests"));
}

void SYSTEMLOCATOR_test_suite_8_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_8_add");

    pTestSuite8 = CU_add_suite("SYSTEMLOCATOR test suite 8",
                SYSTEMLOCATOR_test_suite_8_Init, SYSTEMLOCATOR_test_suite_8_Cleanup);

    if (subTestNumber == 0U)
    {
        TEST1();
        TEST2();
        TEST4();
        TEST5();
        TEST6();
    }
    else
    {
        switch (subTestNumber)
        {
            case 1:
                TEST1();
                break;
            case 2:
                TEST2();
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
            default:
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_1_add: bad sub test number"));
                break;
        }
    }
}

