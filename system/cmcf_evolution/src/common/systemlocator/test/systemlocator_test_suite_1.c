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
    SYSTEMLOCATOR test suite 1 - DVB protocol testing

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
#include "systemlocator_test_suite_1.h"

/* @brief Number of threads to try */
#define DVB_TEST_NUMBER_THREADS 5U

#define TEST1()    do { (void) CU_add_test(pTestSuite1, "DVB: create all valid objects", DVB_test1);} while (0)
#define TEST2()    do { (void) CU_add_test(pTestSuite1, "DVB: create invalid objects", DVB_test2);} while (0)
#define TEST3()    do { (void) CU_add_test(pTestSuite1, "DVB: create all valid objects (multiple threads)", DVB_test3);} while (0)
#define TEST4()    do { (void) CU_add_test(pTestSuite1, "DVB: create invalid objects (multiple threads)", DVB_test4);} while (0)
#define TEST5()    do { (void) CU_add_test(pTestSuite1, "DVB: set valid properties", DVB_test5);} while (0)
#define TEST6()    do { (void) CU_add_test(pTestSuite1, "DVB: set invalid properties", DVB_test6);} while (0)
#define TEST7()    do { (void) CU_add_test(pTestSuite1, "DVB: set valid properties (multiple threads)", DVB_test7);} while (0)
#define TEST8()    do { (void) CU_add_test(pTestSuite1, "DVB: set invalid properties (multiple threads)", DVB_test8);} while (0)
#define TEST9()    do { (void) CU_add_test(pTestSuite1, "DVB: set illegal string", DVB_test9);} while (0)
#define TEST10()   do { (void) CU_add_test(pTestSuite1, "DVB: serialize/deserialize", DVB_test10);} while (0)
#define TEST11()   do { (void) CU_add_test(pTestSuite1, "DVB: serialize/deserialize (multiple threads)", DVB_test11);} while (0)
#define TEST10a()  do { (void) CU_add_test(pTestSuite1, "DVB: serialize with invalid buffer", DVB_test10a);} while (0)
#define TEST11a()  do { (void) CU_add_test(pTestSuite1, "DVB: serialize with invalid buffer (multiple threads)", DVB_test11a);} while (0)
#define TEST12()   do { (void) CU_add_test(pTestSuite1, "DVB: locator clone and compare", DVB_test12);} while (0)
#define TEST13()   do { (void) CU_add_test(pTestSuite1, "DVB: locator clone and compare (multiple threads)", DVB_test13);} while (0)
#define TEST14()   do { (void) CU_add_test(pTestSuite1, "DVB: create locator handle from URI", DVB_testCreateHandleFromUri);} while (0)
#define TEST15()   do { (void) CU_add_test(pTestSuite1, "DVB: create locator handle from URI (multiple threads)", DVB_testCreateHandleFromUriM);} while (0)

/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="DVB: create all valid objects" function="DVB_test1"/>
  *  <TestDescription name="DVB: create invalid objects" function="DVB_test2"/>
  *  <TestDescription name="DVB: create all valid objects (multiple threads)" function="DVB_test3"/>
  *  <TestDescription name="DVB: create invalid objects (multiple threads)" function="DVB_test4"/>
  *  <TestDescription name="DVB: set valid properties" function="DVB_test5"/>
  *  <TestDescription name="DVB: set invalid properties" function="DVB_test6"/>
  *  <TestDescription name="DVB: set valid properties (multiple threads)" function="DVB_test7"/>
  *  <TestDescription name="DVB: set invalid properties (multiple threads)" function="DVB_test8"/>
  *  <TestDescription name="DVB: set illegal string" function="DVB_test9"/>
  *  <TestDescription name="DVB: serialize/deserialize" function="DVB_test10"/>
  *  <TestDescription name="DVB: serialize/deserialize (multiple threads)" function="DVB_test11"/>
  *  <TestDescription name="DVB: serialize with invalid buffer" function="DVB_test10a"/>
  *  <TestDescription name="DVB: serialize with invalid buffer (multiple threads)" function="DVB_test11a"/>
  *  <TestDescription name="DVB: locator clone and compare" function="DVB_test12"/>
  *  <TestDescription name="DVB: locator clone and compare (multiple threads)" function="DVB_test13"/>
  *  <TestDescription name="DVB: create locator handle from URI" function="DVB_testCreateHandleFromUri"/>
  *  <TestDescription name="DVB: create locator handle from URI (multiple threads)" function="DVB_testCreateHandleFromUriM"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_1[] = {
    { "DVB: create all valid objects", DVB_test1},
    { "DVB: create invalid objects", DVB_test2},
    { "DVB: create all valid objects (multiple threads)", DVB_test3},
    { "DVB: create invalid objects (multiple threads)", DVB_test4},
    { "DVB: set valid properties", DVB_test5},
    { "DVB: set invalid properties", DVB_test6},
    { "DVB: set valid properties (multiple threads)", DVB_test7},
    { "DVB: set invalid properties (multiple threads)", DVB_test8},
    { "DVB: set illegal string", DVB_test9},
    { "DVB: serialize/deserialize", DVB_test10},
    { "DVB: serialize/deserialize (multiple threads)", DVB_test11},
    { "DVB: serialize with invalid buffer", DVB_test10a},
    { "DVB: serialize with invalid buffer (multiple threads)", DVB_test11a},
    { "DVB: locator clone and compare", DVB_test12},
    { "DVB: locator clone and compare (multiple threads)", DVB_test13},
    { "DVB: create locator handle from URI", DVB_testCreateHandleFromUri},
    { "DVB: create locator handle from URI (multiple threads)", DVB_testCreateHandleFromUriM},
    CU_TEST_INFO_NULL,
};

static const TEST_SYSTEMLOCATOR_ENTITY dvbEntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
{
    {
        SYSTEMLOCATOR_TYPE_NETWORK,
        true,
        SYSTEMLOCATOR_MAX_SIZE_NETWORK,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:1:"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:1:"TEST_URI_MAX_16_NUM_STRING,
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
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,    true},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_TRANSPORT_STREAM,
        true,
        SYSTEMLOCATOR_MAX_SIZE_TRANSPORT_STREAM,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:2:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:2:"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING,
        {3U,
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
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,   true},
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
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,   true},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,    true},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_SERVICE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_SERVICE,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:3:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:3:"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING,
        {4U,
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
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,   true},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,            true},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,   true},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,    true},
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
        true,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:4:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:4:"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING,
        {4U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID ,             false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,              true},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,   true},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,            true},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,   true},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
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
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:5:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:5:"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING,
        {5U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,              true},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,   true},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,            true},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,   true},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,    true},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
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
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_COLLECTION,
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
        true,
        SYSTEMLOCATOR_MAX_SIZE_SERVICE_COMPONENTS,
        ((SYSTEMLOCATOR_MAX_SIZE_SERVICE_COMPONENTS - 8U) - SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:9:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:9:"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_STRING,
        {5U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,        true},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,   true},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,            true},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,   true},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,    true},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_CAROUSEL_OBJECT,
        true,
        SYSTEMLOCATOR_MAX_SIZE_CAROUSEL_OBJECT,
        ((SYSTEMLOCATOR_MAX_SIZE_CAROUSEL_OBJECT - 10U) - SYSTEMLOCATOR_HEADER_LENGTH),
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:A:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:A:"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_STRING,
        {5U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,         true},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,   true},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,         true},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,            true},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,   true},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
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
        true,
        SYSTEMLOCATOR_MAX_SIZE_PUSH_VOD_ITEM,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:18:"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:18:"TEST_URI_MAX_NUM_STRING,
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
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,          true},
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
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false}
            }
        }
    },
    {
        SYSTEMLOCATOR_TYPE_SERIES,
        false,
        SYSTEMLOCATOR_MAX_SIZE_SERIES,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_TYPE_BDL_CE_ITEM,
        true,
        SYSTEMLOCATOR_MAX_SIZE_BDL_CE_ITEM,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:1D:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"1:1D:"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING":"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING,
        {7U,
            {
                {SYSTEMLOCATOR_PROPID_I_ASSET_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_ITEM_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CHANNEL_OBJECT_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_COMPONENT_TAG,        false},
                {SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS,       false},
                {SYSTEMLOCATOR_PROPID_I_EVENT_ID,              true},
                {SYSTEMLOCATOR_PROPID_I_GROUP_ID,             false},
                {SYSTEMLOCATOR_PROPID_I_INSTANCE_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_HOST_IP_ADDRESS,      false},
                {SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,   true},
                {SYSTEMLOCATOR_PROPID_I_OUTPUT_CONNECTION_ID, false},
                {SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS,        false},
                {SYSTEMLOCATOR_PROPID_I_PORT_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_OBJECT_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID,         false},
                {SYSTEMLOCATOR_PROPID_I_PROVIDER_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_SCHEDULE_OBJECT_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SERIES_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_ID,            true},
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,          false},
                {SYSTEMLOCATOR_PROPID_I_SOURCE_ID,            false},
                {SYSTEMLOCATOR_PROPID_I_SUPER_GROUP_ID,       false},
                {SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,   true},
                {SYSTEMLOCATOR_PROPID_S_HOST_NAME,            false},
                {SYSTEMLOCATOR_PROPID_S_FILE,                 false},
                {SYSTEMLOCATOR_PROPID_S_URI,                  false},
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              false},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,    true},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false},
                {SYSTEMLOCATOR_PROPID_I_TRACKING_ID,          false},
                {SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID,    false},
                {SYSTEMLOCATOR_PROPID_I_RANK_ID,              false},
                {SYSTEMLOCATOR_PROPID_I_CONTENT_TYPE_ID,       true},
                {SYSTEMLOCATOR_PROPID_I_CONTENT_ID,            true}
            }
        }
    }
};

CU_pSuite pTestSuite1;

/* initialise the test suite */
static int SYSTEMLOCATOR_test_suite_1_Init(void)
{
    return(0);
}

/* cleanup the test suite */
static int SYSTEMLOCATOR_test_suite_1_Cleanup(void)
{
    return(0);      /* SUCCESS */
}

/**
 * DVB: create all valid objects
 *
 * @brief DVB_test1
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_21
  *  \li \b REQUIREMENTS 193117 193118 193119 193121 193125 193126 193128 193116 193135 193134 193156 193145
  *  @endif
  *
**/
void DVB_test1(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test1");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);
   
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 1 PASSED"));
        CU_PASS("suite 1 test 1 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 1 FAILED"));
        CU_FAIL("suite 1 test 1 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 1: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: create invalid objects
 *
 * @brief DVB_test2
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_22
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test2(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test2");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 2 PASSED"));
        CU_PASS("suite 1 test 2 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 2 FAILED"));
        CU_FAIL("suite 1 test 2 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 2: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: create all valid objects (multiple threads)
 *
 * @brief DVB_test3
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_23
  *  \li \b REQUIREMENTS 193135 193155 193145 133089
  *  @endif
  *
**/
void DVB_test3(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test3");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 3 PASSED"));
        CU_PASS("suite 1 test 3 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 3 FAILED"));
        CU_FAIL("suite 1 test 3 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 3: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: create invalid objects (multiple threads)
 *
 * @brief DVB_test4
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_24
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test4(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test4");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 4 PASSED"));
        CU_PASS("suite 1 test 4 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 4 FAILED"));
        CU_FAIL("suite 1 test 4 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 4: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: set valid properties
 *
 * @brief DVB_test5
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_25
  *  \li \b REQUIREMENTS 193135 193157 193158 193159 193145
  *  @endif
  *
**/
void DVB_test5(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test5");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 5 PASSED"));
        CU_PASS("suite 1 test 5 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 5 FAILED"));
        CU_FAIL("suite 1 test 5 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 5: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: set invalid properties
 *
 * @brief DVB_test6
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_26
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test6(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test6");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 6 PASSED"));
        CU_PASS("suite 1 test 6 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 6 FAILED"));
        CU_FAIL("suite 1 test 6 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 6: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: set valid properties (multiple threads)
 *
 * @brief DVB_test7
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_27
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test7(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test7");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_VALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 7 PASSED"));
        CU_PASS("suite 1 test 7 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 7 FAILED"));
        CU_FAIL("suite 1 test 7 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 7: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: set invalid properties (multiple threads)
 *
 * @brief DVB_test8
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_28
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test8(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test8");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_PROP_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 8 PASSED"));
        CU_PASS("suite 1 test 8 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 8 FAILED"));
        CU_FAIL("suite 1 test 8 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 8: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: set illegal string
 *
 * @brief DVB_test9
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_29
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test9(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test9");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_ILLEGAL_STRING_SET;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 9 PASSED"));
        CU_PASS("suite 1 test 9 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 9 FAILED"));
        CU_FAIL("suite 1 test 9 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 9: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: serialize/deserialize
 *
 * @brief DVB_test10
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_30
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test10(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test10");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 10 PASSED"));
        CU_PASS("suite 1 test 10 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 10 FAILED"));
        CU_FAIL("suite 1 test 10 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 10: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: serialize/deserialize (multiple threads)
 *
 * @brief DVB_test11
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_31
  *  \li \b REQUIREMENTS 193135 193145
  *  @endif
  *
**/
void DVB_test11(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test11");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    /* carry out valid create test */
    param1.testType = TEST_HANDLE_TYPE_SERIALIZE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 11 PASSED"));
        CU_PASS("suite 1 test 11 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 11 FAILED"));
        CU_FAIL("suite 1 test 11 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 11: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: serialize with invalid buffer
 *
 * @brief DVB_test10a
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_32
  *  \li \b REQUIREMENTS 193135 193152 193145
  *  @endif
  *
**/
void DVB_test10a(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test10a");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_SERIALIZE_INVALID_BUFFER;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 10a PASSED"));
        CU_PASS("suite 1 test 10a PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 10a FAILED"));
        CU_FAIL("suite 1 test 10a FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 10a: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: serialize with invalid buffer (multiple threads)
 *
 * @brief DVB_test11a
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_33
  *  \li \b REQUIREMENTS 193135 193152
  *  @endif
  *
**/
void DVB_test11a(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test11a");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_SERIALIZE_INVALID_BUFFER;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 11a PASSED"));
        CU_PASS("suite 1 test 11a PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 11a FAILED"));
        CU_FAIL("suite 1 test 11a FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 11a: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * DVB: locator clone and compare
 *
 * @brief DVB_test12
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_34
  *  \li \b REQUIREMENTS 193135 193149 193145
  *  @endif
  *
**/
void DVB_test12(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test12");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 12 PASSED"));
        CU_PASS("suite 1 test 12 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 12 FAILED"));
        CU_FAIL("suite 1 test 12 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 12: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * DVB: locator clone and compare (multiple threads)
 *
 * @brief DVB_test13
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_35
  *  \li \b REQUIREMENTS 193135 193149 193145
  *  @endif
  *
**/
void DVB_test13 (void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test13");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_CLONE_COMPARE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 13 PASSED"));
        CU_PASS("suite 1 test 13 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 test 13 FAILED"));
        CU_FAIL("suite 1 test 13 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 test 13: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


/**
 * DVB: create locator handle from URI
 *
 * @brief DVB_testCreateHandleFromUri
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_36
  *  \li \b REQUIREMENTS 193135 193146 193153 193145 133094
  *  @endif
  *
**/
void DVB_testCreateHandleFromUri(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUri");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(1U, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 testCreateHandleFromUri PASSED"));
        CU_PASS("suite 1 testCreateHandleFromUri PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 testCreateHandleFromUri FAILED"));
        CU_FAIL("suite 1 testCreateHandleFromUri FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 testCreateHandleFromUri: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

}

/**
 * DVB: create locator handle from URI (multiple threads)
 *
 * @brief DVB_testCreateHandleFromUriM
  *
  *
  *  @if REQPRO
  *  \li \b TEST _xyz_37
  *  \li \b REQUIREMENTS 193135 193153 193145 133094
  *  @endif
  *
**/
void DVB_testCreateHandleFromUriM(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("testCreateHandleFromUriM");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
    param1.pEntityList = dvbEntityList;
    param1.numberOfEntities = (uint8_t)SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES;

    retVal = startThreads(DVB_TEST_NUMBER_THREADS, &param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 1 testCreateHandleFromUriM PASSED"));
        CU_PASS("suite 1 testCreateHandleFromUriM PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }

        DIAG_LOG_INFO(testDiagSegId, ("suite 1 testCreateHandleFromUriM FAILED"));
        CU_FAIL("suite 1 testCreateHandleFromUriM FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 1 testCreateHandleFromUriM: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}


void SYSTEMLOCATOR_test_suite_1_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_1_add");

    pTestSuite1 = CU_add_suite("SYSTEMLOCATOR test suite 1",
                  SYSTEMLOCATOR_test_suite_1_Init, SYSTEMLOCATOR_test_suite_1_Cleanup);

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
        TEST10a();
        TEST11();
        TEST11a();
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
                TEST10a();
                break;
            case 11:
                TEST11();
                TEST11a();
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
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_1_add: bad sub test number"));
                break;
        }
    }
}

