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
#include "systemlocator_uri.h"
#include "systemlocator_test_suite_1.h"
#include "systemlocator_test_suite_11.h"

/*Temporary change for Porting*/
#define Suite11StartThread(_X_) suite11TestLifeCycle(_X_)

/* @brief Number of threads to try */
#define DVB_TEST_NUMBER_THREADS 5U

/* @brief Number of entities fot test 1 */
#define TEST1_NUMBER_ENTITIES 1U

/* @brief Number of entities fot test 2 */
#define TEST2_NUMBER_ENTITIES 1U

/* @brief Number of entities fot test 3 */
#define TEST3_NUMBER_ENTITIES 4U

/* @brief Number of entities fot test 4 */
#define TEST4_NUMBER_ENTITIES 1U

/* @brief uri 3 digit integer string */
#define TEST_URI_1DIGIT_NUM_STRING  "FFF"  

/* @brief uri 3 digit integer string */
#define TEST_URI_2DIGIT_NUM_STRING  "FFF"  

/* @brief uri 3 digit integer string */
#define TEST_URI_3DIGIT_NUM_STRING  "FFF"  

/* @brief uri 4 digit integer string */
#define TEST_URI_4DIGIT_NUM_STRING  "FFFF"

/* @brief size of a temporary array used in checkInvalidLocatorPtr function */
#define TEMP_ARRAY_SIZE 50U    

#define TEST1() do {(void) CU_add_test(pTestSuite1, "create a generic locator", BCH_test1);} while(0)
#define TEST2() do {(void) CU_add_test(pTestSuite1, "create a dvb locator with different lengths of hex values", BCH_test2);} while(0)
#define TEST3() do {(void) CU_add_test(pTestSuite1, "create dvb locators of different types and compare them", BCH_test3);} while(0)
#define TEST4() do {(void) CU_add_test(pTestSuite1, "create locators, hack them to become invalid and test various systemlocator functions", BCH_test4);} while(0)
#define TEST5() do {(void) CU_add_test(pTestSuite1, "call some of the init functions again (after everything has been initialized)", BCH_test5);} while(0)
#define TEST6() do {(void) CU_add_test(pTestSuite1, "call some functions with invalid parameters", BCH_test6);} while(0)

/**
  * @Brief
  * @if REQPRO
  *     \xmlonly
  *  <TestDescription name="create a generic locator" function="BCH_test1"/>
  *  <TestDescription name="create a dvb locator with different lengths of hex values" function="BCH_test2"/>
  *  <TestDescription name="create dvb locators of different types and compare them" function="BCH_test3"/>
  *  <TestDescription name="create locators, hack them to become invalid and test various systemlocator functions" function="BCH_test4"/>
  *  <TestDescription name="call some of the init functions again (after everything has been initialized)" function="BCH_test5"/>
  *  <TestDescription name="call some functions with invalid parameters" function="BCH_test6"/>
  *     \endxmlonly
  * @endif
  */

/* This is required for the Requirement tagging to work correctly */
CU_TestInfo test_array_11[] = {
    { "create a generic locator", BCH_test1},
    { "create a dvb locator with different lengths of hex values", BCH_test2},
    { "create dvb locators of different types and compare them", BCH_test3},
    { "create locators, hack them to become invalid and test various systemlocator functions", BCH_test4},
    { "call some of the init functions again (after everything has been initialized)", BCH_test5},
    { "call some functions with invalid parameters", BCH_test6},
    CU_TEST_INFO_NULL,
};
#if 0
#define SET_LOCATOR_VERSION(_handle_, _version_)  do { ((uint8_t*)_handle_)[SYSTEMLOCATOR_VERSION_OFFSET] = (_version_); } while (0)

#define MAKE_LOCATOR_INVALID(_handle_) SET_LOCATOR_VERSION(_handle_, SYSTEMLOCATOR_VERSION - 1U)
#define MAKE_LOCATOR_VALID(_handle_)   SET_LOCATOR_VERSION(_handle_, SYSTEMLOCATOR_VERSION)
#endif 
/* @brief value of the generic URI locator*/
#define GENERIC_URI_NAME "ftp://fakeserver.com"

/* @brief macro for calling the SYSTEMLOCATOR_getVarDataOffset function */
#define TEST_SYSTEMLOCATOR_GET_VAR_DATA_OFFSET(_p_, _t_) \
                do {\
                    if (SYSTEMLOCATOR_getVarDataOffset(_p_, _t_, &tempUint16) == SYSTEMLOCATOR_STATUS_OK)\
                    {\
                        DIAG_LOG_ERROR(testDiagSegId,\
                                               ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_getVarDataOffset succeeded with invalid parameter"));\
                        retVal = 1U;\
                    }\
                }while(0)
/* @brief macro for calling the SYSTEMLOCATOR_getFirstPropertyId function */
#define TEST_SYSTEMLOCATOR_GET_FIRST_PROP_ID(_p_, _t_) \
                do {\
                    if (SYSTEMLOCATOR_getFirstPropertyId(_p_, _t_, &propertyStructPtr) == SYSTEMLOCATOR_STATUS_OK)\
                    {\
                        DIAG_LOG_ERROR(testDiagSegId,\
                                               ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_getLastVarDataPropertyId succeeded with invalid parameter"));\
                        retVal = 1U;\
                    }\
                  }while(0)
/* @brief macro for calling the SYSTEMLOCATOR_getPropertyOffset function */
#define TEST_SYSTEMLOCATOR_GET_PROP_OFFSET(_p_, _t_, _prop_id_) \
                do {\
                    if (SYSTEMLOCATOR_getPropertyOffset(_p_, _t_, _prop_id_, &propertyStructPtr) == SYSTEMLOCATOR_STATUS_OK)\
                    {\
                        DIAG_LOG_ERROR(testDiagSegId,\
                                               ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_getLastVarDataPropertyId succeeded with invalid parameter"));\
                        retVal = 1U;\
                    }\
                } while(0)


/* @brief macro for calling the SYSTEMLOCATOR_Create function with too_long_string */
#define TEST_SYSTEMLOCATOR_CREATE(_preamble_, _preamble_size_) \
        do { \
            memset(too_long_string, 1, ENCODE_DECODE_SCRATCHPAD_MEM_SIZE);\
            sprintf((char*)too_long_string, _preamble_);\
            too_long_string[_preamble_size_] = 1U;\
            if (SYSTEMLOCATOR_Create(too_long_string, &handle) == SYSTEMLOCATOR_STATUS_OK)\
            {\
                DIAG_LOG_ERROR(testDiagSegId,\
                      ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_Create succeeded with a too long string with '%s' preamble", _preamble_));\
                retVal = 1U;\
            }\
        } while (0)

typedef enum
{
    TEST_TYPE_HANDLE_COMPARE_DIFFERENT,
    TEST_TYPE_HANDLE_INVALID_LOCATOR,
    TEST_TYPE_INIT_FUNCTIONS,
    TEST_TYPE_INVALID_PARAMS
} SUITE11_TEST_TYPE;

/* @brief description of test locator entity */
typedef struct suite11_test_system_locator_entity
{
    SYSTEMLOCATOR_Protocol     protocol;      /**< protocol */
    const SYSTEMLOCATOR_Type         type;      /**< locator type */
    const bool                       typeValid; /**< is this object type valid? */
    const uint32_t                   requiredBufferSize; /**< size of required buffer for this locator */
    const uint32_t                   maxStringSize; /**< maximum size that a string can take for obj that contain a string */
    char *                     minUri;        /**< min uri */
    char *                     maxUri;        /**< max uri */
    const TEST_SYSTEMLOCATOR_OBJECT  object;    /**< test locator object */
} SUITE11_TEST_SYSTEMLOCATOR_ENTITY;

/* @brief params carried in to testLifeCycle */
typedef struct
{
    int  threadId;
    uint32_t  numRecordToCreate;
    SUITE11_TEST_TYPE testType;    
    const SUITE11_TEST_SYSTEMLOCATOR_ENTITY * pEntityList;
    uint8_t   numberOfEntities;
} suite11ThreadParam;

uint32_t suite11TestLifeCycle(threadParam* param);
#ifdef USE_START_THREAD_IN_EVOLUTION
uint32_t Suite11StartThread(suite11ThreadParam * param);
#endif
static const TEST_SYSTEMLOCATOR_ENTITY Test1EntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
{
    {
        SYSTEMLOCATOR_TYPE_URI_RESOURCE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE,
        (SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE - SYSTEMLOCATOR_HEADER_LENGTH), /* allow space for string offset defs + chksum */
        GENERIC_URI_NAME,
        GENERIC_URI_NAME,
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
                {SYSTEMLOCATOR_PROPID_S_DVB_URI,              true},
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false}
            }
        }
    }
};

static const TEST_SYSTEMLOCATOR_ENTITY Test2EntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
{    
    {
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"5:5:"TEST_URI_4DIGIT_NUM_STRING":"TEST_URI_2DIGIT_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"5:5:"TEST_URI_1DIGIT_NUM_STRING":"TEST_URI_MAX_16_NUM_STRING,
        {0U,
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
                {SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,   false},
                {SYSTEMLOCATOR_PROPID_I_SESSION_ID,           false},
                {SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,        false},
                {SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,         false},
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false}
            }
        }
    }
};

static const SUITE11_TEST_SYSTEMLOCATOR_ENTITY Test3EntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
{    
    {
        SYSTEMLOCATOR_PROTOCOL_XSI,
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_PROTOCOL_XSI,
        SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_COLLECTION,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_PROTOCOL_DVB,
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE,
        NO_PROPERTIES
    },
    {
        SYSTEMLOCATOR_PROTOCOL_DVB,
        SYSTEMLOCATOR_TYPE_NETWORK,
        true,
        SYSTEMLOCATOR_MAX_SIZE_NETWORK,
        NO_PROPERTIES
    },
};

#if 0
static const SUITE11_TEST_SYSTEMLOCATOR_ENTITY Test4EntityList[SYSTEMLOCATOR_MAX_NUM_OBJECTS] =
{    
    {
        SYSTEMLOCATOR_PROTOCOL_XSI,
        SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,
        true,
        SYSTEMLOCATOR_MAX_SIZE_PROGRAMME_INSTANCE,
        0U,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"5:5:"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING":"TEST_URI_MIN_NUM_STRING,
        SYSTEMLOCATOR_NDS_URI_PREAMBLE"5:5:"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING":"TEST_URI_MAX_NUM_STRING,
        {3U,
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
                {SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,           true},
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
                {SYSTEMLOCATOR_PROPID_I_INPUT_CONNECTION_ID,  false}
            }
        }
    },
};
#endif 

CU_pSuite pTestSuite1;

/* initialise the test suite */
static int SYSTEMLOCATOR_test_suite_11_Init(void)
{
    return(0);
}

/* cleanup the test suite */
static int SYSTEMLOCATOR_test_suite_11_Cleanup(void)
{
    return(0);      /* SUCCESS */
}

/*
 * @brief check compare function by comparing the first object with all the others
 *        which should be different (different protocol or type or both)
 * @param[in] param Thread parameters
 */
static uint32_t CheckCompareDifferent(const suite11ThreadParam * pParam)
{
    uint32_t retVal = 0U;
    uint32_t objectCount = 0U;
    SYSTEMLOCATOR_Handle handle1 = 0U;
    SYSTEMLOCATOR_Handle handle2 = 0U;
    SYSTEMLOCATOR_Handle* handle_ptr = &handle1;
    uint32_t locatorSize;
    bool compareResult = false;

    DIAG_DECLARE_FUNCTION("CheckCompareDifferent");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    while (objectCount < pParam->numberOfEntities)
    {        
        /* check if this object is valid for this protocol */
        if (pParam->pEntityList[objectCount].typeValid == true)
        {
            DIAG_LOG_INFO(testDiagSegId,
                          ("%d/%d: CheckCompareDifferent: creating empty object type 0x%x",
                          objectCount, pParam->numberOfEntities, (int)pParam->pEntityList[objectCount].type));
            
            /* create an empty object */
            if (SYSTEMLOCATOR_CreateEmpty(pParam->pEntityList[objectCount].protocol,
                                          pParam->pEntityList[objectCount].type,
                                          handle_ptr) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCompareDifferent: failed to create empty handle for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1U;
                break;
            }

            /* test size is correct */
            if (SYSTEMLOCATOR_GetSerializedSize(*handle_ptr, &locatorSize) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCompareDifferent: error getting serialized size 0x%X",
                                (int)locatorSize));
                retVal = 1U;
                break;
            }

            DIAG_LOG_INFO(testDiagSegId,
                               ("CheckCompareDifferent: object %d type = 0x%X, locatorSize = %d\n",
                                objectCount, (int)pParam->pEntityList[objectCount].type, (int)locatorSize));
#if 0
            /* check locator size */
            if (locatorSize != pParam->pEntityList[objectCount].requiredBufferSize)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCompareDifferent: object %d SERIALIZED SIZE WRONG (%d %d)",
                                objectCount, (int)locatorSize, (int)pParam->pEntityList[objectCount].requiredBufferSize));
                retVal = 1U;
                break;
            }
#endif
            if (handle_ptr == &handle2)
            {
                /* compare now using compare() */
                if (SYSTEMLOCATOR_Compare(handle1, handle2, &compareResult) != SYSTEMLOCATOR_STATUS_OK)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckCompareDifferent: COMPARE handle1 to handle2 FAILED"));
                    retVal = 1U;
                    break;
                }
    
                if (compareResult == true)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckCompareDifferent: handle1 and handle2 MATCH"));
                    retVal = 1U;
                    break;
                }
                /* now delete the handle 2 locator */
                if (SYSTEMLOCATOR_Delete(*handle_ptr) != SYSTEMLOCATOR_STATUS_OK)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckCompareDifferent: CAN NOT DELETE handle2 type 0x%X", 
                                   (int)pParam->pEntityList[objectCount].type));
                    retVal = 1U;
                    break;
                }
            }
            else
            {
                handle_ptr = &handle2;
            }
        }
        /* increment object count */
        objectCount++;
    }
    
    /* now delete the handle1 locator */
    if (SYSTEMLOCATOR_Delete(handle1) != SYSTEMLOCATOR_STATUS_OK)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                       ("CheckCompareDifferent: CAN NOT DELETE handle1 type 0x%X", 
                       (int)pParam->pEntityList[objectCount].type));
        retVal = 1U;
    }    

    DIAG_LOG_RETURN(testDiagSegId, ("CheckCompareDifferent: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

#if 0
/*
 * @brief tests some functions by providing a pointer to a locator that is not valid
 * @param[in] locatorPtr - pointer to the locator
 */ 
static uint32_t checkInvalidLocatorPtr(uint8_t* locatorPtr, uint32_t objectCount, const suite11ThreadParam * pParam)
{
    uint32_t retVal = 0U;
    uint32_t propCount = 0U;
    uint32_t tempInteger;
    uint8_t tempBuffer[TEMP_ARRAY_SIZE];
    uint8_t* tempBufferPtr = tempBuffer;
    uint32_t dataSize;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty = NULL;
                       
    DIAG_DECLARE_FUNCTION("checkInvalidLocatorPtr");

    DIAG_LOG_FN_ENTRY(testDiagSegId);  
                     
    do {
        /* test the SYSTEMLOCATOR_GetUriSize function */
        if (SYSTEMLOCATOR_GetUriSize(locatorPtr, &tempInteger) 
                                      == SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("checkInvalidLocatorPtr: get URI size succeeded with an invalid locator"));
            retVal = 1U;
            break;
        }  
        
        /* test the SYSTEMLOCATOR_CreateUriFromLocator function */
        tempInteger = TEMP_ARRAY_SIZE;
        if (SYSTEMLOCATOR_CreateUriFromLocator(locatorPtr, tempInteger, tempBuffer) 
                                      == SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("checkInvalidLocatorPtr: get URI size succeeded with an invalid locator"));
            retVal = 1U;
            break;
        }
        
        propCount = 0U;
        while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
        {
            pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&pParam->pEntityList[objectCount].object.properties[propCount];
            
            /* test the SYSTEMLOCATOR_writeInteger function */
            if (SYSTEMLOCATOR_writeInteger(locatorPtr, pProperty->propertyID, 0U) 
                                          == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("checkInvalidLocatorPtr: write integer property succeeded with an invalid locator"));
                retVal = 1U;
                break;
            }
            /* test the SYSTEMLOCATOR_readInteger function */
            if (SYSTEMLOCATOR_readInteger(locatorPtr, pProperty->propertyID, &tempInteger) 
                                          == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("checkInvalidLocatorPtr: read integer property succeeded with an invalid locator"));
                retVal = 1U;
                break;
            }
            /* test the SYSTEMLOCATOR_WriteVariableData function */            
            tempInteger = TEMP_ARRAY_SIZE;
            if (SYSTEMLOCATOR_WriteVariableData(locatorPtr, pProperty->propertyID, tempBuffer, (uint16_t)tempInteger) 
                                          == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("checkInvalidLocatorPtr: write var data succeeded with an invalid locator"));
                retVal = 1U;
                break;
            }
            /* test the SYSTEMLOCATOR_ReadVariableData function */
            dataSize = TEMP_ARRAY_SIZE;
            if (SYSTEMLOCATOR_ReadVariableData(locatorPtr, pProperty->propertyID, &dataSize, &tempBufferPtr) 
                                          == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("checkInvalidLocatorPtr: write var data succeeded with an invalid locator"));
                retVal = 1U;
                break;
            }
            
            propCount++;
        }
    } while (0);
    DIAG_LOG_RETURN(testDiagSegId, ("checkInvalidLocatorPtr: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
    return retVal;  
}            
#endif
/*
 * @brief create a valid locator and change it so that it becomes invalid, 
 *        and test all the system locator functions with that invalid locator
 * @param[in] param Thread parameters
 */
static uint32_t CheckInvalidLocatorHandle(const suite11ThreadParam * pParam)
{
    uint32_t retVal = 0U;
    #if 0
    uint32_t objectCount = 0U;
    SYSTEMLOCATOR_Handle handle1;
    SYSTEMLOCATOR_Handle handle2;
    SYSTEMLOCATOR_Handle handle3 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    uint8_t* locator1Ptr;
    uint32_t size = 0U;
    uint32_t bytesRead = 0U;
    bool compareResult = false;
    void * locatorHandlePtr = NULL;
    void * locatorHandlePtr2 = NULL;

    uint8_t serializeBuffer[5];

    DIAG_DECLARE_FUNCTION("CheckCompareDifferent");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    while (objectCount < pParam->numberOfEntities)
    {        
        /* check if this object is valid for this protocol */
        if (pParam->pEntityList[objectCount].typeValid == true)
        {
            DIAG_LOG_INFO(testDiagSegId,
                          ("%d/%d: CheckInvalidLocatorHandle: creating empty object type 0x%x",
                          objectCount, pParam->numberOfEntities, (int)pParam->pEntityList[objectCount].type));
            
            /* create an empty object */
            if (SYSTEMLOCATOR_CreateEmpty(pParam->pEntityList[objectCount].protocol,
                                          pParam->pEntityList[objectCount].type,
                                          &handle1) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: failed to create empty handle for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1U;
                break;
            }

            /* clone handle1 to handle2 */
            if (SYSTEMLOCATOR_Clone(handle1,&handle2) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: failed to clone handle1 to  handle2 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1U;
                break;
            }

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_GetObject(handle1,&locatorHandlePtr))
            {
                    DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Failed in call to SYSTEMUTIL_HDL_LockHandle."));
                retVal = 1U;    
            }
          
            /* change the handle1 locator to become invalid */            
            MAKE_LOCATOR_INVALID(locatorHandlePtr);

            /* get the locator pointer for handle1 */
            locator1Ptr = SYSTEMLOCATOR_MEM_OBJECT_OF(locatorHandlePtr);
                       
            (void) checkInvalidLocatorPtr(locator1Ptr, objectCount, pParam);

           
            /* test SYSTEMLOCATOR_GetSize with an invalid handle */                          
            if (SYSTEMLOCATOR_GetSize(handle1, &size) == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: FAILURE: SYSTEMLOCATOR_GetSize succeeded with an invalid handle"));
                retVal = 1U;                  
            }                                   
          
            /* test the clone function */
            if (SYSTEMLOCATOR_Clone(handle1,&handle3) 
                                          == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("CheckInvalidLocatorHandle: clone succeeded with an invalid locator"));
                retVal = 1U;
                break;
            }                                    
           
            /* test the SYSTEMLOCATOR_DeSerialize function */
            if (SYSTEMLOCATOR_DeSerialize((uint8_t*)locatorHandlePtr, &handle3, &bytesRead) 
                                          == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("CheckInvalidLocatorHandle: deserialize succeeded with an invalid locator"));
                retVal = 1U;
                break;
            }  
        
            /* try to compare the two locators */
            if (SYSTEMLOCATOR_Compare(handle1, handle2, &compareResult) == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: FAILURE: compare succeeded with an invalid locator handle1 "));
                retVal = 1U;
                break;
            }

            
            /* try to compare the two locators' properties */
            if (SYSTEMLOCATOR_CompareProperties(handle1, handle2, &compareResult) == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: FAILURE: compare properties succeeded with an invalid locator handle1 "));
                retVal = 1U;
                break;
            }

            /* try to clone the handle1 locator's properties */
            if (SYSTEMLOCATOR_CloneProperties(handle1, handle2) == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: FAILURE: clone properties succeeded with an invalid locator handle "));
                retVal = 1U;
                break;
            }
     
            /* test the SYSTEMLOCATOR_GetSerializedSize function on an invalid locator */
            if (SYSTEMLOCATOR_GetSerializedSize(handle1, &size) == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: FAILURE: get serialized size succeeded with an invalid locator handle "));
                retVal = 1U;
                break;
            }
            
      
            
            /* change the handle1 locator to become valid again,
             * and the handle2 to become invalid */
            MAKE_LOCATOR_VALID(locatorHandlePtr);
            
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_GetObject(handle2,&locatorHandlePtr2))
            {
                    DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Failed in call to SYSTEMUTIL_HDL_LockHandle."));
                retVal = 1U;    
            }
            
            MAKE_LOCATOR_INVALID(locatorHandlePtr2);

            /* try to clone the handle1 locator's properties */
            if (SYSTEMLOCATOR_CloneProperties(handle1, handle2) == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: FAILURE: clone properties succeeded with an invalid locator handle "));
                retVal = 1U;
                break;
            }

        
            /* fix the handle2 */
            MAKE_LOCATOR_VALID(locatorHandlePtr2);
                        
            /* if handle 3 exists, delete it */
            if (SYSTEMLOCATOR_ILLEGAL_HANDLE != handle3)
            {
                if (SYSTEMLOCATOR_Delete(handle3) != SYSTEMLOCATOR_STATUS_OK)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckInvalidLocatorHandle: CAN NOT DELETE handle3 type 0x%X", 
                                   (int)pParam->pEntityList[objectCount].type));
                    retVal = 1U;
                    break;
                }
            }
                        
            /* now delete the handle 2 locator */
            if (SYSTEMLOCATOR_Delete(handle2) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: CAN NOT DELETE handle2 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1U;
                break;
            }
            
            /* now delete the handle1 locator */
            if (SYSTEMLOCATOR_Delete(handle1) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidLocatorHandle: CAN NOT DELETE handle1 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1U;
                break;
            }    
        }
        /* increment object count */
        objectCount++;
    }

    handle1 = SYSTEMLOCATOR_NULL_HANDLE;
    if (SYSTEMLOCATOR_GetSerializedSize(handle1, &size) != SYSTEMLOCATOR_STATUS_OK)
    {
	DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Failed to get size of NULL locator"));
	retVal = 1U;
    }
    
    if (size != 3U)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Size of NULL locator is wrong"));
        retVal = 1U;
    }

    size = 5U;
    if (SYSTEMLOCATOR_Serialize(handle1, serializeBuffer, &size) != SYSTEMLOCATOR_STATUS_OK)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Failed to serialise NULL locator"));
        retVal = 1U;
    }

    if(SYSTEMLOCATOR_DeSerialize(serializeBuffer, &handle2, &bytesRead) != SYSTEMLOCATOR_STATUS_OK)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Failed to deserialise NULL locator"));
        retVal = 1U;

    }

    if (handle2 != SYSTEMLOCATOR_NULL_HANDLE)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Failed to deserialise NULL locator correctly"));
        retVal = 1U;

    }

    if (bytesRead != 3U)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                      ("CheckInvalidLocatorHandle: Size reported for deserialising null locator is incorrect"));
        retVal = 1U;

    }
    
    CU_ASSERT_EQUAL(retVal, 0U);
    
    DIAG_LOG_RETURN(testDiagSegId, ("CheckInvalidLocatorHandle: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
#endif
    return retVal;
}
/*
 * @brief calls some functions with invalid parameter values
 * @param[in] param Thread parameters
 */
static uint32_t CheckInvalidParams(const suite11ThreadParam * pParam)
{
    uint32_t retVal = 0U;
#if 0
    uint16_t tempUint16;
    SYSTEMLOCATOR_property propertyStruct;
    SYSTEMLOCATOR_property* propertyStructPtr = &propertyStruct;
    uint8_t* too_long_string;
    SYSTEMLOCATOR_Handle handle;
    
    DIAG_DECLARE_FUNCTION("CheckInvalidParams");

    propertyStruct.propertyType = PROP_INVALID;    
    if (SYSTEMLOCATOR_getNextPropertyId(&propertyStructPtr) == SYSTEMLOCATOR_STATUS_OK)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_getNextPropertyId succeeded with invalid parameter"));
    }
    
    /* invalid protocol */
    TEST_SYSTEMLOCATOR_GET_VAR_DATA_OFFSET(0U, 0U);
    TEST_SYSTEMLOCATOR_GET_VAR_DATA_OFFSET(SYSTEMLOCATOR_MAX_NUM_PROTOCOL + 1U, 0U);    
    /* invalid type */    
    TEST_SYSTEMLOCATOR_GET_VAR_DATA_OFFSET(SYSTEMLOCATOR_PROTOCOL_DVB, 0U);
    TEST_SYSTEMLOCATOR_GET_VAR_DATA_OFFSET(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_MAX_NUM_OBJECTS + 1U);
    
    /* invalid protocol */
    TEST_SYSTEMLOCATOR_GET_FIRST_PROP_ID(0U, 0U);
    TEST_SYSTEMLOCATOR_GET_FIRST_PROP_ID(SYSTEMLOCATOR_MAX_NUM_PROTOCOL + 1U, 0U);    
    /* invalid type */    
    TEST_SYSTEMLOCATOR_GET_FIRST_PROP_ID(SYSTEMLOCATOR_PROTOCOL_DVB, 0U);
    TEST_SYSTEMLOCATOR_GET_FIRST_PROP_ID(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_MAX_NUM_OBJECTS + 1U);    
    
    /* invalid protocol */
    TEST_SYSTEMLOCATOR_GET_PROP_OFFSET(0U, 
                                       SYSTEMLOCATOR_TYPE_NETWORK, 
                                       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID);    
    TEST_SYSTEMLOCATOR_GET_PROP_OFFSET(SYSTEMLOCATOR_MAX_NUM_PROTOCOL + 1U, 
                                       SYSTEMLOCATOR_TYPE_NETWORK, 
                                       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID);    
    /* invalid type */
    TEST_SYSTEMLOCATOR_GET_PROP_OFFSET(SYSTEMLOCATOR_PROTOCOL_DVB, 
                                       0U, 
                                       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID);    
    TEST_SYSTEMLOCATOR_GET_PROP_OFFSET(SYSTEMLOCATOR_PROTOCOL_DVB, 
                                       SYSTEMLOCATOR_MAX_NUM_OBJECTS + 1U, 
                                       SYSTEMLOCATOR_PROPID_S_HOST_NAME);   
    /* invalid protocol/type combination */
    TEST_SYSTEMLOCATOR_GET_PROP_OFFSET(SYSTEMLOCATOR_PROTOCOL_DVB, 
                                       SYSTEMLOCATOR_TYPE_IP_NETWORK_PORT, 
                                       SYSTEMLOCATOR_PROPID_S_HOST_NAME);
                         
    /* create a very long string */
    too_long_string = (uint8_t*)malloc(ENCODE_DECODE_SCRATCHPAD_MEM_SIZE + 2U);
    if (too_long_string != NULL)
    {
        memset(too_long_string, 1, ENCODE_DECODE_SCRATCHPAD_MEM_SIZE + 1U);
        too_long_string[ENCODE_DECODE_SCRATCHPAD_MEM_SIZE + 1U] = 0U;
        
        /* now test all the locator creation functions with the too long string */
        if (SYSTEMLOCATOR_CreateLocatorFromFileURI(too_long_string, &handle) == SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                  ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_CreateLocatorFromFileURI succeeded with a too long string"));
            retVal = 1U;                  
        }   
             
        if (SYSTEMLOCATOR_CreateLocatorFromDvbsiURI(too_long_string, &handle) == SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                  ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_CreateLocatorFromDvbsiURI succeeded with a too long string"));
            retVal = 1U;                  
        }   
        
        if (SYSTEMLOCATOR_CreateLocatorFromGenericURI(too_long_string, &handle) == SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                  ("CheckInvalidParams: FAILURE: SYSTEMLOCATOR_CreateLocatorFromGenericURI succeeded with a too long string"));
            retVal = 1U;                  
        }   
        
        /* now test the SYSTEMLOCATOR_Create function for all possible protocols with the too_long_string */
        TEST_SYSTEMLOCATOR_CREATE(SYSTEMLOCATOR_NDS_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_NDS_URI_PREAMBLE);
        TEST_SYSTEMLOCATOR_CREATE(SYSTEMLOCATOR_FILE_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_FILE_URI_PREAMBLE);
        TEST_SYSTEMLOCATOR_CREATE(SYSTEMLOCATOR_DVB_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_DVB_URI_PREAMBLE);
        TEST_SYSTEMLOCATOR_CREATE("http://", strlen("http://"));
        
        free(too_long_string);
    }
    DIAG_LOG_FN_ENTRY(testDiagSegId);
    DIAG_LOG_RETURN(testDiagSegId, ("CheckInvalidParams: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
#endif

    return retVal;
}

/*
 * @brief Checks the initialization functions
 * @param[in] param Thread parameters
 */
static uint32_t CheckInitFunctions(const suite11ThreadParam * pParam)
{
    uint32_t retVal = 0U;
    
    DIAG_DECLARE_FUNCTION("CheckInitFunctions");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    
    /* try to call SYSTEMLOCATOR_initUriMem - it should fail, because system locator is already initialized */
    if (SYSTEMLOCATOR_STATUS_OK == SYSTEMLOCATOR_initUriMem())
    {
        DIAG_LOG_ERROR(testDiagSegId, ("CheckInitFunctions: FAILURE: SYSTEMLOCATOR_initUriMem succeeded when called the second time"));
        retVal = 1U;
    }
    /* try to call SYSTEMLOCATOR_initPropertiesMem - it should fail, because system locator is already initialized */
    #if 0
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_initPropertiesMem())
    {
        DIAG_LOG_ERROR(testDiagSegId, ("CheckInitFunctions: FAILURE: SYSTEMLOCATOR_initPropertiesMem failed when called the second time"));
        retVal = 1U;
    }
    #endif
    else
    {
        /* All is well */
    }
    DIAG_LOG_RETURN(testDiagSegId, ("CheckInitFunctions: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
    return retVal;
}
/*
 * @brief test life cycle
 * @param[in] param thread parameters for this test
 */
uint32_t suite11TestLifeCycle(threadParam* param)
{
    uint32_t retVal = 1U;
    
    DIAG_DECLARE_FUNCTION("suite11TestLifeCycle");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    SYSTEMLOCATOR_ARG_COULD_BE_CONST(param);

    do
    {
        switch (param->testType)
        {
            case TEST_TYPE_HANDLE_COMPARE_DIFFERENT:
                if (CheckCompareDifferent(param) == 0U)
                {
                    retVal = 0U;
                }
                break;                
            case TEST_TYPE_HANDLE_INVALID_LOCATOR:
                if (CheckInvalidLocatorHandle(param) == 0U)
                {
                    retVal = 0U;
                }    
                break;
            case TEST_TYPE_INIT_FUNCTIONS:
                if (CheckInitFunctions(param) == 0U)
                {
                    retVal = 0U;
                }    
                break;                                
            case TEST_TYPE_INVALID_PARAMS:
                if (CheckInvalidParams(param) == 0U)
                {
                    retVal = 0U;
                }    
                break;                
                
            default:
                DIAG_LOG_ERROR(testDiagSegId, ("suite11TestLifeCycle: invalid test type"));
                break;
        }
    }
    while (0);

    DIAG_LOG_RETURN(testDiagSegId, ("suite11TestLifeCycle: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
      
    return retVal;
}

#ifdef USE_START_THREAD_IN_EVOLUTION /*Temporary change for Porting*/
/*
 * @brief start test threads
 * @param[in] numberThreadsToCreate number of threads to create
 * @param[in] param thread parameters for this test
 */
uint32_t Suite11StartThread(suite11ThreadParam * param)
{
    uint32_t  retVal = 0U;
    pthread_t threadId;
    void      * result = NULL;
    bool      threadProblem = false;
    pthread_attr_t attr;
    struct sched_param sched;
    
    DIAG_DECLARE_FUNCTION("Suite11StartThread");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    
    do
    {
        /* initialise the attr structure */
        if (pthread_attr_init(&attr) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Error in calling pthread_attr_init"));
            break;
        }

        if (pthread_attr_setschedpolicy(&attr, SCHED_RR) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Error in calling pthread_attr_setschedpolicy"));
            break;
        }

        if (pthread_attr_getschedparam(&attr, &sched) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Error in calling pthread_attr_getschedparam"));
            break;
        }

        sched.sched_priority = sched_get_priority_max(SCHED_RR) - 8;  /* this is the maximum possible priority */

        if (pthread_attr_setschedparam(&attr, &sched) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Error in calling pthread_attr_setschedparam"));
            break;
        }

        if (pthread_attr_setscope(&attr, PTHREAD_SCOPE_SYSTEM) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Error in calling pthread_attr_setscope"));
            break;
        }

        /* create the thread */
        DIAG_LOG_INFO(testDiagSegId, ("starting thread"));

        if (pthread_create(&threadId, &attr, suite11TestLifeCycle, ((void *)param)) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Suite11StartThread: error in spawning thread"));
            CU_FAIL("error in spawn a thread");
            threadProblem = true;
            break;
        }

        /* join the thread */
        if (pthread_join(threadId, &result) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Suite11StartThread: error in joining thread"));
            CU_FAIL("error in joining a thread");
            DIAG_LOG_ERROR(testDiagSegId, ("Suite11StartThread: FAILED!"));
            break;
        }

        if (*((uint32_t  *)result) != 0U)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("Suite11StartThread: error in thread"));
            CU_FAIL("error in thread");
            break;
        }

        free(result);

        retVal = 0U;
        break;
    }
    while (0);

    if (threadProblem == true)
    {
        /* set top bit */
        retVal |= TEST_THREAD_BIT_MASK;
    }
    else
    {
        /* unset top bit */
        retVal &= ~TEST_THREAD_BIT_MASK;
    }

    DIAG_LOG_RETURN(testDiagSegId, ("Suite11StartThread: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, (retVal));

    return retVal;
}
#endif /*USE_START_THREAD_IN_EVOLUTION*/
/**
 * BCH_test1: create any valid objects 
 *
 * @brief BCH_test1
**/
void BCH_test1(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test1");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_URI;
    param1.pEntityList = Test1EntityList;
    param1.numberOfEntities = TEST1_NUMBER_ENTITIES;
    
     retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 1 PASSED"));
        CU_PASS("suite 11 test 1 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
           DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 1 FAILED"));
        CU_FAIL("suite 11 test 1 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 11 test 1: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BCH_test2: create any valid objects 
 *
 * @brief BCH_test2
**/
void BCH_test2(void)
{
    uint32_t retVal = 1U;
    threadParam param1;
    DIAG_DECLARE_FUNCTION("test2");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_URI_VALID_HANDLE_CREATE;
    param1.protocol = SYSTEMLOCATOR_PROTOCOL_XSI;
    param1.pEntityList = Test2EntityList;
    param1.numberOfEntities = TEST2_NUMBER_ENTITIES;
    
    retVal = startThreads(1U, &param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 2 PASSED"));
        CU_PASS("suite 11 test 2 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 2 FAILED"));
        CU_FAIL("suite 11 test 2 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 11 test 2: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BCH_test3: create any valid objects
 *
 * @brief BCH_test3
**/
void BCH_test3(void)
{
    uint32_t retVal = 1U;
    suite11ThreadParam param1;
    DIAG_DECLARE_FUNCTION("test3");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_COMPARE_DIFFERENT;
    param1.pEntityList = Test3EntityList;
    param1.numberOfEntities = TEST3_NUMBER_ENTITIES;
    
    retVal = Suite11StartThread(&param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 3 PASSED"));
        CU_PASS("suite 11 test 2 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 3 FAILED"));
        CU_FAIL("suite 11 test 2 FAILED");
    }

    DIAG_LOG_RETURN(testDiagSegId, ("suite 11 test 3: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BCH_test4: create any valid objects 
 *
 * @brief BCH_test4
**/
void BCH_test4(void)
{
    #if 0
    uint32_t retVal = 1U;
    suite11ThreadParam param1;
    DIAG_DECLARE_FUNCTION("test4");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_HANDLE_INVALID_LOCATOR;
    param1.pEntityList = Test4EntityList;
    param1.numberOfEntities = TEST4_NUMBER_ENTITIES;
    
    retVal = Suite11StartThread(&param1);

    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 4 PASSED"));
        CU_PASS("suite 11 test 4 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 4 FAILED"));
        CU_FAIL("suite 11 test 4 FAILED");
    }
    
    DIAG_LOG_RETURN(testDiagSegId, ("suite 11 test 4: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
    #endif
}

/**
 * BCH_test5: check the init functions
 *
 * @brief BCH_test5
**/
void BCH_test5(void)
{
    uint32_t retVal = 1U;
    suite11ThreadParam param1;
    DIAG_DECLARE_FUNCTION("test5");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_INIT_FUNCTIONS;
    param1.pEntityList = NULL;
    param1.numberOfEntities = 0U;
    
    retVal = Suite11StartThread(&param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 5 PASSED"));
        CU_PASS("suite 11 test 5 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 5 FAILED"));
        CU_FAIL("suite 11 test 5 FAILED");
    }
    
    DIAG_LOG_RETURN(testDiagSegId, ("suite 11 test 5: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

/**
 * BCH test6: check some functions with invalid parameters
 *
 * @brief BCH_test6
**/
void BCH_test6(void)
{
    uint32_t retVal = 1U;
    suite11ThreadParam param1;
    DIAG_DECLARE_FUNCTION("test6");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    /* carry out valid create test */
    param1.testType = TEST_TYPE_INVALID_PARAMS;
    param1.pEntityList = NULL;
    param1.numberOfEntities = 0U;
    
    retVal = Suite11StartThread(&param1);
    
    if (retVal == 0U)
    {
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 6 PASSED"));
        CU_PASS("suite 11 test 6 PASSED");
    }
    else
    {
        if ((retVal & TEST_THREAD_BIT_MASK) == TEST_THREAD_BIT_MASK)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("THREAD PROBLEM"));
        }
        
        DIAG_LOG_INFO(testDiagSegId, ("suite 11 test 6 FAILED"));
        CU_FAIL("suite 11 test 6 FAILED");
    }
    
    DIAG_LOG_RETURN(testDiagSegId, ("suite 11 test 6: retVal = %d", retVal));
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
}

void SYSTEMLOCATOR_test_suite_11_add(uint8_t subTestNumber)
{
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_test_suite_11_add");
    
    pTestSuite1 = CU_add_suite("SYSTEMLOCATOR test suite 11",
                  SYSTEMLOCATOR_test_suite_11_Init, SYSTEMLOCATOR_test_suite_11_Cleanup);

    if (subTestNumber == 0U)
    {
       TEST1();
       TEST2();
       TEST3();
#ifndef SYSTEMLOCATOR_RELEASE_BUILD       
       TEST4();
#endif       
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
            case 3:
                TEST3();
                break;                
#ifndef SYSTEMLOCATOR_RELEASE_BUILD       
            case 4:
                TEST4();
                break;
#endif                
            case 5:
                TEST5();
                break;  
            case 6:
                TEST6();
                break;  
            default:
                DIAG_LOG_INFO(testDiagSegId, ("SSM_test_suite_11_add: bad sub test number"));
                break;
        }
    }
}


