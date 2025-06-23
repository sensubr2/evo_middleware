/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  App info unit test case
*  File Name           :  appinfo_stubs.c
*  Author              :  Anusha Raykar
*  Originated          :
*
*  Description         :  stubs to functions accessed by appinfo.c.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "apitype.h"


#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"


#include "vws_common.h"
#include "vws_json.h"
#include "vws_context.h"

#include "vws_mem.h"

#include "systemutil_dlist.h"
#include "systemutil_thread.h"
#include "systemutil_ctx_private.h"
#include "systemutil_err_private.h"
#include "systemutil_cmn_private.h"
#include "cmcf_utility.h"

#include "system_common.h"
#include "systemutil_common.h"
#include "cmcf_utility.h"
#include "systemutil_ctx.h"


#include "appinfo.h"

#define EPGE_ENTRY_DBG
#define EPGE_EXIT_DBG
#define EPGE_DBG

void* APIMalloc(unsigned int size);
void APIFree(void *ptr);


#define storage_ull_low(a)       ((uint32_t)(a))

uint32_t xuint64_t_low(const xuint64_t * origin)
{
    return (storage_ull_low(*origin));
}


static ULONG PutByte(UBYTE data, UBYTE* buffer);
static ULONG PutShort(USHORT data, UBYTE* buffer);
static ULONG PutLong(ULONG data, UBYTE* buffer);
static ULONG PutString(UBYTE* str, UBYTE* buffer);
static UBYTE GetByte(UBYTE* data,UBYTE* buffer);
static SHORT GetShort(USHORT* data, UBYTE* buffer);
static ULONG GetLong(ULONG* data, UBYTE* buffer);
static ULONG GetString(UBYTE** inStr,UBYTE* buffer);

extern uint8_t is_first;
STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(_in_ UBYTE *encoded_string,
                        _out_ UBYTE **utf8_string, _out_ ULONG *utf8_str_length);

STATUS LocalDatasource_GetAppInfos(ApplicationInfo ***aInfolist, ULONG *napps);


struct SYSTEMUTIL_CTX_ContextTag ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX];

SYSTEM_STATUS CMCF_UTILITY_CheckForNULLPointers(uint8_t parameter_count, ...)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    void         *ptr = NULL;
    uint8_t       parameter_index;

    va_list arguments;
    va_start (arguments, parameter_count);

    for(parameter_index = 0U; parameter_index < parameter_count; parameter_index++)
    {
        ptr = va_arg(arguments, void *);
        if(ptr == NULL)
        {
            status = SYSTEMUTIL_STATUS_NULL_POINTER;
            break;
        }
    }

    va_end(arguments);

    return status;
}


SYSTEM_STATUS SYSTEMUTIL_THR_MutexInit (
                        SYSTEMUTIL_THR_Mutex_t * pmutex,
                        SYSTEMUTIL_THR_MutexAttr_t * attr,
                        SYSTEMUTIL_CTX_Context ctx )
{
        return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_THR_MutexLock (
                        SYSTEMUTIL_THR_Mutex_t * pmutex )
{
        return SYSTEMUTIL_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_THR_MutexUnlock (
                        SYSTEMUTIL_THR_Mutex_t * pmutex )
{

        return SYSTEMUTIL_STATUS_OK;
}



ULONG AppInfo_Buffer_PutByte(UBYTE data, UBYTE* buffer)
{
	return PutByte(data, buffer);
}
ULONG AppInfo_Buffer_PutLong(ULONG data, UBYTE* buffer)
{
	return PutLong(data, buffer);
}
ULONG AppInfo_Buffer_PutString(UBYTE* str, UBYTE* buffer)
{
	return PutString(str, buffer);
}
UBYTE AppInfo_Buffer_GetByte(UBYTE* data,UBYTE* buffer)
{
	return GetByte(data, buffer);
}
ULONG AppInfo_Buffer_GetLong(ULONG* data, UBYTE* buffer)
{
	return GetLong(data, buffer);
}
ULONG AppInfo_Buffer_GetString(UBYTE** inStr,UBYTE* buffer)
{
	return GetString(inStr, buffer);
}

/* Serialize a byte */
static ULONG PutByte(UBYTE data, UBYTE* buffer)
{
	buffer[0] = data;
	return 1;
}

/* Serialize a short */
static ULONG PutShort(USHORT data, UBYTE* buffer)
{
	buffer[0] = ((data >> 8) & 0xFF);
	buffer[1] = (data & 0xFF);
	return 2;
}

/* Serialize a long */
static ULONG PutLong(ULONG data, UBYTE* buffer)
{
	buffer[0] = (data >> 24) & 0xFF;
	buffer[1] = (data >> 16) & 0xFF;
	buffer[2] = (data >> 8) & 0xFF;
	buffer[3] = data & 0xFF;
	return 4;
}

static ULONG PutString(UBYTE* str, UBYTE* buffer)
{
        USHORT len;
        if(str)
        {
                len = strlen((const char *)str) + 1;
                PutShort(len,buffer);
                buffer += 2;
                do
                {
                        PutByte(*str,buffer);
                        buffer += 1;
                }while(*str++);
        }
        else
        {
                len = 0;
                PutShort(len,buffer);
        }
        return len + 2;
}

static UBYTE GetByte(UBYTE* data,UBYTE* buffer)
{
        *data = buffer[0];
        return 1;
}

static SHORT GetShort(USHORT* data, UBYTE* buffer)
{
        *data  = ((USHORT)(buffer[0]) & 0xFF) << 8;
        *data |= ((USHORT)(buffer[1]) & 0xFF);
        return 2;
}

static ULONG GetLong(ULONG* data, UBYTE* buffer)
{
        *data  = ((ULONG)(buffer[0]) & 0xFF) << 24;
        *data |= ((ULONG)(buffer[1]) & 0xFF) << 16;
        *data |= ((ULONG)(buffer[2]) & 0xFF) << 8;
        *data |= ((ULONG)(buffer[3]) & 0xFF);
        return 4;
}

static ULONG GetString(UBYTE** inStr,UBYTE* buffer)
{
        USHORT len,i=0;
        UBYTE* str;
        ULONG bufferIndex = 0;

        bufferIndex += GetShort(&len,buffer+bufferIndex);
        if(len == 0)
        {
                str = NULL;
        }
        else
        {
                str = APIMalloc(len);
                if(str != NULL)
                {
                        do
                        {
                                bufferIndex += GetByte(&(str[i]),buffer+bufferIndex);
                        }while(str[i++]);
                }
        }

        *inStr = str;

        if(str)
        {
                return (strlen((const char *)str) +1 + 2);
        }
        else
        {
                return (2);
        }
}
void CloneString(char** dst,char* src)
{
        EPGE_ENTRY_DBG(("CloneString"));

        if(!src)
        {
                *dst = NULL;
                EPGE_DBG(("Source string is empty"));
                return;
        }
        *dst = APIMalloc(strlen(src) + 1);
        if(!(*dst))
        {
                EPGE_DBG(("Failed to allocate memory for destination string"));
                return;
        }
        strcpy(*dst,src);
        EPGE_EXIT_DBG(("CloneString"));

}


void* APIMalloc(unsigned int size)
{
	void *ptr = NULL;
	ptr = malloc(size);
	printf("\nstub:: allocated %p\n",ptr);
	return ptr;
}

void APIFree(void *ptr)
{
	printf("\nstub:: freeing %p\n",ptr);
	if(ptr)
		free(ptr);
}





