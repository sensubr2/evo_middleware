/*
    Copyright (c) NDS Limited 2010
     
    P R O P R I E T A R Y & C O N F I D E N T I A L
     
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <CUnit.h>
#include <unistd.h>
#include <stdint.h> 
#include "system_common.h"

#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include "systemlocator_xsi2.h"
#include "systemlocator_test_common.h"
#include "systemlocator_internal.h"
#include "systemlocator_test_suite_headend.h"


/* @brief Number of threads to try */
#define HEADEND_TEST_NUMBER_THREADS 5u

#define TEST1()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: create all valid objects", HEADEND_test1);} while (0)
#define TEST2()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: create invalid objects", HEADEND_test2);} while (0)
#define TEST3()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: create all valid objects (multiple threads)", HEADEND_test3);} while (0)
#define TEST4()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: create invalid objects (multiple threads)", HEADEND_test4);} while (0)
#define TEST5()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: set valid properties", HEADEND_test5);} while (0)
#define TEST6()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: set invalid properties", HEADEND_test6);} while (0)
#define TEST7()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: set valid properties (multiple threads)", HEADEND_test7);} while (0)
#define TEST8()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: set invalid properties (multiple threads)", HEADEND_test8);} while (0)
#define TEST9()  do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: set illegal string", HEADEND_test9);} while (0)
#define TEST10() do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: serialize/deserialize", HEADEND_test10);} while (0)
#define TEST11() do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: serialize/deserialize (multiple threads)", HEADEND_test11);} while (0)
#define TEST12() do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: locator clone and compare", HEADEND_test12);} while (0)
#define TEST13() do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: locator clone and compare (multiple threads)", HEADEND_test13);} while (0)
#define TEST14() do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: create locator handle from URI", HEADEND_testCreateHandleFromUri);} while (0)
#define TEST15() do {(void) CU_add_test(pTestSuiteHeadend, "HEADEND: create locator handle from URI (multiple threads)", HEADEND_testCreateHandleFromUriM);} while (0)

/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="HEADEND: create all valid objects" function="HEADEND_test1"/>
  *  <TestDescription name="HEADEND: create invalid objects" function="HEADEND_test2"/>
  *  <TestDescription name="HEADEND: create all valid objects (multiple threads)" function="HEADEND_test3"/>
  *  <TestDescription name="HEADEND: create invalid objects (multiple threads)" function="HEADEND_test4"/>
  *  <TestDescription name="HEADEND: set valid properties" function="HEADEND_test5"/>
  *  <TestDescription name="HEADEND: set invalid properties" function="HEADEND_test6"/>
  *  <TestDescription name="HEADEND: set valid properties (multiple threads)" function="HEADEND_test7"/>
  *  <TestDescription name="HEADEND: set invalid properties (multiple threads)" function="HEADEND_test8"/>
  *  <TestDescription name="HEADEND: set illegal string" function="HEADEND_test9"/>
  *  <TestDescription name="HEADEND: serialize/deserialize" function="HEADEND_test10"/>
  *  <TestDescription name="HEADEND: serialize/deserialize (multiple threads)" function="HEADEND_test11"/>
  *  <TestDescription name="HEADEND: locator clone and compare" function="HEADEND_test12"/>
  *  <TestDescription name="HEADEND: locator clone and compare (multiple threads)" function="HEADEND_test13"/>
  *  <TestDescription name="HEADEND: create locator handle from URI" function="HEADEND_testCreateHandleFromUri"/>
  *  <TestDescription name="HEADEND: create locator handle from URI (multiple threads)" function="HEADEND_testCreateHandleFromUriM"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_headend[] = {
    { "HEADEND: create all valid objects", HEADEND_test1},
    { "HEADEND: create invalid objects", HEADEND_test2},
    { "HEADEND: create all valid objects (multiple threads)", HEADEND_test3},
    { "HEADEND: create invalid objects (multiple threads)", HEADEND_test4},
    { "HEADEND: set valid properties", HEADEND_test5},
    { "HEADEND: set invalid properties", HEADEND_test6},
    { "HEADEND: set valid properties (multiple threads)", HEADEND_test7},
    { "HEADEND: set invalid properties (multiple threads)", HEADEND_test8},
    { "HEADEND: set illegal string", HEADEND_test9},
    { "HEADEND: serialize/deserialize", HEADEND_test10},
    { "HEADEND: serialize/deserialize (multiple threads)", HEADEND_test11},
    { "HEADEND: locator clone and compare", HEADEND_test12},
    { "HEADEND: locator clone and compare (multiple threads)", HEADEND_test13},
    { "HEADEND: create locator handle from URI", HEADEND_testCreateHandleFromUri},
    { "HEADEND: create locator handle from URI (multiple threads)", HEADEND_testCreateHandleFromUriM},
    CU_TEST_INFO_NULL,
};

static const TEST_SYSTEMLOCATOR_ENTITY headendEntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
{
    {
        SYSTEMLOCATOR_TYPE_NETWORK,
        false,
        SYSTEMLOCATOR_MAX_SIZE_NETWORK,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_TRANSPORT_STREAM,
        false,
        SYSTEMLOCATOR_MAX_SIZE_TRANSPORT_STREAM,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SERVICE,
        false,
        SYSTEMLOCATOR_MAX_SIZE_SERVICE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PDL_VOD_ITEM_HEADEND_PROTOCOL,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"9:17:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"9:17:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING,
        {2U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID , false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,           false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,  false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false},
                {SYSTEMLOCATOR_PROPID_S_CRID_URI,             false},
                {SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_ENTITLEMENT_VOD_ASSET_ID,false},
                {SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_CONTENT_ID,           true},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          true}
            }
        }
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
        SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS,
        false,
        SYSTEMLOCATOR_MAX_SIZE_SERVICE_COMPONENTS,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_CAROUSEL_OBJECT,
        false,
        SYSTEMLOCATOR_MAX_SIZE_CAROUSEL_OBJECT,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_VOD_ASSET,
        true,
        SYSTEMLOCATOR_MAX_SIZE_VOD_ASSET,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"9:B:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"9:B:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING,
        {2U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID , false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,           false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,  false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false},
                {SYSTEMLOCATOR_PROPID_S_CRID_URI,             false},
                {SYSTEMLOCATOR_PROPID_S_IMI_URI,              false},
                {SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_ENTITLEMENT_VOD_ASSET_ID,false},
                {SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_CONTENT_ID, true},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID, true}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_PDL_CLASSIFICATION_ITEM,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PDL_CLASSIFICATION_ITEM,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"9:1B:"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"9:1B:"TEST_URI_MAX_NUM_STRING,
        {1U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID , false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,           false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,  false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false},
                {SYSTEMLOCATOR_PROPID_S_CRID_URI,             false},
                {SYSTEMLOCATOR_PROPID_S_IMI_URI,              false},
                {SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_ENTITLEMENT_VOD_ASSET_ID,false},
                {SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_CONTENT_ID,           false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID,    true}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_SOFTWARE_COMPONENT,
        false,
        SYSTEMLOCATOR_MAX_SIZE_SOFTWARE_COMPONENT,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION,
        false,
        SYSTEMLOCATOR_MAX_SIZE_OUTPUT_CONNECTION,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT,
        false,
        SYSTEMLOCATOR_MAX_SIZE_NETWORK,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_FILE,
        false,
        SYSTEMLOCATOR_MAX_SIZE_FILE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,
        false,
        SYSTEMLOCATOR_MAX_SIZE_CATALOGUE_ITEM,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_DVB_SI,
        false,
        SYSTEMLOCATOR_MAX_SIZE_DVB_URI_RESOURCE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SHREC,
        false,
        SYSTEMLOCATOR_MAX_SIZE_SHREC,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_VFILE,
        false,
        SYSTEMLOCATOR_MAX_SIZE_VFILE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_INPUT_CONNECTION,
        false,
        SYSTEMLOCATOR_MAX_SIZE_INPUT_CONNECTION,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE_TRACKER,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE_TRACKER,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PUSH_VOD_ITEM,
        NO_PROPERTIES
    }, 
    {
        SYSTEMLOCATOR_TYPE_SERIES,
        false,
        SYSTEMLOCATOR_MAX_SIZE_SERIES,
        NO_PROPERTIES
    },
};

CU_pSuite pTestSuiteHeadend;

/* initialise the test suite */
static int SYSTEMLOCATOR_test_suite_headend_Init(void)
{
    return(0);
}

/* cleanup the test suite */
static int SYSTEMLOCATOR_test_suite_headend_Cleanup(void)
{
    return(0);      /* SUCCESS */
}

/**
 * HEADEND: create all valid objects
 * 
 * @brief HEADEND_test1
  *
  *
  *
**/
void HEADEND_test1(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test1");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 1 PASSED"));
        CU_PASS("suite HEADEND test 1 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 1 FAILED"));
        CU_FAIL("suite HEADEND test 1 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 1: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: create invalid objects 
 *
 * @brief HEADEND_test2
  *
  *
  *
**/
void HEADEND_test2(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test2");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out invalid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 2 PASSED"));
        CU_PASS("suite HEADEND test 2 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 2 FAILED"));
        CU_FAIL("suite HEADEND test 2 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 2: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: create all valid objects (multiple threads)
 *
 * @brief HEADEND_test3
  *
  *
  *
**/
void HEADEND_test3(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test3");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(HEADEND_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 3 PASSED"));
        CU_PASS("suite HEADEND test 3 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 3 FAILED"));
        CU_FAIL("suite HEADEND test 3 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 3: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: create invalid objects (multiple threads) 
 *
 * @brief HEADEND_test4
  *
  *
  *
**/
void HEADEND_test4(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test4");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(HEADEND_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 4 PASSED"));
        CU_PASS("suite HEADEND test 4 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 4 FAILED"));
        CU_FAIL("suite HEADEND test 4 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 4: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: set valid properties 
 *
 * @brief HEADEND_test5
  *
  *
  *
**/
void HEADEND_test5(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test5");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
     
    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 5 PASSED"));
        CU_PASS("suite HEADEND test 5 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 5 FAILED"));
        CU_FAIL("suite HEADEND test 5 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 5: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: set invalid properties
 * 
 * @brief HEADEND_test6
  *
  *
  *
**/
void HEADEND_test6(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test6");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 6 PASSED"));
        CU_PASS("suite HEADEND test 6 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 6 FAILED"));
        CU_FAIL("suite HEADEND test 6 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 6: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: set valid properties (multiple threads) 
 *
 * @brief HEADEND_test7
  *
  *
  *
**/
void HEADEND_test7(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test7");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(HEADEND_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 7 PASSED"));
        CU_PASS("suite HEADEND test 7 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 7 FAILED"));
        CU_FAIL("suite HEADEND test 7 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 7: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: set invalid properties (multiple threads) 
 *
 * @brief HEADEND_test8
  *
  *
  *
**/
void HEADEND_test8(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test8");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(HEADEND_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 8 PASSED"));
        CU_PASS("suite HEADEND test 8 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 8 FAILED"));
        CU_FAIL("suite HEADEND test 8 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 8: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: set illegal string 
 *
 * @brief HEADEND_test9
  *
  *
  *
**/
void HEADEND_test9(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test9");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_ILLEGAL_STRING_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 9 PASSED"));
        CU_PASS("suite HEADEND test 9 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 9 FAILED"));
        CU_FAIL("suite HEADEND test 9 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 9: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: serialize/deserialize 
 *
 * @brief HEADEND_test10
  *
  *
  *
**/
void HEADEND_test10(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test10");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 10 PASSED"));
        CU_PASS("suite HEADEND test 10 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 10 FAILED"));
        CU_FAIL("suite HEADEND test 10 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 10: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: serialize/deserialize (multiple threads) 
 *
 * @brief HEADEND_test11
  *
  *
  *
**/
void HEADEND_test11(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test11");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(HEADEND_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 11 PASSED"));
        CU_PASS("suite HEADEND test 11 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 11 FAILED"));
        CU_FAIL("suite HEADEND test 11 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 11: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * HEADEND: clone and compare
 *
 * @brief HEADEND_test12(void)
  *
  *
  *
**/
void HEADEND_test12(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test12");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 12 PASSED"));
        CU_PASS("suite HEADEND test 12 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 12 FAILED"));
        CU_FAIL("suite HEADEND test 12 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 12: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * HEADEND: locator clone and compare (multiple threads)
 *
 * @brief HEADEND_test13
  *
  *
  *
**/
void HEADEND_test13 (void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_test13");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(HEADEND_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 13 PASSED"));
        CU_PASS("suite HEADEND test 13 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND test 13 FAILED"));
        CU_FAIL("suite HEADEND test 13 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND test 13: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * HEADEND: create locator handle from URI 
 *
 * @brief HEADEND_testCreateHandleFromUri
  *
  *
  *
**/
void HEADEND_testCreateHandleFromUri(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_testCreateHandleFromUri");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND testCreateHandleFromUri PASSED"));
        CU_PASS("suite HEADEND testCreateHandleFromUri PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND testCreateHandleFromUri FAILED"));
        CU_FAIL("suite HEADEND testCreateHandleFromUri FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND testCreateHandleFromUri: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

}

/**
 * HEADEND: create locator handle from URI (multiple threads)
 * 
 * @brief HEADEND_testCreateHandleFromUriM
  *
  *
  *
**/
void HEADEND_testCreateHandleFromUriM(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("HEADEND_testCreateHandleFromUriM");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC;
    param1.pEntityList = headendEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;
    
    retVal = startThreads(HEADEND_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND testCreateHandleFromUriM PASSED"));
        CU_PASS("suite HEADEND testCreateHandleFromUriM PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite HEADEND testCreateHandleFromUriM FAILED"));
        CU_FAIL("suite HEADEND testCreateHandleFromUriM FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite HEADEND testCreateHandleFromUriM: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

void SYSTEMLOCATOR_test_suite_headend_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_headend_add");

    pTestSuiteHeadend = CU_add_suite("SYSTEMLOCATOR test suite HEADEND",
                  SYSTEMLOCATOR_test_suite_headend_Init, SYSTEMLOCATOR_test_suite_headend_Cleanup);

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
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_headend_add: bad sub test number"));
                break;
        }
    }
}

