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
    SYSTEMLOCATOR test suite 7 - BAD PROTOCOL testing

    Change History
    
    Date        Author      Description
    3/5/06      Andy Bolt   Initial version created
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
#include "systemlocator_xsi2.h"
#include "systemlocator_test_common.h"
#include "systemlocator_internal.h"
#include "systemlocator_test_suite_7.h"

/* @brief Number of threads to try */
#define BADP_TEST_NUMBER_THREADS 5U

#define TEST1()  do {(void) CU_add_test(pTestSuite7, "BADP: create all valid objects", BADP_test1);} while(0)
#define TEST2()  do {(void) CU_add_test(pTestSuite7, "BADP: create invalid objects", BADP_test2);} while(0)
#define TEST3()  do {(void) CU_add_test(pTestSuite7, "BADP: create all valid objects (multiple threads)", BADP_test3);} while(0)
#define TEST4()  do {(void) CU_add_test(pTestSuite7, "BADP: create invalid objects (multiple threads)", BADP_test4);} while(0)
#define TEST5()  do {(void) CU_add_test(pTestSuite7, "BADP: set valid properties", BADP_test5);} while(0)
#define TEST6()  do {(void) CU_add_test(pTestSuite7, "BADP: set invalid properties", BADP_test6);} while(0)
#define TEST7()  do {(void) CU_add_test(pTestSuite7, "BADP: set valid properties (multiple threads)", BADP_test7);} while(0)
#define TEST8()  do {(void) CU_add_test(pTestSuite7, "BADP: set invalid properties (multiple threads)", BADP_test8);} while(0)
#define TEST9()  do {(void) CU_add_test(pTestSuite7, "BADP: set illegal string", BADP_test9);} while(0)
#define TEST10() do {(void) CU_add_test(pTestSuite7, "BADP: serialize/deserialize", BADP_test10);} while(0)
#define TEST11() do {(void) CU_add_test(pTestSuite7, "BADP: serialize/deserialize (multiple threads)", BADP_test11);} while(0)
#define TEST12() do {(void) CU_add_test(pTestSuite7, "BADP: locator clone and compare", BADP_test12);} while(0)
#define TEST13() do {(void) CU_add_test(pTestSuite7, "BADP: locator clone and compare (multiple threads)", BADP_test13);} while(0)
#define TEST14() do {(void) CU_add_test(pTestSuite7, "BADP: create locator handle from BADP", BADP_testCreateHandleFromUri);} while(0)
#define TEST15() do {(void) CU_add_test(pTestSuite7, "BADP: create locator handle from BADP (multiple threads)", BADP_testCreateHandleFromUriM);} while(0)

/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="BADP: create all valid objects" function="BADP_test1"/>
  *  <TestDescription name="BADP: create invalid objects" function="BADP_test2"/>
  *  <TestDescription name="BADP: create all valid objects (multiple threads)" function="BADP_test3"/>
  *  <TestDescription name="BADP: create invalid objects (multiple threads)" function="BADP_test4"/>
  *  <TestDescription name="BADP: set valid properties" function="BADP_test5"/>
  *  <TestDescription name="BADP: set invalid properties" function="BADP_test6"/>
  *  <TestDescription name="BADP: set valid properties (multiple threads)" function="BADP_test7"/>
  *  <TestDescription name="BADP: set invalid properties (multiple threads)" function="BADP_test8"/>
  *  <TestDescription name="BADP: set illegal string" function="BADP_test9"/>
  *  <TestDescription name="BADP: serialize/deserialize" function="BADP_test10"/>
  *  <TestDescription name="BADP: serialize/deserialize (multiple threads)" function="BADP_test11"/>
  *  <TestDescription name="BADP: locator clone and compare" function="BADP_test12"/>
  *  <TestDescription name="BADP: locator clone and compare (multiple threads)" function="BADP_test13"/>
  *  <TestDescription name="BADP: create locator handle from URI" function="BADP_testCreateHandleFromUri"/>
  *  <TestDescription name="BADP: create locator handle from URI (multiple threads)" function="BADP_testCreateHandleFromUriM"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_7[] = {
    { "BADP: create all valid objects", BADP_test1},
    { "BADP: create invalid objects", BADP_test2},
    { "BADP: create all valid objects (multiple threads)", BADP_test3},
    { "BADP: create invalid objects (multiple threads)", BADP_test4},
    { "BADP: set valid properties", BADP_test5},
    { "BADP: set invalid properties", BADP_test6},
    { "BADP: set valid properties (multiple threads)", BADP_test7},
    { "BADP: set invalid properties (multiple threads)", BADP_test8},
    { "BADP: set illegal string", BADP_test9},
    { "BADP: serialize/deserialize", BADP_test10},
    { "BADP: serialize/deserialize (multiple threads)", BADP_test11},
    { "BADP: locator clone and compare", BADP_test12},
    { "BADP: locator clone and compare (multiple threads)", BADP_test13},
    { "BADP: create locator handle from BADP", BADP_testCreateHandleFromUri},
    { "BADP: create locator handle from BADP (multiple threads)", BADP_testCreateHandleFromUriM},
    CU_TEST_INFO_NULL,
};

/* @brief Bad protocol id */
#define SYSTEMLOCATOR_PROTOCOL_BADP (SYSTEMLOCATOR_MAX_NUM_PROTOCOL + 1U)

static const TEST_SYSTEMLOCATOR_ENTITY badpEntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
{
    {
        SYSTEMLOCATOR_TYPE_NETWORK,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_TRANSPORT_STREAM,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SERVICE,
        false,
        0U,
        NO_PROPERTIES    
     },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME,
        false,
        0U,
        NO_PROPERTIES    
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
        false,
        0U,
        NO_PROPERTIES    
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
        false,
        0U,
        NO_PROPERTIES    
    },
    {
        SYSTEMLOCATOR_TYPE_COLLECTION_GROUP,
        false,
        SYSTEMLOCATOR_MAX_SIZE_COLLECTION_GROUP,
        NO_PROPERTIES
    },        
    {
        SYSTEMLOCATOR_TYPE_URI_RESOURCE,
        false,
        0U,
        NO_PROPERTIES    
    },
    {
        SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS,
        false,
        0U,
        NO_PROPERTIES   
    },
    {
        SYSTEMLOCATOR_TYPE_CAROUSEL_OBJECT,
        false,
        0U,
        NO_PROPERTIES    
    },
    {
        SYSTEMLOCATOR_TYPE_VOD_ASSET,
        false,
        0U,
        NO_PROPERTIES    
    },
    {
        SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SOFTWARE_COMPONENT,
        false,
        0U,
        NO_PROPERTIES    
    },
    {
        SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_FILE,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_DVB_SI,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SHREC,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_VFILE,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_VFLIST,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_INPUT_CONNECTION,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE_TRACKER,
        false,
        0U,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM,
        false,
        0U,
        NO_PROPERTIES
    }, 
    {
        SYSTEMLOCATOR_TYPE_SERIES,
        false,
        0U,
        NO_PROPERTIES
    }   
};

CU_pSuite pTestSuite7;

/* initialise the test suite */
static int SYSTEMLOCATOR_test_suite_7_Init(void)
{
    return(0);
}

/* cleanup the test suite */
static int SYSTEMLOCATOR_test_suite_7_Cleanup(void)
{

    return(0);      /* SUCCESS */
}

/**
 * BADP: create all valid objects
 * 
 * @brief BADP_test1
**/
void BADP_test1(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test1");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 1 PASSED"));
        CU_PASS("suite 7 test 1 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 1 FAILED"));
        CU_FAIL("suite 7 test 1 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 1: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: create invalid objects 
 *
 * @brief BADP_test2
**/
void BADP_test2(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test2");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 2 PASSED"));
        CU_PASS("suite 7 test 2 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 2 FAILED"));
        CU_FAIL("suite 7 test 2 FAILED");
    }
    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 2: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: create all valid objects (multiple threads)
 *
 * @brief BADP_test3
**/
void BADP_test3(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test3");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(BADP_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 3 PASSED"));
        CU_PASS("suite 7 test 3 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 3 FAILED"));
        CU_FAIL("suite 7 test 3 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 3: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: create invalid objects (multiple threads) 
 *
 * @brief BADP_test4
**/
void BADP_test4(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test4");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(BADP_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 4 PASSED"));
        CU_PASS("suite 7 test 4 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 4 FAILED"));
        CU_FAIL("suite 7 test 4 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 4: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: set valid properties 
 *
 * @brief BADP_test5
**/
void BADP_test5(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test5");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 5 PASSED"));
        CU_PASS("suite 7 test 5 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 5 FAILED"));
        CU_FAIL("suite 7 test 5 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 5: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: set invalid properties
 * 
 * @brief BADP_test6
**/
void BADP_test6(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test6");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 6 PASSED"));
        CU_PASS("suite 7 test 6 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 6 FAILED"));
        CU_FAIL("suite 7 test 6 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 6: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: set valid properties (multiple threads) 
 *
 * @brief BADP_test7
**/
void BADP_test7(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test7");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(BADP_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 7 PASSED"));
        CU_PASS("suite 7 test 7 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 7 FAILED"));
        CU_FAIL("suite 7 test 7 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 7: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: set invalid properties (multiple threads) 
 *
 * @brief BADP_test8
**/
void BADP_test8(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test8");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(BADP_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 8 PASSED"));
        CU_PASS("suite 7 test 6 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 8 FAILED"));
        CU_FAIL("suite 7 test 8 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 8: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: set illegal string 
 *
 * @brief BADP_test9
**/
void BADP_test9(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test9");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_ILLEGAL_STRING_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 9 PASSED"));
        CU_PASS("suite 7 test 9 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 9 FAILED"));
        CU_FAIL("suite 7 test 9 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 9: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: serialize/deserialize 
 *
 * @brief BADP_test10
**/
void BADP_test10(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test10");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 10 PASSED"));
        CU_PASS("suite 7 test 10 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 10 FAILED"));
        CU_FAIL("suite 7 test 10 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 10: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: serialize/deserialize (multiple threads) 
 *
 * @brief BADP_test11
**/
void BADP_test11(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test11");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(BADP_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 11 PASSED"));
        CU_PASS("suite 7 test 11 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 11 FAILED"));
        CU_FAIL("suite 7 test 11 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 11: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

 
/**
 * BADP: clone and compare
 *
 * @brief BADP_test12(void)
**/
void BADP_test12(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test12");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 12 PASSED"));
        CU_PASS("suite 7 test 12 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 12 FAILED"));
        CU_FAIL("suite 7 test 12 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 12: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BADP: locator clone and compare (multiple threads)
 *
 * @brief BADP_test13
**/
void BADP_test13 (void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test13");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_BADP;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(BADP_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 13 PASSED"));
        CU_PASS("suite 7 test 13 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 test 13 FAILED"));
        CU_FAIL("suite 7 test 13 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 test 13: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}
 

/**
 * BADP: create locator handle from URI 
 *
 * @brief BADP_testCreateHandleFromUri
**/
void BADP_testCreateHandleFromUri(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUri");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_XSI;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 testCreateHandleFromUri PASSED"));
        CU_PASS("suite 7 testCreateHandleFromUri PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 testCreateHandleFromUri FAILED"));
        CU_FAIL("suite 7 testCreateHandleFromUri FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 testCreateHandleFromUri: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

}

/**
 * BADP: create locator handle from URI (multiple threads)
 * 
 * @brief BADP_testCreateHandleFromUriM
**/
void BADP_testCreateHandleFromUriM(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUriM");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_XSI;
    param1.pEntityList = badpEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(BADP_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 7 testCreateHandleFromUriM PASSED"));
        CU_PASS("suite 7 testCreateHandleFromUriM PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 7 testCreateHandleFromUriM FAILED"));
        CU_FAIL("suite 7 testCreateHandleFromUriM FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 7 testCreateHandleFromUriM: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

void SYSTEMLOCATOR_test_suite_7_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_7_add");

    pTestSuite7 = CU_add_suite("SYSTEMLOCATOR test suite 7",
                  SYSTEMLOCATOR_test_suite_7_Init, SYSTEMLOCATOR_test_suite_7_Cleanup);

    if (subTestNumber == 0U)
    {
        TEST1();
        TEST2();
        TEST3();
        TEST4();
        TEST5();
        TEST6();
        TEST7();
        TEST8();
        TEST9();
        TEST10(); 
        TEST11(); 
        TEST12();
        TEST13();
        TEST14();
        TEST15();
 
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
            case 8:
                TEST8();
                break;
            case 9:
                TEST9();
                break;
            case 10:
                TEST10(); 
                break;
            case 11:
                TEST11(); 
                break;
            case 12:
                TEST12();
                break;
            case 13:
                TEST13();
                break;
            case 14:
                TEST14();
                break;
            case 15:
                TEST15();
                break; 
            default:
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_7_add: bad sub test number"));
                break;
        }
    }
}

