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
    SYSTEMLOCATOR test suite 5 - LOCAL PROTOCOL testing

    Change History

    Date         Author      Description
    10/5/06      Andy Bolt   Initial version created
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
#include "systemlocator_test_suite_5.h"

/* @brief Number of threads to try */
#define LOCAL_TEST_NUMBER_THREADS 5U

#define TEST1()  do {(void) CU_add_test(pTestSuite5, "LOCAL: create all valid objects", LOCAL_test1);} while (0)
#define TEST2()  do {(void) CU_add_test(pTestSuite5, "LOCAL: create invalid objects", LOCAL_test2);} while (0)
#define TEST3()  do {(void) CU_add_test(pTestSuite5, "LOCAL: create all valid objects (multiple threads)", LOCAL_test3);} while (0)
#define TEST4()  do {(void) CU_add_test(pTestSuite5, "LOCAL: create invalid objects (multiple threads)", LOCAL_test4);} while (0)
#define TEST5()  do {(void) CU_add_test(pTestSuite5, "LOCAL: set valid properties", LOCAL_test5);} while (0)
#define TEST6()  do {(void) CU_add_test(pTestSuite5, "LOCAL: set invalid properties", LOCAL_test6);} while (0)
#define TEST7()  do {(void) CU_add_test(pTestSuite5, "LOCAL: set valid properties (multiple threads)", LOCAL_test7);} while (0)
#define TEST8()  do {(void) CU_add_test(pTestSuite5, "LOCAL: set invalid properties (multiple threads)", LOCAL_test8);} while (0)
#define TEST9()  do {(void) CU_add_test(pTestSuite5, "LOCAL: set illegal string", LOCAL_test9);} while (0)
#define TEST10() do {(void) CU_add_test(pTestSuite5, "LOCAL: serialize/deserialize", LOCAL_test10);} while (0)
#define TEST11() do {(void) CU_add_test(pTestSuite5, "LOCAL: serialize/deserialize (multiple threads)", LOCAL_test11);} while (0)
#define TEST12() do {(void) CU_add_test(pTestSuite5, "LOCAL: locator clone and compare", LOCAL_test12);} while (0)
#define TEST13() do {(void) CU_add_test(pTestSuite5, "LOCAL: locator clone and compare (multiple threads)", LOCAL_test13);} while (0)
#define TEST14() do {(void) CU_add_test(pTestSuite5, "LOCAL: create locator handle from URI", LOCAL_testCreateHandleFromUri);} while (0)
#define TEST15() do {(void) CU_add_test(pTestSuite5, "LOCAL: create locator handle from URI (multiple threads)", LOCAL_testCreateHandleFromUriM);} while (0)

/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="LOCAL: create all valid objects" function="LOCAL_test1"/>
  *  <TestDescription name="LOCAL: create invalid objects" function="LOCAL_test2"/>
  *  <TestDescription name="LOCAL: create all valid objects (multiple threads)" function="LOCAL_test3"/>
  *  <TestDescription name="LOCAL: create invalid objects (multiple threads)" function="LOCAL_test4"/>
  *  <TestDescription name="LOCAL: set valid properties" function="LOCAL_test5"/>
  *  <TestDescription name="LOCAL: set invalid properties" function="LOCAL_test6"/>
  *  <TestDescription name="LOCAL: set valid properties (multiple threads)" function="LOCAL_test7"/>
  *  <TestDescription name="LOCAL: set invalid properties (multiple threads)" function="LOCAL_test8"/>
  *  <TestDescription name="LOCAL: set illegal string" function="LOCAL_test9"/>
  *  <TestDescription name="LOCAL: serialize/deserialize" function="LOCAL_test10"/>
  *  <TestDescription name="LOCAL: serialize/deserialize (multiple threads)" function="LOCAL_test11"/>
  *  <TestDescription name="LOCAL: locator clone and compare" function="LOCAL_test12"/>
  *  <TestDescription name="LOCAL: locator clone and compare (multiple threads)" function="LOCAL_test13"/>
  *  <TestDescription name="LOCAL: create locator handle from URI" function="LOCAL_testCreateHandleFromUri"/>
  *  <TestDescription name="LOCAL: create locator handle from URI (multiple threads)" function="LOCAL_testCreateHandleFromUriM"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_5[] = {
    { "LOCAL: create all valid objects", LOCAL_test1},
    { "LOCAL: create invalid objects", LOCAL_test2},
    { "LOCAL: create all valid objects (multiple threads)", LOCAL_test3},
    { "LOCAL: create invalid objects (multiple threads)", LOCAL_test4},
    { "LOCAL: set valid properties", LOCAL_test5},
    { "LOCAL: set invalid properties", LOCAL_test6},
    { "LOCAL: set valid properties (multiple threads)", LOCAL_test7},
    { "LOCAL: set invalid properties (multiple threads)", LOCAL_test8},
    { "LOCAL: set illegal string", LOCAL_test9},
    { "LOCAL: serialize/deserialize", LOCAL_test10},
    { "LOCAL: serialize/deserialize (multiple threads)", LOCAL_test11},
    { "LOCAL: locator clone and compare", LOCAL_test12},
    { "LOCAL: locator clone and compare (multiple threads)", LOCAL_test13},
    { "LOCAL: create locator handle from URI", LOCAL_testCreateHandleFromUri},
    { "LOCAL: create locator handle from URI (multiple threads)", LOCAL_testCreateHandleFromUriM},
    CU_TEST_INFO_NULL,
};

static const TEST_SYSTEMLOCATOR_ENTITY localEntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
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
        false,
        SYSTEMLOCATOR_MAX_SIZE_VOD_ASSET,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_PDL_VOD_ITEM,
        false,
        SYSTEMLOCATOR_MAX_SIZE_PDL_VOD_ITEM,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SOFTWARE_COMPONENT,
        true,
        SYSTEMLOCATOR_MAX_SIZE_SOFTWARE_COMPONENT,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:C:"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:C:"TEST_URI_MAX_NUM_STRING,
        {1U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,             true},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,         false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,    false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,               false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,              false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,           false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION,
        true,
        SYSTEMLOCATOR_MAX_SIZE_OUTPUT_CONNECTION,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:D:"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:D:"TEST_URI_MAX_NUM_STRING,
        {1U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,         false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID ,    false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,     true},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,               false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,              false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,           false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT,
        true,
        SYSTEMLOCATOR_MAX_SIZE_IP_NETWORK_PORT,
        ((SYSTEMLOCATOR_MAX_SIZE_IP_NETWORK_PORT - 8U) - SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:E:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:E:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_STRING,
        {3U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,          true},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,    false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                  true},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,                true},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,              false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,           false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_FILE,
        false,
        SYSTEMLOCATOR_MAX_SIZE_FILE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,
        true,
        SYSTEMLOCATOR_MAX_SIZE_CATALOGUE_ITEM,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:11:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:11:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING,
        {2U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                  true},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,         false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,    false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,               false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,               true},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,           false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_DVB_SI,
        false,
        SYSTEMLOCATOR_MAX_SIZE_DVB_URI_RESOURCE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_SHREC,
        true,
        SYSTEMLOCATOR_MAX_SIZE_SHREC,
        (SYSTEMLOCATOR_MAX_SIZE_SHREC - SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:14:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:14:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_STRING,
        {1U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                  true},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,         false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,    false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,               false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,              false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,            true},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_VFILE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_VFILE,
        (SYSTEMLOCATOR_MAX_SIZE_VFILE - SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:15:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:15:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_STRING,
        {2U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                  true},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,         false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,    false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,               false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,              false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,           false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,             true},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_VFLIST,
        true,
        SYSTEMLOCATOR_MAX_SIZE_VFLIST,
        (SYSTEMLOCATOR_MAX_SIZE_VFLIST- SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:1E:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:1E:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_STRING,
        {2U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              true},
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
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_S_VFILE_LIST,           true},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_INPUT_CONNECTION,
        true,
        SYSTEMLOCATOR_MAX_SIZE_INPUT_CONNECTION,
        (SYSTEMLOCATOR_MAX_SIZE_INPUT_CONNECTION - SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:16:"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:16:"TEST_URI_MAX_NUM_STRING,
        {1U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,         false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,    false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,               false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,              false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,           false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,      true},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,       false},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,  false},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,  false}
            }
        }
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
    {
        SYSTEMLOCATOR_TYPE_AV_PRESENTATION,
        true,
        SYSTEMLOCATOR_MAX_SIZE_AV_PRESENTATION,
        (SYSTEMLOCATOR_MAX_SIZE_AV_PRESENTATION - SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:1F:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:1F:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING,
        {3U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,           false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,          false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,                false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,         false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID,    false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,           false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,                 false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,             false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,               false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,     false},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,               false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                    false},
                {SYSTEMLOCATOR_PROPID_S_URI,                     false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,                 false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,      false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,              false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,           false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,            false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,     false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_BEM_OUTPUT_HANDLE,        true},
                {SYSTEMLOCATOR_PROPID_I_BEM_VIDEO_PLANE_HANDLE,   true},
                {SYSTEMLOCATOR_PROPID_I_BEM_AUDIO_TRACK_HANDLE,   true}
            }
        }
    },

    {
        SYSTEMLOCATOR_TYPE_NETWORK_DESTINATION,
        true,
        SYSTEMLOCATOR_MAX_SIZE_NETWORK_DESTINATION,
        (SYSTEMLOCATOR_MAX_SIZE_NETWORK_DESTINATION - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:20:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:20:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID, true},
                {SYSTEMLOCATOR_PROPID_S_PEER_CONNECTION_MANAGER, true}
    }
        }
    },

    {
        SYSTEMLOCATOR_TYPE_NETWORK_SOURCE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_NETWORK_SOURCE,
        (SYSTEMLOCATOR_MAX_SIZE_NETWORK_SOURCE - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:21:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:21:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_CONNECTION_MANAGER_ID, true}
            }
        }
    },

    {
        SYSTEMLOCATOR_TYPE_CDS,
        true,
        SYSTEMLOCATOR_MAX_SIZE_CDS,
        (SYSTEMLOCATOR_MAX_SIZE_CDS - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:22:"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"3:22:"TEST_URI_MAX_STRING,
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
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false},
                {SYSTEMLOCATOR_PROPID_S_CDS_ID,               true}
            }
        }
    }
};

CU_pSuite pTestSuite5;

/* initialise the test suite */
static int SYSTEMLOCATOR_test_suite_5_Init(void)
{
    return(0);
}

/* cleanup the test suite */
static int SYSTEMLOCATOR_test_suite_5_Cleanup(void)
{
    return(0);      /* SUCCESS */
}

/**
 * LOCAL: create all valid objects
 *
 * @brief LOCAL_test1
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_83
  *  \li \b REQUIREMENTS 193125 193128 193129 193130 193133 488813 488814 488815 193116 193137 193134
  *  @endif
  *
**/
void LOCAL_test1(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test1");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 1 PASSED"));
        CU_PASS("suite 5 test 1 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 1 FAILED"));
        CU_FAIL("suite 5 test 1 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 1: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: create invalid objects
 *
 * @brief LOCAL_test2
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_84
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test2(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test2");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 2 PASSED"));
        CU_PASS("suite 5 test 2 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 2 FAILED"));
        CU_FAIL("suite 5 test 2 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 2: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: create all valid objects (multiple threads)
 *
 * @brief LOCAL_test3
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_85
  *  \li \b REQUIREMENTS 193137 193155 133089
  *  @endif
  *
**/
void LOCAL_test3(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test3");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(LOCAL_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 3 PASSED"));
        CU_PASS("suite 5 test 3 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 3 FAILED"));
        CU_FAIL("suite 5 test 3 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 3: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: create invalid objects (multiple threads)
 *
 * @brief LOCAL_test4
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_86
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test4(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test4");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(LOCAL_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 4 PASSED"));
        CU_PASS("suite 5 test 4 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 4 FAILED"));
        CU_FAIL("suite 5 test 4 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 4: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: set valid properties
 *
 * @brief LOCAL_test5
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_87
  *  \li \b REQUIREMENTS 193137 193157 193160
  *  @endif
  *
**/
void LOCAL_test5(void)
{

    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test5");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 5 PASSED"));
        CU_PASS("suite 5 test 5 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 5 FAILED"));
        CU_FAIL("suite 5 test 5 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 5: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: set invalid properties
 *
 * @brief LOCAL_test6
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_88
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test6(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test6");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    
    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 6 PASSED"));
        CU_PASS("suite 5 test 6 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 6 FAILED"));
        CU_FAIL("suite 5 test 6 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 6: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: set valid properties (multiple threads)
 *
 * @brief LOCAL_test7
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_89
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test7(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test7");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(LOCAL_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 7 PASSED"));
        CU_PASS("suite 5 test 7 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 7 FAILED"));
        CU_FAIL("suite 5 test 7 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 7: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: set invalid properties (multiple threads)
 *
 * @brief LOCAL_test8
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_90
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test8(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test8");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(LOCAL_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 8 PASSED"));
        CU_PASS("suite 5 test 8 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 8 FAILED"));
        CU_FAIL("suite 5 test 8 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 8: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: set illegal string
 *
 * @brief LOCAL_test9
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_91
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test9(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test9");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_ILLEGAL_STRING_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 9 PASSED"));
        CU_PASS("suite 5 test 9 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 9 FAILED"));
        CU_FAIL("suite 5 test 9 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 9: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: serialize/deserialize
 *
 * @brief LOCAL_test10
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_92
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test10(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test10");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 10 PASSED"));
        CU_PASS("suite 5 test 10 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 10 FAILED"));
        CU_FAIL("suite 5 test 10 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 10: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: serialize/deserialize (multiple threads)
 *
 * @brief LOCAL_test11
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_93
  *  \li \b REQUIREMENTS 193137
  *  @endif
  *
**/
void LOCAL_test11(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test11");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(LOCAL_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 11 PASSED"));
        CU_PASS("suite 5 test 11 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 11 FAILED"));
        CU_FAIL("suite 5 test 11 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 11: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: clone and compare
 *
 * @brief LOCAL_test12(void)
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_94
  *  \li \b REQUIREMENTS 193137 193149
  *  @endif
  *
**/
void LOCAL_test12(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test12");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 12 PASSED"));
        CU_PASS("suite 5 test 12 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 12 FAILED"));
        CU_FAIL("suite 5 test 20 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 12: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * LOCAL: locator clone and compare (multiple threads)
 *
 * @brief LOCAL_test13
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_95
  *  \li \b REQUIREMENTS 193137 193149
  *  @endif
  *
**/
void LOCAL_test13 (void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test13");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(LOCAL_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 13 PASSED"));
        CU_PASS("suite 5 test 13 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 test 13 FAILED"));
        CU_FAIL("suite 5 test 13 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 test 13: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * LOCAL: create locator handle from URI
 *
 * @brief LOCAL_testCreateHandleFromUri
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_96
  *  \li \b REQUIREMENTS 193137 193146 133094
  *  @endif
  *
**/
void LOCAL_testCreateHandleFromUri(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUri");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;


    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 testCreateHandleFromUri PASSED"));
        CU_PASS("suite 5 testCreateHandleFromUri PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 testCreateHandleFromUri FAILED"));
        CU_FAIL("suite 5 testCreateHandleFromUri FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 testCreateHandleFromUri: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

}

/**
 * LOCAL: create locator handle from URI (multiple threads)
 *
 * @brief LOCAL_testCreateHandleFromUriM
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_97
  *  \li \b REQUIREMENTS 193137 133094
  *  @endif
  *
**/
void LOCAL_testCreateHandleFromUriM(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUriM");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_LOCAL;
    param1.pEntityList = localEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(LOCAL_TEST_NUMBER_THREADS, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 5 testCreateHandleFromUriM PASSED"));
        CU_PASS("suite 5 testCreateHandleFromUriM PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 5 testCreateHandleFromUriM FAILED"));
        CU_FAIL("suite 5 testCreateHandleFromUriM FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 5 testCreateHandleFromUriM: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

void SYSTEMLOCATOR_test_suite_5_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_5_add");

    pTestSuite5 = CU_add_suite("SYSTEMLOCATOR test suite 5",
                  SYSTEMLOCATOR_test_suite_5_Init, SYSTEMLOCATOR_test_suite_5_Cleanup);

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
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_5_add: bad sub test number"));
                break;
        }
    }
}

