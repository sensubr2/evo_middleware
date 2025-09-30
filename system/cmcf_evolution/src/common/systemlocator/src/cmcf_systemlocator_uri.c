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
* Filename      :   systemlocator_uri.c
* Author        :   N. Garbett
* Creation Date :   7th June 2006
* Description:  :   This file contains the functions required to
                    support the handling of URI's received from
                    the system locator API and also the generation
                    of a URI from a locator


    Change History

    Date        Author      Description
    07/06/06    N. Garbett  Initial File


*************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <stdint.h> /* definition of uint8_t, uint16_t, uint32_t... */
#include <string.h>

#include "diag_log.h"
#include "memman_api.h"
#include "systemlocator.h"
#include "systemlocator_uri.h"
#include "systemlocator_internal.h"




/*****************************************************************************/
/*              Static and macro declarations                                */
/*****************************************************************************/
static uint8_t*  encodeDecodeBufPtr = NULL; /* Pointer to the local static buffer used for encoding and decoding URI's */

#define _1_DIGIT 0x0000000FU
#define _2_DIGIT 0x000000FFU
#define _3_DIGIT 0x00000FFFU
#define _4_DIGIT 0x0000FFFFU
#define _5_DIGIT 0x000FFFFFU
#define _6_DIGIT 0x00FFFFFFU
#define _7_DIGIT 0x0FFFFFFFU
#define _8_DIGIT 0xFFFFFFFFU



/*****************************************************************************/
/*              FORWARD DECLARATION OF LOCAL FUNCTIONS                       */
/*****************************************************************************/


/** Get the size of buffer required to contain a URI which will be % encoded ( less URI protocol header )if
    encoded = ENCODE else it gets the size of a URI which is not %encoded ( Less the URI protocol header )

 @param[in] * locatorPtr - pointer to the Locator to size
 @param[in] protocolType - Protocol of locator to size
 @param[in] objectType - object type of locator to size
 @param[in] encoded - if ENCODE then get percent encoded size else get unencoded size
 @param[out] bufferSizePtr - size required to store the encoded URI without the header is written into this field
 @return SYSTEMLOCATOR_STATUS_OK else returns an error condition
*/


static SYSTEM_STATUS getUriLocatorSize(const uint8_t* const locatorPtr, SYSTEMLOCATOR_encodedType encoded, uint32_t * bufferSizePtr);



/** returns the number of Hexadecimal digits in a faster way then to convert into a string and
   call strlen

 @param[in] number - number to work out the number of digits
 @return the number of Hexadecimal digits
*/
static uint32_t getNumberHexDigit(uint32_t number);



/** encode the specified string in percent encoded format and copy to the specified buffer

 @param[in] * locatorPropertiesPtr - pointer to a struct holding various properties about the locator
 @param[in] bufferPtr - pointer to the outputbuffer where the URI data is to be written

 @return current buffer position if execution is successful else returns NULL if error
*/
static uint8_t * percentEncodeString(const SYSTEMLOCATOR_uriDescriptor * const locatorPropertiesPtr, SYSTEMLOCATOR_Propid propId, uint8_t * bufferPtr);




/** Copy the specified string in unencoded to the specified buffer

 @param[in] * locatorPropertiesPtr - pointer to a struct holding various properties about the locator
 @param[in] bufferPtr - pointer to the outputbuffer where the URI data is to be written
 @param[out] size - The length of the string copied

 @return current buffer position if execution is successful else returns NULL if error
*/
static uint8_t* copyUnencodedString(const SYSTEMLOCATOR_uriDescriptor * const locatorPropertiesPtr, SYSTEMLOCATOR_Propid propId, uint8_t * bufferPtr, uint32_t * size);



/** write the integer and string fields in the locator into the buffer where the URI is being assembled

 @param[in] * locatorPropertiesPtr - pointer to a struct holding various properties about th elocator
 @param[in] pOutputPtr - pointer to the outputbuffer where the URI data is to be written
 @return SYSTEMLOCATOR_STATUS_OK else returns an error condition
*/

static SYSTEM_STATUS writeLocatorUriDataToBuffer( SYSTEMLOCATOR_uriDescriptor * const locatorPropertiesPtr, uint8_t * pOutputPtr);


/*****************************************************************************/
/*                             PUBLIC URI FUNCTIONS                          */
/*****************************************************************************/


/**
    Allocate local block of scratch pad memory for use by the URI functions.
    Max size that an encoded string can take is Max Locator size * 3 + terminator


 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_initUriMem(void)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_initUriMem");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

    /* If already got mem return error */
    if (encodeDecodeBufPtr != NULL )
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("already initialised"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    /* Get the static encode / decode memory */
    else if (NULL == (encodeDecodeBufPtr = SYSTEMLOCATOR_MEM_ALLOC_STATIC(ENCODE_DECODE_SCRATCHPAD_MEM_SIZE)))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_MEM_ALLOC_STATIC failed"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {
        /* no Action */
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}


/**
    De-allocate local block of scratch pad memory used by the URI functions.

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_termUriMem(void)
{
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_termUriMem");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);

    /* If mem is not allocated then return error */
    if (encodeDecodeBufPtr == NULL )
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("encodeDecodeBufPtr not initialised"));

    }
    else if (MEMMAN_API_STATUS_OK != MEMMAN_API_FreeStaticP(SYSTEMLOCATOR_memoryPool, encodeDecodeBufPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_MEM_ALLOC_STATIC failed"));

    }
    else
    {
       status = SYSTEMLOCATOR_STATUS_OK;
    }

    /* Set the buffer pointer to NULL to prevent possible re-initialisation issues */
    encodeDecodeBufPtr = NULL;


    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}


/** Create a new locator from an external File URI representation

 @param[in] external_representationPtr - string that containes the file URI
 @param[out] handlePtr - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromFileURI(const uint8_t* external_representationPtr,
                                                     SYSTEMLOCATOR_Handle* handlePtr )
{

    uint8_t*                pLocatorPtr = NULL;
    uint16_t                stringLength = 0U;
    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Protocol  protocolType = SYSTEMLOCATOR_PROTOCOL_URI;          /* File */
    SYSTEMLOCATOR_Type      ObjectType = SYSTEMLOCATOR_TYPE_FILE ;       /* Generic URI */


    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateLocatorFromFileURI");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = 0x%p, handle = 0x%p",
                    external_representationPtr, (void*)handlePtr));

    *handlePtr = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    /* the string must be like "file://c:fred/burt/harry" */

    /* Get the length of the string - limit to MAX buffer size*/
    stringLength = 0U;

    while(external_representationPtr[stringLength] != 0U )
    {
        /* Check that will fit in buffer - if not exit */
        if(stringLength++ >= ENCODE_DECODE_SCRATCHPAD_MEM_SIZE)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Decoded URI string too big for decode buffer"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
            break;
        }
    }

    /* If we have an error then exit */
    if(status == SYSTEMLOCATOR_STATUS_OK)
    {
        SYSTEMLOCATOR_INT_TYPE intType;
        DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = %s", external_representationPtr));

        /* Create the locator */
        /* try to create a valid object */
        intType = SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(protocolType, ObjectType);
        if (intType == SYSTEMLOCATOR_INT_TYPE_INVALID)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid protocol (%d) and type (%d)", protocolType, ObjectType));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateNewLocator(intType, handlePtr))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("unable to create a new object with protocol (%d) and type (%d)", protocolType, ObjectType));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {
            /* MEMORY LOCKED */

            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(*handlePtr,(void**)&pLocatorPtr))
            {
                /* Everything else is a file so decode and store */
                /* Get the length of the string - Should be terminated by a ':' or a '0' */
                /* Can't check size here as need to know locator type */
                /* Write the variable data to the locator created */
                if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_WriteVariableData(pLocatorPtr, SYSTEMLOCATOR_PROPID_S_FILE, (uint8_t *)external_representationPtr, stringLength))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Decoded URI string too big for decode buffer"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }

                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(*handlePtr))
                {
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_UnlockHandle"));
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                }
            }
            else
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_LockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }

            /* MEMORY UNLOCKED */
            /* If there is an error writing data to the locator then release the locator memory */
            if (status != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Locator creation error - locator destroyed"));
                if (MEMMAN_API_STATUS_OK != SYSTEMLOCATOR_MEM_FREE(pLocatorPtr))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_MEM_FREE"));
                }

                /* reset the system locator handle */
                *handlePtr= SYSTEMLOCATOR_ILLEGAL_HANDLE;
            }
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}


/** Create a new locator from an external Dvbsi URI representation

 @param[in] external_representationPtr - string that containes the URI NDS external representation
 @param[out] handlePtr - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromDvbsiURI(const uint8_t* external_representationPtr,
                                                  SYSTEMLOCATOR_Handle* handlePtr )
{

    uint8_t*                pLocatorPtr = NULL;
    uint16_t                stringLength = 0U;
    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Protocol  protocolType = SYSTEMLOCATOR_PROTOCOL_URI;          /* URI */
    SYSTEMLOCATOR_Type      ObjectType = SYSTEMLOCATOR_TYPE_DVB_SI;             /* DVB URI */

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateLocatorFromDvbsiURI");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = 0x%p, handle = 0x%p",
        external_representationPtr, (void*)handlePtr));

    *handlePtr= SYSTEMLOCATOR_ILLEGAL_HANDLE;

    /* the string must be like "dvb://123.345.678" */

    /* Get the length of the string - limit to MAX buffer size*/
    stringLength = 0U;

    while(external_representationPtr[stringLength] != 0U )
    {
        /* Check that will fit in buffer - if not exit */
        if(stringLength++ >= ENCODE_DECODE_SCRATCHPAD_MEM_SIZE)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Decoded URI string too big for decode buffer"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
            break;
        }
    }

    /* If we have an error then exit */
    if(status == SYSTEMLOCATOR_STATUS_OK)
    {
        SYSTEMLOCATOR_INT_TYPE intType;
        DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = %s", external_representationPtr));

        /* Create the locator */
        /* try to create a valid object */
        intType = SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(protocolType, ObjectType);
        if (intType == SYSTEMLOCATOR_INT_TYPE_INVALID)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid protocol (%d) and type (%d)", protocolType, ObjectType));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateNewLocator(intType, handlePtr))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("unable to create a new object with protocol (%d) and type (%d)", protocolType, ObjectType));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {
            /* MEMORY LOCKED */

            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(*handlePtr,(void**)&pLocatorPtr))
            {

                /* Everything else is a file so decode and store */
                /* Get the length of the string - Should be terminated by a ':' or a '0' */
                /* Can't check size here as need to know locator type */
                /* Write the variable data to the locator created */
                if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_WriteVariableData(pLocatorPtr, SYSTEMLOCATOR_PROPID_S_DVB_URI,(uint8_t *)external_representationPtr, stringLength))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Decoded URI string too big for decode buffer"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }

                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(*handlePtr))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_UnlockHandle"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }
            }
            else
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_LockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }

            /* MEMORY UNLOCKED */

            /* If there is an error writing data to the locator then release the locator memory */
            if (status != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Locator creation error - locator destroyed"));
                if (MEMMAN_API_STATUS_OK != SYSTEMLOCATOR_MEM_FREE(pLocatorPtr))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_MEM_FREE"));
                }

                /* reset the system locator handle */
                *handlePtr= SYSTEMLOCATOR_ILLEGAL_HANDLE;
            }
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}


/** Create a new locator from an external Generic URI  representation

 @param[in] external_representationPtr - string that containes the URI NDS external representation
 @param[out] handlePtr - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @param[in] ObjectType - Type of locator to create, this can be any locator type that stores
                         the uri in the SYSTEMLOCATOR_PROPID_S_URI field.
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromGenericURI(const uint8_t* external_representationPtr,
                                                        SYSTEMLOCATOR_Handle* handlePtr,
                                                        SYSTEMLOCATOR_Type ObjectType)
{

    uint8_t*                pLocatorPtr = NULL;
    uint16_t                stringLength = 0U;
    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Protocol  protocolType = SYSTEMLOCATOR_PROTOCOL_URI;          /* Set Protocol type for generic URI */

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateLocatorFromGenericURI");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = 0x%p, handle = 0x%p",
        external_representationPtr, (void*)handlePtr));

    *handlePtr= SYSTEMLOCATOR_ILLEGAL_HANDLE;

    /* Get the length of the string */
    stringLength = 0U;
    while(external_representationPtr[stringLength] != 0U )
    {
        /* Check that will fit in buffer - if not exit */
        if(stringLength++ >= ENCODE_DECODE_SCRATCHPAD_MEM_SIZE)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Decoded URI string too big for decode buffer"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
            break;
        }
    }

    /* If we have an error then exit */
    if(status == SYSTEMLOCATOR_STATUS_OK)
    {
        SYSTEMLOCATOR_INT_TYPE intType;
        DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = %s", external_representationPtr));

        /* Create the locator */
        /* try to create a valid object */
        intType = SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(protocolType, ObjectType);
        if (intType == SYSTEMLOCATOR_INT_TYPE_INVALID)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid protocol (%d) and type (%d)", protocolType, ObjectType));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateNewLocator(intType, handlePtr))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("unable to create a new object with protocol (%d) and type (%d)", protocolType, ObjectType));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {
            /* MEMORY LOCKED */

            if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(*handlePtr,(void**)&pLocatorPtr))
            {
                /* Everything else is a file so decode and store */
                /* Get the length of the string - Should be terminated by a ':' or a '0' */
                /* Can't check size here as need to know locator type */
                     /* Write the variable data to the locator created */
                if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_WriteVariableData(pLocatorPtr, SYSTEMLOCATOR_PROPID_S_URI,(uint8_t *)external_representationPtr, stringLength))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Decoded URI string too big for decode buffer"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }

                if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(*handlePtr))
                {
                   DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_UnlockHandle"));
                   status = SYSTEMLOCATOR_STATUS_FAILED;
                }
            }
            else
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Failed in call to SYSTEMUTIL_HDL_LockHandle"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }

            /* MEMORY UNLOCKED */

           /* If there is an error writing data to the locator then release the locator memory */
            if (status != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Locator creation error - locator destroyed"));
                if (MEMMAN_API_STATUS_OK != SYSTEMLOCATOR_MEM_FREE(pLocatorPtr))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_MEM_FREE"));
                }

                /* reset the system locator handle */
                *handlePtr= SYSTEMLOCATOR_ILLEGAL_HANDLE;
            }
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}



/** Create a new locator from an NDS "locator" URI representation

 @param[in] external_representationPtr - string that containes the URI NDS external representation
 @param[out] handlePtr - a pointer to a location where the the newly created locators
                      handle is wrtitten
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/
SYSTEM_STATUS SYSTEMLOCATOR_CreateLocatorFromLocatorUri(const char *external_representationPtr,
                                                 SYSTEMLOCATOR_Handle* handlePtr)
{

    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Protocol  protocol;
    SYSTEMLOCATOR_Type      type;
    const char*             remainingString = NULL;
    uint8_t*                bufferAddress;
    uint16_t                stringLength = 0U;
    bool                    keepProcessing;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateLocatorFromLocatorUri");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = 0x%p, handle = 0x%p", external_representationPtr, (void*)handlePtr));

    *handlePtr= SYSTEMLOCATOR_ILLEGAL_HANDLE;

    /* the string must be like "locator:12:5:A5:3B" */

    /* try to see if it is an NDS locator */
    remainingString = strchr(external_representationPtr, ':');

    if (remainingString == NULL)
    {
         DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid external representation"));
         status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {
        /* skip the ":" */
        remainingString++;

        /* try to extract the protocol */
        protocol = (uint32_t)strtoul(remainingString, (char **) &remainingString, HEX);

        DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("protocol = %lu", protocol));

        if (NULL == (remainingString = strchr(remainingString, ':')))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid external representation"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
        else
        {
            SYSTEMLOCATOR_INT_TYPE intType;
            DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("external_representation = %s", external_representationPtr));

            /* skip the ":" */
            remainingString++;

            /* try to extract the type */
            type = (uint32_t)strtoul(remainingString, (char**) &remainingString, HEX);
            DIAG_LOG_INFO(SYSTEMLOCATOR_diagSegId, ("type = %lu", type));

            intType = SYSTEMLOCATOR_getInternalTypeFromProtocolAndType(protocol, type);
            if (intType == SYSTEMLOCATOR_INT_TYPE_INVALID)
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid protocol (%d) and type (%d)", protocol, type));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
            else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateNewLocator(intType, handlePtr))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("unable to create a new object with protocol (%d) and type (%d)", protocol, type));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
            else
            {
                /* MEMORY LOCKED */

                if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(*handlePtr,(void**)&bufferAddress))
                {
                    uint32_t propIdx = 0U;
                    keepProcessing = true;
                    while (keepProcessing)
                    {
                        if (NULL == (remainingString = strchr(remainingString, ':')))
                        {
                            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid external representation"));
                            status = SYSTEMLOCATOR_STATUS_FAILED;
                            keepProcessing = false;
                        }
                        else
                        {
                            SYSTEMLOCATOR_Propid propId = systemlocator_map_table[intType].contents[propIdx].propertyId;

                            /* skip the ":" */
                            remainingString++;

                            /* Process property */
                            switch(SYSTEMLOCATOR_PROPID_GET_TYPE(propId))
                            {
                                case SYSTEMLOCATOR_PROP_TYPE_INTEGER:
                                {
                                    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_writeInteger(bufferAddress,
                                                           propId,
                                                           (uint32_t)strtoul(remainingString, (char**) &remainingString, HEX)))
                                    {
                                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_writeInteger"));
                                        status = SYSTEMLOCATOR_STATUS_FAILED;
                                    }
                                    break;
                                }

                                case SYSTEMLOCATOR_PROP_TYPE_STRING:
                                {
                                    /* Get the length of the encoded string to write */
                                    stringLength = 0U;
                                    while(((remainingString[stringLength] != (char)':') && (remainingString[stringLength] != 0)))
                                    {
                                        stringLength++;

                                        /* If too big exit here and let check in write string report the error */
                                        if(stringLength >= ENCODE_DECODE_SCRATCHPAD_MEM_SIZE)
                                        {
                                            break;
                                        }

                                    }

                                    /* Write the variable data to the locator created */
                                    if ( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_writeUriToLocator((uint8_t *)remainingString,  propId, bufferAddress, stringLength))
                                    {
                                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Decoded URI string too big for decode buffer"));
                                        status = SYSTEMLOCATOR_STATUS_FAILED;
                                    }
                                    break;
                                }


                                default:
                                {
                                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Unknown property ID"));
                                    status = SYSTEMLOCATOR_STATUS_FAILED;
                                    break;
                                }

                            }

                            if (status != SYSTEMLOCATOR_STATUS_OK)
                            {
                                keepProcessing = false;
                            }

                            /* go to the next property */
                            propIdx++;
                            if (systemlocator_map_table[intType].contents[propIdx].propertyId == SYSTEMLOCATOR_PROP_ID_INVALID)
                            {
                                keepProcessing = false;
                            }
                        }
                    }

                    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(*handlePtr))
                    {
                          DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnlockHandle"));
                          status = SYSTEMLOCATOR_STATUS_FAILED;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_LockHandle"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }

                /* MEMORY UNLOCKED */

                /* If write to locator fails then delete the locator as it will be invalid */
                if (status != SYSTEMLOCATOR_STATUS_OK)
                {
                    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_HDL_LockHandle(*handlePtr,(void**)&bufferAddress))
                    {
                        /* MEMORY UNLOCKED */
                        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_UnlockHandle(*handlePtr))
                        {
                                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_UnLockHandle"));
                        }
                        else
                        {
                          if (MEMMAN_API_STATUS_OK != SYSTEMLOCATOR_MEM_FREE(bufferAddress))
                          {
                                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_MEM_FREE"));
                          }

                          if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Destroy(*handlePtr))
                          {
                                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMUTIL_HDL_Destroy"));
                          }
                        }
                    }
                    else
                    {
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Error in SYSTEMUTIL_HDL_LockHandle"));
                    }
                }
            }
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;


}


/**
 Determine which type of URI has been received.

 @param[in] external_representationPtr - A null terminated ASCII string containing
                                      the external representation of the locator.
 @return The type of URI received.
*/

SYSTEMLOCATOR_URI_Type SYSTEMLOCATOR_getTypeOfURI(const uint8_t *external_representationPtr)
{

    SYSTEMLOCATOR_URI_Type uriType = ILLEGAL_URI;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_getTypeOfURI");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("external_representation = %s, ", external_representationPtr));

    if ((external_representationPtr== NULL) )
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid parameters"));
    }
    /* try to see if it is an NDS locator */
    else if (strncmp((char *)external_representationPtr, SYSTEMLOCATOR_NDS_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_NDS_URI_PREAMBLE) == 0)
    {
        uriType =  NDS_URI;
    }
    else if(strncmp((char *)external_representationPtr, SYSTEMLOCATOR_FILE_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_FILE_URI_PREAMBLE) == 0)
    {
        uriType = FILE_URI;
    }
    else if(strncmp((char *)external_representationPtr, SYSTEMLOCATOR_DVB_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_DVB_URI_PREAMBLE) == 0)
    {
        uriType = DVBSI_URI;
    }
    else if (strncmp((char *)external_representationPtr, SYSTEMLOCATOR_VODSERVICE_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_VODSERVICE_URI_PREAMBLE) == 0)
    {
        uriType = VODSERVICE_URI;
    }
    else if (strncmp((char *)external_representationPtr, SYSTEMLOCATOR_VODASSET_URI_PREAMBLE, SIZEOF_SYSTEMLOCATOR_VODASSET_URI_PREAMBLE) == 0)
    {
        uriType = VODASSET_URI;
    }
    else
    {
        /* Must be an unknown URI so store as a Generic URI */
        uriType = GENERIC_URI;
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, uriType);

    return uriType;
}

/** Takes a string from a URI and inserts it into the appropriate locator

 @param[in] * inputStringPtr - pointer to URI data string to be decoded and written
 @param[in] propertyId - propertyId into which the string must be written
 @param[in] *locatorPtr - Pointer to the locator which is being modifiedlength of input string being written
 @param[in] inputStringLength - length of string pointed at by inputStringPtr
 @return SYSTEMLOCATOR_STATUS_OK else returns an error condition
*/
SYSTEM_STATUS SYSTEMLOCATOR_writeUriToLocator(const uint8_t * const inputStringPtr, SYSTEMLOCATOR_Propid propertyId, uint8_t * locatorPtr, uint16_t inputStringLength)
{

    uint16_t        encodedStringLength;
    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_writeUriToLocator");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("inputString = %s d propertyId = %d locatorPtr = 0x%p", inputStringPtr, propertyId, (void*)locatorPtr));


    /* Decode the percent encoded string into the temporary buffer */
    if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_DecodeURIString(inputStringPtr,
                                                                 (uint32_t) inputStringLength,
                                                                 encodeDecodeBufPtr,
                                                                 (ENCODE_DECODE_SCRATCHPAD_MEM_SIZE)))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in DecodeURI string"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {
        /* Get the length of the decoded string to write */
        encodedStringLength = (uint16_t) strlen((char *)encodeDecodeBufPtr);

        /* Write the string to the Locator */
        if( SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_WriteVariableData(locatorPtr, propertyId, encodeDecodeBufPtr, encodedStringLength))
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("Write decoded string to Locator failed"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}


/**
    Copy the the specified string into the designated buffer, converting any
    percent encoded characters to ASCII. Decoded string is null terminated so
    buffer must be one bigger than input buffer

 @param[in] stringPtr - pointer to the start of the string to be processed
 @param[in] stringLength - length of the string to be processed
 @param[out] outputBufferPtr - pointer to output buffer where the decoded string is written
 @param[in] OutputBufferLength - length of the output buffer
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */

SYSTEM_STATUS SYSTEMLOCATOR_DecodeURIString(const uint8_t* stringPtr,
                                            uint32_t stringLength,
                                            uint8_t* outputBufferPtr,
                                            uint32_t outputBufferLength)
{
    const uint8_t*  inputCharPtr = stringPtr;
    uint32_t        inputNumCharRead = 0U;
    uint32_t        outputCharCount = 0U;
    uint32_t        longChar =0U;
    char            convertBuff[3]; /* Buffer to store chars for conversion*/
    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;
    bool            processString = true;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_DecodeURIString");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("StringPtr = 0x%p, stringLen = %d, outputbuffer = 0x%p, outputbufferLen = %d ",
                                              (void*)stringPtr, stringLength, (void*)outputBufferPtr, outputBufferLength));
    /* Check input and output buffer pointers */
    if ((NULL == stringPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid stringPtr parameter 0x%p",(void*)stringPtr));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else if ((NULL == outputBufferPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid outputBufferPtr parameter 0x%p",(void*)outputBufferPtr));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {
        /*decode input string until whole string is processed or the output buffer is full */
        while(processString == true)
        {
            if (inputNumCharRead >= stringLength)
            {
                processString = false;
            }
            /* Check we have space in output buffer  - need to leave length for null terminator*/
            else if (outputCharCount >= (outputBufferLength - 1U))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("outputBuffer %d too small",outputBufferLength));
                status = SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL;
                processString = false;
            }
            else
            {
                switch(*inputCharPtr)
                {

                    case '%' :
                        /* Got a % so decode the ascii string */
                        /* Move past the % and get the hex code */
                        inputCharPtr++; inputNumCharRead++;

                        /* Get the hex code and convert to An integer */
                        convertBuff[0] = (char) *inputCharPtr++;
                        /* input chars read must be incremented everytime the inputChar Ptr is incremented */
                        inputNumCharRead++;
                        convertBuff[1] = (char)*inputCharPtr++;
                        /* input chars read must be incremented everytime the inputChar Ptr is incremented */
                        inputNumCharRead++;
                        convertBuff[2] = 0;
                        longChar = (uint32_t)strtoul((char *)convertBuff, (char **)NULL, HEX);

                        /* If conversion fails or value returned is too large return error */
                        if ((ERANGE == errno) || (longChar > MAX_VALID_ASCII_CHAR))
                        {
                            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("SYSTEMLOCATOR_DecodeURIString() illegal percent decode %d",longChar));
                            status = SYSTEMLOCATOR_STATUS_BUFFER_TOO_SMALL;
                            processString = false;
                        }
                        else
                        {
                            /* Save the char loaded */
                            outputBufferPtr[outputCharCount++] = (uint8_t)longChar;
                        }
                        break;

                    default:
                        /* Does not need decoding so copy across */
                        outputBufferPtr[outputCharCount++] = *inputCharPtr;
                        inputCharPtr++;
                        /* input chars read must be incremented everytime the inputChar Ptr is incremented */
                        inputNumCharRead++;
                        break;
                }
            }

        }

        /* Terminate the decoded string */
        outputBufferPtr[outputCharCount] = 0U;
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}



/** Return the size of the locator encoded as an URI

 @param[in] locatorPtr - pointer to the internal buffer
 @param[out] size - size of the external representation including the NULL terminator character
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_GetUriSize(const uint8_t* const locatorPtr,
                                                          uint32_t* size)
{
    uint32_t                    headerSize = 0U;
    uint32_t                    varDataLen = 0U;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Protocol      protocolType;
    SYSTEMLOCATOR_Type          objectType;
    SYSTEMLOCATOR_encodedType   encode = ENCODED;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetUriSize");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locatorPtr = 0x%p, size = 0x%p", (void*)locatorPtr, (void*)size));

    /* Initialise to 0 */
    *size = 0U;

    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_getLocatorProtocolAndType(locatorPtr, &protocolType,&objectType))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_getLocatorProtocolAndType"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {

        /* Get the size of the URI header */
        switch(protocolType)
        {
            case SYSTEMLOCATOR_PROTOCOL_URI:
                switch(objectType)
                {
                    case SYSTEMLOCATOR_TYPE_FILE:           /* If URI protocol & File object should be already % encoded and have file:// attached */
                    case SYSTEMLOCATOR_TYPE_DVB_SI:         /* If URI protocol & DVB SI object don't add on file header length as not stripped*/
                    case SYSTEMLOCATOR_TYPE_URI_RESOURCE:   /* Don't bother encoding Generic URI as they are of unknown format */
                    case SYSTEMLOCATOR_TYPE_SERVICE:        /* Same as for Generic URI type */
                    case SYSTEMLOCATOR_TYPE_VOD_ASSET:      /* Same as for Generic URI type */
                        /* DO NOT  Percent encode URI var data */
                        encode = NOT_ENCODED;
                        break;

                    default:
                        /* Unknown type so flag error */
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_getFirstPropertyId"));
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                        break;
                }
                break; /* Break out of case */



            case SYSTEMLOCATOR_PROTOCOL_DVB:
            case SYSTEMLOCATOR_PROTOCOL_LOCAL:
            case SYSTEMLOCATOR_PROTOCOL_XSI:
            case SYSTEMLOCATOR_PROTOCOL_XSI2:
            case SYSTEMLOCATOR_PROTOCOL_OIG:
            case SYSTEMLOCATOR_PROTOCOL_TVA:
            case SYSTEMLOCATOR_PROTOCOL_CMDC:
            case SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC:
            case SYSTEMLOCATOR_PROTOCOL_GENERIC_ID: /* CQ1296886*/
                /* All other protocols are in this format */
                /* Percent encode URI var data */
                encode = ENCODED;

                /* Everyother proptocol uses a Com NDS header */
                headerSize = SIZEOF_SYSTEMLOCATOR_NDS_URI_PREAMBLE;

                /* add the protocol and type */
                headerSize+= (getNumberHexDigit(protocolType));  /* Already got ':' on com nds string */
                headerSize+= (getNumberHexDigit(objectType) + 1U);/* +1 for the ':' */
                break;



            default:
                /* Shouldn't be here - unknown protocol */

                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_getFirstPropertyId"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
                break;

        }

        /* If we have an error exit */
        if (status == SYSTEMLOCATOR_STATUS_OK)
        {
            /* Calculate the size of the string either encoded ( if encoded = true ) or unencoded if (encode = false) */
            if( SYSTEMLOCATOR_STATUS_OK !=getUriLocatorSize(locatorPtr, encode, &varDataLen))
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error getting size"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
            else
            {
                *size = (headerSize + varDataLen + 1U);   /* add the NULL terminator character */
            }
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}


/**
    Work how out big a buffer i srequired to store the specified string taking into account any
    URI reserved characters which need storing in % encoded format

 @param[in] stringPtr - pointer to the start of the string to be processed
 @param[in] stringLength - length of the string to be processed
 @param[out] encodedStringLengthPtr - Length of the buffer required to hold the encoded string is written through this
 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
  */

SYSTEM_STATUS SYSTEMLOCATOR_GetURIEncodedStringSize(const uint8_t* const stringPtr,
                                                       uint32_t stringLength,
                                                       uint32_t* encodedStringLengthPtr)
{
    SYSTEM_STATUS   status = SYSTEMLOCATOR_STATUS_OK;

    uint32_t        inputCharCount = 0U;
    uint32_t        encodedStringLength =0U;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_GetURIEncodedStringSize");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("stringPtr = 0x%p, stringLen = %d, encodedOutputPtr = 0x%p ",
                                              (void*)stringPtr, stringLength, (void*)encodedStringLengthPtr ));
    /* Verify input pointers */
    if ((NULL == stringPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid stringPtr parameter 0x%p",(void*)stringPtr));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else if ((NULL == encodedStringLengthPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid encodedStringLengthPtr parameter 0x%p",(void*)encodedStringLengthPtr));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {
        /*decode input string until whole string is processed or the output buffer is full */
        while(inputCharCount < stringLength)
        {

            switch(stringPtr[inputCharCount++])
            {

                case '%':
                case ':':
                case '/':
                case '?':
                case '#':
                case '[':
                case ']':
                case '@':
                case '!':
                case '$':
                case '&':
                case '\'':  /* ' char */
                case '(':
                case ')':
                case '*':
                case '+':
                case ',':
                case ';':
                case '=':
                {
                    /* Got a URI Reserved character so need to % encode it */
                    /* therefore need to add 3 to the char counter */
                    encodedStringLength+= PERCENT_ENCODED_CHAR_SIZE;
                    break;
                }



                default:
                {
                    /* Non control character so only need space for 1 char */
                    encodedStringLength++;
                    break;
                }
            }

        }

        /* Return size of buffer needed to store encoded string */
        *encodedStringLengthPtr = encodedStringLength;

    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;
}




/** Return the external URI representation of the buffer

 @param[in] locatorPtr - pointer to the internal buffer
 @param[in] maxSize - maximum size of the buffer
 @param[out] externalRepresentationPtr - pointer to the string that represent the external representation

 @return SYSTEMLOCATOR_STATUS_OK if successful, otherwise a failure code.
*/

SYSTEM_STATUS SYSTEMLOCATOR_CreateUriFromLocator(const uint8_t* const locatorPtr,
                                                      uint32_t maxSize,
                                                      uint8_t *externalRepresentationPtr)
{

    uint8_t *                   pOutputPtr = NULL;
    uint32_t                    size = 0U;
    uint32_t                    bufferSpaceLeft = maxSize;
    uint32_t                    numberOfCharsOutput;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Protocol      protocolType;
    SYSTEMLOCATOR_Type          objectType;
    SYSTEMLOCATOR_uriDescriptor locatorProperties;
    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_CreateUriFromLocator");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locatorPtr = 0x%p, max_size = %d, external_representation = 0x%p", (void*)locatorPtr, maxSize, (void*)externalRepresentationPtr));

    /* Make sure the buffer is terminated */
    *externalRepresentationPtr = 0U;

    locatorProperties.intType = SYSTEMLOCATOR_getInternalType(locatorPtr);
    (void) SYSTEMLOCATOR_getLocatorProtocolAndType(locatorPtr, &protocolType, &objectType);

    /* Must have a valid locator handle so set */
    locatorProperties.locatorPtr = (uint8_t *)locatorPtr;

    /* Make sure that URI will fit in buffer provided */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetUriSize(locatorPtr, &size))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_GetUriSize"));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else if (bufferSpaceLeft < size)
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("output buffer size %d smaller than URI buffer %d ",bufferSpaceLeft, size));
        status = SYSTEMLOCATOR_STATUS_FAILED;
    }
    else
    {
        /* PREAMBLE, PROTOCOL, TYPE */
        pOutputPtr = externalRepresentationPtr;

        /* Get the size of the URI header */
        switch(protocolType)
        {

            case SYSTEMLOCATOR_PROTOCOL_URI:

                /* Don't add ':' seperators to URI strings */
                locatorProperties.insertColonSeperator = false;

                /* If URI protocol & File descriptor add on file header length */
                switch(objectType)
                {
                    case SYSTEMLOCATOR_TYPE_FILE:           /* File type is not stored compressed so don't add in file:// header */
                    case SYSTEMLOCATOR_TYPE_DVB_SI:         /* DVB type is not stored compressed so don't add in dvb:// header */
                    case SYSTEMLOCATOR_TYPE_URI_RESOURCE:   /* must be a Generic URI  */
                    case SYSTEMLOCATOR_TYPE_SERVICE:        /* treat as though a Generic URI i.e. unencoded */
                    case SYSTEMLOCATOR_TYPE_VOD_ASSET:      /* treat as though a Generic URI i.e. unencoded */
                        /* Don't encode as should be stored encoded */
                        locatorProperties.encode = NOT_ENCODED;
                        break;

                    default:
                        /* Shouldn't be here - unknown URI object type */
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error unknown object type"));
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                        break;
                }
                break;


            case SYSTEMLOCATOR_PROTOCOL_DVB:
            case SYSTEMLOCATOR_PROTOCOL_LOCAL:
            case SYSTEMLOCATOR_PROTOCOL_XSI:
            case SYSTEMLOCATOR_PROTOCOL_XSI2:
            case SYSTEMLOCATOR_PROTOCOL_OIG:
            case SYSTEMLOCATOR_PROTOCOL_TVA:
            case SYSTEMLOCATOR_PROTOCOL_CMDC:
            case SYSTEMLOCATOR_PROTOCOL_HEADEND_SPECIFIC:
            case SYSTEMLOCATOR_PROTOCOL_GENERIC_ID: /* CQ1296886 */
                /* Everyother protocol uses a NDS "locator" header */
                numberOfCharsOutput = (uint32_t) sprintf((char *)pOutputPtr, "%s%X:%X", SYSTEMLOCATOR_NDS_URI_PREAMBLE, protocolType, objectType);

                /* Move pointer forward and decrement buffer count by number of chars inserted */
                pOutputPtr += numberOfCharsOutput;
                bufferSpaceLeft -= numberOfCharsOutput;

                /* add ':' seperators to locator strings and % encode strings */
                locatorProperties.insertColonSeperator = true;
                locatorProperties.encode = ENCODED;
                break;


            default:
                /* Shouldn't be here - unknown protocol */
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error unknown protocol type"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
                break;

        }

        /* If error occurred then break without further processing */
        if(status == SYSTEMLOCATOR_STATUS_OK)
        {
            locatorProperties.bufferSpaceLeft = bufferSpaceLeft;

            /* decode the locator contents and write them into the buffer in URI format */
            status = writeLocatorUriDataToBuffer(&locatorProperties, pOutputPtr);
            if (status != SYSTEMLOCATOR_STATUS_OK)
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error writing locator Data to URI"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
            }
        }
    }

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("URI = %s", externalRepresentationPtr));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}




/**
    Copy the the specified string into the designated buffer, converting any
    URI reserved characters into percent encoded form.
    Output buffer is checked against output string to ensure that output string does not write outside of buffer.

 @param[in] stringPtr - pointer to the start of the string to be processed
 @param[in] stringLength - length of the string to be processed
 @param[out] encodedoutputBufferPtr - pointer to output buffer where the decoded string is written
 @param[in,out] encodedBufferLength - length of the output buffer. On return, this is the length of the encoded data.
 @return pointer to end of buffer if successful else return NULL.
  */

uint8_t* SYSTEMLOCATOR_EncodeStringAsURI(const uint8_t* const stringPtr,
                                                       uint32_t stringLength,
                                                       uint8_t* encodedBufferPtr,
                                                       uint32_t * encodedBufferLength)
{
    bool            encodeString = true;
    uint8_t*        outputBufferPtr = NULL;
    uint32_t        inputCharCount = 0U;
    uint32_t        encodedStringLength =0U;

    DIAG_DECLARE_FUNCTION("SYSTEMLOCATOR_EncodeStringAsURI");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("stringPtr = %s, stringLen = %d, encodedOutputPtr = 0x%p encodedBufferLength %d ",
                                              stringPtr, stringLength, (void*)encodedBufferPtr, *encodedBufferLength));
    /* Verify input pointers */
    if ((NULL == stringPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid stringPtr parameter 0x%p",(void*)stringPtr));
    }
    else if ((NULL == encodedBufferPtr))
    {
        /* Buffer ptr already NULL */
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid outputBufferPtr parameter 0x%p",(void*)encodedBufferPtr));
    }
    else
    {
        encodeString = true;

        /*decode input string until whole string is processed or the output buffer is full */
        while(encodeString == true)
        {

            /* If hit end of input string so store retun value and exit */
            if (inputCharCount >= stringLength)
            {
                outputBufferPtr = encodedBufferPtr + encodedStringLength;
                encodeString = false;
            }
            /* If encoded string exceeds encode buffer size got error so exit */
            else if(encodedStringLength >= *encodedBufferLength)
            {
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("encoder buffer too small"));
                encodeString = false;
            }
            else
            {
                switch(stringPtr[inputCharCount])
                {

                    case '%':
                    case ':':
                    case '/':
                    case '?':
                    case '#':
                    case '[':
                    case ']':
                    case '@':
                    case '!':
                    case '$':
                    case '&':
                    case '\'':  /* ' char */
                    case '(':
                    case ')':
                    case '*':
                    case '+':
                    case ',':
                    case ';':
                    case '=':

                        /* Check that we have enough space left to encode char */
                        if(encodedStringLength >= (*encodedBufferLength - 2U))
                        {
                            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("encoder buffer too small"));
                            encodeString = false;
                        }
                        else
                        {
                            /* Encode a % char */
                            encodedBufferPtr[encodedStringLength++] = (uint8_t)'%';

                            /* Ouput the ascii char as 2 digits */
                            sprintf((char*) &encodedBufferPtr[encodedStringLength], "%2X", stringPtr[inputCharCount]);

                            /* Move counters forward */
                            encodedStringLength += 2U;
                            inputCharCount++;
                        }
                        break;

                    default:
                    {
                        /* Non control character so only need space for 1 char */
                        encodedBufferPtr[encodedStringLength++] = stringPtr[inputCharCount++];
                        break;
                    }
                }
            }
        }
    }

    *encodedBufferLength = encodedStringLength;

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("encoded string = %s", encodedBufferPtr));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, outputBufferPtr);

    return outputBufferPtr;

}




/*****************************************************************************/
/*****************************************************************************/
/*                                                                           */
/*                                                                           */
/*                              LOCAL FUNCTIONS                              */
/*                                                                           */
/*                                                                           */
/*****************************************************************************/
/*****************************************************************************/




/** Get the size of buffer required to contain a URI which will be % encoded ( less URI protocol header )if
    encoded = ENCODE else it gets the size of a URI which is not %encoded ( Less the URI protocol header )

 @param[in] * locatorPtr - pointer to the Locator to size
 @param[in] protocolType - Protocol of locator to size
 @param[in] objectType - object type of locator to size
 @param[in] encoded - if ENCODE then get percent encoded size else get unencoded size
 @param[out] bufferSizePtr - size required to store the encoded URI without the header is written into this field
 @return SYSTEMLOCATOR_STATUS_OK else returns an error condition
*/

static SYSTEM_STATUS getUriLocatorSize(const uint8_t* const locatorPtr, SYSTEMLOCATOR_encodedType encoded, uint32_t * bufferSizePtr)

{

    uint32_t                    varDataLength = 0U;
    uint8_t *                   varDataStartPtr = 0U;
    uint32_t                    value = 0U;
    uint32_t                    bufferSize = 0U;
    uint32_t                    propIdx = 0U;
    SYSTEMLOCATOR_Propid        propId;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_INT_TYPE      intType = SYSTEMLOCATOR_getInternalType(locatorPtr);

    DIAG_DECLARE_FUNCTION("getUriLocatorSize");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locatorPtr = 0x%p, encoded = %d, bufferSizePtr = 0x%p",
                                              (void*)locatorPtr, encoded,(void*)bufferSizePtr));

    /* Initialise to 0 */
    *bufferSizePtr =0U;

    while(((propId = systemlocator_map_table[intType].contents[propIdx].propertyId) != SYSTEMLOCATOR_PROP_ID_INVALID) &&
          (status == SYSTEMLOCATOR_STATUS_OK))
    {
        switch(SYSTEMLOCATOR_PROPID_GET_TYPE(propId))
        {

            case SYSTEMLOCATOR_PROP_TYPE_INTEGER:

                /* read the value */
                if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_readInteger((uint8_t *)locatorPtr, propId, &value))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_readInteger"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }
                else
                {
                    bufferSize+= (getNumberHexDigit(value) + 1U);/* +1 for the ':' */
                }
                break;



            case SYSTEMLOCATOR_PROP_TYPE_STRING:

                /* Processing variable data so get the offset of the string from the start of the locator */
                if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_getPropertyPointer(locatorPtr, propId, &varDataStartPtr))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error reading variable data locator pointer!"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }
                else
                {
                    /* The end of var data offset is effectively the length and sits one byte before the var data starts */
                    varDataLength = strlen((char *)varDataStartPtr);

                    if(encoded == ENCODED)
                    {
                        /* Get the size of the string when URI encoded */
                        status =  SYSTEMLOCATOR_GetURIEncodedStringSize(varDataStartPtr,
                                                                        varDataLength,
                                                                        &value);
                    }
                    else
                    {
                        /* Get the size of string without percent encoding */
                        value = varDataLength;
                    }


                    if( status != SYSTEMLOCATOR_STATUS_OK )
                    {
                            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error reading locator string size!"));
                    }
                    else
                    {
                        /* Add to buffer size */
                        /* if NOT URI protocol add length of encoded string + 1 for leading ':'  */
                        if(systemlocator_map_table[intType].protocol == SYSTEMLOCATOR_PROTOCOL_URI)
                        {
                            bufferSize+= value;
                        }
                        else
                        {
                            bufferSize+= value + 1U;
                        }
                    }
                }
                break;

            default:                /* Unknown property type so treat as error */
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid property type"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
                break;
        }

        /* If error then break */
        if (status == SYSTEMLOCATOR_STATUS_OK )
        {
            /* go to the next property */
            propIdx++;
        }
    }

    if (status == SYSTEMLOCATOR_STATUS_OK)
    {
        /* write back length if OK*/
        *bufferSizePtr = bufferSize;
    }

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("bufferSize = %lu", bufferSize));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}



/** returns the number of Hexadecimal digits in a faster way then to convert into a string and
   call strlen

 @param[in] number - number to work out the number of digits
 @return the number of Hexadecimal digits
*/
static uint32_t getNumberHexDigit(uint32_t number)
{
    uint32_t numDigits = 0U;

    if (number > _4_DIGIT)
    {
        if (number > _6_DIGIT)
        {
            if (number > _7_DIGIT)
            {
                numDigits = 8U;
            }
            else
            {
                numDigits = 7U;
            }
        }
        else
        {
            if (number > _5_DIGIT)
            {
                numDigits = 6U;
            }
            else
            {
                numDigits = 5U;
            }
        }
    }
    else
    {
        if (number > _2_DIGIT)
        {
            if (number > _3_DIGIT)
            {
                numDigits = 4U;
            }
            else
            {
                numDigits = 3U;
            }
        }
        else
        {
            if (number > _1_DIGIT)
            {
                numDigits = 2U;
            }
            else
            {
                numDigits = 1U;
            }
        }
    }

    return numDigits;

}




/** encode the specified string in percent encoded format and copy to the specified buffer

 @param[in] * locatorPropertiesPtr - pointer to a struct holding various properties about the locator
 @param[in] bufferPtr - pointer to the outputbuffer where the URI data is to be written

 @return current buffer position if execution is successful else returns NULL if error
*/
static uint8_t * percentEncodeString(const SYSTEMLOCATOR_uriDescriptor * const locatorPropertiesPtr, SYSTEMLOCATOR_Propid propId, uint8_t * bufferPtr)
{
    uint8_t *       currentBufferPtr = bufferPtr;
    uint8_t *       varDataStartPtr = NULL;
    size_t          stringLength = 0U;
    DIAG_DECLARE_FUNCTION("percentEncodeString");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locatorPtr = 0x%p, bufferPtr = 0x%p, bufferSpaceLeft = %lu",
                                                (void*)locatorPropertiesPtr->locatorPtr,
                                                (void*)bufferPtr,
                                                locatorPropertiesPtr->bufferSpaceLeft));

    /* Processing variable data so get the offset of the string from the start of the locator */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_getPropertyPointer(locatorPropertiesPtr->locatorPtr, propId, &varDataStartPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error reading locator variable data offset!"));
        currentBufferPtr = NULL;
    }
    else
    {
        uint32_t bufferLength = locatorPropertiesPtr->bufferSpaceLeft;
        uint32_t propSize;

        /* Initialise the string variables */
        (void) SYSTEMLOCATOR_getPropertySize(locatorPropertiesPtr->intType, propId, &propSize);

        stringLength = strlen((char*)varDataStartPtr);
        if (stringLength > propSize)
        {
            stringLength = propSize;
        }

        /* Encode the string - if get NULL encode has failed*/
        currentBufferPtr = SYSTEMLOCATOR_EncodeStringAsURI(varDataStartPtr, (uint32_t) stringLength, currentBufferPtr, &bufferLength);
        if (currentBufferPtr == NULL)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error encode string as URI failed!"));
        }
    }

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("currentBufferPtr = 0x%p", (void*)currentBufferPtr));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, 0);

    /* return new pointer position back */
    return currentBufferPtr;
}



/** Copy the specified string in unencoded to the specified buffer

 @param[in] * locatorPropertiesPtr - pointer to a struct holding various properties about the locator
 @param[in] bufferPtr - pointer to the outputbuffer where the URI data is to be written
 @param[out] size - The length of the copied string

 @return current buffer position if execution is successful else returns NULL if error
*/
static uint8_t* copyUnencodedString(const SYSTEMLOCATOR_uriDescriptor * const locatorPropertiesPtr, SYSTEMLOCATOR_Propid propId, uint8_t * bufferPtr, uint32_t * size)
{
    uint8_t *       varDataStartPtr = NULL;
    uint32_t        stringLength = 0U;

    DIAG_DECLARE_FUNCTION("copyUnencodedString");

    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("locatorPtr = 0x%p, bufferPtr = 0x%p, bufferSpaceLeft = %lu",
                                                (void*)locatorPropertiesPtr->locatorPtr,
                                                (void*)bufferPtr,
                                                locatorPropertiesPtr->bufferSpaceLeft));


    /* Processing variable data so get the offset of the string from the start of the locator */
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_getPropertyPointer(locatorPropertiesPtr->locatorPtr, propId, &varDataStartPtr))
    {
        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error reading locator variable data offset!"));
    }
    else
    {
        /* Initialise the string variables */
        stringLength= strlen((char *)varDataStartPtr);

        /* Check we have space + need space for null terminator */
        if( stringLength >= locatorPropertiesPtr->bufferSpaceLeft)
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("insufficient buffer space to decode locator!"));
            bufferPtr = NULL;
            stringLength = 0U;
        }
        else
        {

            /* Copy the string less the null terminator into the locator memory */
            memcpy( bufferPtr, varDataStartPtr, (size_t)stringLength);
        }
    }
    *size = stringLength;

    DIAG_LOG_RETURN(SYSTEMLOCATOR_diagSegId, ("pointer = 0x%p", (void*)(bufferPtr==NULL) ? (uint8_t *)0xFFFFFFFFU : (bufferPtr + stringLength)));
    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, 0);

    /* return new buffer pointer */
    return (bufferPtr == NULL) ? NULL :(bufferPtr + stringLength);
}




/** write the integer and string fields in the locator into the buffer where the URI is being assembled

 @param[in] * locatorPropertiesPtr - pointer to a struct holding various properties about the locator
 @param[in] pOutputPtr - pointer to the outputbuffer where the URI data is to be written
 @return SYSTEMLOCATOR_STATUS_OK else returns an error condition
*/

static SYSTEM_STATUS writeLocatorUriDataToBuffer( SYSTEMLOCATOR_uriDescriptor * const locatorPropertiesPtr, uint8_t * pOutputPtr)

{
    uint32_t                    value = 0U;
    uint32_t                    size = 0U;
    SYSTEM_STATUS               status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                    propIdx = 0U;
    SYSTEMLOCATOR_Propid        propId;

    DIAG_DECLARE_FUNCTION("writeLocatorUriDataToBuffer");


    DIAG_LOG_FN_ENTRY(SYSTEMLOCATOR_diagSegId);
    DIAG_LOG_PARAMS(SYSTEMLOCATOR_diagSegId, ("intTyp = %d, insertColonSeperator = %s, encode = %s bufferSpaceLeft = %lu",
                                              locatorPropertiesPtr->intType,
                                              (locatorPropertiesPtr->insertColonSeperator == true) ? "true" : "false",

                                              (locatorPropertiesPtr->encode == ENCODED) ? "ENCODED" :
                                              (locatorPropertiesPtr->encode == NOT_ENCODED) ? "NOT_ENCODED" :
                                              "UNKNOWN",
                                              locatorPropertiesPtr->bufferSpaceLeft));

    while (((propId = systemlocator_map_table[locatorPropertiesPtr->intType].contents[propIdx].propertyId) != SYSTEMLOCATOR_PROP_ID_INVALID) &&
           (status == SYSTEMLOCATOR_STATUS_OK))
    {
        uint32_t var_size = 0U;

        switch(SYSTEMLOCATOR_PROPID_GET_TYPE(propId))
        {
            case SYSTEMLOCATOR_PROP_TYPE_INTEGER:
                /* read the value */
                if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_readInteger((uint8_t *)locatorPropertiesPtr->locatorPtr, propId, &value))
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("error in SYSTEMLOCATOR_readInteger"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }
                else
                {
                    /* Keep track of buffer space left and make sure it will fit */
                    size = getNumberHexDigit(value);
                    if (size >= locatorPropertiesPtr->bufferSpaceLeft)
                    {
                        DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("no space left in URI output buffer"));
                        status = SYSTEMLOCATOR_STATUS_FAILED;
                    }
                    else
                    {
                        /* Decrement available space by size of string inserted + ':'*/
                        locatorPropertiesPtr->bufferSpaceLeft -= (size + 1U);

                        /* Wite integer as a hex value */
                        pOutputPtr += sprintf((char *)pOutputPtr, ":%X",value);
                    }

                }
                break;

            case SYSTEMLOCATOR_PROP_TYPE_STRING:
                /* FOLLOWING ONLY WORKS FOR ONE STRING PER LOCATOR - REVISE IF MORE */

                /* Put ':' infront of String if required*/
                if( locatorPropertiesPtr->insertColonSeperator== true)
                {
                    pOutputPtr += sprintf((char *)pOutputPtr, ":");
                }

                if(locatorPropertiesPtr->encode == ENCODED)
                {
                    /* Write percent encoded version of string to specified buffer */
                    pOutputPtr = percentEncodeString(locatorPropertiesPtr, propId, pOutputPtr);
                }
                else
                {
                    /* Write string unencoded to buffer */
                    pOutputPtr = copyUnencodedString(locatorPropertiesPtr, propId, pOutputPtr, &var_size);

                }

                /* Check for an error processing string */
                if(pOutputPtr == NULL)
                {
                    DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("string property encode failed"));
                    status = SYSTEMLOCATOR_STATUS_FAILED;
                }
                else
                {
                    /* If got here must be enough space so just subtract var data size to give space left */
                    locatorPropertiesPtr->bufferSpaceLeft -= var_size;
                }
                break;

            default:
                DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("invalid property type"));
                status = SYSTEMLOCATOR_STATUS_FAILED;
                break;
        }

        propIdx++;
    }

    /* Put null terminator at end if successful */
    if((status == SYSTEMLOCATOR_STATUS_OK) && (pOutputPtr != NULL))
    {
        if (locatorPropertiesPtr->bufferSpaceLeft >= 1U)  /* Make sure buffer has space for terminator */
        {
            *pOutputPtr =  0U;
        }
        else
        {
            DIAG_LOG_ERROR(SYSTEMLOCATOR_diagSegId, ("insufficient space for string terminator"));
            status = SYSTEMLOCATOR_STATUS_FAILED;
        }
    }

    DIAG_LOG_FN_EXIT(SYSTEMLOCATOR_diagSegId, status);

    return status;

}

#ifdef __cplusplus
}
#endif

