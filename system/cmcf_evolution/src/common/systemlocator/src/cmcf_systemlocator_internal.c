/******************************************************************************
*   Copyright (c) NDS Limited 2009
* 
*   P R O P R I E T A R Y & C O N F I D E N T I A L
*  
*   The copyright of this code and related documentation together with
*   any other associated intellectual property rights are vested in
*   NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*   Use of this material without an express licence from NDS Limited
*   shall be an infringement of copyright and any other intellectual
*   property rights that may be incorporated with this material.
*******************************************************************************
*
* Project Name  :   Darwin 
* Module Name   :   SYSTEMLOCATOR   
*/


#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <unistd.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>

#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include "systemlocator_xsi.h"
#include "systemlocator_xsi2.h"
#include "systemlocator_internal.h"

MEMMAN_API_MemoryPoolHandle* SYSTEMLOCATOR_memoryPool = NULL;
DIAG_LOG_uiSegmentId_t       SYSTEMLOCATOR_diagSegId = 0U;
bool                         SYSTEMLOCATOR_initialised = false;

SYSTEMUTIL_HDL_ClientID_t   g_SYSTEMLOCATOR_client_id;
SYSTEMUTIL_CTX_Context      g_SYSTEMLOCATOR_ctxContext;

/**
 * Get the internal type index for a locator
 * 
 * @param[in] locator_ptr - A pointer to the locator to query
 *
 * @retval The internal type ID
 */
SYSTEMLOCATOR_INT_TYPE SYSTEMLOCATOR_getInternalType(const uint8_t * const locator_ptr)
{
    return locator_ptr[SYSTEMLOCATOR_INT_TYPE_OFFSET];
}

/**
 * Get the internal type for a given protocol and type
 * 
 * @param[in] proto - The protocol to query
 * @param[in] type  - The type to query
 *
 * @retval The internal type ID
 */
SYSTEMLOCATOR_INT_TYPE SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(SYSTEMLOCATOR_Protocol proto, 
                                                                        SYSTEMLOCATOR_Type type)
{
    SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_INT_TYPE_INVALID;
    uint8_t i = 0U;

    while (systemlocator_map_table[i].type != SYSTEMLOCATOR_TYPE_INVALID)
    {
        if ((systemlocator_map_table[i].type == type) &&
            (systemlocator_map_table[i].protocol == proto))
        {
            intType = i;
            /* We deliberately don't break here. 
               The map table is arranged so that later versioned object come last in the table,
               so by not breaking here, we can guarantee that the internal type we return references the
               latest version of a given protocol and type */
        }
        i++;
    }

    return intType;
}

SYSTEM_STATUS SYSTEMLOCATOR_getPropertySize(SYSTEMLOCATOR_INT_TYPE int_type, SYSTEMLOCATOR_Propid propertyId, uint32_t * size)
{
    uint32_t                 propIdx = 0U;
    SYSTEM_STATUS            status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_getPropertyOffset");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("int_type = %d, property ID = %d", int_type, propertyId));

    while (systemlocator_map_table[int_type].contents[propIdx].propertyId != SYSTEMLOCATOR_PROP_ID_INVALID)
    {
        if (systemlocator_map_table[int_type].contents[propIdx].propertyId == propertyId) 
        {
            *size = systemlocator_map_table[int_type].contents[propIdx].propertySize;
            break;
        }
        
        propIdx++;
    }

    if ((systemlocator_map_table[int_type].contents[propIdx].propertyId == SYSTEMLOCATOR_PROP_ID_INVALID) &&
        (propertyId != SYSTEMLOCATOR_PROP_ID_INVALID))
    {
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}


SYSTEM_STATUS SYSTEMLOCATOR_getPropertyOffset(SYSTEMLOCATOR_INT_TYPE int_type, SYSTEMLOCATOR_Propid propertyId, uint32_t * offset)
{
    uint32_t                 propIdx = 0U;
    SYSTEM_STATUS            status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_getPropertyOffset");
    
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("int_type = %d, property ID = %d", int_type, propertyId));

    *offset = 0U;

    while ((systemlocator_map_table[int_type].contents[propIdx].propertyId != propertyId) &&
           (systemlocator_map_table[int_type].contents[propIdx].propertyId != SYSTEMLOCATOR_PROP_ID_INVALID))
    {
        *offset += systemlocator_map_table[int_type].contents[propIdx].propertySize;
        propIdx++;
    }

    if ((systemlocator_map_table[int_type].contents[propIdx].propertyId == SYSTEMLOCATOR_PROP_ID_INVALID) &&
        (propertyId != SYSTEMLOCATOR_PROP_ID_INVALID))
    {
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
   
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}

SYSTEM_STATUS SYSTEMLOCATOR_getPropertyPointer(const uint8_t * locatorPtr, SYSTEMLOCATOR_Propid propertyId, uint8_t **  ptr)
{
    SYSTEM_STATUS status;
    SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
    uint32_t offset;

    status =  SYSTEMLOCATOR_getPropertyOffset(intType, propertyId, &offset);
    
    *ptr = (uint8_t*)(locatorPtr + SYSTEMLOCATOR_HEADER_LENGTH + offset);
    
    return status;
}

uint32_t SYSTEMLOCATOR_getLocatorSize(SYSTEMLOCATOR_INT_TYPE internal_type)
{
    uint32_t size;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_getLocatorSize");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("internal_type = %d", internal_type));

    (void) SYSTEMLOCATOR_getPropertyOffset(internal_type, SYSTEMLOCATOR_PROP_ID_INVALID, &size);

    size += SYSTEMLOCATOR_HEADER_LENGTH;

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("size = %d", size));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, 0);

    return size;
}

/** Create a new locator with version, protocol and object types loaded

    This is a NON-BLOCKING method.

 @param[in] protocolType - The locator protocol type.
 @param[in] objectType - The locator object type.
 @param[out] *handlePtr - a pointer to a location where the the newly created locators
                handle is wrtitten
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CreateNewLocator(SYSTEMLOCATOR_INT_TYPE intType,
                                             SYSTEMLOCATOR_Handle *handlePtr)

{

    uint32_t                    size = 0U;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    uint8_t*                    object_handle  = NULL;
    uint8_t*                    storedhandle_object;
    SYSTEMUTIL_HDL_Handle_t     systemutil_handle  = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    extern SYSTEMUTIL_HDL_ClientID_t   g_SYSTEMLOCATOR_client_id;

    
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateNewLocator");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("intType = %d", intType));
        
    *handlePtr = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    
    /* check if the required size */
    size = SYSTEMLOCATOR_getLocatorSize(intType);
    
    /* Check valid memory allocation */
    if (NULL == (object_handle = SYSTEMLOCATOR_MEM_ALLOC(size)))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_MEM_ALLOC size = %d", size));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else 
    {
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(g_SYSTEMLOCATOR_client_id, object_handle, &systemutil_handle))
        {  
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMUTIL_HDL_Create ERROR!"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
        else
        {
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_GetObject(systemutil_handle, (void **)&storedhandle_object))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_LockHandle"));
                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(systemutil_handle))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_Destroy"));
                }
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }
            else
            {
                storedhandle_object[SYSTEMLOCATOR_INT_TYPE_OFFSET] = (uint8_t) intType;

                /* memset the rest of the buffer */
                memset(&storedhandle_object[SYSTEMLOCATOR_HEADER_LENGTH], 0, ((size_t)size - (size_t)SYSTEMLOCATOR_HEADER_LENGTH));
            }
        }

        if (status != SYSTEMLOCATOR_STATUS_OK)
        {
            if (MEMMAN_API_STATUS_OK != SYSTEMLOCATOR_MEM_FREE(object_handle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_MEM_FREE"));
            }
        }
        else
        {
            /* Return Handle to new locator */
           *handlePtr = (SYSTEMLOCATOR_Handle)systemutil_handle;   
        }
    }
        
    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("object_handle = 0x%X", object_handle));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    
    return status;
}

/** 
    Given a buffer it returns the the protocol and the type
    
    This is a NON-BLOCKING method.
    
 @param[in] locatorPtr - pointer to the locator buffer
 @param[out] protocol locator of protocol type (it can be NULL)
 @param[out] objectType obect type of locator (it can be NULL)
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_getLocatorProtocolAndType(const uint8_t* const locatorPtr, 
                                                                     SYSTEMLOCATOR_Protocol* protocol, 
                                                                     SYSTEMLOCATOR_Type* objectType)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_getInternalType(locatorPtr);

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_getLocatorProtocolAndType");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locatorPtr = 0x%p", (void *)locatorPtr));

    
    if (protocol != NULL)
    {
        *protocol = systemlocator_map_table[intType].protocol;
    }
    
    if (objectType != NULL)
    {
        *objectType = systemlocator_map_table[intType].type;
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}

/**  
    Writes an Integer into a locator pointed at by locatorPtr
    
    This is a NON-BLOCKING method.
    
 @param[in] locatorPtr pointer to locator from which the integer is to be written
 @param[in] propertyId of the integer to be writenread in the locator
 @param[in] value integer to be written
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */
SYSTEM_STATUS SYSTEMLOCATOR_writeInteger(uint8_t * locatorPtr, SYSTEMLOCATOR_Propid propertyId, uint32_t value)
{
    uint8_t *                   writePtr = NULL; 
    uint32_t                    size = 0U;
    SYSTEMLOCATOR_INT_TYPE      intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
    SYSTEM_STATUS               status =  SYSTEMLOCATOR_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_writeInteger");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

    /* Lint is wrong - The memory pointed to by locatorPtr is modified in here */
    locatorPtr = locatorPtr;
    
    if(SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_getPropertyPointer(locatorPtr, propertyId, &writePtr)))
    {
        uint8_t   val_8  = (uint8_t)  value;
        uint16_t  val_16 = (uint16_t) value;
        uint32_t  val_32 = (uint32_t) value;
        (void) SYSTEMLOCATOR_getPropertySize(intType, propertyId, &size);
        
        switch (size)
        {
            case 1:
                memcpy(writePtr, (uint8_t *)&val_8, (size_t)1);
                break;
            case 2:
                memcpy(writePtr, (uint8_t *)&val_16, (size_t)2);
                break;
            case 4:
                memcpy(writePtr, (uint8_t *)&val_32, (size_t)4);
                break;
            default:
                status = SYSTEMLOCATOR_STATUS_FAILED;
                break;
        
        }
    }
    else
    {
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
       

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}

/**  
    Returns value of an Integer in a locator pointed at by locatorPtr
    
    This is a NON-BLOCKING method.
    
 @param[in] locatorPtr - pointer to locator from which the integer is to be read
 @param[in] propertyId - of the integer to be writenread in the locator
 @param[out] dataPtr - pointer to location where integer read is to be written
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */
SYSTEM_STATUS SYSTEMLOCATOR_readInteger(const uint8_t* locatorPtr, SYSTEMLOCATOR_Propid propertyId, uint32_t* dataPtr)
{
    uint8_t *                   readPtr = NULL; 
    uint32_t                    size = 0U;
    SYSTEMLOCATOR_INT_TYPE      intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
    SYSTEM_STATUS               status =  SYSTEMLOCATOR_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_readInteger");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

    if (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_getPropertyPointer(locatorPtr, propertyId, &readPtr)))
    {
        uint8_t   val_8;
        uint16_t  val_16;
        uint32_t  val_32;
        (void) SYSTEMLOCATOR_getPropertySize(intType, propertyId, &size);
        
        switch (size)
        {
            case 1:
                memcpy((uint8_t *)&val_8, readPtr, (size_t)1);
                *dataPtr = val_8;
                break;
            case 2:
                memcpy((uint8_t *)&val_16, readPtr, (size_t)2);
                *dataPtr = val_16;
                break;
            case 4:
                memcpy((uint8_t *)&val_32, readPtr, (size_t)4);
                *dataPtr = val_32;
                break;
            default:
                status = SYSTEMLOCATOR_STATUS_FAILED;
                break;
        
        }
        status = SYSTEMLOCATOR_STATUS_OK;
    }
    else 
    {
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}

/** Writes the variable data specified by the variableDataPtr and writes it into the specified locator

    This is a NON-BLOCKING method.

 @param[in] *locatorPtr - Pointer to the locator which is being modified
 @param[in] propertyId  - property identifier
 @param[in] * varDataPtr - pointer to data to be written 
 @param[in] varDataLen - Length of the Variable data to write
 @param[in / out] locatorDescriptorPtr - Pointer to a structure containing information about the descriptor.
 @return SYSTEMLOCATOR_STATUS_OK if data will fit - else returns SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL
*/
SYSTEM_STATUS SYSTEMLOCATOR_WriteVariableData(uint8_t * locatorPtr,
                                              SYSTEMLOCATOR_Propid propertyId,
                                              const uint8_t * const varDataPtr,
                                              uint16_t varDataLength)
{
    uint8_t *                   pPropertyData = NULL;
    uint32_t                    size = 0U;
    SYSTEMLOCATOR_INT_TYPE      intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_WriteVariableData");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    
    /* Lint is wrong - The memory pointed to by locatorPtr is modified in here */
    locatorPtr = locatorPtr;
    
    (void) SYSTEMLOCATOR_getPropertySize(intType, propertyId, &size);

    if (varDataLength > size)
    {
        status = SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL;
    }
    else
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_getPropertyPointer(locatorPtr, propertyId, &pPropertyData)))
        {   
            memcpy(pPropertyData, varDataPtr, (size_t)varDataLength);
        }
        else
        {
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}

/** Reads the variable data in the locator and puts it into outputBufferPtr with 
    a  null terminator at the end. The output string is limited to maxSize by 
    truncating the string read. This is not considered to be an error.
    
    This is a NON-BLOCKING method.
    
 @param[in] *locatorPtr - Pointer to the locator which is being Read
 @param[in] propertyId  - property identifier
 @param[in,out] dataSize - The maximum size to copy. On exit, this is the amount of data copied.
 @param[out] outputBufferPtrPtr - a pointer to a pointer to the output buffer 
                                    into which the variable data is written
                                    A pointer to the next byte after the 
                                    variable data is returned if successful 
                                    else a null pointer is written back 
                                    
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_ReadVariableData(const uint8_t *locatorPtr, 
                                             SYSTEMLOCATOR_Propid propertyId, 
                                             uint32_t * dataSize,
                                             uint8_t ** outputBufferPtrPtr)
                                             
{
    size_t                      variableDataLength = 0U;         /* Size of Variable Data associated with Property */
    uint8_t *                   pPropertyData = NULL;
    uint32_t                    size = 0U;
    SYSTEMLOCATOR_INT_TYPE      intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_ReadVariableData");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

    if (SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_getPropertyPointer(locatorPtr, propertyId, &pPropertyData)))
    {
        (void) SYSTEMLOCATOR_getPropertySize(intType, propertyId, &size);

        variableDataLength = strlen((char *) pPropertyData);

        if (variableDataLength > size)
        {
            variableDataLength = size;
        }

        if (variableDataLength > *dataSize)
        {
            variableDataLength = *dataSize;
        }
        
        memcpy(*outputBufferPtrPtr, pPropertyData, variableDataLength);

        *dataSize = variableDataLength;
        *outputBufferPtrPtr += *dataSize;
    }
    else
    {
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}

/** This function copies the properties from one locator ( the source) to 
    another ( the destination). Only properties common to both locator types
    will be copied.
    
    This is a NON-BLOCKING method.
    
 @param[in] *sourceLocatorPtr Pointer to the locator which is being Cloned.
 @param[in] *destinationLocatorPtr  Pointer to the locator to which the 
                                      properties are copied.
                                     
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CloneLocatorProperties(const uint8_t * srcPtr, uint8_t * dstPtr)
{
    SYSTEMLOCATOR_INT_TYPE      srcType;
    SYSTEMLOCATOR_INT_TYPE      dstType;

    uint32_t srcPropIdx = 0U;
    uint32_t dstPropIdx = 0U;
    
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CloneLocatorProperties");


    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("sourceLocatorPtr = 0x%p destinationLocatorPtr =  0x%p", (void*)srcPtr, (void*)dstPtr));

    /* Lint is wrong - The memory pointed to by dstPtr is modified in here */
    dstPtr = dstPtr;
    
    srcType = SYSTEMLOCATOR_getInternalType(srcPtr);
    dstType = SYSTEMLOCATOR_getInternalType(dstPtr);

    while (systemlocator_map_table[srcType].contents[srcPropIdx].propertyId != SYSTEMLOCATOR_PROP_ID_INVALID)
    {
        while (systemlocator_map_table[dstType].contents[dstPropIdx].propertyId != SYSTEMLOCATOR_PROP_ID_INVALID)
        {
            if (systemlocator_map_table[srcType].contents[srcPropIdx].propertyId == systemlocator_map_table[dstType].contents[dstPropIdx].propertyId)
            {
                /* Copy the field */
                SYSTEMLOCATOR_Propid property = systemlocator_map_table[srcType].contents[srcPropIdx].propertyId;
                uint8_t * src;
                uint8_t * dst;
                uint32_t size;

                
                (void) SYSTEMLOCATOR_getPropertySize(srcType, property, &size);

                (void) SYSTEMLOCATOR_getPropertyPointer(srcPtr, property, &src);
                (void) SYSTEMLOCATOR_getPropertyPointer(dstPtr, property, &dst);
                
                memcpy(dst, src, (size_t)size);
            }
            dstPropIdx++;
        }
        dstPropIdx = 0U;
        srcPropIdx++;
    }
    
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}


/** Checks if the properties common to both locators are the same.  
    Properties that are NOT common to both locators will be ignored.
    
    This is a NON-BLOCKING method.

 @param[in] handle_1  Pointer to the first locator to be compared.
 @param[in] handle_2  Pointer to the second locator to be compared.
 @param[out] *match_ptr Write true through this pointer if the common properties are the same or false if they are not. 
 
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CompareLocatorProperties(const uint8_t * locator1Ptr,
                                                     const uint8_t * locator2Ptr,
                                                     bool *matchPtr)
{

    SYSTEMLOCATOR_INT_TYPE      loc1Type;
    SYSTEMLOCATOR_INT_TYPE      loc2Type;

    uint32_t loc1PropIdx = 0U;
    uint32_t loc2PropIdx = 0U;
    uint32_t propertiesMatched = 0U;
    
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CompareLocatorProperties");


    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locator1Ptr = 0x%p locator2Ptr =  0x%p", (void*)locator1Ptr, (void*)locator2Ptr));

    *matchPtr = true;
    
    loc1Type = SYSTEMLOCATOR_getInternalType(locator1Ptr);
    loc2Type = SYSTEMLOCATOR_getInternalType(locator2Ptr);

    while ((systemlocator_map_table[loc1Type].contents[loc1PropIdx].propertyId != SYSTEMLOCATOR_PROP_ID_INVALID) &&
           (*matchPtr == true))
    {
        while ((systemlocator_map_table[loc2Type].contents[loc2PropIdx].propertyId != SYSTEMLOCATOR_PROP_ID_INVALID) &&
               (*matchPtr == true))
        {
            if (systemlocator_map_table[loc1Type].contents[loc1PropIdx].propertyId == systemlocator_map_table[loc2Type].contents[loc2PropIdx].propertyId)
            {
                /* Copy the field */
                SYSTEMLOCATOR_Propid property = systemlocator_map_table[loc1Type].contents[loc1PropIdx].propertyId;
                uint8_t * loc1PropPtr;
                uint8_t * loc2PropPtr;
                uint32_t size;
                
                propertiesMatched++;

                (void) SYSTEMLOCATOR_getPropertySize(loc1Type, property, &size);

                (void) SYSTEMLOCATOR_getPropertyPointer(locator1Ptr, property, &loc1PropPtr);
                (void) SYSTEMLOCATOR_getPropertyPointer(locator2Ptr, property, &loc2PropPtr);
                
                if (memcmp(loc1PropPtr, loc2PropPtr, (size_t)size) != 0)
                {
                    *matchPtr = false;
                    break;
                }
            }
            loc2PropIdx++;
        }
        loc2PropIdx = 0U;
        loc1PropIdx++;
    }

    if (propertiesMatched == 0U)
    {
        *matchPtr = false;
    }
    
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}


#ifdef __cplusplus
}
#endif

