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
    SYSTEMLOCATOR test suite 6 - URI PROTOCOL testing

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
#include "systemlocator_test_suite_6.h"

/* @brief Number of threads to try */
#define URI_TEST_NUMBER_THREADS 5U

#define TEST1()  do {(void) CU_add_test(pTestSuite6, "URI: create all valid objects", URI_test1);} while (0)
#define TEST2()  do {(void) CU_add_test(pTestSuite6, "URI: create invalid objects", URI_test2);} while (0)
#define TEST3()  do {(void) CU_add_test(pTestSuite6, "URI: create all valid objects (multiple threads)", URI_test3);} while (0)
#define TEST4()  do {(void) CU_add_test(pTestSuite6, "URI: create invalid objects (multiple threads)", URI_test4);} while (0)
#define TEST5()  do {(void) CU_add_test(pTestSuite6, "URI: set valid properties", URI_test5);} while (0)
#define TEST6()  do {(void) CU_add_test(pTestSuite6, "URI: set invalid properties", URI_test6);} while (0)
#define TEST7()  do {(void) CU_add_test(pTestSuite6, "URI: set valid properties (multiple threads)", URI_test7);} while (0)
#define TEST8()  do {(void) CU_add_test(pTestSuite6, "URI: set invalid properties (multiple threads)", URI_test8);} while (0)
#define TEST9()  do {(void) CU_add_test(pTestSuite6, "URI: set illegal string", URI_test9);} while (0)
#define TEST10() do {(void) CU_add_test(pTestSuite6, "URI: serialize/deserialize", URI_test10);} while (0)
#define TEST11() do {(void) CU_add_test(pTestSuite6, "URI: serialize/deserialize (multiple threads)", URI_test11);} while (0)
#define TEST12() do {(void) CU_add_test(pTestSuite6, "URI: locator clone and compare", URI_test12);} while (0)
#define TEST13() do {(void) CU_add_test(pTestSuite6, "URI: locator clone and compare (multiple threads)", URI_test13);} while (0)
#define TEST14() do {(void) CU_add_test(pTestSuite6, "URI: create locator handle from URI", URI_testCreateHandleFromUri);} while (0)
#define TEST15() do {(void) CU_add_test(pTestSuite6, "URI: create locator handle from URI (multiple threads)", URI_testCreateHandleFromUriM);} while (0)


/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="URI: create all valid objects" function="URI_test1"/>
  *  <TestDescription name="URI: create invalid objects" function="URI_test2"/>
  *  <TestDescription name="URI: create all valid objects (multiple threads)" function="URI_test3"/>
  *  <TestDescription name="URI: create invalid objects (multiple threads)" function="URI_test4"/>
  *  <TestDescription name="URI: set valid properties" function="URI_test5"/>
  *  <TestDescription name="URI: set invalid properties" function="URI_test6"/>
  *  <TestDescription name="URI: set valid properties (multiple threads)" function="URI_test7"/>
  *  <TestDescription name="URI: set invalid properties (multiple threads)" function="URI_test8"/>
  *  <TestDescription name="URI: set illegal string" function="URI_test9"/>
  *  <TestDescription name="URI: serialize/deserialize" function="URI_test10"/>
  *  <TestDescription name="URI: serialize/deserialize (multiple threads)" function="URI_test11"/>
  *  <TestDescription name="URI: locator clone and compare" function="URI_test12"/>
  *  <TestDescription name="URI: locator clone and compare (multiple threads)" function="URI_test13"/>
  *  <TestDescription name="URI: create locator handle from URI" function="URI_testCreateHandleFromUri"/>
  *  <TestDescription name="URI: create locator handle from URI (multiple threads)" function="URI_testCreateHandleFromUriM"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_6[] = {
    { "URI: create all valid objects", URI_test1},
    { "URI: create invalid objects", URI_test2},
    { "URI: create all valid objects (multiple threads)", URI_test3},
    { "URI: create invalid objects (multiple threads)", URI_test4},
    { "URI: set valid properties", URI_test5},
    { "URI: set invalid properties", URI_test6},
    { "URI: set valid properties (multiple threads)", URI_test7},
    { "URI: set invalid properties (multiple threads)", URI_test8},
    { "URI: set illegal string", URI_test9},
    { "URI: serialize/deserialize", URI_test10},
    { "URI: serialize/deserialize (multiple threads)", URI_test11},
    { "URI: locator clone and compare", URI_test12},
    { "URI: locator clone and compare (multiple threads)", URI_test13},
    { "URI: create locator handle from URI", URI_testCreateHandleFromUri},
    { "URI: create locator handle from URI (multiple threads)", URI_testCreateHandleFromUriM},
    CU_TEST_INFO_NULL,
};

static const TEST_SYSTEMLOCATOR_ENTITY uriEntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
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
        true,
        SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE,
        (SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        SYSTEMLOCATOR_VODSERVICE_URI_PREAMBLE""TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_VODSERVICE_URI_PREAMBLE""TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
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
                {SYSTEMLOCATOR_PROPID_S_URI,                   true},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_COLLECTION,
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
        true,
        SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE,
        (SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        TEST_URI_MIN_STRING,
        TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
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
                {SYSTEMLOCATOR_PROPID_S_URI,                   true},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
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
        SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE,
        (SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        SYSTEMLOCATOR_VODASSET_URI_PREAMBLE""TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_VODASSET_URI_PREAMBLE""TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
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
                {SYSTEMLOCATOR_PROPID_S_URI,                   true},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PDL_VOD_ITEM,
        NO_PROPERTIES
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
        true,
        SYSTEMLOCATOR_MAX_SIZE_FILE,
        (SYSTEMLOCATOR_MAX_SIZE_FILE - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        SYSTEMLOCATOR_FILE_URI_PREAMBLE""TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_FILE_URI_PREAMBLE""TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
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
                {SYSTEMLOCATOR_PROPID_S_FILE,                  true},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,
        false,
        SYSTEMLOCATOR_MAX_SIZE_CATALOGUE_ITEM,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_DVB_SI,
        true,
        SYSTEMLOCATOR_MAX_SIZE_DVB_URI_RESOURCE,
        (SYSTEMLOCATOR_MAX_SIZE_FILE - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        SYSTEMLOCATOR_DVB_URI_PREAMBLE""TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_DVB_URI_PREAMBLE""TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,  false},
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
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,               true},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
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
        SYSTEMLOCATOR_TYPE_VFLIST,
        false,
        SYSTEMLOCATOR_MAX_SIZE_VFLIST,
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
    }    
};

CU_pSuite pTestSuite6;

/* initialise the test suite */
static int SYSTEMLOCATOR_test_suite_6_Init(void)
{
    return(0);
}

/* cleanup the test suite */
static int SYSTEMLOCATOR_test_suite_6_Cleanup(void)
{
    return(0);      /* SUCCESS */
}

/**
 * URI: create all valid objects
 *
 * @brief URI_test1
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_98
  *  \li \b REQUIREMENTS 193124 193132 488812 193116 193138 193134
  *  @endif
  *
**/
void URI_test1(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test1");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 1 PASSED"));
        CU_PASS("suite 6 test 1 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 1 FAILED"));
        CU_FAIL("suite 6 test 1 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 1: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * URI: create invalid objects
 *
 * @brief URI_test2
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_99
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test2(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test2");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 2 PASSED"));
        CU_PASS("suite 6 test 2 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 2 FAILED"));
        CU_FAIL("suite 6 test 2 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 2: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: create all valid objects (multiple threads)
 *
 * @brief URI_test3
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_100
  *  \li \b REQUIREMENTS 193138 193155
  *  @endif
  *
**/
void URI_test3(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test3");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(URI_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 3 PASSED"));
        CU_PASS("suite 6 test 3 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 3 FAILED"));
        CU_FAIL("suite 6 test 3 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 3: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: create invalid objects (multiple threads)
 *
 * @brief URI_test4
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_101
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test4(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test4");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(URI_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 4 PASSED"));
        CU_PASS("suite 6 test 4 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 4 FAILED"));
        CU_FAIL("suite 6 test 4 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 4: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: set valid properties
 *
 * @brief URI_test5
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_102
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test5(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test5");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 5 PASSED"));
        CU_PASS("suite 6 test 5 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 5 FAILED"));
        CU_FAIL("suite 6 test 5 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 5: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: set invalid properties
 *
 * @brief URI_test6
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_103
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test6(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test6");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 6 PASSED"));
        CU_PASS("suite 6 test 6 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 6 FAILED"));
        CU_FAIL("suite 6 test 6 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 6: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: set valid properties (multiple threads)
 *
 * @brief URI_test7
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_104
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test7(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test7");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(URI_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 7 PASSED"));
        CU_PASS("suite 6 test 7 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 7 FAILED"));
        CU_FAIL("suite 6 test 7 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 7: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: set invalid properties (multiple threads)
 *
 * @brief URI_test8
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_105
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test8(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test8");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(URI_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 8 PASSED"));
        CU_PASS("suite 6 test 8 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 8 FAILED"));
        CU_FAIL("suite 6 test 8 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 8: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: set illegal string
 *
 * @brief URI_test9
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_106
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test9(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test9");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_ILLEGAL_STRING_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 9 PASSED"));
        CU_PASS("suite 6 test 9 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 9 FAILED"));
        CU_FAIL("suite 6 test 9 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 9: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: serialize/deserialize
 *
 * @brief URI_test10
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_107
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test10(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test10");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 10 PASSED"));
        CU_PASS("suite 6 test 10 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 10 FAILED"));
        CU_FAIL("suite 6 test 10 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 10: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: serialize/deserialize (multiple threads)
 *
 * @brief URI_test11
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_108
  *  \li \b REQUIREMENTS 193138
  *  @endif
  *
**/
void URI_test11(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test11");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(URI_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 11 PASSED"));
        CU_PASS("suite 6 test 11 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 11 FAILED"));
        CU_FAIL("suite 6 test 11 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 11: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * URI: clone and compare
 *
 * @brief URI_test12(void)
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_109
  *  \li \b REQUIREMENTS 193138 193149
  *  @endif
  *
**/
void URI_test12(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test12");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 12 PASSED"));
        CU_PASS("suite 6 test 12 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 12 FAILED"));
        CU_FAIL("suite 6 test 12 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 12: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * URI: locator clone and compare (multiple threads)
 *
 * @brief URI_test13
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_110
  *  \li \b REQUIREMENTS 193138 193149
  *  @endif
  *
**/
void URI_test13 (void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test13");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(URI_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 13 PASSED"));
        CU_PASS("suite 6 test 13 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 test 13 FAILED"));
        CU_FAIL("suite 6 test 13 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 test 13: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * URI: create locator handle from URI
 *
 * @brief URI_testCreateHandleFromUri
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_111
  *  \li \b REQUIREMENTS 193138 193146 193154 133094
  *  @endif
  *
**/
void URI_testCreateHandleFromUri(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUri");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 testCreateHandleFromUri PASSED"));
        CU_PASS("suite 6 testCreateHandleFromUri PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 testCreateHandleFromUri FAILED"));
        CU_FAIL("suite 6 testCreateHandleFromUri FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 testCreateHandleFromUri: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

}

/**
 * URI: create locator handle from URI (multiple threads)
 *
 * @brief URI_testCreateHandleFromUriM
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_112
  *  \li \b REQUIREMENTS 193138 193154 133094
  *  @endif
  *
**/
void URI_testCreateHandleFromUriM(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUriM");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = uriEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(URI_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 6 testCreateHandleFromUriM PASSED"));
        CU_PASS("suite 6 testCreateHandleFromUriM PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 6 testCreateHandleFromUriM FAILED"));
        CU_FAIL("suite 6 testCreateHandleFromUriM FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 6 testCreateHandleFromUriM: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

void SYSTEMLOCATOR_test_suite_6_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_6_add");

    pTestSuite6 = CU_add_suite("SYSTEMLOCATOR test suite 6",
                  SYSTEMLOCATOR_test_suite_6_Init, SYSTEMLOCATOR_test_suite_6_Cleanup);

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
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_6_add: bad sub test number"));
                break;
        }
    }
}

