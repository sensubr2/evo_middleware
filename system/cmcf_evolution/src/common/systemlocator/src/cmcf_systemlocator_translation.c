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

* Project Name  :   Darwin 
* Module Name   :   SYSTEMLOCATOR   
* Filename      :   systemlocator_translation.c
* Author        :   N. Garbett & Y. Pasquali 
* Creation Date :   8th May 2006    
* Description:  :   This file contains the API interface methods
                    required to translate system locators between 
                    different formats 
                    ( buffer -> handlebased to URI based locators)
                    Also serialise and de serialise functions for
                    both Hanlde and buffer based locators.
                    serialise is used to format data for transmission 
                    over an IPC link.


    Change History
    
    Date        Author      Description
    08/05/06    N. Garbett  Initial File 
    16/5/06     N. Garbett  Added URI Encode and decode functions

*************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>


#include "stdint.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include <systemlocator_uri.h>
#include "systemlocator_internal.h"







/*****************************************************************************/
/*                               LOCAL FUNCTIONS                               */
/*****************************************************************************/




/*****************************************************************************/
/*                               API FUNCTIONS                               */
/*****************************************************************************/


/**
 Create a locator from its external representation.

 when no longer needed the locator handle must be freed with #SYSTEMLOCATOR_Delete.
 
 This is a BLOCKING method.

 @param[in] external_representationPtr - A null terminated ASCII string containing
                                      the external representation of the locator.
 @param[out] handlePtr - The handle of the newly created locator.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
#undef SYSTEMLOCATOR_Create
SYSTEM_STATUS SYSTEMLOCATOR_CreateDebug(uint8_t *external_representationPtr,
                                   SYSTEMLOCATOR_Handle *handlePtr,
                                   const char *file,
                                   const int line)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateDebug");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
                
    DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId,("SYSTEMLOCATOR_CreateDebug() (Called by %s:%d)", file, line)); 
    status = SYSTEMLOCATOR_Create(external_representationPtr, handlePtr);

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status; 
}
#endif


SYSTEM_STATUS SYSTEMLOCATOR_Create(uint8_t *external_representationPtr,
                                     SYSTEMLOCATOR_Handle *handlePtr)
                                     

{
    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_URI_Type  uriType = ILLEGAL_URI;    
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_Create");
    SYSTEMLOCATOR_ARG_COULD_BE_CONST(external_representationPtr);
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = %s, handle = 0x%p", 
                                              (external_representationPtr== NULL) ? (char *)"NULL" : (char *)external_representationPtr, 
                                              (void *)handlePtr));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* Get the type of URI we are handling */
    uriType = SYSTEMLOCATOR_getTypeOfURI( external_representationPtr);

    /* Handle the URI */
    switch(uriType)
    {
        case NDS_URI:
            /* process an NDS "locator" URI (locator) */        
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateLocatorFromLocatorUri((char *)external_representationPtr, handlePtr))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error creating NDS locator from URI %s",external_representationPtr));
                status = SYSTEMLOCATOR_STATUS_FAILED;                
            }            
            break;
        
        case FILE_URI:
            /* Process a file URI */
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateLocatorFromFileURI(external_representationPtr, handlePtr))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in creating file locator from URI %s",external_representationPtr));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }  
            break;

        case DVBSI_URI:
            /* Process a DVB SI URI */
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateLocatorFromDvbsiURI(external_representationPtr, handlePtr))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in creating DVBSi locator from URI %s",external_representationPtr));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }  
            break;


        case GENERIC_URI:     

            /* Process a Generic URI */
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateLocatorFromGenericURI(external_representationPtr, handlePtr, SYSTEMLOCATOR_TYPE_URI_RESOURCE))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in generic NDS locator from URI %s",external_representationPtr));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
            break;

        case VODSERVICE_URI:

            /* A service locator with URI protocol */
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateLocatorFromGenericURI(external_representationPtr, handlePtr, SYSTEMLOCATOR_TYPE_SERVICE))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in vodservice NDS locator from URI %s",external_representationPtr));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
            break;

        case VODASSET_URI:
            /* A vod asset locator with URI protocol */
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateLocatorFromGenericURI(external_representationPtr, handlePtr, SYSTEMLOCATOR_TYPE_VOD_ASSET))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in vod NDS locator from URI %s",external_representationPtr));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
            break;

        default:
            /* Unknown URI Type so flag error */
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error attempt to create locator from unknow URI %s",external_representationPtr));
            status = SYSTEMLOCATOR_STATUS_FAILED;  
            break;
  
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status); 
        
    return status;

}



/**
 Get the size of the external representation of the locator.

 The size of the null terminated array of ASCII characters that represents the locator.

 This is a BLOCKING method.
 
 @param[in] handle - The handle of the locator
 @param[out] sizePtr - The size of the representation, including the terminating null.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetSize(SYSTEMLOCATOR_Handle handle,
                                    uint32_t *sizePtr)
{
    SYSTEM_STATUS  status = SYSTEMLOCATOR_STATUS_OK;
    uint8_t*       locatorPtr;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetSize");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X, sizePtr = 0x%p", handle, (void*)sizePtr));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    if (sizePtr== NULL)
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid parameters"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {
        /* MEMORY LOCKED */

        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_LockHandle(handle,(void**)&locatorPtr))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_LockHandle"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else 
        {
            if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetUriSize(locatorPtr, sizePtr))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid handle"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
        }
     
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_UnlockHandle."));
                status = SYSTEMLOCATOR_STATUS_FAILED; 
        }
        
        /* MEMORY UNLOCKED */
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;
}

/**
 Get the external URI representation of the locator.

 The representation is a null terminated array of ASCII characters.
 
 This is a BLOCKING method.

 @param[in] handle - The handle of the locator
 @param[in] max_size - The maximum size of the returned array, including the terminator.
                       If the size is exceeded the string is truncated.
 @param[out] external_representationPtr - The external representation can be used later to
                                       create another instance of the locator.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_GetURI(SYSTEMLOCATOR_Handle handle,
                                   uint32_t max_size,
                                   uint8_t *external_representationPtr)
{
    SYSTEM_STATUS  status = SYSTEMLOCATOR_STATUS_OK;
    uint8_t*       locatorPtr;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetURI");
    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("handle = 0x%X, max_size = %lu, external_representation = 0x%p", 
                                               handle, max_size,  (void*)external_representationPtr));

    SYSTEMLOCATOR_ENTERING_CRITICAL_SESSION();

    /* MEMORY LOCKED */

    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(handle,(void**)&locatorPtr))
    {
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateUriFromLocator(locatorPtr, max_size, external_representationPtr))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error creating URI"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
 
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(handle))
        {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in call to SYSTEMUTIL_HDL_UnlockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
        }
    }
    else
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_LockHandle"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }

    SYSTEMLOCATOR_LEAVING_CRITICAL_SESSION();

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);
    return status;
}

#ifdef __cplusplus
}
#endif

