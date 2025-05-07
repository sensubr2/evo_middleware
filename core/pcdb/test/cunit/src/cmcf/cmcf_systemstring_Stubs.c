/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
#include <pthread.h>
#include <errno.h>

#include "systemstring.h"
/*
#include <systemconfig.h>
#include <systemutil_common.h>
#include <memman_api.h>
#include <memman.h>
#include <systemlang.h>
#include "systemstring_systemlang.h"
#include "systemutil_thread.h"
*/
/*--------------------------------------------------------------------------------------------------------*
                            TypeDefs,structs and enums
 *--------------------------------------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------------------------------------
                                        Defines
 *---------------------------------------------------------------------------------------------------------*/
#define SYSTEMSTRING_MIN(a,b) (((a)<(b))?(a):(b))

#define SYSTEMSTRING_NAME             "SYSTEMSTRING"
#define SYSTEMSTRING_NAME_LEN         strlen(SYSTEMSTRING_NAME)
#define SYSTEMSTRING_CONFIG_FILE_NAME "systemstring.cfg"
#define MEMORY_POOL_SECTION_NAME      "MEMORY_CONFIGURATION"
#define DEFAULT_ENCODING_SECTION_NAME "ENCODING_CONFIGURATION"
#define DEFAULT_ENCODING_NAME         "ISO_8859_1"
#define DEFAULT_ENCODING_NAME_LEN     strlen(DEFAULT_ENCODING_NAME)
#define MAX_DEFAULT_ENCODING_NAME 	  10
#define IS_SYS_STRING_INITIALIZED if(eUNINITIALIZED == eSysStringstat)	{\
										return SYSTEMSTRING_STATUS_FAILED;}

typedef struct _SYSTEMSTRING_Header_
{
    uint16_t 				byteLength; 	/*!<@brief byteLength*/
    uint8_t* 				pU8bytes;	 	/*!<@brief bytes*/
    SYSTEMSTRING_Encoding 	encoding;	 	/*!<@brief encoding*/
	SYSTEMLANG_ISO639 		language;
	bool 					clonable;	 	/*!<@brief clonable*/
}SYSTEMSTRING_Header;

typedef enum _StrStat	{
	eUNINITIALIZED,
	eINITIALIZED
}StrStat;
	
StrStat eSysStringstat = eUNINITIALIZED;


/*-----------------------------------------------------------------------------------------------------*
                                    SYSTEMSTRING APIs
 *-----------------------------------------------------------------------------------------------------*/

SYSTEM_STATUS SYSTEMSTRING_Init(void)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
	eSysStringstat = eINITIALIZED;
	return status;
}

SYSTEM_STATUS SYSTEMSTRING_Term(void)
{
	eSysStringstat = eUNINITIALIZED;
	return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t *encodedString,
        uint8_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Header  *handleTemp;

	IS_SYS_STRING_INITIALIZED;
    if( byteLength > 0U )   {
		handleTemp = (SYSTEMSTRING_Header*)malloc(sizeof(SYSTEMSTRING_Header));
		if(NULL != handleTemp)	{
			handleTemp->pU8bytes = (uint8_t*)malloc(byteLength);
			if(NULL != handleTemp->pU8bytes )	{
				memcpy(handleTemp->pU8bytes,encodedString, byteLength);        
		        handleTemp->encoding = encoding;
        		handleTemp->byteLength = byteLength;
        		handleTemp->clonable = clonable;
		        handleTemp->language = language;
				status = SYSTEMSTRING_STATUS_OK;
				*handle = (SYSTEMSTRING_Handle)handleTemp;
			}	
		}	
	}
    return status;
}
SYSTEM_STATUS SYSTEMSTRING_CreateLong(const uint8_t *encodedString,
        uint16_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Header  *handleTemp;

	IS_SYS_STRING_INITIALIZED;
    if( byteLength > 0U )   {
		handleTemp = (SYSTEMSTRING_Header*)malloc(sizeof(SYSTEMSTRING_Header));
		if(NULL != handleTemp)	{
			handleTemp->pU8bytes = (uint8_t*)malloc(byteLength);
			if(NULL != handleTemp->pU8bytes )	{
				memcpy(handleTemp->pU8bytes,encodedString, byteLength);        
		        handleTemp->encoding = encoding;
        		handleTemp->byteLength = byteLength;
        		handleTemp->clonable = clonable;
		        handleTemp->language = language;
				status = SYSTEMSTRING_STATUS_OK;
				*handle = (SYSTEMSTRING_Handle)handleTemp;
			}	
		}	
	}
    return status;
}

SYSTEM_STATUS SYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle, 
                                 SYSTEMSTRING_Handle *clonedString)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Header  *handleSrc = (SYSTEMSTRING_Header*)handle;
    SYSTEMSTRING_Header  *dest = NULL;

	IS_SYS_STRING_INITIALIZED;
    if( handleSrc->byteLength > 0U )   
    {
		dest = (SYSTEMSTRING_Header*)malloc(sizeof(SYSTEMSTRING_Header));
		if(NULL != dest)	{
			dest->pU8bytes = (uint8_t*)malloc(handleSrc->byteLength);
			if(NULL != dest->pU8bytes )	{
				memcpy(dest->pU8bytes,handleSrc->pU8bytes, handleSrc->byteLength);        
		        dest->encoding = handleSrc->encoding;
        		dest->byteLength = handleSrc->byteLength;
        		dest->clonable = handleSrc->clonable;
		        dest->language = handleSrc->language;
				status = SYSTEMSTRING_STATUS_OK;
			}	
		}	
	}
    *clonedString = (SYSTEMSTRING_Handle)dest;
    return status;
    
}

SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Header  *handleTemp = (SYSTEMSTRING_Header*)handle;

	IS_SYS_STRING_INITIALIZED;
    if( NULL != handle)   {
		if(handleTemp->byteLength > 0U )   {
			free(handleTemp->pU8bytes); 
			handleTemp->pU8bytes = NULL;
			handleTemp->byteLength = 0;
			free(handleTemp);
			status = SYSTEMSTRING_STATUS_OK;
		}
	}
    return status;
}


SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Encoding encoding, uint32_t *byteLength)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;

	IS_SYS_STRING_INITIALIZED;
	if( NULL != handle)   {
		*byteLength = ((SYSTEMSTRING_Header*)handle)->byteLength;
		status = SYSTEMSTRING_STATUS_OK;
	}
    return status;

}

SYSTEM_STATUS SYSTEMSTRING_GetEncoding(SYSTEMSTRING_Handle handle, 
										SYSTEMSTRING_Encoding *encoding)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;

	IS_SYS_STRING_INITIALIZED;
	if( NULL != handle)   {
		*encoding = ((SYSTEMSTRING_Header*)handle)->encoding;
		status = SYSTEMSTRING_STATUS_OK;
	}
    return status;

}

SYSTEM_STATUS SYSTEMSTRING_GetLanguage(SYSTEMSTRING_Handle handle, 
		SYSTEMLANG_ISO639 *language)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;

	IS_SYS_STRING_INITIALIZED;
	if( NULL != handle)   {
		*language = ((SYSTEMSTRING_Header*)handle)->language;
		status = SYSTEMSTRING_STATUS_OK;
	}
    return status;

}

SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle handle, bool *clonable)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;

	IS_SYS_STRING_INITIALIZED;
	if( NULL != handle)   {
		*clonable = ((SYSTEMSTRING_Header*)handle)->clonable;
		status = SYSTEMSTRING_STATUS_OK;
	}
    return status;

}

SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Encoding encoding, uint32_t maxLength,
        uint32_t *actualLength, uint8_t *buffer)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
	SYSTEMSTRING_Header  *handleTemp = (SYSTEMSTRING_Header*)handle;

	IS_SYS_STRING_INITIALIZED;
	if(NULL != handle)   {
		if(NULL == handleTemp->pU8bytes){
			*buffer = '\0';
		}
		else	{
			if(maxLength > handleTemp->byteLength)	{
				memcpy(buffer, handleTemp->pU8bytes,handleTemp->byteLength);
				*actualLength = handleTemp->byteLength;
			}
			else	{
				memcpy(buffer, handleTemp->pU8bytes,maxLength);
				*actualLength = maxLength;
			}
		}
		status = SYSTEMSTRING_STATUS_OK;
	}
    return status;
}

