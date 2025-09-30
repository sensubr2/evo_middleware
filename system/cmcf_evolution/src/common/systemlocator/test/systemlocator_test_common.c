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
    SYSTEMLOCATOR test common functions

    Change History
    
    Date        Author      Description
    3/5/06      Andy Bolt   Initial version created
*/

#include <stdio.h>
#include <stdlib.h>
#include <CUnit.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <pthread.h>

#include "diag_log.h"
#include "memman_api.h"
#include "memman.h"
#include "systemlocator.h"
#include "systemlocator_xsi2.h"
#include "systemlocator_test_common.h"
#include "systemlocator_internal.h"

#ifdef MEMWATCH
#include "memwatch.h"
#endif

/* remove this and all its uses when string functions are implemented */
#define TEST_STRINGS_USED

/* @brief Max string size */
#define TEST_COMMON_MAX_STRING_SIZE (SYSTEMLOCATOR_MAX_SIZE_ANY + 2U)

/* @brief Invalid string size */
#define TEST_COMMON_ILLEGAL_STRING_SIZE (SYSTEMLOCATOR_MAX_SIZE_ANY + 2U)

/* @brief definition of test string */
#define TEST_STRING "MyString"

/** @brief test diagnostics segment id */
DIAG_LOG_uiSegmentId_t testDiagSegId;


/*
 * @brief set illegal string set
 * @param[in] handle locator handle
 * @param[in] propId property id
 * @param[in] maxStringSize size of string to test
 */
static int SetIllegalString(SYSTEMLOCATOR_Handle handle,
                            SYSTEMLOCATOR_Propid propId,
                            uint32_t maxStringSize);

/*
 * @brief create all handles
 * @param[in] param Thread parameters
 * @param[in] testType type of test (positive/negative)
 * @param[in] handleList handle array
 */
static int CreateAllHandles(const threadParam * pParam,
                     TEST_TYPE testType,
                     SYSTEMLOCATOR_Handle * handleList);


/*
 * @brief delete all handles
 * @param[in] param Thread parameters
 */
static int DeleteAllHandles(const threadParam * pParam,
                     const SYSTEMLOCATOR_Handle * handleList);


/*
 * @brief check cannot create handles from uri's for invalid object types
 * @param[in] param Thread parameters
 */
static int CheckUriInvalidHandleCreation(const threadParam * pParam);


/*
 * @brief test if prop is string or not
 * @param[in] propId property id
 */
static bool isPropString(SYSTEMLOCATOR_Propid propId)
{
    bool stringProp = false;
    DIAG_DECLARE_FUNCTION("isPropString");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    stringProp = (SYSTEMLOCATOR_PROPID_GET_TYPE(propId)== SYSTEMLOCATOR_PROP_TYPE_STRING)? true : false;

    DIAG_LOG_RETURN(testDiagSegId, ("isPropString: stringProp = %d", (int)stringProp));

    DIAG_LOG_FN_EXIT(testDiagSegId, 0);

    return stringProp;
}

/*
 * @brief set valid integer property
 * @param[in] handle locator handle
 * @param[in] propId property id
 */
static int SetPropertyInteger(SYSTEMLOCATOR_Handle handle,
                                   SYSTEMLOCATOR_Propid propId,
                                   uint8_t value_offset)
{
    int retVal = 1;
    uint32_t propValue = 42U;
    DIAG_DECLARE_FUNCTION("SetPropertyInteger");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
    
    propValue += value_offset;
   /* set a value */
   if (SYSTEMLOCATOR_SetIntegerProperty(handle, propId, propValue) != SYSTEMLOCATOR_STATUS_OK)
   {
      DIAG_LOG_ERROR(testDiagSegId,
                ("SetPropertyInteger: can not set prop value, propid = 0x%x",
                (int)propId));
   }
   retVal = 0;

    DIAG_LOG_RETURN(testDiagSegId, ("SetPropertyInteger: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief set valid string property
 * @param[in] handle locator handle
 * @param[in] propId property id
 * @param[in] value_offset this will be added to the second char of testString 
 */
static int SetPropertyString(SYSTEMLOCATOR_Handle handle,
                             SYSTEMLOCATOR_Propid propId,
                             uint8_t value_offset)
{
    int retVal = 1;
    uint8_t testString[] = "MinString";
    DIAG_DECLARE_FUNCTION("SetPropertyString");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    testString[1] += value_offset;
    /* set a test value */
    if (SYSTEMLOCATOR_SetStringProperty(handle, propId, testString) != SYSTEMLOCATOR_STATUS_OK)
    {
        DIAG_LOG_ERROR(testDiagSegId, ("SetPropertyString: can not set test string, propid = 0x%x", (int)propId));
        
    }
       
    retVal = 0;

    DIAG_LOG_RETURN(testDiagSegId, ("SetPropertyString: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief set valid property
 * @param[in] handle locator handle
 * @param[in] propId property id
 * @param[in] value_offset value offset
 */
static int SetProperty(SYSTEMLOCATOR_Handle handle,
                       SYSTEMLOCATOR_Propid propId,
                       uint8_t value_offset)
{
    int retVal = 1;
    DIAG_DECLARE_FUNCTION("SetProperty");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    switch (propId)
    {
       /* isolate string properties */
       case SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS:
       case SYSTEMLOCATOR_PROPID_S_HOST_NAME:
       case SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS:
       case SYSTEMLOCATOR_PROPID_S_FILE:
       case SYSTEMLOCATOR_PROPID_S_URI:
       case SYSTEMLOCATOR_PROPID_S_DVB_URI:
#ifdef TEST_STRINGS_USED
            retVal = SetPropertyString(handle, propId,value_offset);
#else
            retVal = 0;
#endif
            break;
            
       default:
          /* Nothing to be done... */
          break;
    }

    /* must be integer property if here */
    retVal = SetPropertyInteger(handle, propId,value_offset);
    
    retVal = SetPropertyString(handle, propId, value_offset);
    retVal = SetPropertyInteger(handle, propId, value_offset);

    DIAG_LOG_RETURN(testDiagSegId, ("SetProperty: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief compare integer property
 * @param[in] handle1 1st locator handle
 * @param[in] handle2 snd locator handle
 * @param[in] propId property id
 */
static int ComparePropertyInteger(SYSTEMLOCATOR_Handle handle1,
                                  SYSTEMLOCATOR_Handle handle2,
                                  SYSTEMLOCATOR_Propid propId)
{
    int retVal = 1;
    uint32_t propValue1;
    uint32_t propValue2;
    DIAG_DECLARE_FUNCTION("ComparePropertyInteger");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    if (SYSTEMLOCATOR_GetIntegerProperty(handle1, propId, &propValue1) != SYSTEMLOCATOR_STATUS_OK)
    {
          DIAG_LOG_ERROR(testDiagSegId,
                          ("ComparePropertyInteger: can not get handle1 int value, propid = 0x%x",
                           (int)propId));
    }

    if (SYSTEMLOCATOR_GetIntegerProperty(handle2, propId, &propValue2) != SYSTEMLOCATOR_STATUS_OK)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                      ("ComparePropertyInteger: can not get handle2 int value, propid = 0x%x",
                      (int)propId));
    }

    if (propValue1 != propValue2)
    {
        DIAG_LOG_ERROR(testDiagSegId,
                       ("ComparePropertyInteger: INT VALUES DO NOT MATCH (%d vs %d)",
                       (int)propValue1, (int)propValue2));
    }
        
    retVal = 0;


    DIAG_LOG_RETURN(testDiagSegId, ("ComparePropertyInteger: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief compare integer property
 * @param[in] handle1 1st locator handle
 * @param[in] handle2 snd locator handle
 * @param[in] propId property id
 */
static int ComparePropertyString(SYSTEMLOCATOR_Handle handle1,
                                 SYSTEMLOCATOR_Handle handle2,
                                 SYSTEMLOCATOR_Propid propId)
{
    int retVal = 1;
    uint8_t propString1[TEST_COMMON_MAX_STRING_SIZE];
    uint8_t propString2[TEST_COMMON_MAX_STRING_SIZE];
    DIAG_DECLARE_FUNCTION("ComparePropertyString");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    
    do
    {
        if (SYSTEMLOCATOR_GetStringProperty(handle1, propId, TEST_COMMON_MAX_STRING_SIZE, propString1) != SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ComparePropertyString: can not get handle1 string value, propid = 0x%x",
                            (int)propId));
            break;
        }

        if (SYSTEMLOCATOR_GetStringProperty(handle2, propId, TEST_COMMON_MAX_STRING_SIZE, propString2) != SYSTEMLOCATOR_STATUS_OK)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("ComparePropertyString: can not get handle2 string value, propid = 0x%x",
                            (int)propId));
            break;
        }

        if (strcmp((char*)propString1, (char*)propString2) != 0)
        {DIAG_LOG_ERROR(testDiagSegId,
                           ("ComparePropertyString: INT VALUES DO NOT MATCH (%s vs %s)",
                            propString1, propString2));
            break;
        }
        
        retVal = 0;
        break;
    }
    while (0);

    DIAG_LOG_RETURN(testDiagSegId, ("ComparePropertyString: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief compare property
 * @param[in] handle1 1st locator handle
 * @param[in] handle2 2nd locator handle
 * @param[in] propId property id
 */
static int CompareProperty(SYSTEMLOCATOR_Handle handle1,
                           SYSTEMLOCATOR_Handle handle2,
                           SYSTEMLOCATOR_Propid propId)
{
    int retVal = 1;
    DIAG_DECLARE_FUNCTION("CompareProperty");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
       
        switch (SYSTEMLOCATOR_PROPID_GET_TYPE(propId))
        {
            /* isolate string properties */
            case SYSTEMLOCATOR_PROP_TYPE_STRING:
#ifdef TEST_STRINGS_USED
                retVal = ComparePropertyString(handle1, handle2, propId);
#else
                retVal = 0;
#endif
                break;
            default:
                /* must be integer property if here */
                retVal = ComparePropertyInteger(handle1, handle2, propId);
                break;
        }
    }
    while (0);

    DIAG_LOG_RETURN(testDiagSegId, ("SetProperty: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check props in handle created from uri
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int CheckGetAllPropsInHandleFromUri(SYSTEMLOCATOR_Handle handle,
                                           const threadParam * pParam,
                                           uint32_t objectArrayIndex,
                                           const TEST_SYSTEMLOCATOR_OBJECT * testObject,
                                           TEST_URI_TYPE uriType)
{
    int retVal = 0;
    uint32_t  propCount;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue = 0U;
    uint32_t correctMinPropValue = 1U; /* "0x1" */
    uint32_t correctMaxPropValue = 0xFFFFFFFFU;
    uint8_t returnedString[TEST_COMMON_MAX_STRING_SIZE];

    DIAG_DECLARE_FUNCTION("CheckGetAllPropsInHandleFromUri");

    if (pParam->protocol == SYSTEMLOCATOR_PROTOCOL_URI)
    {
        do
        {
            SYSTEMLOCATOR_Type type;
            SYSTEMLOCATOR_Propid prop = SYSTEMLOCATOR_PROP_ID_INVALID;
            
            (void) SYSTEMLOCATOR_GetType(handle, &type);

            if (type == SYSTEMLOCATOR_TYPE_URI_RESOURCE)
            {
                prop = SYSTEMLOCATOR_PROPID_S_URI;
            }
            else if (type == SYSTEMLOCATOR_TYPE_FILE)
            {
                prop = SYSTEMLOCATOR_PROPID_S_FILE;
            }
            else if (type == SYSTEMLOCATOR_TYPE_DVB_SI)
            {
                prop = SYSTEMLOCATOR_PROPID_S_DVB_URI;
            }
            else if (type == SYSTEMLOCATOR_TYPE_SERVICE)
            {
                prop = SYSTEMLOCATOR_PROPID_S_URI;
            }
            else if (type == SYSTEMLOCATOR_TYPE_VOD_ASSET)
            {
                prop = SYSTEMLOCATOR_PROPID_S_URI;
            }
            else
            {
                /* Keep misra happy */
            }
               
            
            /* test string get */

            if (SYSTEMLOCATOR_GetStringProperty(handle,
                                                prop,
                                                TEST_COMMON_MAX_STRING_SIZE,
                                                returnedString)
                                                != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckGetAllPropsInHandleFromUri: DVB ONLY - can not get property SYSTEMLOCATOR_PROPID_S_URI"));
                retVal = 1;
                break;
            }

            DIAG_LOG_INFO(testDiagSegId,
                           ("returnedString %s", returnedString));

            /* check return value is correct */
            if (uriType == TEST_MAX_URI)
            {
                if (strcmp((char*)returnedString, pParam->pEntityList[objectArrayIndex].maxUri) != 0)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckGetAllPropsInHandleFromUri: DVB ONLY - MAX INTEGER VALUE IS NOT CORRECT, SYSTEMLOCATOR_PROPID_S_URI, returnedString = %s",
                                   returnedString));
                    retVal = 1;
                    break;
                }
            }
            else
            {
                if (strcmp((char*)returnedString, pParam->pEntityList[objectArrayIndex].minUri) != 0)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckGetAllPropsInHandleFromUri: DVB ONLY - MIN INTEGER VALUE IS NOT CORRECT, SYSTEMLOCATOR_PROPID_S_URI, returnedString = %s",
                                   returnedString));
                    retVal = 1;
                    break;
                }
            }
        }
        while (0);
    }
    else
    {
        propCount = 0U;
        while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
        {
            pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
            
            if (pProperty->propertyValid == true)
            {
                if (isPropString(pProperty->propertyID))
                {
                    /* test string get */
                    if (SYSTEMLOCATOR_GetStringProperty(handle,
                                                        pProperty->propertyID,
                                                        TEST_COMMON_MAX_STRING_SIZE,
                                                        returnedString)
                                                        != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckGetAllPropsInHandleFromUri: can not get property, propid = 0x%x", 
                                       (int)pProperty->propertyID));
                        retVal = 1;
                        break;
                    }

                    /* check return value is correct */
                    if (uriType == TEST_MAX_URI)
                    {
                        /* special check for SYSTEMLOCATOR_PROPID_S_URI & SYSTEMLOCATOR_PROPID_S_DVB_URI */
                        if (((pParam->pEntityList[objectArrayIndex].type == SYSTEMLOCATOR_TYPE_DVB_SI) ||
                             (pParam->pEntityList[objectArrayIndex].type == SYSTEMLOCATOR_TYPE_URI_RESOURCE)) &&
                            ((pProperty->propertyID == SYSTEMLOCATOR_PROPID_S_URI) ||
                             (pProperty->propertyID == SYSTEMLOCATOR_PROPID_S_DVB_URI)))
                            {
                            if (strcmp((char*)returnedString, pParam->pEntityList[objectArrayIndex].maxUri) != 0)
                            {
                                DIAG_LOG_ERROR(testDiagSegId,
                                               ("CheckGetAllPropsInHandleFromUri: MAX STRING VALUE IS NOT CORRECT, propid = 0x%x, string = %s",
                                               (int)pProperty->propertyID, returnedString));
                                retVal = 1;
                                break;
                            }
                        }
                        else
                        {
                            if (strcmp((char*)returnedString, TEST_URI_MAX_STRING_CHECK) != 0)
                            {
                                DIAG_LOG_ERROR(testDiagSegId,
                                               ("CheckGetAllPropsInHandleFromUri: MAX STRING VALUE IS NOT CORRECT, propid = 0x%x, string = %s",
                                               (int)pProperty->propertyID, returnedString));
                                retVal = 1;
                                break;
                            }
                        }
                    }
                    else
                    {
                        /* special check for SYSTEMLOCATOR_PROPID_S_URI & SYSTEMLOCATOR_PROPID_S_DVB_URI */
                        if (((pParam->pEntityList[objectArrayIndex].type == SYSTEMLOCATOR_TYPE_DVB_SI) ||
                             (pParam->pEntityList[objectArrayIndex].type == SYSTEMLOCATOR_TYPE_URI_RESOURCE)) &&
                            ((pProperty->propertyID == SYSTEMLOCATOR_PROPID_S_URI) ||
                             (pProperty->propertyID == SYSTEMLOCATOR_PROPID_S_DVB_URI)))
                            {
                            if (strcmp((char*)returnedString, pParam->pEntityList[objectArrayIndex].minUri) != 0)
                            {
                                DIAG_LOG_ERROR(testDiagSegId,
                                               ("CheckGetAllPropsInHandleFromUri: MIN STRING VALUE IS NOT CORRECT, propid = 0x%x, string = %s",
                                               (int)pProperty->propertyID, returnedString));
                                retVal = 1;
                                break;
                            }
                        }
                        else
                        {
                            if (strcmp((char*)returnedString, TEST_URI_MIN_STRING_CHECK) != 0)
                            {
                                DIAG_LOG_ERROR(testDiagSegId,
                                               ("CheckGetAllPropsInHandleFromUri: MIN STRING VALUE IS NOT CORRECT, propid = 0x%x, string = %s",
                                               (int)pProperty->propertyID, returnedString));
                                retVal = 1;
                                break;
                            }
                        }
                    }
                    
                }
                else
                {
                    SYSTEMLOCATOR_INT_TYPE intType;
                    SYSTEMLOCATOR_Type type;
                    SYSTEMLOCATOR_Protocol proto;
                    uint32_t size;
                    
                                
                    (void) SYSTEMLOCATOR_GetType(handle, &type);
                    (void) SYSTEMLOCATOR_GetProtocol(handle, &proto);
                    intType = SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(proto, type);
                    (void) SYSTEMLOCATOR_getPropertySize(intType, pProperty->propertyID, &size);
                    if (size == 4U)
                    {
                        correctMaxPropValue = 0xFFFFFFFFU;
                    }
                    else if (size == 2U)
                    {
                        correctMaxPropValue = 0xFFFFU;
                    }
                    else if (size == 1U)
                    {
                        correctMaxPropValue = 0xFFU;
                    }
                    else
                    {
                        correctMaxPropValue = 0xFFFFFFFFU;
                    }
                    /* test integer get */
                    if (SYSTEMLOCATOR_GetIntegerProperty(handle,
                                                         pProperty->propertyID,
                                                         &propValue)
                                                         != SYSTEMLOCATOR_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckGetAllPropsInHandleFromUri: can not get property before set,propid = 0x%x",
                                       (int)pProperty->propertyID));
                        retVal = 1;
                        break;
                    }

                    /* check return value is correct */
                    if (uriType == TEST_MAX_URI)
                    {
                        if (propValue != correctMaxPropValue)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllPropsInHandleFromUri: MAX INTEGER VALUE IS NOT CORRECT, propid = 0x%x, propValue = %d",
                                           (int)pProperty->propertyID, propValue));
                            retVal = 1;
                            break;
                        }
                    }
                    else
                    {
                        if (propValue != correctMinPropValue)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllPropsInHandleFromUri: MIN INTEGER VALUE IS NOT CORRECT, propid = 0x%x, propValue = %d",
                                           (int)pProperty->propertyID, propValue));
                            retVal = 1;
                            break;
                        }
                    }
                }

            }
            propCount++;
        }
    }

    return retVal;
}

/*
 * @brief create all handles
 * @param[in] param Thread parameters
 * @param[in] testType type of test (positive/negative)
 * @param[in] handleList handle array
 */
static int CreateAllHandles(const threadParam * pParam,
                     TEST_TYPE testType,
                     SYSTEMLOCATOR_Handle * handleList)
{
    int retVal = 0;
    uint32_t objectCount = 0U;
    SYSTEMLOCATOR_Type returnedType;
    SYSTEMLOCATOR_Protocol returnedProtocol;
    uint32_t size;
    uint8_t * uriBuffer;
    
    DIAG_DECLARE_FUNCTION("CreateAllHandles");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    if (pParam->numberOfEntities <= SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES)
    {
        switch (testType)
        {
            case TEST_TYPE_HANDLE_VALID_CREATE:
            {
                while (objectCount < pParam->numberOfEntities)
                {
                    /* check if this object is valid for this protocol */
                    if (pParam->pEntityList[objectCount].typeValid == true)
                    {
                        DIAG_LOG_INFO(testDiagSegId,
                                      ("CreateAllHandles: creating empty object type 0x%x",
                                      (int)pParam->pEntityList[objectCount].type));
                        
                        /* create an empty object */
                        if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                                      pParam->pEntityList[objectCount].type,
                                                      &handleList[objectCount]) 
                                                      != SYSTEMLOCATOR_STATUS_OK)
        
                         
                        {
                            DIAG_LOG_ERROR(testDiagSegId, ("CreateAllHandles: failed to create empty locator for type 0x%X",
                                    (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* check protocol */
                        if (SYSTEMLOCATOR_GetProtocol(handleList[objectCount],
                                                      &returnedProtocol)
                                                      != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId, ("CreateAllHandles: failed to get protocol for type 0x%X",
                                   (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        if (returnedProtocol != pParam->protocol)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: PROTOCOLS DO NOT MATCH"));
                            retVal = 1;
                            break;
                        }

                        /* check type */
                        if (SYSTEMLOCATOR_GetType(handleList[objectCount], &returnedType)
                                                      != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to get object type for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }
                        
                        if (returnedType != pParam->pEntityList[objectCount].type)
                        {
                            DIAG_LOG_ERROR(testDiagSegId, 
                                           ("CreateAllHandles: TYPES DO NOT MATCH"));
                            retVal = 1;
                            break;
                        }
                    }
                    
                    /* increment object count */
                    objectCount++;
                }
            }
            break;

            case TEST_TYPE_HANDLE_INVALID_CREATE:
            {
                while ((objectCount < pParam->numberOfEntities) &&
                       (pParam->numberOfEntities <= SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES))
                {
                    /* check if this object is valid for this protocol */
                    if (pParam->pEntityList[objectCount].typeValid == false)
                    {
                        DIAG_LOG_INFO(testDiagSegId,
                                      ("CreateAllHandles: creating empty object type 0x%x",
                                      (int)pParam->pEntityList[objectCount].type));

                        /* create an empty object */
                        if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                                      pParam->pEntityList[objectCount].type,
                                                      &handleList[objectCount]) 
                                                      == SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId, 
                                           ("CreateAllHandles: failed as could create empty locator for invalid type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }
                         
                        if(SYSTEMLOCATOR_ILLEGAL_HANDLE != handleList[objectCount])
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed as handle not equal to SYSTEMLOCATOR_ILLEGAL_HANDLE 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }
                    }
                    
                    /* increment object count */
                    objectCount++;
                }
            }
            break;

            case TEST_TYPE_URI_VALID_HANDLE_CREATE:
            {
                while (objectCount < pParam->numberOfEntities)
                {
                    SYSTEMLOCATOR_Type locator_type = SYSTEMLOCATOR_TYPE_INVALID;

                    /* check if this object is valid for this protocol */
                    if (pParam->pEntityList[objectCount].typeValid == true)
                    {
                        DIAG_LOG_INFO(testDiagSegId,
                                      ("CreateAllHandles: URI creating empty object type 0x%x",
                                      (int)pParam->pEntityList[objectCount].type));
                        /* create handle from uri */
                        if (SYSTEMLOCATOR_Create((uint8_t*)pParam->pEntityList[objectCount].minUri,
                                                 &handleList[objectCount]) 
                                                 != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to create handle from min URI for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* Check correct type of locator created */
                        if (SYSTEMLOCATOR_GetType(handleList[objectCount],
                                                  &locator_type) != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to retrieve created URI type for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        if (locator_type != pParam->pEntityList[objectCount].type)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                               ("CreateAllHandles: created object type 0x%x does not match expected 0x%X",
                                               locator_type, pParam->pEntityList[objectCount].type));
                                retVal = 1;
                                break;
                        }

                        /* check props in locator */
                        if (CheckGetAllPropsInHandleFromUri(handleList[objectCount],
                                                        pParam,
                                                        objectCount,
                                                        &pParam->pEntityList[objectCount].object,
                                                        TEST_MIN_URI) != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to check props for min URI of type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* check locator size */

                        if (SYSTEMLOCATOR_GetSize(handleList[objectCount], 
                                                  &size) != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to get handle size after uri creation for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }
#if 0
                        /* check size */
                        if (size != (uint32_t)(strlen(pParam->pEntityList[objectCount].minUri) + 1U))
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: MIN URI SIZES DO NOT MATCH for type real %d, returned %d",
                                           (strlen(pParam->pEntityList[objectCount].minUri) + 1), size));
                            retVal = 1;
                            break;
                        }
#endif
                        /* malloc the buffer */
                        uriBuffer = malloc((size_t) size);

                        if (uriBuffer == NULL)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: malloc failed for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* copy to buffer */
                        if (SYSTEMLOCATOR_GetURI(handleList[objectCount],
                                                 size,
                                                 uriBuffer) != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to get uri for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* check buffer matches correct uri */
                        if (strcmp((char*)uriBuffer, pParam->pEntityList[objectCount].minUri) != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: Min URI's DO NOT MATCH for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* free uriBuffer */
                        if (uriBuffer != NULL)
                        {
                            free (uriBuffer);
                        }

                        /* delete handle so can re-use */
                        if (SYSTEMLOCATOR_Delete(handleList[objectCount]) 
                                                 != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to delete min URI handle for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }
                        
                        
                        /* create handle from uri */
                        if (SYSTEMLOCATOR_Create((uint8_t*)pParam->pEntityList[objectCount].maxUri,
                                                 &handleList[objectCount]) 
                                                 != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to create handle from max URI for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* check props in locator */
                        if (CheckGetAllPropsInHandleFromUri(handleList[objectCount],
                                                        pParam,
                                                        objectCount,
                                                        &pParam->pEntityList[objectCount].object,
                                                        TEST_MAX_URI) != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to check props for max URI of type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* check locator size */
                        if (SYSTEMLOCATOR_GetSize(handleList[objectCount], 
                                                  &size) != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to get handle size after uri creation for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }
#if 0
                        /* check size */
                        if (size != (uint32_t)(strlen(pParam->pEntityList[objectCount].maxUri) + 1U))
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: MAX URI SIZES DO NOT MATCH for type real %d, returned %d",
                                           (strlen(pParam->pEntityList[objectCount].maxUri) + 1), size));
                            retVal = 1;
                            break;
                        }
#endif
                        /* malloc the buffer */
                        uriBuffer = malloc((size_t) size);

                        if (uriBuffer == NULL)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: malloc failed for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* copy to buffer */
                        if (SYSTEMLOCATOR_GetURI(handleList[objectCount],
                                                 size,
                                                 uriBuffer) != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: failed to get uri for type 0x%X",
                                           (int)pParam->pEntityList[objectCount].type));
                            retVal = 1;
                            break;
                        }

                        /* check buffer matches correct uri */
                        if (strcmp((char*)uriBuffer, pParam->pEntityList[objectCount].maxUri) != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CreateAllHandles: URI's DO NOT MATCH for type 0x%X %s != %s",
                                           (int)pParam->pEntityList[objectCount].type,
                                           uriBuffer,
                                           pParam->pEntityList[objectCount].maxUri));
                            retVal = 1;
                            break;
                        }

                        /* free uriBuffer */
                        if (uriBuffer != NULL)
                        {
                            free (uriBuffer);
                        }

                    }

                    /* increment object count */
                    objectCount++;
                }
            }
            break;

            default:
            {
                DIAG_LOG_ERROR(testDiagSegId,
                              ("CreateAllHandles: BAD TEST TYPE, testType = 0x%X",
                              (int)testType));
                retVal = 1;
            }
            break;
        }
    }
    else
    {
        DIAG_LOG_ERROR(testDiagSegId, 
                       ("CreateAllHandles: TOO MANY OBJECTS"));
        retVal = 1;
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CreateAllHandles: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}


/*
 * @brief delete all handles
 * @param[in] param Thread parameters
 */
static int DeleteAllHandles(const threadParam * pParam,
                            const SYSTEMLOCATOR_Handle * handleList)
{
    int retVal = 0;
    uint32_t objectCount = 0U;

    DIAG_DECLARE_FUNCTION("DeleteAllHandles");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    if (pParam->numberOfEntities <= SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES)
    {
        while ((objectCount < pParam->numberOfEntities) &&
               (pParam->numberOfEntities <= SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES))
        {
            /* check if this object is valid for this protocol */
            if (pParam->pEntityList[objectCount].typeValid == true)
            {
                DIAG_LOG_INFO(testDiagSegId,
                              ("DeleteAllHandles: deleting empty object type 0x%x",
                              (int)pParam->pEntityList[objectCount].type));

                /* now delete the locator */
                if (SYSTEMLOCATOR_Delete(handleList[objectCount]) != SYSTEMLOCATOR_STATUS_OK)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("DeleteAllHandles: CAN NOT DELETE type 0x%X", 
                                   (int)pParam->pEntityList[objectCount].type));
                    retVal = 1;
                    break;
                }
            }
            
            /* increment object count */
            objectCount++;
        }
    }
    else
    {
        DIAG_LOG_ERROR(testDiagSegId, 
                       ("DeleteAllHandles: TOO MANY OBJECTS"));
        retVal = 1;
    }

    DIAG_LOG_RETURN(testDiagSegId, ("DeleteAllHandles: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}


/*
 * @brief check object creation function
 * @param[in] param Thread parameters
 */
int CheckHandleValidCreation(const threadParam * pParam)
{
    int retVal = 0;
    SYSTEMLOCATOR_Handle handle[SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES];

    DIAG_DECLARE_FUNCTION("CheckHandleValidCreation");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    retVal = CreateAllHandles(pParam, TEST_TYPE_HANDLE_VALID_CREATE, handle);


    if (retVal == 0)
    {
        retVal = DeleteAllHandles(pParam, handle);
        
        if (retVal != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleValidCreation: OBJECT DELETION FAILED"));
        }
    }
    else
    {
        DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleValidCreation: BAD VALID OBJECT CREATION"));
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckHandleValidCreation: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check invalid object creation function
 * @param[in] param Thread parameters
 */
int CheckHandleInvalidCreation(const threadParam * pParam)
{
    int retVal = 0;
    SYSTEMLOCATOR_Handle handle[SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES];

    DIAG_DECLARE_FUNCTION("CheckHandleInvalidCreation");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    retVal = CreateAllHandles(pParam, TEST_TYPE_HANDLE_INVALID_CREATE, handle);

    if (retVal != 0)
    {
        DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleInvalidCreation: BAD INVALID OBJECT CREATION"));
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckHandleInvalidCreation: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check all props are NULL incrementing count
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int CheckNullPropsIncrement(TEST_LOCATOR_PARAM testParams,
                                   const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;
    uint32_t propCount;
    SYSTEMLOCATOR_Handle handle;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue;
#ifdef TEST_STRINGS_USED
    uint8_t returnedString[TEST_COMMON_MAX_STRING_SIZE];
#endif

    DIAG_DECLARE_FUNCTION("CheckNullPropsIncrement");

    propCount = 0U;
    while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
    {
        pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
        
        if (pProperty->propertyValid == true)
        {
            switch (testParams.locatorType)
            {
                case TEST_LOCATOR_HANDLE:
                {
                    handle = (uint32_t)testParams.locator;
                    if (isPropString(pProperty->propertyID))
                    {
                        /* test string get */
#ifdef TEST_STRINGS_USED
                        if (SYSTEMLOCATOR_GetStringProperty(handle, pProperty->propertyID, TEST_COMMON_MAX_STRING_SIZE, returnedString)
                                                            != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsIncrement: can not get property before set,propid = 0x%x", 
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check returned string is null */
                        if (strcmp((char*)returnedString, "") != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsIncrement: returned a non-zero property value,propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
#endif
                    }
                    else
                    {
                        /* test integer get */
                        if (SYSTEMLOCATOR_GetIntegerProperty(handle, pProperty->propertyID, &propValue)
                                                             != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsIncrement: can not get property before set,propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check return value is 0 */
                        if (propValue != 0U)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsIncrement: returned a non-zero property value, propid = 0x%x, propValue = %d",
                                           (int)pProperty->propertyID, propValue));
                            retVal = 1;
                            break;
                        }
                    }
                }
                break;

 
                case TEST_LOCATOR_URI:
                {
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsIncrement: BAD LOCATOR TYPE, testParams.locatorType = 0x%x",
                                           (int)testParams.locatorType));
                    retVal = 1;
                }
                break;
            }
        }
        propCount++;
    }

    return retVal;
}

/*
 * @brief check all props are NULL decrementing count
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int CheckNullPropsDecrement(TEST_LOCATOR_PARAM testParams,
                                   const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;
    int propCount;
    SYSTEMLOCATOR_Handle handle;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue;
#ifdef TEST_STRINGS_USED
    uint8_t returnedString[TEST_COMMON_MAX_STRING_SIZE];
#endif

    DIAG_DECLARE_FUNCTION("CheckNullPropsDecrement");

    propCount = ((int)MAX_NUMBER_OF_PROPERTIES_TO_TEST - 1);
    while (propCount >= 0)
    {
        pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
        
        if (pProperty->propertyValid == true)
        {
            switch (testParams.locatorType)
            {
                case TEST_LOCATOR_HANDLE:
                {
                    handle = (uint32_t)testParams.locator;
                    if (isPropString(pProperty->propertyID))
                    {
                        /* test string get */
#ifdef TEST_STRINGS_USED
                        if (SYSTEMLOCATOR_GetStringProperty(handle, pProperty->propertyID, TEST_COMMON_MAX_STRING_SIZE, returnedString)
                                                            != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsDecrement: can not get property before set,propid = 0x%x", 
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check returned string is null */
                        if (strcmp((char*)returnedString, "") != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsDecrement: returned a non-zero property value,propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
#endif
                    }
                    else
                    {
                        /* test integer get */
                        if (SYSTEMLOCATOR_GetIntegerProperty(handle, pProperty->propertyID, &propValue)
                                                             != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsDecrement: can not get property before set,propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check return value is 0 */
                        if (propValue != 0U)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsDecrement: returned a non-zero property value, propid = 0x%x, propValue = %d",
                                           (int)pProperty->propertyID, propValue));
                            retVal = 1;
                            break;
                        }
                    }
                }
                break;
                

                case TEST_LOCATOR_URI:
                {
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckNullPropsDecrement: BAD LOCATOR TYPE, testParams.locatorType = 0x%x",
                                           (int)testParams.locatorType));
                    retVal = 1;
                }
                break;
            }
        }
        propCount--;
    }

    return retVal;
}

/*
 * @brief check all props are NULL
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int CheckNullProps(TEST_LOCATOR_PARAM testParams,
                          const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;

    DIAG_DECLARE_FUNCTION("CheckNullProps");
    
    switch (testParams.countDirection)
    {
        case TEST_INCREMENT:
            retVal = CheckNullPropsIncrement(testParams, testObject);
            break;
        case TEST_DECREMENT:
            retVal = CheckNullPropsDecrement(testParams, testObject);
            break;
        case TEST_ODD_EVEN:
            /* not supported yet */
        case TEST_EVEN_ODD:
            /* not supported yet */
        default:
            DIAG_LOG_ERROR(testDiagSegId,
                           ("CheckNullProps: BAD COUNT DIRECTION, testParams.countDirection = 0x%x",
                           (int)testParams.countDirection));
            retVal = 1;
            break;
    }

    return retVal;
}

/*
 * @brief set all valid props incrementing prop count
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int SetAllValidPropsIncrement(TEST_LOCATOR_PARAM testParams,
                                     const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;
    uint32_t propCount;
    SYSTEMLOCATOR_Handle handle;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue;
#ifdef TEST_STRINGS_USED
    uint8_t testString[20];
#endif

    DIAG_DECLARE_FUNCTION("SetAllValidPropsIncrement");

    propCount = 0U;
    while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
    {
        pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
        
        if (pProperty->propertyValid == true)
        {
            switch (testParams.locatorType)
            {
                case TEST_LOCATOR_HANDLE:
                {
                    handle = (uint32_t)testParams.locator;
                    if (isPropString(pProperty->propertyID))
                    {
                        /* test string set */
#ifdef TEST_STRINGS_USED 
                        sprintf((char*)testString, "%s_%d", TEST_STRING, propCount);  

                        if (SYSTEMLOCATOR_SetStringProperty(handle,
                                                            pProperty->propertyID,
                                                            testString)
                                                            != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidPropsIncrement (handle): can not set property, propid = 0x%x", 
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
#endif
                    }
                    else
                    {
                        /* test integer set */
                        propValue = (uint32_t)propCount;
                        if (SYSTEMLOCATOR_SetIntegerProperty(handle, pProperty->propertyID, propValue)
                                                             != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidPropsIncrement (handle): can not set property, propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
                    }
                }
                break;
 


                case TEST_LOCATOR_URI:
                {
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidPropsIncrement: BAD LOCATOR TYPE, testParams.locatorType = 0x%x",
                                           (int)testParams.locatorType));
                    retVal = 1;
                }
                break;
            }
        }
        propCount++;
    }

    return retVal;
}

/*
 * @brief set all valid props incrementing prop count
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int SetAllValidPropsDecrement(TEST_LOCATOR_PARAM testParams,
                                     const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;
    int propCount = 0 ;
    SYSTEMLOCATOR_Handle handle;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue;
#ifdef TEST_STRINGS_USED
    uint8_t testString[20];
#endif

    DIAG_DECLARE_FUNCTION("SetAllValidPropsDecrement");

    propCount = ((int)MAX_NUMBER_OF_PROPERTIES_TO_TEST - 1);
    while (propCount >= 0)
    {
        pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
        
        if (pProperty->propertyValid == true)
        {
            switch (testParams.locatorType)
            {
                case TEST_LOCATOR_HANDLE:
                {
                    handle = (uint32_t)testParams.locator;
                    if (isPropString(pProperty->propertyID))
                    {
                        /* test string set */
#ifdef TEST_STRINGS_USED

                        sprintf((char*)testString, "%s_%d", TEST_STRING, propCount);   


                        if (SYSTEMLOCATOR_SetStringProperty(handle,
                                                            pProperty->propertyID,
                                                            testString)
                                                            != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidPropsDecrement (handle): can not set property, propid = 0x%x", 
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
#endif
                    }
                    else
                    {
                        /* test integer set */
                        propValue = (uint32_t)propCount;
                        if (SYSTEMLOCATOR_SetIntegerProperty(handle, pProperty->propertyID, propValue)
                                                             != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidPropsDecrement (handle): can not set property, propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
                    }
                }
                break;
 


                case TEST_LOCATOR_URI:
                {
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidPropsDecrement: BAD LOCATOR TYPE, testParams.locatorType = 0x%x",
                                           (int)testParams.locatorType));
                    retVal = 1;
                }
                break;
            }
        }
        propCount--;
    }

    return retVal;
}

/*
 * @brief set all valid props
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int SetAllValidProps(TEST_LOCATOR_PARAM testParams,
                            const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;

    DIAG_DECLARE_FUNCTION("SetAllValidProps");
    
    switch (testParams.countDirection)
    {
        case TEST_INCREMENT:
            retVal = SetAllValidPropsIncrement(testParams, testObject);
            break;
        case TEST_DECREMENT:
            retVal = SetAllValidPropsDecrement(testParams, testObject);
            break;
        case TEST_ODD_EVEN:
            /* not supported yet */
        case TEST_EVEN_ODD:
            /* not supported yet */
        default:
            DIAG_LOG_ERROR(testDiagSegId,
                           ("SetAllValidProps: BAD COUNT DIRECTION, testParams.countDirection = 0x%x",
                           (int)testParams.countDirection));
            retVal = 1;
            break;
    }

    return retVal;
}

/*
 * @brief try to set all invalid props
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int SetAllInvalidProps(TEST_LOCATOR_PARAM testParams,
                              const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;
    uint32_t propCount = 0U;
    SYSTEMLOCATOR_Handle handle;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue;
#ifdef TEST_STRINGS_USED
    uint8_t testString[20];
#endif
       
    DIAG_DECLARE_FUNCTION("SetAllInvalidProps");

    while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
    {
        pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
        
        if (pProperty->propertyValid == false)
        {
            switch (testParams.locatorType)
            {
                case TEST_LOCATOR_HANDLE:
                {
                    handle = (uint32_t)testParams.locator;
                    if (isPropString(pProperty->propertyID))
                    {
                    /* test string set */
#ifdef TEST_STRINGS_USED
                        sprintf((char*)testString, "%s_%d", TEST_STRING, propCount);
                        
                        if (SYSTEMLOCATOR_SetStringProperty(handle,
                                                            pProperty->propertyID,
                                                            testString)
                                                            == SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllInvalidProps (handle): should not be able to set prop, propid = 0x%x", 
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
#endif
                    }
                    else
                    {
                        /* test integer set */
                        propValue = (uint32_t)propCount;
                        if (SYSTEMLOCATOR_SetIntegerProperty(handle,
                                                             pProperty->propertyID,
                                                             propValue)
                                                             == SYSTEMLOCATOR_STATUS_OK)
                        {   
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllInvalidProps (handle): should not be able to set prop, propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
                    }
                }
                break;


                case TEST_LOCATOR_URI:
                {
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllInvalidProps: BAD LOCATOR TYPE, testParams.locatorType = 0x%x",
                                           (int)testParams.locatorType));
                    retVal = 1;
                }
                break;
            }
        }
        propCount++;
    }

    return retVal;
}

/*
 * @brief get all props and check they are correct incrementing count
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int CheckGetAllPropsIncrement(TEST_LOCATOR_PARAM testParams,
                                     const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;
    uint32_t propCount;
    SYSTEMLOCATOR_Handle handle;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue;
#ifdef TEST_STRINGS_USED
    uint8_t returnedString[TEST_COMMON_MAX_STRING_SIZE];
    uint8_t testString[20];
#endif

    DIAG_DECLARE_FUNCTION("CheckGetAllPropsIncrement");

    propCount = 0U;
    while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
    {
        pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
        
        if (pProperty->propertyValid == true)
        {
            switch (testParams.locatorType)
            {
                case TEST_LOCATOR_HANDLE:
                {
                    handle = (uint32_t)testParams.locator;
                    if (isPropString(pProperty->propertyID))
                    {
                        /* test string get */
#ifdef TEST_STRINGS_USED

                        sprintf((char*)testString, "%s_%d", TEST_STRING, propCount);  
      

                        if (SYSTEMLOCATOR_GetStringProperty(handle,
                                                            pProperty->propertyID,
                                                            TEST_COMMON_MAX_STRING_SIZE,
                                                            returnedString)
                                                            != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: can not get property, propid = 0x%x", 
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check returned string is null */
                        if (strcmp((char*)returnedString, (char*)testString) != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: STRINGS DO NOT MATCH, propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
#endif
                    }
                    else
                    {
                        /* test integer get */
                        if (SYSTEMLOCATOR_GetIntegerProperty(handle, pProperty->propertyID, &propValue)
                                                             != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: can not get property before set,propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check return value is 0 */
                        if (propValue != (uint32_t)propCount)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: INTEGER VALUE IS NOT CORRECT, propid = 0x%x, propValue = %d",
                                           (int)pProperty->propertyID, propValue));
                            retVal = 1;
                            break;
                        }
                    }
                }
                break;
                 
                
                case TEST_LOCATOR_URI:
                {
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidProps: BAD LOCATOR TYPE, testParams.locatorType = 0x%x",
                                           (int)testParams.locatorType));
                    retVal = 1;
                }
                break;
            }
        }
        propCount++;
    }

    return retVal;
}

/*
 * @brief get all props and check they are correct decrementing count
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int CheckGetAllPropsDecrement(TEST_LOCATOR_PARAM testParams,
                                     const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;
    int propCount;
    SYSTEMLOCATOR_Handle handle;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;
    uint32_t propValue;
#ifdef TEST_STRINGS_USED
    uint8_t returnedString[TEST_COMMON_MAX_STRING_SIZE];
    uint8_t testString[20];
#endif

    DIAG_DECLARE_FUNCTION("CheckGetAllPropsDecrement");

    propCount = ((int)MAX_NUMBER_OF_PROPERTIES_TO_TEST - 1);
    while (propCount >= 0)
    {
        pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&testObject->properties[propCount];
        
        if (pProperty->propertyValid == true)
        {
            switch (testParams.locatorType)
            {
                case TEST_LOCATOR_HANDLE:
                {
                    handle = (uint32_t)testParams.locator;
                    if (isPropString(pProperty->propertyID))
                    {
                        /* test string get */
#ifdef TEST_STRINGS_USED
                        sprintf((char*)testString, "%s_%d", TEST_STRING, propCount);  

                        
                        if (SYSTEMLOCATOR_GetStringProperty(handle,
                                                            pProperty->propertyID,
                                                            TEST_COMMON_MAX_STRING_SIZE,
                                                            returnedString)
                                                            != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: can not get property, propid = 0x%x", 
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check returned string is null */
                        if (strcmp((char*)returnedString, (char*)testString) != 0)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: STRINGS DO NOT MATCH, propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }
#endif
                    }
                    else
                    {
                        /* test integer get */
                        if (SYSTEMLOCATOR_GetIntegerProperty(handle, pProperty->propertyID, &propValue)
                                                             != SYSTEMLOCATOR_STATUS_OK)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: can not get property before set,propid = 0x%x",
                                           (int)pProperty->propertyID));
                            retVal = 1;
                            break;
                        }

                        /* check return value is 0 */
                        if (propValue != (uint32_t)propCount)
                        {
                            DIAG_LOG_ERROR(testDiagSegId,
                                           ("CheckGetAllProps: INTEGER VALUE IS NOT CORRECT, propid = 0x%x, propValue = %d",
                                           (int)pProperty->propertyID, propValue));
                            retVal = 1;
                            break;
                        }
                    }
                }
 
                break;
                case TEST_LOCATOR_URI:
                {
                }
                break;

                default:
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                           ("SetAllValidProps: BAD LOCATOR TYPE, testParams.locatorType = 0x%x",
                                           (int)testParams.locatorType));
                    retVal = 1;
                }
                break;
            }
        }
        propCount--;
    }

    return retVal;
}

/*
 * @brief get all props
 * @param[in] testParams test parameters
 * @param[in] testObject locator object under test
 */
static int CheckGetAllProps(TEST_LOCATOR_PARAM testParams,
                            const TEST_SYSTEMLOCATOR_OBJECT * testObject)
{
    int retVal = 0;

    DIAG_DECLARE_FUNCTION("CheckGetAllProps");
    
    switch (testParams.countDirection)
    {
        case TEST_INCREMENT:
            retVal = CheckGetAllPropsIncrement(testParams, testObject);
            break;
        case TEST_DECREMENT:
            retVal = CheckGetAllPropsDecrement(testParams, testObject);
            break;
        case TEST_ODD_EVEN:
            /* not supported yet */
        case TEST_EVEN_ODD:
            /* not supported yet */
        default:
            DIAG_LOG_ERROR(testDiagSegId,
                           ("CheckGetAllProps: BAD COUNT DIRECTION, testParams.countDirection = 0x%x",
                           (int)testParams.countDirection));
            retVal = 1;
            break;
    }

    return retVal;
}

/*
 * @brief check set/get for valid properties
 * @param[in] param Thread parameters
 */
static int CheckHandleValidPropSet(const threadParam * pParam)
{
    int retVal = 0;
    uint32_t objectCount = 0U;
    SYSTEMLOCATOR_Handle handleList[SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES] = {0U};
    TEST_LOCATOR_PARAM testParams;

    DIAG_DECLARE_FUNCTION("CheckHandleValidPropSet");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        if (CreateAllHandles(pParam, TEST_TYPE_HANDLE_VALID_CREATE, handleList) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleValidPropSet: BAD VALID HANDLE CREATION"));
            retVal = 1;
            break;
        }
        
        while (objectCount < pParam->numberOfEntities)
        {
            /* check if this object is valid for this protocol */
            if (pParam->pEntityList[objectCount].typeValid == true)
            {
                do
                {
                    /* set-up test params */
                    testParams.locatorType = TEST_LOCATOR_HANDLE;
                    testParams.locator = handleList[objectCount];
                    testParams.countDirection = TEST_INCREMENT;

                    if (CheckNullProps(testParams,
                                       &pParam->pEntityList[objectCount].object) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckHandleValidPropSet: TEST_INCREMENT NULL PROP CHECK FAILED type 0x%X",
                                       (int)pParam->pEntityList[objectCount].type));
                        retVal = 1;
                        break;
                    }

                    if (SetAllValidProps(testParams,
                                    &pParam->pEntityList[objectCount].object) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckHandleValidPropSet: TEST_INCREMENT SET ALL VALID PROPS FAILED type 0x%X",
                                       (int)pParam->pEntityList[objectCount].type));
                        retVal = 1;
                        break;
                    }

                    if (CheckGetAllProps(testParams,
                                         &pParam->pEntityList[objectCount].object) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckHandleValidPropSet: TEST_INCREMENT CHECK GET PROPS FAILED type 0x%X",
                                       (int)pParam->pEntityList[objectCount].type));
                        retVal = 1;
                        break;
                    }
                }
                while (0);
            }

            /* check if something has gone wrong, and if so, break */
            if (retVal == 1)
            {
                break;
            }

            /* increment object count */
            objectCount++;
        }

        if (DeleteAllHandles(pParam, handleList) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleValidPropSet: HANDLE DELETION FAILED"));
            retVal = 1;
            break;
        }
    }
    while (0);

    DIAG_LOG_RETURN(testDiagSegId, ("CheckHandleValidPropSet: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check set/get for invalid properties
 * @param[in] param Thread parameters
 */
static int CheckHandleInvalidPropSet(const threadParam * pParam)
{
    int retVal = 0;
    uint32_t objectCount = 0U;
    SYSTEMLOCATOR_Handle handle[SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES] = {0U};
    TEST_LOCATOR_PARAM testParams;

    DIAG_DECLARE_FUNCTION("CheckHandleInvalidPropSet");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);
       
    while (objectCount < pParam->numberOfEntities)
    {
        /* check if this object is valid for this protocol */
        if (pParam->pEntityList[objectCount].typeValid == true)
        {
            DIAG_LOG_INFO(testDiagSegId,
                          ("creating empty object type 0x%x",
                          (int)pParam->pEntityList[objectCount].type));

            do
            {
                /* create an empty object */
                if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                              pParam->pEntityList[objectCount].type,
                                              &handle[objectCount]) != SYSTEMLOCATOR_STATUS_OK)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckHandleInvalidPropSet: failed to create empty locator for valid type 0x%X",
                                   (int)pParam->pEntityList[objectCount].type));
                    retVal = 1;
                    break;
                }

                /* set-up test params */
                testParams.locatorType = TEST_LOCATOR_HANDLE;
                testParams.locator = handle[objectCount];

                if (SetAllInvalidProps(testParams,
                                       &pParam->pEntityList[objectCount].object) != 0)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckHandleValidPropSet: SET ALL INVALID PROPS FAILED type 0x%X",
                                   (int)pParam->pEntityList[objectCount].type));
                    retVal = 1;
                    break;
                }
                /* now delete the locator */
                if (SYSTEMLOCATOR_Delete(handle[objectCount]) != SYSTEMLOCATOR_STATUS_OK)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckHandleValidCreation: CAN NOT DELETE type 0x%X", 
                                   (int)pParam->pEntityList[objectCount].type));
                    retVal = 1;
                    break;
                }
            }
            while (0);
        }
        
        /* check if something has gone wrong, and if so, break */
        if (retVal == 1)
        {
            break;
        }

        /* increment object count */
        objectCount++;
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckHandleInvalidPropSet: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check set/get for valid properties
 * @param[in] param Thread parameters
 */
int CheckHandleIllegalStringSet(const threadParam * pParam)
{
    int retVal = 0;
    uint32_t objectCount = 0U;
    uint32_t propCount = 0U;
    SYSTEMLOCATOR_Handle handleList[SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES];
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty;

    DIAG_DECLARE_FUNCTION("CheckHandleIllegalStringSet");
    
    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        if (CreateAllHandles(pParam, TEST_TYPE_HANDLE_VALID_CREATE, handleList) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleIllegalStringSet: BAD VALID HANDLE CREATION"));
            retVal = 1;
            break;
        }
        
        while (objectCount < pParam->numberOfEntities)
        {
            /* check if this object is valid for this protocol */
            if (pParam->pEntityList[objectCount].typeValid == true)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleIllegalStringSet: trying to set valid strings for object count %d", objectCount));
                propCount = 0U;
                while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
                {
                    pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&pParam->pEntityList[objectCount].object.properties[propCount];
                    
                    if (pProperty->propertyValid == true)
                    {
                        switch (pProperty->propertyID)
                        {
                            case SYSTEMLOCATOR_PROPID_S_COMPONENT_TAGS:
                            case SYSTEMLOCATOR_PROPID_S_PATH_SEGMENTS:
                            case SYSTEMLOCATOR_PROPID_S_HOST_NAME:
                            case SYSTEMLOCATOR_PROPID_S_FILE:
                            case SYSTEMLOCATOR_PROPID_S_URI:
                                if (SetIllegalString(handleList[objectCount],
                                    pProperty->propertyID,
                                    pParam->pEntityList[objectCount].maxStringSize) == 0)
                                {
                                    /* bad as should not be able to set string */
                                    retVal = 1;
                                }
                                break;
                            default:
                                break;
                        }
                    }
                    propCount++;
                }
            }

            /* check if something has gone wrong, and if so, break */
            if (retVal == 1)
            {
                break;
            }

            /* increment object count */
            objectCount++;
        }

        if (DeleteAllHandles(pParam, handleList) != 0)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("CheckHandleValidPropSet: HANDLE DELETION FAILED"));
            retVal = 1;
            break;
        }
    }
    while (0);

    DIAG_LOG_RETURN(testDiagSegId, ("CheckHandleIllegalStringSet: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);
    
    return retVal;
}


/*
 * @brief set illegal string set
 * @param[in] handle locator handle
 * @param[in] propId property id
 * @param[in] maxStringSize size of string to test
 */
static int SetIllegalString(SYSTEMLOCATOR_Handle handle,
                            SYSTEMLOCATOR_Propid propId,
                            uint32_t maxStringSize)
{
    int retVal = 1;
    uint32_t i;
    uint8_t * bigString = NULL;
    uint32_t stringSize;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("SetIllegalString");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        if (maxStringSize == 0U)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("SetIllegalString: ZERO STRING SIZE, propid = %d", propId));
            retVal = 0;
            break;
        }
        /* make string size too big */
        stringSize = maxStringSize + 2U;
        
        bigString = malloc((size_t) stringSize);

        if (bigString == NULL)
        {
            DIAG_LOG_ERROR(testDiagSegId,
                           ("SetIllegalString: MALLOC FAILED"));
            retVal = 0;
            break;
        }

        /* fill string */
        for (i = 0U; i < (stringSize - 1U); i++)
        {
            bigString[i] = (uint8_t)'a';
        }
        bigString[stringSize - 1U] = (uint8_t)'\0';

        if ((status = SYSTEMLOCATOR_SetStringProperty(handle, propId, bigString)) == SYSTEMLOCATOR_STATUS_OK)
        {
            /* bad news since this string is too big */
            DIAG_LOG_ERROR(testDiagSegId,
                           ("SetIllegalString: FAILED as could set illegal string"));
            retVal = 0;
            break;
        }

        if (status == SYSTEMLOCATOR_NOT_IMPLEMENTED)
        {
            /* bad news since string is not implemented */
            DIAG_LOG_ERROR(testDiagSegId,
                           ("SetIllegalString: FAILED AS NOT IMPLEMENTED"));
            retVal = 0;
            break;
        }
    }
    while (0);

    /* free malloc */
    if (bigString != NULL)
    {
        free(bigString);
    }

    DIAG_LOG_RETURN(testDiagSegId, ("SetIllegalString: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check serialize with invalid buffer
 * @param[in] pParam Thread parameters
 */
static int CheckSerializeInvalidBuffer(const threadParam * pParam)
{
    int retVal = 0;
    uint32_t objectCount = 0U;
    SYSTEMLOCATOR_Handle handle2;
    uint32_t size;
    uint8_t * buffer = NULL;

    DIAG_DECLARE_FUNCTION("CheckSerializeInvalidBuffer");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    while (objectCount < pParam->numberOfEntities)
    {
        /* check if this object is valid for this protocol */
        if (pParam->pEntityList[objectCount].typeValid == true)
        {
            DIAG_LOG_INFO(testDiagSegId,
                          ("CheckSerializeInvalidBuffer: creating empty object type 0x%x",
                          (int)pParam->pEntityList[objectCount].type));

            /* create an empty object */
            if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                          pParam->pEntityList[objectCount].type,
                                          &handle2) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeInvalidBuffer: failed to create empty handle2 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* TEST FOR TOO SMALL BUFFER PASSED TO SERIALIZE */
            (void) SYSTEMLOCATOR_GetSerializedSize(handle2, &size);
            size -= 3U;

            /* malloc some memory for the buffer */
            buffer = malloc((size_t) size);


            if (SYSTEMLOCATOR_Serialize(handle2, buffer, &size)
                                        == SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: serialize should have failed for type 0x%X",
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* now delete the locator */
            if (SYSTEMLOCATOR_Delete(handle2) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: CAN NOT DELETE handle2 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* free any used memory */
            if (buffer != NULL)
            {
                free(buffer);
            }
        }
        
        /* increment object count */
        objectCount++;
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckSerializeDeserialize: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check serialize/deserialize functions
 * @param[in] param Thread parameters
 */
int CheckSerializeDeserialize(const threadParam * pParam)
{
    int retVal = 0;
    uint32_t objectCount = 0U;
    uint32_t propCount = 0U;
    SYSTEMLOCATOR_Handle handle1;
    SYSTEMLOCATOR_Handle handle2;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty = NULL;
    uint32_t locatorSize;
    uint32_t size;
    uint8_t * buffer = NULL;

    DIAG_DECLARE_FUNCTION("CheckSerializeDeserialize");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    while (objectCount < pParam->numberOfEntities)
    {
        /* check if this object is valid for this protocol */
        if (pParam->pEntityList[objectCount].typeValid == true)
        {
            DIAG_LOG_INFO(testDiagSegId,
                          ("CheckSerializeDeserialize: creating empty object type 0x%x",
                          (int)pParam->pEntityList[objectCount].type));
            
            /* create an empty object */
            if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                          pParam->pEntityList[objectCount].type,
                                          &handle1) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: failed to create empty handle1 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* test size is correct */
            if (SYSTEMLOCATOR_GetSerializedSize(handle1, &locatorSize) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: handle1 error getting serialized size 0x%X",
                                (int)locatorSize));
                retVal = 1;
                break;
            }
            DIAG_LOG_INFO(testDiagSegId,
                               ("CheckSerializeDeserialize: handle1 type = 0x%X, locatorSize = %d\n",
                                (int)pParam->pEntityList[objectCount].type, (int)locatorSize));
#if 0
            /* check locator size */
            if (locatorSize != pParam->pEntityList[objectCount].requiredBufferSize)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: handle1 SERIALIZED SIZE WRONG (%d %d)",
                                (int)locatorSize, (int)pParam->pEntityList[objectCount].requiredBufferSize));
                retVal = 1;
                break;
            }
#endif 
            /* create an empty object */
            if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                          pParam->pEntityList[objectCount].type,
                                          &handle2) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: failed to create empty handle2 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* test size is correct */
            if (SYSTEMLOCATOR_GetSerializedSize(handle2, &locatorSize) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: handle2 error getting serialized size 0x%X",
                                (int)locatorSize));
                retVal = 1;
                break;
            }

            DIAG_LOG_INFO(testDiagSegId,
                               ("CheckSerializeDeserialize: handle2 type = 0x%X, locatorSize = %d\n",
                                (int)pParam->pEntityList[objectCount].type, (int)locatorSize));
#if 0
            /* check locator size */
            if (locatorSize != pParam->pEntityList[objectCount].requiredBufferSize)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: handle2 SERIALIZED SIZE WRONG (%d %d)",
                                (int)locatorSize, (int)pParam->pEntityList[objectCount].requiredBufferSize));
                retVal = 1;
                break;
            }
#endif
            propCount = 0U;
            while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
            {
                pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&pParam->pEntityList[objectCount].object.properties[propCount];
                
                if (pProperty->propertyValid == true)
                {
                    if (SetProperty(handle1, 
                                    pProperty->propertyID, 0U) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckSerializeDeserialize: failed to set handle1 property id 0x%x",
                                       pProperty->propertyID));

                        retVal = 1;
                        break;
                    }

                    if (SetProperty(handle2, 
                                    pProperty->propertyID, 0U) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckSerializeDeserialize: failed to set handle2 property id 0x%x",
                                       pProperty->propertyID));

                        retVal = 1;
                        break;
                    }
                }
                propCount++;
            }

            /* now serialize and deserialize */
            (void) SYSTEMLOCATOR_GetSerializedSize(handle2, &size);

            /* malloc some memory for the buffer */
            buffer = malloc((size_t) size);

            if (SYSTEMLOCATOR_Serialize(handle2, buffer, &size)
                                        != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("CheckSerializeDeserialize: serialize failed for type 0x%X",
                        (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }
            /* now delete the locator */
            if (SYSTEMLOCATOR_Delete(handle2) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckHandleValidCreation: CAN NOT DELETE type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            if (SYSTEMLOCATOR_DeSerialize(buffer, &handle2, &size)
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("CheckSerializeDeserialize: deserialize failed for type 0x%X",
                        (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* compare handle1 and handle2 */
            propCount = 0U;
            while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
            {
                pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&pParam->pEntityList[objectCount].object.properties[propCount];
                
                if (pProperty->propertyValid == true)
                {
                    if (CompareProperty(handle1,
                                        handle2,
                                        pProperty->propertyID) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckSerializeDeserialize: compare failed for property id 0x%x",
                                       pProperty->propertyID));

                        retVal = 1;
                        break;
                    }
                }
                propCount++;
            }

            /* now delete the locator */
            if (SYSTEMLOCATOR_Delete(handle1) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: CAN NOT DELETE handle1 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* now delete the locator */
            if (SYSTEMLOCATOR_Delete(handle2) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckSerializeDeserialize: CAN NOT DELETE handle2 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* free any used memory */
            if (buffer != NULL)
            {
                free(buffer);
            }
        }
        
        /* increment object count */
        objectCount++;
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckSerializeDeserialize: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}



/*
 * @brief check clone and compare functions
 * @param[in] param Thread parameters
 */
static int CheckCloneCompare(const threadParam * pParam)
{
    int retVal = 0;
    uint32_t objectCount = 0U;
    uint32_t propCount = 0U;
    SYSTEMLOCATOR_Handle handle1;
    SYSTEMLOCATOR_Handle handle2;
    SYSTEMLOCATOR_Handle handle3;
    TEST_SYSTEMLOCATOR_PROPERTY * pProperty = NULL;
    uint32_t locatorSize;
    bool compareResult = false;
    bool different = false;

    DIAG_DECLARE_FUNCTION("CheckCloneCompare");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    while (objectCount < pParam->numberOfEntities)
    {
        /* check if this object is valid for this protocol */
        if (pParam->pEntityList[objectCount].typeValid == true)
        {
            DIAG_LOG_INFO(testDiagSegId,
                          ("CheckCloneCompare: creating empty object type 0x%x",
                          (int)pParam->pEntityList[objectCount].type));
            
            /* create an empty object */
            if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                          pParam->pEntityList[objectCount].type,
                                          &handle1) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: failed to create empty handle1 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }


            /* test size is correct */
            if (SYSTEMLOCATOR_GetSerializedSize(handle1, &locatorSize) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: handle1 error getting serialized size 0x%X",
                                (int)locatorSize));
                retVal = 1;
                break;
            }

            DIAG_LOG_INFO(testDiagSegId,
                               ("CheckCloneCompare: handle1 type = 0x%X, locatorSize = %d \n",
                                (int)pParam->pEntityList[objectCount].type, (int)locatorSize));

#if 0
            /* check locator size */
            if (locatorSize != pParam->pEntityList[objectCount].requiredBufferSize)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: handle1 SERIALIZED SIZE WRONG (%d %d)",
                                (int)locatorSize, (int)pParam->pEntityList[objectCount].requiredBufferSize));
                retVal = 1;
                break;
            }
#endif

            /* set all props */
            propCount = 0U;
            while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
            {
                pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&pParam->pEntityList[objectCount].object.properties[propCount];
                
                if (pProperty->propertyValid == true)
                {
                    if (SetProperty(handle1, 
                                    pProperty->propertyID, 0U) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckCloneCompare: failed to set handle1 property id 0x%x",
                                       pProperty->propertyID));

                        retVal = 1;
                        break;
                    }
                }
                propCount++;
            }

            if (retVal == 1)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: failed to set all properties for handle1 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* clone handle1 to handle2 */
            if (SYSTEMLOCATOR_Clone(handle1,&handle2) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: failed to clone handle1 to  handle2 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }


            /* test size is correct */
            if (SYSTEMLOCATOR_GetSerializedSize(handle2, &locatorSize) != SYSTEMLOCATOR_STATUS_OK)
            {   
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: handle2 error getting serialized size 0x%X",
                                (int)locatorSize));
                retVal = 1;
                break;
            }

            DIAG_LOG_INFO(testDiagSegId,
                               ("CheckCloneCompare: handle2 type = 0x%X, locatorSize = %d\n",
                                (int)pParam->pEntityList[objectCount].type, (int)locatorSize));


#if 0        
            /* check locator size */
            if (locatorSize != pParam->pEntityList[objectCount].requiredBufferSize)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: handle2 SERIALIZED SIZE WRONG (%d %d)",
                                (int)locatorSize, (int)pParam->pEntityList[objectCount].requiredBufferSize));
                retVal = 1;
                break;
            }
#endif

            /* compare handle1 and handle2 */
            propCount = 0U;
            while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
            {
                pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&pParam->pEntityList[objectCount].object.properties[propCount];
                
                if (pProperty->propertyValid == true)
                {
                    if (CompareProperty(handle1,
                                        handle2,
                                        pProperty->propertyID) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckCloneCompare: compare failed for property id 0x%x",
                                       pProperty->propertyID));

                        retVal = 1;
                        break;
                    }
                }
                propCount++;
            }

            /* compare now using compare() */
            if (SYSTEMLOCATOR_Compare(handle1, handle2, &compareResult) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: COMPARE handle1 to handle2 FAILED"));
                retVal = 1;
                break;
            }

            if (compareResult == false)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: handle1 and handle2 DO NOT MATCH"));
                retVal = 1;
                break;
            }

	 
            /* CQ 147425 - Deadlock in SYSTEMLOCATOR_Compare when giving the same locator.
		     Compare against the same locator handle...
	     */
            if (SYSTEMLOCATOR_Compare(handle1, handle1, &compareResult) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: COMPARE handle1 to handle1 FAILED"));
                retVal = 1;
                break;
            }

            if (compareResult == false)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: handle1 and handle1 DO NOT MATCH"));
                retVal = 1;
                break;
            }
	     /* CQ 147425 - end */
		
            /* now create a third object */            
            if (SYSTEMLOCATOR_CreateEmpty(pParam->protocol,
                                          pParam->pEntityList[objectCount].type,
                                          &handle3) 
                                          != SYSTEMLOCATOR_STATUS_OK)
            {
                 DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: failed to create empty handle1 for type 0x%X",
                                (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }
            /* set the properties to be different from the properies of handle1 locator */ 
            propCount = 0U;
            while (propCount < MAX_NUMBER_OF_PROPERTIES_TO_TEST)
            {
                pProperty = (TEST_SYSTEMLOCATOR_PROPERTY *)&pParam->pEntityList[objectCount].object.properties[propCount];
                
                if (pProperty->propertyValid == true)
                {
                    if (SetProperty(handle1, 
                                    pProperty->propertyID, 1U) != 0)
                    {
                        DIAG_LOG_ERROR(testDiagSegId,
                                       ("CheckCloneCompare: failed to set handle1 property id 0x%x",
                                       pProperty->propertyID));

                        retVal = 1;
                        break;
                    }
                    else
                    {
                        different = true;
                    }
                }
                propCount++;
            }
            if (different)
            {
                /* compare handle1 with handle3 - they should be different */
                if (SYSTEMLOCATOR_Compare(handle1, handle3, &compareResult) != SYSTEMLOCATOR_STATUS_OK)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckCloneCompare: COMPARE handle1 to handle3 FAILED"));
                    retVal = 1;
                    break;
                }
    
                if (compareResult == true)
                {
                    DIAG_LOG_ERROR(testDiagSegId,
                                   ("CheckCloneCompare: handle1 and handle3 MATCH"));
                    retVal = 1;
                    break;
                }
            }
            
            /* now delete the locator */
            if (SYSTEMLOCATOR_Delete(handle3) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: CAN NOT DELETE handle3 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }
            
            /* now delete the locator */
            if (SYSTEMLOCATOR_Delete(handle1) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: CAN NOT DELETE handle1 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }

            /* now delete the locator */
            if (SYSTEMLOCATOR_Delete(handle2) != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(testDiagSegId,
                               ("CheckCloneCompare: CAN NOT DELETE handle2 type 0x%X", 
                               (int)pParam->pEntityList[objectCount].type));
                retVal = 1;
                break;
            }
        }
        
        /* increment object count */
        objectCount++;
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckCloneCompare: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check creation of all handles from uri's for valid object types
 * @param[in] param Thread parameters
 */
static int CheckUriValidHandleCreation(const threadParam * pParam)
{
    int retVal = 0;
    SYSTEMLOCATOR_Handle handle[SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES];

    DIAG_DECLARE_FUNCTION("CheckUriValidHandleCreation");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    retVal = CreateAllHandles(pParam, TEST_TYPE_URI_VALID_HANDLE_CREATE, handle);
    
    if (retVal == 0)
    {        
        retVal = DeleteAllHandles(pParam, handle);
              
        if (retVal != 0)
        {            
            DIAG_LOG_ERROR(testDiagSegId, ("CheckUriValidHandleCreation: OBJECT DELETION FAILED"));
        }
    }
    else
    {        
        DIAG_LOG_ERROR(testDiagSegId, ("CheckUriValidHandleCreation: BAD VALID OBJECT CREATION"));
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckUriValidHandleCreation: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/*
 * @brief check cannot create handles from uri's for invalid object types
 * @param[in] param Thread parameters
 */
static int CheckUriInvalidHandleCreation(const threadParam * pParam)
{
    int retVal = 0;
    SYSTEMLOCATOR_Handle handle[SYSTEMLOCATOR_TYPE_MAX_NUM_OBJ_TYPES];

    DIAG_DECLARE_FUNCTION("CheckUriInvalidHandleCreation");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    retVal = CreateAllHandles(pParam, TEST_TYPE_URI_INVALID_HANDLE_CREATE, handle);

    if (retVal != 0)
    {
        DIAG_LOG_ERROR(testDiagSegId, ("CheckUriInvalidHandleCreation: BAD INVALID OBJECT CREATION"));
    }

    DIAG_LOG_RETURN(testDiagSegId, ("CheckUriInvalidHandleCreation: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

    return retVal;
}

/* @ brief Initialise the test suite
   @ return 0 if ok, 1 if error
*/
int TEST_InitTestHarness(void)
{
    int retVal = 0;
    static bool   testInitialised = false;
    
    if (testInitialised == false)
    {
        (void) MEMMAN_Init();
        
        do
        {
            if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
            {
                retVal = 1;
                break;
            }

            if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment("TEST",
                                                                         strlen((const char *)"TEST"),
                                                                         NULL,
                                                                         &testDiagSegId))
            {
                retVal = 1;
                break;
            }

            testInitialised = true;
            
        }
        while(0);
    }

    return retVal;
}

/* @ brief Initialise the system locator
   @ return 0 if ok, 1 if error
*/
int TEST_InitSystemLocator(void)
{
    int retVal = 0;

    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Init())
    {
		retVal = 1;
    }

    return retVal;
}

/*
 * @brief Retrieve test diagnostics segment id
 * @return Diag seg id
 */
DIAG_LOG_uiSegmentId_t TEST_GetDiagSegId(void)
{
    return testDiagSegId;
}

/*
 * @brief test life cycle
 * @param[in] param thread parameters for this test
 */
int testLifeCycle(threadParam* param)
{
    /* In Fusion testlifecycle()is called as a separate task for each
     * thread, here in evolution we are not creating threads so we 
     * have called testLifecycle() directly.
     */    
    int retVal = 1;
    DIAG_DECLARE_FUNCTION("testLifeCycle");

    DIAG_LOG_FN_ENTRY(testDiagSegId);
    SYSTEMLOCATOR_ARG_COULD_BE_CONST(param);
    
    do
    {    
        switch (param->testType)
        {
            case TEST_TYPE_HANDLE_VALID_CREATE:
                if (CheckHandleValidCreation(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_HANDLE_INVALID_CREATE:
                if (CheckHandleInvalidCreation(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_HANDLE_VALID_PROP_SET:
                if (CheckHandleValidPropSet(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_HANDLE_INVALID_PROP_SET:
                if (CheckHandleInvalidPropSet(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_HANDLE_ILLEGAL_STRING_SET:
                if (CheckHandleIllegalStringSet(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_HANDLE_TYPE_SERIALIZE:
                if (CheckSerializeDeserialize(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_HANDLE_SERIALIZE_INVALID_BUFFER:
                if (CheckSerializeInvalidBuffer(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_HANDLE_CLONE_COMPARE:
                if (CheckCloneCompare(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_URI_VALID_HANDLE_CREATE:
                if (CheckUriValidHandleCreation(param) == 0)
                {
                    retVal = 0;
                }
                break;

            case TEST_TYPE_URI_INVALID_HANDLE_CREATE:
                if (CheckUriInvalidHandleCreation(param) == 0)
                {
                    retVal = 0;
                }
                break;
                
            default:
                DIAG_LOG_ERROR(testDiagSegId, ("testLifeCycle: invalid test type"));
                break;
        }
    }
    while (0);

    DIAG_LOG_RETURN(testDiagSegId, ("testLifeCycle: retVal = %d", retVal));

    DIAG_LOG_FN_EXIT(testDiagSegId, retVal);

   
   return ( retVal );
}
#ifdef USE_START_THREAD_IN_EVOLUTION /*Temporary change for porting*/
/*
 * @brief start test threads
 * @param[in] numberThreadsToCreate number of threads to create
 * @param[in] param thread parameters for this test
 */
uint32_t startThreads(uint8_t numberThreadsToCreate, threadParam * param)
{
    uint32_t  retVal = 0U;
    uint32_t  errorCount = 0U;
    uint32_t  i;
    pthread_t * threadId;
    void      * result = NULL;
    bool      threadProblem = false;
    pthread_attr_t attr;
    struct sched_param sched;
    
    DIAG_DECLARE_FUNCTION("startThreads");

    DIAG_LOG_FN_ENTRY(testDiagSegId);

    do
    {
        /* check number of threads required versus that supported */
        if (numberThreadsToCreate > TEST_MAX_NUM_THREADS)
        {
            DIAG_LOG_ERROR(testDiagSegId, ("startThreads: TOO MANY THREADS REQUESTED"));
            break;
        }

        threadId = malloc(numberThreadsToCreate * sizeof(pthread_t));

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

        if (threadId != NULL)
        {
            /* create the threads */
            for (i = 0U; i < numberThreadsToCreate; i++)
            {
                DIAG_LOG_INFO(testDiagSegId, ("startThreads: starting thread %d", i));

                if (pthread_create(&threadId[i], &attr, testLifeCycle, ((void *)param)) != 0)
                {
                    DIAG_LOG_ERROR(testDiagSegId, ("startThreads: error in spawning thread %d", i));
                    CU_FAIL("error in spawn a thread");
                    threadProblem = true;
                    break;
                }
            }

            if (threadProblem == true)
            {
                break;
            }

            /* join the threads... */
            for (i=0U; i < numberThreadsToCreate; i++)
            {
                if (pthread_join(threadId[i], &result) != 0)
                {
                    DIAG_LOG_ERROR(testDiagSegId, ("startThreads: error in joining thread %d", i));
                    CU_FAIL("error in joining a thread");
                    threadProblem = true;
                    break;
                }
                if (*((int *) result) != 0)
                {
                    DIAG_LOG_ERROR(testDiagSegId, ("startThreads: error count %d\n", errorCount));
                    errorCount++;
                }
                free(result);
            }

            if (threadProblem == true)
            {
                DIAG_LOG_ERROR(testDiagSegId, ("startThreads: FAILED!"));
                break;
            }
            
            free(threadId);
        }
        else
        {
            DIAG_LOG_ERROR(testDiagSegId, ("startThreads: FAILED!"));
            break;

        }
        retVal = 0U;
        
        break;
    }
    while (0);

    /* assign return code as combination of error count from tests and thread problem flag */
    retVal = errorCount;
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

    DIAG_LOG_RETURN(testDiagSegId, ("startThreads: retVal = %d", retVal));
    
    DIAG_LOG_FN_EXIT(testDiagSegId, (retVal));

    return retVal;
}
#endif /*USE_START_THREAD_IN_EVOLUTION*/
