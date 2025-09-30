/******************************************************************************
*   Copyright (c) NDS Limited 2006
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
* Filename      :   systemlocator_handle.c
* Author        :   N. Garbett & Y Pasquali
* Creation Date :   3rd May 2006
*
* Description   :   This file contains the functions to support the 
*                   SYSTEMLOCATOR API interface for locators accessed via 
*                   handles.
*
*******************************************************************************
*
* Modification History
* --------------------
*
*   Date            Author      Description
*   3rd May 2006    N. Garbett  Initial Version
*   16th May 2006   N. Garbett  Added header and added Buffer String funtions
*                               Code reviewed by T. Palmer
*
*
******************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>

#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include "systemlocator_internal.h"

/**
 Check if two locators identify the same object.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the first locator
 @param[in] other_locator_handle - The handle of the second locator
 @param[out] matchPtr - true if the two locators identify the same object.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_Compare(SYSTEMLOCATOR_Handle handle,
                                    SYSTEMLOCATOR_Handle other_locator_handle,
                                    bool *matchPtr)
{
    uint32_t                    size = 0U;
    uint8_t*                    handleBufferAddress;
    uint8_t*                    otherHandleBufferAddress;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_Compare");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X, other_locator_handle = 0x%X, matchPtr = 0x%p", handle, other_locator_handle, matchPtr));
    
    /* by default the match is equal to FALSE... */
    *matchPtr= false;

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    if (handle == other_locator_handle)
    {
        /* they are the same handle... the compare has to return true */
        *matchPtr= true;
    }
    /* MEMORY LOCKED */
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(handle,(void**)&handleBufferAddress))
    {
       DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_LockHandle"));
       status = SYSTEMLOCATOR_STATUS_FAILED;  
    }
    else
    {
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(other_locator_handle,(void**)&otherHandleBufferAddress))
        {
           DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_LockHandle"));
           status = SYSTEMLOCATOR_STATUS_FAILED;  
        }
        else 
        {
            SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_getInternalType(handleBufferAddress);
            size = SYSTEMLOCATOR_getLocatorSize(intType);
            
            if (0 == memcmp((const void*) handleBufferAddress, (const void*)otherHandleBufferAddress, (size_t)size))
            {
                *matchPtr= true;
            }
          
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(other_locator_handle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnlockHandle for other_locator_handle "));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
        }           

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
           DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnlockHandle for handle"));
           status = SYSTEMLOCATOR_STATUS_FAILED;
        }   
    }        

    /* MEMORY UNLOCKED */
    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_Compare match = %s", (*matchPtr== true)?"true":"false"));        
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}



/**
 Create a locator of a given protocol and type.

 The locator is created with all relevant integer properties set to 0 and all string properties
 set to an empty string. The user can then set each property individually.

 When no longer needed the locator handle must be freed with #SYSTEMLOCATOR_Delete.
 
 This is a BLOCKING mehtod.

 @param[in] protocol - The protocol of the locator to create.
 @param[in] type - The type of the locator to create.
 @param[out] handlePtr - The handle of the newly created locator.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#undef SYSTEMLOCATOR_CreateEmpty
SYSTEM_STATUS SYSTEMLOCATOR_CreateEmptyDebug(SYSTEMLOCATOR_Protocol protocolType,
                                        SYSTEMLOCATOR_Type objectType,
                                        SYSTEMLOCATOR_Handle *handlePtr,
                                        const char *file,
                                        const int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateEmptyDebug");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);       
    DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_CreateEmptyDebug() (Called by %s:%d)", file, line));

    status = SYSTEMLOCATOR_CreateEmpty(protocolType, objectType, handlePtr);
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    /* SYSTEM LEAK DETECTION */
    if( SYSTEMLOCATOR_STATUS_OK == status )
    {
        DIAG_LOG_WARN(SYSTEMLOCATOR_diagSegId, ("DMS_SYS_MONITOR: SYSTEMLOCATOR_CreateEmpty: handle=%#010x file='%s' line=%d",
            *handlePtr, file, line));
    }
    /* SYSTEM LEAK DETECTION */

    return status;

}

#endif

SYSTEM_STATUS SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_Protocol protocolType,
                                        SYSTEMLOCATOR_Type objectType,
                                        SYSTEMLOCATOR_Handle *handlePtr)
{

    SYSTEMLOCATOR_INT_TYPE      intType;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateEmpty");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("protocol = %d, type = %d", protocolType, objectType));


    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    *handlePtr = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    /* Create the locator */
    /* try to create a valid object */
    intType = SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(protocolType, objectType);
    if (intType == SYSTEMLOCATOR_INT_TYPE_INVALID)
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid protocol (%d) and type (%d)", protocolType, objectType));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateNewLocator(intType, handlePtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("unable to create a new object with protocol (%d) and type (%d)", protocolType, objectType));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }       
    else
    {
        /* Nothing to be done */
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("*handle = 0x%X", *handlePtr));       
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;
}



/**
 Clone a locator.

 The clone has an independent life and must be eventually deleted.
 
 This is a Blocking method.

 @param[in] handle - The handle of the locator to clone
 @param[out] clone_handle - The handle of the newly created clone.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#undef SYSTEMLOCATOR_Clone

SYSTEM_STATUS SYSTEMLOCATOR_CloneDebug(SYSTEMLOCATOR_Handle handle,
                                       SYSTEMLOCATOR_Handle *clone_handle,
                                       const char *file,
                                       const int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CloneDebug");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

    DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_CloneDebug() (Called by %s:%d)", file, line));

    status = SYSTEMLOCATOR_Clone(handle,clone_handle);
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    
    /* SYSTEM LEAK DETECTION */
    if( SYSTEMLOCATOR_STATUS_OK == status )
    {
        DIAG_LOG_WARN(SYSTEMLOCATOR_diagSegId, ("DMS_SYS_MONITOR: SYSTEMLOCATOR_Clone: handle=%#010x clone_handle=%#010x file='%s' line=%d",
            handle, *clone_handle, file, line));
    }
    /* SYSTEM LEAK DETECTION */
    
    return status;
}

#endif



SYSTEM_STATUS SYSTEMLOCATOR_Clone(SYSTEMLOCATOR_Handle handle,
                                            SYSTEMLOCATOR_Handle *clone_handle)

{
    uint32_t                    size = 0U;
    void *                      locatorHandle = NULL;
    uint8_t*                    cloneBufferAddress;
    uint8_t*                    origBufferAddress;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMUTIL_HDL_Handle_t     systemutil_handle  = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    extern SYSTEMUTIL_HDL_ClientID_t   g_SYSTEMLOCATOR_client_id;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_Clone");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X, clone_handle = 0x%p", handle, clone_handle));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* MEMORY LOCKED */

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&origBufferAddress))
    {
        /* retrieve protocol and size from the handle */
        SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_getInternalType(origBufferAddress);
        size = SYSTEMLOCATOR_getLocatorSize(intType);
        
        if (NULL == (locatorHandle = SYSTEMLOCATOR_MEM_ALLOC(size)))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_MEM_ALLOC size = %d", size));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {
            DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId,("Obtained original buffer for clone operation."));
    
            
            cloneBufferAddress = locatorHandle;

            memcpy(cloneBufferAddress, (const void *)origBufferAddress, (size_t) size);

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Create(g_SYSTEMLOCATOR_client_id, locatorHandle, &systemutil_handle))
            {  
                /* Free the memory to avoid a memory leak */
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMUTIL_HDL_Create ERROR!"));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }
            else
            {
                /* Return Handle to new locator */
                *clone_handle = (SYSTEMLOCATOR_Handle)systemutil_handle;
            }
            
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                (void)SYSTEMLOCATOR_MEM_FREE(locatorHandle);
            }
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnlockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_Clone:error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("*clone_handle = 0x%X", (clone_handle != NULL) ? *clone_handle : 0xFFFFFFFF));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}



/**
 Delete a locator.

 Releases the resources used by the locator and invalidates its handle.
 Objects retrieved using this locator remain in existence after the locator
 itself is deleted, and must be eventually deleted with the
 Delete method of their own class.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#undef SYSTEMLOCATOR_Delete

SYSTEM_STATUS SYSTEMLOCATOR_DeleteDebug(SYSTEMLOCATOR_Handle handle,
                                            const char *file,
                                            const int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_DeleteDebug");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);


    DIAG_LOG_WARN(SYSTEMLOCATOR_diagSegId, ("DMS_SYS_MONITOR: SYSTEMLOCATOR_Delete: handle=%#010x file='%s' line=%d", handle, file, line));
    
    status =  SYSTEMLOCATOR_Delete(handle);

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;   
}
    
#endif

SYSTEM_STATUS SYSTEMLOCATOR_Delete(SYSTEMLOCATOR_Handle handle)
{
    uint8_t*      bufferAddress;
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_Delete");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X", handle));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();
    
    /* MEMORY LOCKED */
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&bufferAddress))
    {     
        /* MEMORY UNLOCKED */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
        else
        {
            if (MEMMAN_API_STATUS_OK != SYSTEMLOCATOR_MEM_FREE(bufferAddress))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_MEM_FREE"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }

            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(handle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_Destroy"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }  
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_Delete:error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    
    return status;
}


/**
 Get the type of the locator.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @param[out] locator_type - The type of the locator indicates which objects
                            can be retrieved from the locator.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetType(SYSTEMLOCATOR_Handle handle,
                                    SYSTEMLOCATOR_Type *locator_type)
{
    uint8_t*            bufferAddress;
    SYSTEM_STATUS       status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Type  type = 0U;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetType");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X", handle));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();
    
    if(locator_type != NULL)
    {

        /* MEMORY LOCKED */                  
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&bufferAddress))
        {
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_getLocatorProtocolAndType(bufferAddress, NULL, &type))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMLOCATOR_getLocatorProtocolAndType!"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
    
            /* MEMORY UNLOCKED */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_UnLockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }
        
            *locator_type = type;
        }
        else
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }

    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Locator Type Ptr == NULL"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("type = %d", type));        
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    
    return status;
}



/**
 Get the protocol of the locator.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @param[out] locator_protocol - The protocol of the locator.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetProtocol(SYSTEMLOCATOR_Handle handle,
                                        SYSTEMLOCATOR_Protocol *locator_protocol)
{
    uint8_t*                bufferAddress;
    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Protocol  protocol = 0U;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetProtocol");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X", handle));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    if(locator_protocol != NULL)
    {
        /* MEMORY LOCKED */
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&bufferAddress))
        {
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_getLocatorProtocolAndType(bufferAddress, &protocol, NULL))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_getLocatorProtocolAndType!"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }

            /* MEMORY UNLOCKED */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }
        
            *locator_protocol = protocol;
        }
        else
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }

    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("locator_protocol Ptr == NULL"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("protocol = %d", protocol));      
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
        
    return status;
}

/**
 Get an integer property of the locator.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @param[in] property_id - The identifier of the desired property
 @param[out] property_value - The value the locator property.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_Handle handle,
                                               SYSTEMLOCATOR_Propid property_id,
                                               uint32_t* property_value)
{
    uint8_t*                    locatorPtr;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetIntegerProperty");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X, property_id = %d, property_value = 0x%p", handle, property_id, (void *)property_value));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* LOCK MEMORY and get the memory address  */

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&locatorPtr))
    {
        /* Write the integer into the locator */
        status = SYSTEMLOCATOR_readInteger(locatorPtr, property_id, property_value);
    
        /* MEMORY UNLOCKED */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    
    return status;
}




/**
 Set an integer property of the locator.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @param[in] property_id - The identifier of the desired property
 @param[in] property_value - The new value the locator property.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_Handle handle,
                                               SYSTEMLOCATOR_Propid property_id,
                                               uint32_t property_value)
{

    uint8_t*                    locatorPtr;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_SetIntegerProperty");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X, property_id = %d, property_value = %lu", handle, property_id, property_value));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* LOCK MEMORY and get the memory address  */
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&locatorPtr))
    {
        /* Write the integer into the locator */
        status = SYSTEMLOCATOR_writeInteger(locatorPtr, property_id, property_value);

        /* MEMORY UNLOCKED */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
        
    return status;
}

/**
 Get a string property of the locator.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @param[in] property_id - The identifier of the desired property
 @param[in] max_size - The maximum size of the returned array, including the terminator.
                       If the size is exceeded the string is truncated.
 @param[out] property_value - The value of the property, a null terminated array of characters.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetStringProperty(SYSTEMLOCATOR_Handle handle,
                                              SYSTEMLOCATOR_Propid property_id,
                                              uint32_t max_size,
                                              uint8_t *property_value)
{

    uint8_t*        locatorPtr;
    uint8_t *       pReadBufferPtr = property_value;
    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t        dataSize = max_size;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetStringProperty");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X property_id = %d property_value = 0x%p", handle, property_id, (void*)property_value));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* LOCK MEMORY and get the memory address  */
    
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&locatorPtr))
    {
        /* Read the variable data */   
        status = SYSTEMLOCATOR_ReadVariableData(locatorPtr, property_id, &dataSize, &pReadBufferPtr);

        /* Add the null terminator if the read variable data succeeded */
        if(pReadBufferPtr != NULL)
        {
            /* NULL Terminate Variable data to create string */
            *pReadBufferPtr = 0U; 
        }

        /* MEMORY UNLOCKED */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();   

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    
    return status;
}


/**
 Set a string property of the locator.
 
 This is a BLOCKING method.

 @param[in] locatorHandle - The handle of the locator
 @param[in] property_id - The identifier of the desired property
 @param[in] property_value - The new value of the property, a null terminated array of characters.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_SetStringProperty(SYSTEMLOCATOR_Handle locatorHandle,
                                              SYSTEMLOCATOR_Propid property_id,
                                              uint8_t *property_value)
{

    uint8_t*        locatorPtr = NULL;
    uint16_t        stringLength = 0U;
    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_SetStringProperty");

    SYSTEMLOCATOR_ARG_COULD_BE_CONST(property_value);

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X property_id = %d property_value = %s", locatorHandle, property_id, property_value));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* Get the length of the string - Can't check size here as need to know locator type */
    stringLength = (uint16_t)strlen((const char *)property_value) + 1U;

    /* MEMORY LOCKED */

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(locatorHandle,(void**)&locatorPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }
    else
    {
        /* Locator is OK so write data */
        status = SYSTEMLOCATOR_WriteVariableData(locatorPtr, property_id, property_value, stringLength);

        /* MEMORY UNLOCKED */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(locatorHandle))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;
}




/** Serializes the content of the Locator into the provided buffer.
    This creates an endian safe respresentation of the locator that can be transferred across IPC.
    The data serialized and copied into the buffer will not exceed the size passed in.
    The length of the serialized data copied into the buffer is returned in size.
    
    This is a BLOCKING method.

 @param[in] locatorHandle - Handle to the locator buffer.
 @param[out] buffer - The buffer for serialized data to be copied to
 @param[in,out] sizePtr - inputs size of the buffer and writes back the number of bytes copied to the buffer.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#undef SYSTEMLOCATOR_Serialize

SYSTEM_STATUS SYSTEMLOCATOR_SerializeDebug(const SYSTEMLOCATOR_Handle locatorHandle,
                                           uint8_t* const buffer,
                                           uint32_t* const sizePtr,
                                           const char *file,
                                           const int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_SerializeDebug");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

    DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("(Called by %s:%d)", file,line));
    status =  SYSTEMLOCATOR_Serialize(locatorHandle,buffer,sizePtr);

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;   
}
#endif


SYSTEM_STATUS SYSTEMLOCATOR_Serialize(const SYSTEMLOCATOR_Handle locatorHandle,
                                      uint8_t* const buffer,
                                      uint32_t* const sizePtr)
{

    uint8_t *       locatorPtr = NULL;
    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_Serialize");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X size = %d", locatorHandle, *sizePtr));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* Special case for NULL locators */
    if (locatorHandle == SYSTEMLOCATOR_NULL_HANDLE)
    {
        if (*sizePtr < 2U)
        {
            status = SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL;
        }
        else
        {
            buffer[SYSTEMLOCATOR_INT_TYPE_OFFSET] = SYSTEMLOCATOR_INT_TYPE_INVALID;
            *sizePtr = 2U;
            status = SYSTEMLOCATOR_STATUS_OK;
        }
    }
    else
    {
        /* MEMORY LOCKED */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(locatorHandle,(void**)&locatorPtr))
        {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
        /* Serialise buffer */
        else 
        {
            SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
            uint32_t size = SYSTEMLOCATOR_getLocatorSize(intType);
            if (*sizePtr < size)
            {
                *sizePtr = 0U;
                status = SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL;
            }
            else
            {
                memcpy(buffer, locatorPtr, (size_t) size);
                *sizePtr = size;
            }
            /* MEMORY UNLOCKED */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(locatorHandle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }
        }
    }
    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}




/** De-serializes the content of the serialized locator, creates the locator and returns a 
    handle to the locator.
    The data de-serialized and copied into the buffer will not exceed the size passed in.
    The length of de-serialized data copied into the buffer is returned in bytesRead.
    
    This is a BLOCKING method.

 @param[in] serializedBuffer - The buffer for serialized data to be copied from.
 @param[out] * handlePtr - Handle to the locator buffer.
 @param[out] * bytesReadPtr - Number of bytes read from the serializedBuffer.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#undef SYSTEMLOCATOR_DeSerialize

SYSTEM_STATUS SYSTEMLOCATOR_DeSerializeDebug(const uint8_t* const serializedBuffer,
                                             SYSTEMLOCATOR_Handle* const handlePtr,
                                             uint32_t* const bytesReadPtr,
                                             const char *file,
                                             const int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_DesSrializeDebug");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
            
    DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("(Called by %s:%d)", file, line));
    status = SYSTEMLOCATOR_DeSerialize(serializedBuffer,handlePtr,bytesReadPtr);

    /* SYSTEM LEAK DETECTION */
    if( SYSTEMLOCATOR_STATUS_OK == status )
    {
        DIAG_LOG_WARN(SYSTEMLOCATOR_diagSegId, ("DMS_SYS_MONITOR: SYSTEMLOCATOR_DeSerialize: handle=%#010x file='%s' line=%d",
            *handlePtr, file, line));
    }
    /* SYSTEM LEAK DETECTION */

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);     
    return status;   
}
#endif

SYSTEM_STATUS SYSTEMLOCATOR_DeSerialize(const uint8_t* const serializedBuffer,
                                        SYSTEMLOCATOR_Handle* const handlePtr,
                                        uint32_t* const bytesReadPtr)

{

    uint8_t *               locatorPtr = NULL;
    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Handle    locatorHandle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_DeSerialize");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("buffer = 0x%p bytesReadPtr = 0x%p handlePtr = 0x%p", (void*)serializedBuffer,  (void*)bytesReadPtr, handlePtr));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* Special Case - Is this a null locator we're dealing with? */
    if (serializedBuffer[SYSTEMLOCATOR_INT_TYPE_OFFSET] == SYSTEMLOCATOR_INT_TYPE_INVALID)
    {
        /* We have a serialised null locator... deal appropriately */
        *handlePtr = SYSTEMLOCATOR_NULL_HANDLE;
        *bytesReadPtr = 2U;
        status = SYSTEMLOCATOR_STATUS_OK;
    }
    else
    {
        SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_getInternalType(serializedBuffer);

        /* Is this the right version for this locator?  This function should always return the latest version... */
        SYSTEMLOCATOR_INT_TYPE latestVersionType = SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(systemlocator_map_table[intType].protocol, 
                                                                                                    systemlocator_map_table[intType].type);  

        if (intType != latestVersionType)
        {
           /* Versions aren't right - As we currently only have one version of each locator, this is a failure  */
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Version check failed"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {

            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateNewLocator(intType, &locatorHandle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("locator create failed "));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
            else
            {
                /* MEMORY LOCKED */
                if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(locatorHandle,(void**)&locatorPtr))
                {

                    memcpy(locatorPtr, serializedBuffer, (size_t)SYSTEMLOCATOR_getLocatorSize(intType));
                    *bytesReadPtr = SYSTEMLOCATOR_getLocatorSize(intType);

                     /* MEMORY UNLOCKED */
                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(locatorHandle))
                    {
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMUTIL_HDL_UnLockHandle"));
                        status = SYSTEMLOCATOR_STATUS_FAILED; 
                    } 
                    
                    if(status == SYSTEMLOCATOR_STATUS_OK)
                    {
                        /* Return Handle and set status */
                        *handlePtr = locatorHandle;
                    }
                }
                else
                {                  
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMUTIL_HDL_LockHandle"));
                    status = SYSTEMLOCATOR_STATUS_FAILED; 
                }           
            }         
        }
    }    
    
    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;
}



/** Returns the size of buffer required to hold a serialised locator

    This is a BLOCKING method.

 @param[in] locatorHandle - Handle to the locator buffer.
 @param[out] sizePtr - Size of the buffer.in bytes required to store a serialised buffer.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetSerializedSize(const SYSTEMLOCATOR_Handle locatorHandle,
                                              uint32_t * const sizePtr)
{

    uint8_t*                    locatorPtr = NULL;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetSerializedSize");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locatorHandle = 0x%X", locatorHandle));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    if (locatorHandle == SYSTEMLOCATOR_NULL_HANDLE)
    {
        *sizePtr = 2U;
        status = SYSTEMLOCATOR_STATUS_OK;
    }
    else
    {
        /***************************************************************************/
        /* MEMORY LOCKED ***********************************************************/

        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(locatorHandle,(void**)&locatorPtr))
        {
            SYSTEMLOCATOR_INT_TYPE intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
            *sizePtr = SYSTEMLOCATOR_getLocatorSize(intType);
          
            /* MEMORY UNLOCKED */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(locatorHandle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }
        }
        else
        {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_LockHandle for locatorHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
    }
       
    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
        
    return status;
}




/**
 Copies the properties from the source locator to the destination locator.
 The properties common to both locators are copied from the source locator 
 to the destination locator. Properties NOT common to both locators 
 will be ignored.
 
 This is a BLOCKING method.

 @param[in] destination_handle   The handle of the locator to be copied to.
 @param[in] source_handle The handle of the locator to be copied from.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CloneProperties(SYSTEMLOCATOR_Handle destinationHandle,
                                            SYSTEMLOCATOR_Handle sourceHandle)

{

    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;
    void*           destinationHandle_object = NULL;
    void*           sourceHandle_object = NULL;
    
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CloneProperties");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("Source locatorHandle = 0x%X  Destination Locator Handle = 0x%X", sourceHandle, destinationHandle));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* MEMORY LOCKED */
    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(destinationHandle,(void**)&destinationHandle_object))
    {
    
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(sourceHandle,(void**)&sourceHandle_object))
        {
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CloneLocatorProperties(sourceHandle_object, destinationHandle_object))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("clone locator failed"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
           
            /* MEMORY UNLOCK */
            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(sourceHandle))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }
        }
        else
        {

            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(destinationHandle))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }
    
    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();        
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;
}




/**
 Checks if the properties common to both locators are the same.  
 Properties that are NOT common to both locators will be ignored.
 
 This is a BLOCKING method.

 @param[in] handle_1  The handle of the first locator to be compared.
 @param[in] handle_2  The handle of the second locator to be compared.
 @param[out] *match_ptr  Write true through this pointer if the common properties are the same or false if they are not. 
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CompareProperties(SYSTEMLOCATOR_Handle handle1,
                                              SYSTEMLOCATOR_Handle handle2,
                                              bool *matchPtr)
{

    uint8_t*        handle1LocatorPtr = NULL;
    uint8_t*        handle2LocatorPtr = NULL;
    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CompareProperties");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locator 1 Handle = 0x%X  locator 2 Handle = 0x%X", handle1, handle2));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();
    
    if (handle1 == handle2)
    {
        /* they are the same handle... the compare has to return true */
        *matchPtr= true;
    } 
    else if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle1,(void**)&handle1LocatorPtr))
    {
        if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle2,(void**)&handle2LocatorPtr))
        {
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CompareLocatorProperties(handle1LocatorPtr, handle2LocatorPtr, matchPtr))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("get protocol and type failed"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle2))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
            }

        }
        else
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle1))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED; 
    }

    /* Locator MEMORY UNLOCKED *********************************************************/
    /***************************************************************************/    
    
    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;
}

#ifdef __cplusplus
}
#endif







