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
    SYSTEMLOCATOR test suite 9 - Unit Testing

    Change History
    
    Date        Author      Description
    31/5/06     Andy Bolt   Created by renaming test_suite_0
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
#include "systemlocator_uri.h"
#include "systemlocator_internal.h"
#include "systemlocator_test_suite_9.h"

#define TEST1() do {(void) CU_add_test(pTestSuite9, "UNIT: test SYSTEMLOCATOR_verifyLocator()", test_SYSTEMLOCATOR_verifyLocator);} while (0)
#define TEST2() do {(void) CU_add_test(pTestSuite9, "GENERIC: test null parameters", GENERIC_URI_nullParamTests);} while (0)
    
/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="UNIT: test SYSTEMLOCATOR_verifyLocator()" function="test_SYSTEMLOCATOR_verifyLocator"/>
  *  <TestDescription name="GENERIC: test null parameters" function="GENERIC_URI_nullParamTests"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_9[] = {
    { "UNIT: test SYSTEMLOCATOR_verifyLocator()", test_SYSTEMLOCATOR_verifyLocator},
    { "GENERIC: test null parameters", GENERIC_URI_nullParamTests},
    CU_TEST_INFO_NULL,
};

CU_pSuite pTestSuite9;

/* initialise the Test Suite */
static int SYSTEMLOCATOR_test_suite_9_Init(void)
{
    return(0);
}

/* cleanup the Test Suite */
static int SYSTEMLOCATOR_test_suite_9_Cleanup(void)
{

    return(0);      /* SUCCESS */
}

/**
 * test_SYSTEMLOCATOR_verifyLocator: test SYSTEMLOCATOR_verifyLocator()
 *
 * @brief test_SYSTEMLOCATOR_verifyLocator
**/
void test_SYSTEMLOCATOR_verifyLocator(void)
{
#if 0
    int retVal = 1;
    
#ifndef SYSTEMLOCATOR_RELEASE_BUILD  
    uint8_t       bufferAddress[3];
#endif

    DIAG_DECLARE_FUNCTION("test_SYSTEMLOCATOR_verifyLocator");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
    
#ifndef SYSTEMLOCATOR_RELEASE_BUILD   
        if (SYSTEMLOCATOR_verifyLocator(NULL) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("ERROR: should not be able to verify NULL locator"));
            break;
        }

        bufferAddress[SYSTEMLOCATOR_VERSION_OFFSET] = (SYSTEMLOCATOR_VERSION + 1U);
        if (SYSTEMLOCATOR_verifyLocator(bufferAddress) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ERROR: should not be able to verify locator with ver  %d",
                            (SYSTEMLOCATOR_VERSION + 1)));
            break;
        }

        bufferAddress[SYSTEMLOCATOR_VERSION_OFFSET] = SYSTEMLOCATOR_VERSION;
        bufferAddress[SYSTEMLOCATOR_PROTOCOL_OFFSET] = 0U;
        if (SYSTEMLOCATOR_verifyLocator(bufferAddress) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ERROR: should not be able to verify locator with protocol = %d",
                            0));
            break;
        }

        bufferAddress[SYSTEMLOCATOR_VERSION_OFFSET] = SYSTEMLOCATOR_VERSION;
        bufferAddress[SYSTEMLOCATOR_PROTOCOL_OFFSET] = (SYSTEMLOCATOR_MAX_NUM_PROTOCOL + 1U);
        if (SYSTEMLOCATOR_verifyLocator(bufferAddress) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ERROR: should not be able to verify locator with protocol = %d",
                            (SYSTEMLOCATOR_MAX_NUM_PROTOCOL + 1)));
            break;
        }

        bufferAddress[SYSTEMLOCATOR_VERSION_OFFSET] = SYSTEMLOCATOR_VERSION;
        bufferAddress[SYSTEMLOCATOR_PROTOCOL_OFFSET] = 1U;
        bufferAddress[SYSTEMLOCATOR_OBJ_TYPE_OFFSET] = 0U;
        if (SYSTEMLOCATOR_verifyLocator(bufferAddress) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ERROR: should not be able to verify locator with type = %d",
                            0));
            break;
        }

        bufferAddress[SYSTEMLOCATOR_VERSION_OFFSET] = SYSTEMLOCATOR_VERSION;
        bufferAddress[SYSTEMLOCATOR_PROTOCOL_OFFSET] = 1U;
        bufferAddress[SYSTEMLOCATOR_OBJ_TYPE_OFFSET] = (SYSTEMLOCATOR_MAX_NUM_OBJECTS + 1U);
        if (SYSTEMLOCATOR_verifyLocator(bufferAddress) != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ERROR: should not be able to verify locator with type = %d",
                            (SYSTEMLOCATOR_MAX_NUM_OBJECTS + 1)));
            break;
        }
        
#endif

        /* all tests passed */
        retVal = 0;
        break;
    }
    while (0);
    
    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 9 test_SYSTEMLOCATOR_verifyLocator PASSED"));
        CU_PASS("suite 9 test_SYSTEMLOCATOR_verifyLocator PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 9 test_SYSTEMLOCATOR_verifyLocator FAILED"));
        CU_FAIL("suite 9 test_SYSTEMLOCATOR_verifyLocator FAILED");
    }
    DIAG_LOG_RETURN(testDiagSegId, ("suite 9 test_SYSTEMLOCATOR_verifyLocator: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
#endif
}

/**
 * test nullParamTests()
 *
 * @brief GENERIC_nullParamTests
**/
void GENERIC_URI_nullParamTests(void)
{
    int retVal = 0;
    uint8_t string[32] = {0U};
    uint32_t bufferLength;
    DIAG_DECLARE_FUNCTION("nullParamTests");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        if (SYSTEMLOCATOR_DecodeURIString(NULL, 0U, NULL, 0U) 
                                != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_DecodeURIString() (1) should have failed"));
            retVal = 1;
            break;
        }

        if (SYSTEMLOCATOR_DecodeURIString(string, 32U, NULL, 0U) 
                                != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_DecodeURIString() (2) should have failed"));
            retVal = 1;
            break;
        }

        if (SYSTEMLOCATOR_GetURIEncodedStringSize(NULL, 0U, NULL) 
                                != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_GetURIEncodedStringSize() (1) should have failed"));
            retVal = 1;
            break;
        }

        if (SYSTEMLOCATOR_GetURIEncodedStringSize(string, 32U, NULL) 
                                != SYSTEMLOCATOR_STATUS_FAILED)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_GetURIEncodedStringSize() (2) should have failed"));
            retVal = 1;
            break;
        }
        
        bufferLength = 0U;

        if (SYSTEMLOCATOR_EncodeStringAsURI(NULL, 0U, NULL, &bufferLength) 
                                != NULL)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_EncodeStringAsURI() (1) should have failed"));
            retVal = 1;
            break;
        }

        bufferLength = 0U;

        if (SYSTEMLOCATOR_EncodeStringAsURI(string, 32U, NULL, &bufferLength) 
                                != NULL)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("nullParamTests SYSTEMLOCATOR_EncodeStringAsURI() (2) should have failed"));
            retVal = 1;
            break;
        }

    }
    while (0);

    if (retVal == 0)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 9 nullParamTests PASSED"));
        CU_PASS("suite 9 nullParamTests PASSED");
    }
    else
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 9 nullParamTests FAILED"));
        CU_FAIL("suite 9 nullParamTests FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 9 nullParamTests: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

void SYSTEMLOCATOR_test_suite_9_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_9_add");

    pTestSuite9 = CU_add_suite("SYSTEMLOCATOR test suite 9",
                SYSTEMLOCATOR_test_suite_9_Init, SYSTEMLOCATOR_test_suite_9_Cleanup);

    if (subTestNumber == 0U)
    {
        TEST1();
        TEST2();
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
            default:
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_9_add: bad sub test number"));
                break;
        }
    }
}

