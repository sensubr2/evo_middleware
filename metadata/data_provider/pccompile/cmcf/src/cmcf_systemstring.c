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
#include <errno.h>

#include "systemstring.h"
#include "systemstring_private.h"
#include <systemconfig.h>
#include <systemutil_common.h>
#include <memman_api.h>
#include <memman.h>
#include <diag_log.h>
#include <systemlang.h>
#include "systemstring_systemlang.h"
#include "systemutil_thread.h"
#include "systemstring_base64.h"

/*--------------------------------------------------------------------------------------------------------*
                            TypeDefs,structs and enums
 *--------------------------------------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------------------------------------
                                        Defines
 *---------------------------------------------------------------------------------------------------------*/
#ifdef SYSTEMSTRING_ALLOC_DEBUG
#undef SYSTEMSTRING_CreateLong
#undef SYSTEMSTRING_Create
#undef SYSTEMSTRING_Clone
#undef SYSTEMSTRING_DeSerialize
#undef SYSTEMSTRING_Destroy
#endif

/**
 * TODO: This is a temporary solution to make systemstring pool size project configurable.
 * In the permanent fix, pool size will be read from configuration file.
 */
#if defined(SYSTEMSTRING_MAX_POOL_SIZE)
#define SYSTEMUTIL_THR_CreateMemoryPool(_a, _b, _c, _d)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, "SYSTEMSTRING_POOL", NULL, SYSTEMSTRING_MAX_POOL_SIZE)
#else
/* Added for porting from fusion to evolution */
#define SYSTEMUTIL_THR_CreateMemoryPool(_a, _b, _c, _d)\
            MEMMAN_API_MemoryPoolCreateFixedSizeP(_a, "SYSTEMSTRING_POOL", NULL, 4096)
#endif

/* used to be sizeof(struct SYSTEMSTRING_Header), but some compilers do some padding */
#define SYSTEMSTRING_SERIALIZE_INTERNAL_HEADER_SIZE 5U
#define SYSTEMSTRING_CTRLDATA_SIZE (sizeof(SYSTEMSTRING_CtrlCodePair))

#define SYSTEMSTRING_Free(PTR)   MEMMAN_API_FreeStaticP(SYSTEMSTRING_PoolHandle, PTR)

#define SYSTEMSTRING_OBJECT_OFFSET offsetof(struct SYSTEMSTRING_HandleTag, object)
#define SYSTEMSTRING_MIN(a,b) (((a)<(b))?(a):(b))

#define SYSTEMSTRING_NAME             "SYSTEMSTRING"
#define SYSTEMSTRING_NAME_LEN         strlen(SYSTEMSTRING_NAME)
#define SYSTEMSTRING_CONFIG_FILE_NAME "systemstring.cfg"
#define MEMORY_POOL_SECTION_NAME      "MEMORY_CONFIGURATION"
#define DEFAULT_ENCODING_SECTION_NAME "ENCODING_CONFIGURATION"
#define MAX_DEFAULT_ENCODING_NAME_LEN 20U
/*---------------------------------------------------------------------------------------------------------*
                                    static variables
 *---------------------------------------------------------------------------------------------------------*/

static SYSTEMUTIL_THR_Mutex_t systemstring_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static uint32_t systemstring_init_counter = 0U;
MEMMAN_API_MemoryPoolHandle *SYSTEMSTRING_PoolHandle = NULL;
static uint32_t SYSTEMSTRING_USE_DVB_DEFAULT = 1U;

struct SYSTEMSTRING_MapConfigEncoding map_array[17]=
{

{SYSTEMSTRING_ENCODING_ISO_6937_DVB, "ISO_6937_DVB"},
{SYSTEMSTRING_ENCODING_ISO_8859_1, "ISO_8859_1"},
{SYSTEMSTRING_ENCODING_ISO_8859_2, "ISO_8859_2"},
{SYSTEMSTRING_ENCODING_ISO_8859_3, "ISO_8859_3"},
{SYSTEMSTRING_ENCODING_ISO_8859_4, "ISO_8859_4"},
{SYSTEMSTRING_ENCODING_ISO_8859_5, "ISO_8859_5"},
{SYSTEMSTRING_ENCODING_ISO_8859_6, "ISO_8859_6"},
{SYSTEMSTRING_ENCODING_ISO_8859_7, "ISO_8859_7"},
{SYSTEMSTRING_ENCODING_ISO_8859_8, "ISO_8859_8"},
{SYSTEMSTRING_ENCODING_ISO_8859_9, "ISO_8859_9"},
{SYSTEMSTRING_ENCODING_ISO_8859_10, "ISO_8859_10"},
{SYSTEMSTRING_ENCODING_ISO_8859_11, "ISO_8859_11"},
{SYSTEMSTRING_ENCODING_ISO_8859_12, "ISO_8859_12"},
{SYSTEMSTRING_ENCODING_ISO_8859_13, "ISO_8859_13"},
{SYSTEMSTRING_ENCODING_ISO_8859_14, "ISO_8859_14"},
{SYSTEMSTRING_ENCODING_ISO_8859_15, "ISO_8859_15"}

};

SYSTEMSTRING_Encoding f_MappedEncoding;

/*-------------------------------------------------------------------------------------------------------*
                                    global variables
 *-------------------------------------------------------------------------------------------------------*/
bool support_shekel_mapping=false;

/*-------------------------------------------------------------------------------------------------------*
                                    Local Function Declartions
 *-------------------------------------------------------------------------------------------------------*/

static SYSTEM_STATUS SYSTEMSTRING_PoolInit(void);
static SYSTEM_STATUS SYSTEMSTRING_PoolDestroy(void);
static bool SYSTEMSTRING_Is_Initialized(void);




/*-----------------------------------------------------------------------------------------------------*
                                    DIAG Defines
 *-----------------------------------------------------------------------------------------------------*/

#ifndef DIAG_RELEASE
#define SYSTEMSTRING_SEGMENT_NAME "SYSTEMSTRING"
static DIAG_LOG_uiSegmentId_t SYSTEMSTRING_segId;
#define SYSTEMSTRING_DBG_PRINT(x)   do{ DIAG_LOG_INFO(SYSTEMSTRING_segId,x);}while(0)
#define SYSTEMSTRING_DBG_WARN(x)    do{ DIAG_LOG_WARN(SYSTEMSTRING_segId,x);}while(0)
#define SYSTEMSTRING_DBG_FATAL(x)   do{ DIAG_LOG_FATAL(SYSTEMSTRING_segId,x);}while(0)
#define SYSTEMSTRING_DBG_ERROR(x)   do{ DIAG_LOG_ERROR(SYSTEMSTRING_segId,x);}while(0)
#define SYSTEMSTRING_DBG_INFO(x)    do{ DIAG_LOG_INFO(SYSTEMSTRING_segId,x);}while(0)

#define SYSTEMSTRING_DBG_ENTER(x)   DIAG_DECLARE_FUNCTION(x) ; DIAG_LOG_FN_ENTRY(SYSTEMSTRING_segId)
#define SYSTEMSTRING_DBG_EXIT(x)    do{ DIAG_LOG_FN_EXIT(SYSTEMSTRING_segId,x);} while(0)


#else /* DIAG_RELEASE */


#define SYSTEMSTRING_DBG_PRINT(x)
#define SYSTEMSTRING_DBG_WARN(x)
#define SYSTEMSTRING_DBG_FATAL(x)
#define SYSTEMSTRING_DBG_ERROR(x)
#define SYSTEMSTRING_DBG_INFO(x)

#define SYSTEMSTRING_DBG_ENTER(x)
#define SYSTEMSTRING_DBG_EXIT(x)
#endif /* DIAG_RELEASE */

/*-----------------------------------------------------------------------------------------------------*
                                    SYSTEMSTRING APIs
 *-----------------------------------------------------------------------------------------------------*/

SYSTEM_STATUS SYSTEMSTRING_Init(void)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER(("SYSTEMSTRING_Init"));

    if(systemstring_init_mutex.os_event == 0)
    {
        status = SYSTEMUTIL_THR_MutexInit(&systemstring_init_mutex, NULL, NULL);

#ifndef DIAG_RELEASE
        /* DIAG Initialization */
        if( DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(SYSTEMSTRING_SEGMENT_NAME,         \
                (uint32_t)strlen(SYSTEMSTRING_SEGMENT_NAME), ( DIAG_CMN_tRPCTable_t *) NULL,&SYSTEMSTRING_segId ))
        {
            SYSTEMSTRING_DBG_PRINT(("DIAG_LOG_RegistereTraceSegment():Failed"));
        }
#endif /* DIAG_RELEASE */
    }

    /* MEMMAN Initialization */
    if( MEMMAN_API_STATUS_OK != MEMMAN_API_Init() )
    {
        SYSTEMSTRING_DBG_PRINT(("MEMMAN_API_Init():Failed"));
    }

    SYSTEMUTIL_THR_MutexLock(&systemstring_init_mutex);

    if ((uint32_t)systemstring_init_counter == 0U)
    {
        status = SYSTEMSTRING_PoolInit();
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        systemstring_init_counter++;
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&systemstring_init_mutex);
    SYSTEMSTRING_DBG_EXIT(status);
    return status;
}

SYSTEM_STATUS SYSTEMSTRING_Term(void)
{
    SYSTEMSTRING_DBG_ENTER(("SYSTEMSTRING_Term"));

    (void)SYSTEMUTIL_THR_MutexLock(&systemstring_init_mutex);

    if ( ( uint32_t) systemstring_init_counter > 0U)
    {
        systemstring_init_counter--;
        if ( ( uint32_t )systemstring_init_counter == 0U)
        {
            /* SYSTEMSTRING termination */

            if( SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_PoolDestroy())
            {
                SYSTEMSTRING_DBG_ERROR(("SYSTEMSTRING_PoolDestroy Failed"));
            }
#ifndef DIAG_RELEASE
            if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_UnregisterTraceSegment(SYSTEMSTRING_segId))
            {
                SYSTEMSTRING_DBG_ERROR(("DIAG_LOG_UnregisterTraceSegment Failed"));
            }
#endif

            /* MEMMAN_API_Term(); */
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&systemstring_init_mutex);

    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t *encodedString,
        uint8_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle)
{
    uint32_t size = 0U;
	uint8_t bom_count = 0U;
    uint16_t nbCodePts = 0U;
    uint8_t *pstr = NULL ;
    uint16_t inval_count = 0U, tCodePair = 0U;
    uint16_t ui16byteLen =(uint16_t) byteLength;
    bool Isinit = true;

    SYSTEMSTRING_Handle_t  *handleTemp;
    SYSTEMSTRING_StringType strtype;
    SYSTEMSTRING_Encoding localencoding;
    SYSTEMSTRING_CtrlCodePair *pCtrlCodePts = NULL;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_Create");

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    if (( encoding <= SYSTEMSTRING_ENCODING_UNDEF ) || ( encoding >= SYSTEMSTRING_ENCODING_LastValue ) || ( encoding == SYSTEMSTRING_ENCODING_UNCHANGED ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    if(encodedString == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    localencoding = encoding;
    if( encoding == SYSTEMSTRING_ENCODING_DVB )
    {
        inval_count = (uint16_t)((encodedString[0] == 0x10U)?3U:1U);
        if( byteLength > 0U )
        {
            if(SYSTEMSTRING_GetEncodingFromString(encodedString,&localencoding) != true)
            {
                return SYSTEMSTRING_STATUS_ENCODING_UNKNOWN;
            }
        }
        else
        {   localencoding = SYSTEMSTRING_ENCODING_ISO_6937_DVB;}
    }
    if( localencoding == SYSTEMSTRING_ENCODING_ISO_6937_DVB)
    {
        inval_count = 0U;
        localencoding = (SYSTEMSTRING_USE_DVB_DEFAULT != 1U)?f_MappedEncoding:
                                SYSTEMSTRING_ENCODING_ISO_6937_DVB;
    }

    if( (localencoding == SYSTEMSTRING_ENCODING_UTF16) ||
		(localencoding == SYSTEMSTRING_ENCODING_UTF16_BE) ||
		(localencoding == SYSTEMSTRING_ENCODING_UTF16_LE) ||
		(localencoding == SYSTEMSTRING_ENCODING_ISO_10646_1))
	{
		if( byteLength > 0U )
		{
			if(SYSTEMSTRING_GetEndiannessFromString(&encodedString[inval_count],&localencoding,&bom_count) != true)
			{
				return SYSTEMSTRING_STATUS_ENCODING_UNKNOWN;
			}
		}
	}

    if(SYSTEMSTRING_CheckEncodingSupport(localencoding) != true){
        return SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED;}


    if( (byteLength > 0U) && (encoding != SYSTEMSTRING_ENCODING_BASE64)
         && (encoding != SYSTEMSTRING_ENCODING_ASCII) )
    {
        strtype = SYSTEMSTRING_getstringtype(localencoding);
        ui16byteLen = byteLength - (inval_count + bom_count);
        /* Get Encoded string with control codes stripped off */
        if(0U != ui16byteLen)
        {
            if(SYSTEMSTRING_GetStringWithOutControlCodes(
                                                            (uint8_t *)(&encodedString[inval_count+bom_count]),
                                                            &pstr,
                                                            (uint16_t *)&ui16byteLen,
                                                            strtype,
                                                            &pCtrlCodePts,
                                                            &nbCodePts) != true)
            {
                if(NULL != pstr)
                {
                    (void)SYSTEMSTRING_Free(pstr);
                }
                if(NULL != pCtrlCodePts)
                {
                    (void)SYSTEMSTRING_Free(pCtrlCodePts);
                }
                return  SYSTEMSTRING_STATUS_NO_MEMORY;
            }
        }
    }

    else if((encoding == SYSTEMSTRING_ENCODING_BASE64)
         || (encoding == SYSTEMSTRING_ENCODING_ASCII))
    {
        pstr = (uint8_t *) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle,(uint32_t)byteLength);
        memcpy(pstr,encodedString,(size_t)byteLength);
    }

    else
    {
        /* MISRA */
    }

    tCodePair = (uint16_t)(SYSTEMSTRING_CTRLDATA_SIZE * nbCodePts) ;
    size = ( uint32_t )ui16byteLen + SYSTEMSTRING_OBJECT_OFFSET + ( uint32_t )tCodePair;
    handleTemp = (SYSTEMSTRING_Handle_t*) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle, size);

    if ((void *) handleTemp != NULL)
    {
        byteLength = (uint8_t)ui16byteLen;
        handleTemp->header.encoding = (uint8_t)localencoding;
        handleTemp->header.byteLength = (uint16_t)byteLength;
        handleTemp->header.clonable = (uint8_t) clonable;
        handleTemp->header.nbIndexbytes = (uint8_t)tCodePair;
        handleTemp->language = language;

        if( ((uint16_t)nbCodePts > 0U ) && (pCtrlCodePts != NULL))
        {
            memcpy(handleTemp->object,pCtrlCodePts,(size_t)tCodePair);
        }
        if( ((uint8_t)byteLength > 0U) && (pstr != NULL))
        {
            /* possible null terminator won't be copied */
            memcpy((handleTemp->object + tCodePair),pstr,(size_t)byteLength);
        }
    }
    else
    {
        status = SYSTEMSTRING_STATUS_NO_MEMORY;
    }
    if(NULL != pstr)
    {
        (void)SYSTEMSTRING_Free(pstr);
    }
    if(NULL != pCtrlCodePts)
    {
        (void)SYSTEMSTRING_Free(pCtrlCodePts);
    }
    *handle = (void*)handleTemp;
    SYSTEMSTRING_DBG_EXIT(status);
    return status;

}

SYSTEM_STATUS SYSTEMSTRING_CreateLong(const uint8_t *encodedString,
        uint16_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle)
{
    uint32_t size = 0U;
    uint8_t bom_count = 0U;
    uint16_t nbCodePts = 0U;
    uint8_t *pstr = (uint8_t *)NULL;
    uint16_t inval_count = 0U,tCodePair = 0U;
    uint16_t ui16byteLen =(uint16_t) byteLength;
    bool Isinit = true;

    SYSTEMSTRING_Handle_t *handleTemp;
    SYSTEMSTRING_StringType strtype;
    SYSTEMSTRING_Encoding localencoding;
    SYSTEMSTRING_CtrlCodePair *pCtrlCodePts = NULL ;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_CreateLong");

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
    return SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    if ( ( encoding <= SYSTEMSTRING_ENCODING_UNDEF )
         || ( encoding >= SYSTEMSTRING_ENCODING_LastValue )
          || ( encoding == SYSTEMSTRING_ENCODING_UNCHANGED ) )
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    if (((uint16_t)byteLength > 0U ) && ( encodedString == NULL ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    localencoding = encoding;
    if( encoding == SYSTEMSTRING_ENCODING_DVB )
    {
        inval_count = (uint16_t)((encodedString[0] == 0x10U)?3U:1U);
        if( byteLength > 0U )
        {
            if(SYSTEMSTRING_GetEncodingFromString(encodedString,&localencoding) != true)
            {
                return SYSTEMSTRING_STATUS_ENCODING_UNKNOWN;
            }
        }
        else
        {   localencoding = SYSTEMSTRING_ENCODING_ISO_6937_DVB;}
    }
    if( localencoding == SYSTEMSTRING_ENCODING_ISO_6937_DVB)
    {
        inval_count = 0U;
        localencoding = (SYSTEMSTRING_USE_DVB_DEFAULT != 1U)?f_MappedEncoding:
                                SYSTEMSTRING_ENCODING_ISO_6937_DVB;
    }

    if((localencoding == SYSTEMSTRING_ENCODING_UTF16) ||
	   (localencoding == SYSTEMSTRING_ENCODING_UTF16_BE) ||
		(localencoding== SYSTEMSTRING_ENCODING_UTF16_LE) ||
		(localencoding == SYSTEMSTRING_ENCODING_ISO_10646_1))
	{
		if( byteLength > 0U )
		{
			if(SYSTEMSTRING_GetEndiannessFromString(&encodedString[inval_count],&localencoding,&bom_count) != true)
			{
				return SYSTEMSTRING_STATUS_ENCODING_UNKNOWN;
			}
		}

	}

    if(SYSTEMSTRING_CheckEncodingSupport(localencoding) != true){
        return SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED;}

    if( (byteLength > 0U) && (encoding != SYSTEMSTRING_ENCODING_BASE64)
         && (encoding != SYSTEMSTRING_ENCODING_ASCII) )
    {
        strtype = SYSTEMSTRING_getstringtype(localencoding);
        ui16byteLen = (byteLength - (inval_count + bom_count));
        /* Get Encoded string with control codes stripped off */
        if(0U != ui16byteLen)
        {
            if(SYSTEMSTRING_GetStringWithOutControlCodes((uint8_t *)(&encodedString[inval_count + bom_count]),
                            &pstr,
                            (uint16_t *)&ui16byteLen,
                            strtype,
                            &pCtrlCodePts,
                            &nbCodePts) != true)
            {
                if(NULL != pstr)
                {
                    (void)SYSTEMSTRING_Free(pstr);
                }
                if(NULL != pCtrlCodePts)
                {
                    (void)SYSTEMSTRING_Free(pCtrlCodePts);
                }
                return  SYSTEMSTRING_STATUS_NO_MEMORY;
            }
        }
    }

    else if((encoding == SYSTEMSTRING_ENCODING_BASE64)
         || (encoding == SYSTEMSTRING_ENCODING_ASCII))
    {
        pstr = (uint8_t *) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle,(uint32_t)byteLength);
        memcpy(pstr,encodedString,(size_t)byteLength);
    }

    else
    {
        /* MISRA */
    }

    tCodePair = (uint16_t)( SYSTEMSTRING_CTRLDATA_SIZE * nbCodePts);
    size = (( uint32_t )ui16byteLen  + ( SYSTEMSTRING_OBJECT_OFFSET ) + ( uint32_t )tCodePair );
    handleTemp = (SYSTEMSTRING_Handle) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle, size);

    if ((void *) handleTemp != NULL)
    {
        byteLength = ui16byteLen;
        handleTemp->header.encoding = (uint8_t)localencoding;
        handleTemp->header.byteLength = (uint16_t)byteLength;
        handleTemp->header.clonable = (uint8_t) clonable;
        handleTemp->header.nbIndexbytes = (uint8_t)tCodePair;
        handleTemp->language = language;

        if( ((uint16_t)nbCodePts > 0U ) && (pCtrlCodePts != NULL))
        {
            memcpy(handleTemp->object, pCtrlCodePts,(size_t)tCodePair);

        }
        if( ((uint16_t)byteLength > 0U) && (pstr != NULL))
        {
            /* possible null terminator won't be copied */
            memcpy(handleTemp->object +( tCodePair),pstr,(size_t)byteLength);
        }
    }
    else
    {
        status = SYSTEMSTRING_STATUS_NO_MEMORY;
    }
    if(NULL != pstr)
    {
        (void)SYSTEMSTRING_Free(pstr);
    }
    if(NULL != pCtrlCodePts)
    {
        (void)SYSTEMSTRING_Free(pCtrlCodePts);
    }
    *handle = (void*)handleTemp;
    SYSTEMSTRING_DBG_EXIT(status);
    return status;

}

SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
    bool Isinit = true;
    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_Destroy");
    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }
    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    if (SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Free(handle)))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
        return SYSTEMSTRING_STATUS_OK;
    }
    else
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_FAILED);
        return SYSTEMSTRING_STATUS_FAILED;
    }
}



SYSTEM_STATUS SYSTEMSTRING_Clone( SYSTEMSTRING_Handle handle, SYSTEMSTRING_Handle *clonedString)

{
    SYSTEMSTRING_Handle_t *handleCloneTemp;
    register uint32_t size;
    uint16_t objbytes = 0U;
    bool Isinit = true;
    SYSTEMSTRING_Handle_t * HandleTemp = (SYSTEMSTRING_Handle_t * )handle;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_Clone");

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }
    if ( ( handle == NULL )||( clonedString == NULL ) )
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    size = ( uint32_t )((HandleTemp->header).byteLength  + (/*lint --e{545,413}*/SYSTEMSTRING_OBJECT_OFFSET) + ((HandleTemp->header).nbIndexbytes));

    if (!((HandleTemp->header).clonable))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NOT_CLONABLE);
        return SYSTEMSTRING_STATUS_NOT_CLONABLE;
    }

      handleCloneTemp = (SYSTEMSTRING_Handle_t *) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle, size);

    if ((void *) handleCloneTemp == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NO_MEMORY);
        return SYSTEMSTRING_STATUS_NO_MEMORY;
    }

    handleCloneTemp->header = HandleTemp->header;
    handleCloneTemp->language = HandleTemp->language;

    objbytes = (HandleTemp->header).byteLength + (HandleTemp->header).nbIndexbytes;
    if( ((HandleTemp->header).nbIndexbytes > 0U) || ((HandleTemp->header).byteLength > 0U) )
    {
        memcpy(handleCloneTemp->object,HandleTemp->object,(size_t)objbytes);
    }
    *clonedString = handleCloneTemp;
    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}


SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Encoding encoding, uint32_t *byteLength)
{
    bool Isinit = true;
    SYSTEMSTRING_Handle_t * HandleTemp = (SYSTEMSTRING_Handle_t *)handle;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetByteLength");

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
    return SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    if( encoding == (SYSTEMSTRING_Encoding)(HandleTemp->header.encoding) )
    {
        encoding = SYSTEMSTRING_ENCODING_UNCHANGED;
    }
    else if(( encoding != SYSTEMSTRING_ENCODING_UNCHANGED )
    && ( encoding != SYSTEMSTRING_ENCODING_UTF16 )
		&& ( encoding != SYSTEMSTRING_ENCODING_UTF8)
		&& ( encoding != SYSTEMSTRING_ENCODING_ASCII)
		&& ( encoding != SYSTEMSTRING_ENCODING_BASE64)
		&& ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_1)
		&& ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_4)
		&& ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_5)
		&& ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_6)
		&& ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_8)
		&& ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_9)
		&& ( encoding != SYSTEMSTRING_ENCODING_ISO_6937_DVB))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* misra */
    }
    if( HandleTemp->header.byteLength == 0U )
    {
        *byteLength = 0U;
        return SYSTEMSTRING_STATUS_OK;
    }

    if( encoding != SYSTEMSTRING_ENCODING_UNCHANGED )
    {
            /* check whether encoding is supported or not*/
        if(SYSTEMSTRING_CheckEncodingSupport(encoding) != true)
        {
            SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED);
            return SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED;
        }
    }
    if ( SYSTEMSTRING_GetBytesCount(    &HandleTemp->object[HandleTemp->header.nbIndexbytes],
                                        (SYSTEMSTRING_Encoding)HandleTemp->header.encoding,
                                        encoding,
                                        HandleTemp->header.byteLength,
                                        byteLength) != true )
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_FAILED);
        return SYSTEMSTRING_STATUS_FAILED;
    }

    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;

}

SYSTEM_STATUS SYSTEMSTRING_GetCharacterLength(SYSTEMSTRING_Handle handle, uint32_t *charLength)
{
    bool ret = true,Isinit = true;

    SYSTEMSTRING_Handle_t* HandleTemp =(SYSTEMSTRING_Handle_t*)handle;

    SYSTEMSTRING_DBG_ENTER(("SYSTEMSTRING_GetCharacterLength"));

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }
    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    *charLength = 0U;

    ret = SYSTEMSTRING_GetCharCount((uint8_t *)&HandleTemp->object[HandleTemp->header.nbIndexbytes],
                              HandleTemp->header.byteLength,
                              charLength,
                              (SYSTEMSTRING_Encoding)HandleTemp->header.encoding);
    if(ret)
    {
        SYSTEMSTRING_DBG_INFO(("SYSTEMSTRING_GetCharCount got the count"));
    }

    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;

}

SYSTEM_STATUS SYSTEMSTRING_GetEncoding(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding *encoding)
{
    bool Isinit = true;

    SYSTEMSTRING_DBG_ENTER(("SYSTEMSTRING_GetEncoding"));

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    *encoding = ( SYSTEMSTRING_Encoding )((((SYSTEMSTRING_Handle_t*)handle)->header).encoding);
    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_GetLanguage(SYSTEMSTRING_Handle handle, SYSTEMLANG_ISO639 *language)
{
    bool Isinit = true;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetLanguage");

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }
    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    *language = ((SYSTEMSTRING_Handle_t*)handle)->language;

    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle handle, bool *clonable)
{
    bool Isinit = true;
    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_IsClonable");

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }
    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    *clonable = (bool) (((SYSTEMSTRING_Handle_t*)handle)->header).clonable;
    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle,
        SYSTEMSTRING_Encoding encoding, uint32_t maxLength,
        uint32_t *actualLength, uint8_t *buffer)
{
    bool Isinit = true;
    struct SYSTEMSTRING_GetBytesInput gbInput;
    SYSTEMSTRING_Handle_t* HandleTemp =(SYSTEMSTRING_Handle_t*)handle;
    uint32_t bytelength = maxLength;
    const uint8_t *src;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetBytes");
    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    if (buffer == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    if( encoding == (SYSTEMSTRING_Encoding)(HandleTemp->header).encoding )
    {
        encoding = SYSTEMSTRING_ENCODING_UNCHANGED;
    }
    else if(( encoding != SYSTEMSTRING_ENCODING_UNCHANGED )
              && ( encoding != SYSTEMSTRING_ENCODING_UTF8)
            && ( encoding != SYSTEMSTRING_ENCODING_UTF16 )
              && ( encoding != SYSTEMSTRING_ENCODING_BASE64)
              && ( encoding != SYSTEMSTRING_ENCODING_ASCII)
              && ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_1)
              && ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_4)
              && ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_5)
              && ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_6)
              && ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_8)
              && ( encoding != SYSTEMSTRING_ENCODING_ISO_8859_9)
              && ( encoding != SYSTEMSTRING_ENCODING_ISO_6937_DVB))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* misra */
    }
    if( encoding != SYSTEMSTRING_ENCODING_UNCHANGED )
    {
        /* check whether encoding is supported or not*/
        if(SYSTEMSTRING_CheckEncodingSupport(encoding) != true)
        {
            SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED);
            return SYSTEMSTRING_STATUS_ENCODING_NOT_SUPPORTED;
        }
    }

    if ( (uint16_t)HandleTemp->header.byteLength == 0U)
    {
        *actualLength = 0U;
    }
    else
    {
        if( encoding == SYSTEMSTRING_ENCODING_BASE64)
        {
            src = (const uint8_t*)&(HandleTemp->object[HandleTemp->header.nbIndexbytes]);
            SYSTEMSTRING_ConvertASCIIToBase64(src, buffer, HandleTemp->header.byteLength, &bytelength);
            *actualLength = bytelength;
        }
        else if( encoding == SYSTEMSTRING_ENCODING_ASCII)
        {
            src = (const uint8_t*)&(HandleTemp->object[HandleTemp->header.nbIndexbytes]);
            SYSTEMSTRING_ConvertBase64ToASCII(src, buffer, HandleTemp->header.byteLength, &bytelength);
            *actualLength = bytelength;
        }
        else
        {
        gbInput.src = (uint8_t *)&HandleTemp->object[HandleTemp->header.nbIndexbytes];
        gbInput.dest = buffer;
        gbInput.srcLength = HandleTemp->header.byteLength;
        gbInput.maxLength = (uint16_t)maxLength;
        gbInput.curenc = (SYSTEMSTRING_Encoding)HandleTemp->header.encoding;
        gbInput.reqenc = encoding;

        if ( SYSTEMSTRING_GetConvBytes(&gbInput,actualLength) != true)
        {
            return SYSTEMSTRING_STATUS_FAILED;
        }
    }
    }
    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_GetCharacterAt(SYSTEMSTRING_Handle handle, uint32_t position, SYSTEMSTRING_Character *character)
{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
	SYSTEMSTRING_Encoding l_encoding;
	uint32_t bytelength = 0U;
	uint32_t charlength = 0U;
	uint8_t *src = NULL;
	SYSTEMSTRING_Handle_t* HandleTemp =(SYSTEMSTRING_Handle_t*)handle;
	bool Isinit = true;

	SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetCharacterAt");

	/* MISRA */
	handle = handle;

	Isinit = SYSTEMSTRING_Is_Initialized();
	if(!Isinit)
	{
		SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
	}

	if((handle == NULL) || (character == NULL))
	{
		SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
		return SYSTEMSTRING_STATUS_NULL_POINTER;
	}

	status = SYSTEMSTRING_GetEncoding(handle,&l_encoding);
	if(SYSTEMSTRING_STATUS_OK != status)
	{
		SYSTEMSTRING_DBG_ERROR(("SYSTEMSTRING_GetEncoding Failed"));
		status = SYSTEMSTRING_STATUS_FAILED;
	}

	status = SYSTEMSTRING_GetByteLength(handle,l_encoding,&bytelength);
	if(SYSTEMSTRING_STATUS_OK != status)
	{
		SYSTEMSTRING_DBG_ERROR(("SYSTEMSTRING_GetByteLength Failed"));
		status = SYSTEMSTRING_STATUS_FAILED;
	}

	status = SYSTEMSTRING_GetCharacterLength(handle,&charlength);
	if(SYSTEMSTRING_STATUS_OK != status)
	{
		SYSTEMSTRING_DBG_ERROR(("SYSTEMSTRING_GetCharacterLength Failed"));
		status = SYSTEMSTRING_STATUS_FAILED;
	}

	if(position >= bytelength)
	{
		status = SYSTEMSTRING_STATUS_FAILED;
	}

	character->size = (uint8_t) (bytelength/charlength);

	src = (uint8_t *)&HandleTemp->object[position *(character->size)];
	memcpy((character->bytes),src,(size_t)(character->size));

	SYSTEMSTRING_DBG_EXIT(status);
	return status;
}

SYSTEM_STATUS SYSTEMSTRING_CharacterCompare( SYSTEMSTRING_Character char1,
		                             SYSTEMSTRING_Character char2,
		                             SYSTEMSTRING_Encoding encoding,
		                             SYSTEMLANG_ISO639  language,
		                             int *result )

{
	SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

	SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetCharacterAt");

	if(result == NULL)
	{
		SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
		return SYSTEMSTRING_STATUS_NULL_POINTER;
	}

	if((char1.size > SYSTEMSTRING_MAX_CHAR_LENGTH) || (char2.size > SYSTEMSTRING_MAX_CHAR_LENGTH))
	{
		SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
		return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
	}

	if(char1.size == char2.size)
	{
		*result = memcmp(char1.bytes, char2.bytes, (size_t)(char1.size));
		status = SYSTEMSTRING_STATUS_OK;
	}

	else
	{
		status = SYSTEMSTRING_STATUS_FAILED;
	}

	SYSTEMSTRING_DBG_EXIT(status);
	return status;
}


SYSTEM_STATUS SYSTEMSTRING_GetSerializedSize(SYSTEMSTRING_Handle handle,
                                             uint32_t *size)
{
    bool Isinit = true;
    int32_t lgSize;
    SYSTEMSTRING_Handle_t* HandleTemp = (SYSTEMSTRING_Handle_t*)handle;


    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetSerializedSize");

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    if (SYSTEMLANG_GetSerializedSize(&HandleTemp->language, (int*)&lgSize) != SYSTEMLANG_STATUS_OK)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_FAILED);
        return SYSTEMSTRING_STATUS_FAILED;
    }

    if ( (uint16_t)(HandleTemp->header).byteLength < 256U)
    {
        *size = ( uint32_t )(SYSTEMSTRING_SERIALIZE_INTERNAL_HEADER_SIZE + (uint32_t) lgSize +
                             (uint32_t)((HandleTemp->header).byteLength) + ((uint32_t)((HandleTemp->header).nbIndexbytes) - 1U ));
    }
    else
    {
        *size = ( uint32_t )( SYSTEMSTRING_SERIALIZE_INTERNAL_HEADER_SIZE + (uint32_t) lgSize +
                              (HandleTemp->header).byteLength + (HandleTemp->header).nbIndexbytes);
    }

    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_Serialize(SYSTEMSTRING_Handle handle,
                                     uint8_t *buffer,
                                     uint32_t *bufferLength)
{
    register uint32_t buf_index = (uint32_t)0U;
    SYSTEMSTRING_Handle_t* HandleTemp = (SYSTEMSTRING_Handle_t*)handle;

    uint32_t buf_index2;
    SYSTEM_STATUS error;
    uint32_t lgSize;
    bool Isinit = true;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_Serialize");
    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
    return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    if (buffer == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
    return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    error = SYSTEMSTRING_GetSerializedSize(handle, &lgSize);
    if (error != SYSTEMSTRING_STATUS_OK)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_FAILED);
    return SYSTEMSTRING_STATUS_FAILED;
    }
    if ( (uint32_t)*bufferLength < (uint32_t)lgSize)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_BUFFER_TOO_SMALL);
    return SYSTEMSTRING_STATUS_BUFFER_TOO_SMALL;
    }

    /* Serialize object header */
    if ( (uint16_t)HandleTemp->header.byteLength < 256U)
    {
        buffer[buf_index] = (uint8_t) HandleTemp->header.byteLength;
        buf_index += (uint32_t)( sizeof(HandleTemp->header.byteLength) - 1U );
    }
    else
    {
        buffer[buf_index] = (uint8_t) ((( (uint16_t)HandleTemp->header.byteLength ) & 0xFF00U ) >> 8U);
        buffer[buf_index + 1U] = (uint8_t) ((HandleTemp->header.byteLength) & 0x00FFU);
        buf_index += sizeof(HandleTemp->header.byteLength);
    }
    buffer[buf_index++] = HandleTemp->header.nbIndexbytes;
    buffer[buf_index++] = HandleTemp->header.encoding;
    buffer[buf_index++] = (uint8_t)(HandleTemp->header.clonable | 254U);

    buf_index2 = *bufferLength - buf_index;
    error = SYSTEMLANG_Serialize(&HandleTemp->language, &buffer[buf_index], (int *) &buf_index2);
    if (error != SYSTEMLANG_STATUS_OK)
    {
        SYSTEMSTRING_DBG_EXIT(error);
        return error;
    }
    buf_index += buf_index2;
    (void)SYSTEMLANG_GetSerializedSize(&HandleTemp->language, (int*)&lgSize);

    /* Check consistency */
    if ((( (uint32_t)HandleTemp->header.byteLength >= 256U ) && ( buf_index != ( SYSTEMSTRING_SERIALIZE_INTERNAL_HEADER_SIZE + (uint32_t)lgSize))) \
        || (( HandleTemp->header.byteLength < 256U ) && (buf_index != ( SYSTEMSTRING_SERIALIZE_INTERNAL_HEADER_SIZE + ((uint32_t) lgSize - 1U)) )))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_FAILED);
        return SYSTEMSTRING_STATUS_FAILED;
    }

    if ( ((uint16_t)HandleTemp->header.nbIndexbytes > 0U ) || ( HandleTemp->header.byteLength > 0U ))
    {
        /* Serialize string */
        memcpy(&buffer[buf_index],HandleTemp->object,(size_t)(((size_t)(HandleTemp->header.byteLength)) + (HandleTemp->header.nbIndexbytes)));
    }
    *bufferLength = buf_index + HandleTemp->header.byteLength + HandleTemp->header.nbIndexbytes;
    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}


SYSTEM_STATUS SYSTEMSTRING_DeSerialize(SYSTEMSTRING_Handle *handle,
                                       const uint8_t *buffer,
                                       uint32_t *bufferLength)

{
    SYSTEM_STATUS error;
    SYSTEMSTRING_Handle_t *handleTemp;
    register uint32_t buf_index = 0U;
    uint32_t buf_index2;
    uint32_t size = 0U;
    bool Isinit = true;


    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_DeSerialize");

    if (handle == NULL)
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
    return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }


    if ( ( buffer == NULL ) || ( handle == NULL ) )
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return  SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    if (buffer[3] >= 254U) /*then buffer[2] is SYSTEMSTRING clonable field */
    {
        size = ( SYSTEMSTRING_OBJECT_OFFSET + (uint32_t)buffer[0] + (uint32_t)buffer[1] );
    }
    else if (buffer[3] <= 25U) /*then buffer[2] is SYSTEMSTRING encoding field -> long string */
    {
        size = (SYSTEMSTRING_OBJECT_OFFSET + ((((uint32_t)buffer[0] & 0xFFU )<<8U)| ((uint32_t)buffer[1] & 0xFFU ))+ (uint32_t)buffer[2]);
    }
    else
    {
        /* misra */
        size = 0U;
    }

    /* Allocate buffer for object */

    handleTemp = (SYSTEMSTRING_Handle_t*) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle, size);

    if ((void *) handleTemp == NULL)
    {
        *bufferLength = 0U;
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NO_MEMORY);
        return SYSTEMSTRING_STATUS_NO_MEMORY;
    }

    /* Deserialize header */
    if (buffer[3] >= 254U)
    {
        handleTemp->header.byteLength = buffer[buf_index];
        buf_index += sizeof(handleTemp->header.byteLength) - 1U;
    }
    else if (buffer[3] <= 25U)
    {
        ((handleTemp->header).byteLength) = ((uint16_t)(((uint16_t)((uint16_t)buffer[buf_index]) & 0xFFU ) << (uint16_t)8 )|((uint16_t)buffer[buf_index + 1U] & 0xFFU ));
        buf_index += sizeof(handleTemp->header.byteLength);
    }
    else
    {
        /* misra */
    }

    handleTemp->header.nbIndexbytes = buffer[buf_index++];
    handleTemp->header.encoding   = buffer[buf_index++];
    handleTemp->header.clonable   = (uint8_t)(buffer[buf_index++] & 0x01U);

    buf_index2 = *bufferLength - buf_index;
    error = SYSTEMSTRING_DeSerializeLangObject(&buffer[buf_index], &handleTemp->language, (int *) &buf_index2);
    if (error != SYSTEMSTRING_STATUS_OK)
    {
        *bufferLength = 0U;
        if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Free((void *) handleTemp)))
        {
            SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_FAILED);
            return SYSTEMSTRING_STATUS_FAILED;
        }
        SYSTEMSTRING_DBG_EXIT(error);
        return error;
    }
    buf_index += buf_index2;

    if (((uint16_t)handleTemp->header.byteLength > 0U ) || ( ( uint16_t)handleTemp->header.nbIndexbytes > 0U))
    {
        /* Deserialize string */
        memcpy((uint8_t *)handleTemp->object, &buffer[buf_index], ((size_t)((handleTemp->header).byteLength )+ (handleTemp->header).nbIndexbytes));
    }
    /* Check object */
    if ( ( ((SYSTEMSTRING_Encoding)handleTemp->header.encoding) >= SYSTEMSTRING_ENCODING_LastValue )
            || ((uint32_t)(SYSTEMSTRING_OBJECT_OFFSET + (uint32_t)((handleTemp->header).byteLength) +(uint32_t)( (handleTemp->header).nbIndexbytes)) != size))
    {
        *bufferLength = 0U;
        if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Free((void *) handleTemp)))
        {
            SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_FAILED);
            return SYSTEMSTRING_STATUS_FAILED;
        }
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    *handle = (void*)handleTemp;
    *bufferLength = buf_index + (handleTemp->header).byteLength + (handleTemp->header).nbIndexbytes;

    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;
}

SYSTEM_STATUS SYSTEMSTRING_Compare(SYSTEMSTRING_Handle handle1,  SYSTEMSTRING_Handle handle2,
                                                                               SYSTEMLANG_ISO639 language, SYSTEMSTRING_CompareResult *result)
{
    uint32_t l_byte_length = 0U;
    int  l_compare_result;
    SYSTEM_STATUS l_status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_Handle_t *Handletemp1 = (SYSTEMSTRING_Handle_t *)handle1;
    SYSTEMSTRING_Handle_t *Handletemp2 = (SYSTEMSTRING_Handle_t *)handle2;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_Equals");

    if ((handle1 == NULL) || (handle2 == NULL) || (result == NULL))
    {
         l_status = SYSTEMSTRING_STATUS_NULL_POINTER;
         SYSTEMSTRING_DBG_ERROR(("Wrong handles"));
    }
    else if((Handletemp1->header.encoding) != (Handletemp2->header.encoding))
    {
         SYSTEMSTRING_DBG_ERROR(("Encoding doesn't match"));
         l_status = SYSTEMSTRING_STATUS_FAILED;
    }
    else
    {
        if((Handletemp1)->header.byteLength > (Handletemp2)->header.byteLength)
        {
            l_byte_length = (Handletemp2->header).byteLength;
        }
        else
        {
            l_byte_length = (Handletemp1->header).byteLength;
        }
        l_compare_result = memcmp(((Handletemp2->object) +((Handletemp2->header).nbIndexbytes)),
                                                    ((Handletemp1->object) +((Handletemp1->header).nbIndexbytes)),
                                                    (size_t)(l_byte_length ));
        if(l_compare_result == 0)
        {
            if(l_byte_length < (Handletemp2->header).byteLength)
            {
                *result = SYSTEMSTRING_COMPARE_RESULT_GREATER;
            }
            else if(l_byte_length < (Handletemp1->header).byteLength)
            {
                *result = SYSTEMSTRING_COMPARE_RESULT_LESSER;
            }
            else
            {
                *result = SYSTEMSTRING_COMPARE_RESULT_EQUAL;
            }
        }
        else if(l_compare_result > 0)
        {
            *result = SYSTEMSTRING_COMPARE_RESULT_GREATER;
        }
        else
        {
            *result = SYSTEMSTRING_COMPARE_RESULT_LESSER;
        }
    }

    SYSTEMSTRING_DBG_EXIT(l_status);
    return l_status;

}
SYSTEM_STATUS SYSTEMSTRING_Equals(SYSTEMSTRING_Handle handle1,SYSTEMSTRING_Handle handle2, bool *equals)
{

    bool result= true;

    SYSTEMSTRING_Handle_t *Handletemp1 = (SYSTEMSTRING_Handle_t *)handle1;
    SYSTEMSTRING_Handle_t *Handletemp2 = (SYSTEMSTRING_Handle_t *)handle2;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_Equals");

    /* MISRA */
    handle1 = handle1;
    handle2 = handle2;

    if ((handle1 == NULL) || (handle2 == NULL))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    if(!(((Handletemp1)->header.byteLength == (Handletemp2)->header.byteLength)&&
        ((Handletemp1)->header.nbIndexbytes ==(Handletemp2)->header.nbIndexbytes)&&
        ((Handletemp1)->header.encoding ==( Handletemp2)->header.encoding)&&
        ((Handletemp1)->header.clonable ==( Handletemp2)->header.clonable))
        )
    {
        *equals = false;
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
        return SYSTEMSTRING_STATUS_OK;
    }

    if( SYSTEMLANG_STATUS_OK != SYSTEMLANG_Compare(&((Handletemp1)->language), &((Handletemp2)->language), &result))
    {
        SYSTEMSTRING_DBG_FATAL(("SYSTEMLANG_Compare Failed"));
    }
    if(!result)
    {
        *equals = false;
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
        return SYSTEMSTRING_STATUS_OK;
    }
    if(memcmp((Handletemp1)->object,(Handletemp2)->object,((size_t)(((Handletemp1)->header).byteLength) + (((Handletemp1)->header).nbIndexbytes)) ))
    {
        *equals = false;
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
        return SYSTEMSTRING_STATUS_OK;
    }
    /* Success: all objects properties match */
    *equals = true;

    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;

}

SYSTEM_STATUS SYSTEMSTRING_GetEmphasizedStringsCount(   SYSTEMSTRING_Handle handle,
                                                        uint8_t *count)
{
    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetEmphasizedStringsCount");

    /* MISRA */
    handle = handle;

    if( count == NULL )
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_NULL_POINTER);
        return SYSTEMSTRING_STATUS_NULL_POINTER;
    }

    *count = (uint8_t)(((((SYSTEMSTRING_Handle_t *)handle)->header).nbIndexbytes)/(sizeof(SYSTEMSTRING_CtrlCodePair)));
    SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
    return SYSTEMSTRING_STATUS_OK;

}

SYSTEM_STATUS SYSTEMSTRING_GetEmphasizedByteLengthAt(   SYSTEMSTRING_Handle handle,
                                                        uint8_t emph_index,
                                                        SYSTEMSTRING_Encoding encoding,
                                                        uint32_t *byteLength
                                                    )
{
    SYSTEMSTRING_CtrlCodePair *pccpair = NULL;
    uint8_t *pstr = NULL;
    uint16_t pcount,strIndex,nbbytes;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_Handle_t * HandleTemp = (SYSTEMSTRING_Handle_t *)handle;
    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetEmphasizedByteLengthAt");

    /* MISRA */
    handle = handle;

    if( (handle == NULL ) || ( byteLength == NULL ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    if( encoding == (SYSTEMSTRING_Encoding)HandleTemp->header.encoding )
    {
        encoding = SYSTEMSTRING_ENCODING_UNCHANGED;
    }
    else if(( encoding != SYSTEMSTRING_ENCODING_UNCHANGED )
            && ( encoding != SYSTEMSTRING_ENCODING_UTF16 )
                && ( encoding != SYSTEMSTRING_ENCODING_UTF8 ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* misra */
    }

    if( HandleTemp->header.nbIndexbytes == 0U )
    {
        *byteLength = 0U;
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
        return SYSTEMSTRING_STATUS_OK;
    }

    pcount = (uint16_t)((HandleTemp->header.nbIndexbytes) / (sizeof(SYSTEMSTRING_CtrlCodePair)));
    if ( emph_index > ( pcount - 1U ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    *byteLength = 0U;
    pccpair = (SYSTEMSTRING_CtrlCodePair*)MEMMAN_API_AllocStaticP(  SYSTEMSTRING_PoolHandle,
                                                            (uint32_t)((HandleTemp->header).nbIndexbytes));
    if( pccpair != NULL )
    {
        memcpy(pccpair,&HandleTemp->object[0],(size_t)((HandleTemp->header).nbIndexbytes));
        nbbytes = (pccpair[emph_index].i_coff - pccpair[emph_index].i_con ) + 1U;
        if( nbbytes != 0U)
        {
            strIndex = HandleTemp->header.nbIndexbytes + pccpair[emph_index].i_con;
            pstr = ( uint8_t *) MEMMAN_API_AllocStaticP(    SYSTEMSTRING_PoolHandle,(uint32_t)nbbytes);
            if( pstr != NULL )
            {
                memcpy(pstr,(uint8_t *)&HandleTemp->object[strIndex],(size_t)nbbytes);
                if (SYSTEMSTRING_GetBytesCount(pstr,(SYSTEMSTRING_Encoding)HandleTemp->header.encoding,encoding,
                                        nbbytes,byteLength) == false)
                {
                    status = SYSTEMSTRING_STATUS_INVALID_SEQ;
                }
            }
            else
            {
                status = SYSTEMSTRING_STATUS_NO_MEMORY;
            }
        }
    }
    else
    {
        status = SYSTEMSTRING_STATUS_NO_MEMORY;
    }
    if(NULL != pstr)
    {
        (void)SYSTEMSTRING_Free((void*)pstr);
    }
    if(NULL != pccpair)
    {
        (void)SYSTEMSTRING_Free((void*)pccpair);
    }
    SYSTEMSTRING_DBG_EXIT(status);
    return status;
}

SYSTEM_STATUS SYSTEMSTRING_GetEmphasizedBytesAt(
                                                    SYSTEMSTRING_Handle handle,
                                                    uint8_t emph_index,
                                                    SYSTEMSTRING_Encoding encoding,
                                                    uint32_t maxLength,
                                                    uint32_t *actualLength,
                                                    uint8_t *buffer
                                                )
{
    uint16_t pcount,nbytes,strIndex;
    struct SYSTEMSTRING_GetBytesInput gbInput;
    uint8_t *ptIndexbyte = NULL;
    SYSTEMSTRING_CtrlCodePair *pccpair;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    SYSTEMSTRING_Handle_t *HandleTemp = (SYSTEMSTRING_Handle_t *)handle;
    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_GetEmphasizedBytesAt");

    /* MISRA */
    handle = handle;

    if( (handle == NULL ) || ( actualLength == NULL ) || ( buffer == NULL ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }

    if( encoding == (SYSTEMSTRING_Encoding)HandleTemp->header.encoding )
    {
        encoding = SYSTEMSTRING_ENCODING_UNCHANGED;
    }
    else if(( encoding != SYSTEMSTRING_ENCODING_UNCHANGED )
            && ( encoding != SYSTEMSTRING_ENCODING_UTF16 )
                && ( encoding != SYSTEMSTRING_ENCODING_UTF8 ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* misra */
    }

    if( HandleTemp->header.nbIndexbytes == 0U )
    {
        *actualLength = 0U;
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_OK);
        return SYSTEMSTRING_STATUS_OK;
    }

    pcount = (HandleTemp->header.nbIndexbytes / (uint16_t)(sizeof(SYSTEMSTRING_CtrlCodePair)));
    if ( emph_index > ( pcount - 1U ))
    {
        SYSTEMSTRING_DBG_EXIT(SYSTEMSTRING_STATUS_INVALID_PARAMETER);
        return SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    *actualLength = 0U;
    pccpair = (SYSTEMSTRING_CtrlCodePair*)MEMMAN_API_AllocStaticP( SYSTEMSTRING_PoolHandle,
                                                               (uint32_t)((HandleTemp->header).nbIndexbytes));
    if( pccpair != NULL )
    {
        memcpy((uint8_t *)pccpair,(uint8_t *)&HandleTemp->object[0],(size_t)HandleTemp->header.nbIndexbytes);
        nbytes = (pccpair[emph_index].i_coff - pccpair[emph_index].i_con ) + 1U;
        if( nbytes != 0U )
        {
            strIndex = HandleTemp->header.nbIndexbytes + pccpair[emph_index].i_con;
            ptIndexbyte = ( uint8_t *)MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle,(uint32_t)nbytes);
            if( ptIndexbyte != NULL )
            {
                memcpy(ptIndexbyte,(uint8_t *)&HandleTemp->object[strIndex],(size_t)nbytes);

                gbInput.src = ptIndexbyte;
                gbInput.dest = buffer;
                gbInput.srcLength = nbytes;
                gbInput.maxLength = (uint16_t)maxLength;
                gbInput.curenc = (SYSTEMSTRING_Encoding)HandleTemp->header.encoding;
                gbInput.reqenc = encoding;

                if(SYSTEMSTRING_GetConvBytes(&gbInput,actualLength) == false )
                {
                    status = SYSTEMSTRING_STATUS_FAILED;
                }
            }
            else
            {
                status = SYSTEMSTRING_STATUS_NO_MEMORY;
            }
        }
    }
    else
    {
        status = SYSTEMSTRING_STATUS_NO_MEMORY;
    }
    if(NULL != pccpair)
    {
        (void)SYSTEMSTRING_Free(pccpair);
    }
    if(NULL != ptIndexbyte)
    {
        (void)SYSTEMSTRING_Free(ptIndexbyte);
    }
    SYSTEMSTRING_DBG_EXIT(status);
    return status;
}


static SYSTEM_STATUS SYSTEMSTRING_PoolInit(void)
{
    char defaultTableName[MAX_DEFAULT_ENCODING_NAME_LEN];
    uint32_t defaultLen = MAX_DEFAULT_ENCODING_NAME_LEN;
    SYSTEMCONFIG_HANDLE configHandle;
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;
    uint32_t l_index;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_PoolInit");

    if (SYSTEMCONFIG_OpenFile(SYSTEMSTRING_CONFIG_FILE_NAME, &configHandle) == SYSTEMCONFIG_STATUS_OK)
    {
        if( SYSTEMCONFIG_GetStringValue(configHandle,DEFAULT_ENCODING_SECTION_NAME,
                                         "DEFAULT_TABLE",&defaultLen,defaultTableName)
                != SYSTEMCONFIG_STATUS_OK )
        {
            SYSTEMSTRING_USE_DVB_DEFAULT = 1U;
        }
        else
        {
            for(l_index = 0U; l_index < 16U; l_index++)
            {
                if( !(strcmp(map_array[l_index].defaultTableName, defaultTableName)))
                {
                    f_MappedEncoding = map_array[l_index].encoding;
                    break;
                }
            }
            SYSTEMSTRING_USE_DVB_DEFAULT = 0U;
        }

	if( SYSTEMCONFIG_GetBooleanValue(configHandle,DEFAULT_ENCODING_SECTION_NAME,
                                         "SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING",&support_shekel_mapping)
                != SYSTEMCONFIG_STATUS_OK )
        {
			SYSTEMSTRING_DBG_FATAL(("Cannot retrieve SYSTEMSTRING_SUPPORT_UNICODE_SHEKEL_MAPPING value "));
			status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if (SYSTEMCONFIG_CloseFile(configHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            SYSTEMSTRING_DBG_FATAL(("Cannot close config file"));
            status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* Note:
             *
             * 1. SYSTEMUTIL_THR_CreateMemoryPool() is mapped to MEMMAN_API_MemoryPoolCreateFixedSizeP()
             *    Hence the return status is compared against MEMMAN_API_STATUS_OK and not
             *    SYSTEMSTRING_STATUS_OK
             * 2. The name & size of the memory pool created below is hard-coded as
             *    Name: SYSTEMSTRING_POOL
             *    Size: 4096.
             *    See the definition of SYSTEMUTIL_THR_CreateMemoryPool.
             */
            if( MEMMAN_API_STATUS_OK != SYSTEMUTIL_THR_CreateMemoryPool(&SYSTEMSTRING_PoolHandle,
                                                     SYSTEMSTRING_CONFIG_FILE_NAME,
                                                     SYSTEMSTRING_POOL_PREFIX,true))
            {
                SYSTEMSTRING_DBG_FATAL(("SYSTEMUTIL_THR_CreateMemoryPool failed"));
                status = SYSTEMSTRING_STATUS_FAILED;
            }
        }
    }
    else
    {
        SYSTEMSTRING_DBG_FATAL(("Cannot open config file"));
        status = SYSTEMSTRING_STATUS_CONFIG_FILE_ERROR;
    }

    SYSTEMSTRING_DBG_EXIT(status);
    return status;
}

static SYSTEM_STATUS SYSTEMSTRING_PoolDestroy(void)
{
    SYSTEM_STATUS status;
    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_PoolDestroy");
    if (SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolDestroyP(SYSTEMSTRING_PoolHandle)))
    {
    status = SYSTEMSTRING_STATUS_OK;
    }
    else
    {
        status = SYSTEMSTRING_STATUS_FAILED;
    }

    SYSTEMSTRING_DBG_EXIT(status);
    return status;
}

#ifdef SYSTEMSTRING_ALLOC_DEBUG
SYSTEM_STATUS SYSTEMSTRING_CreateDebug(const uint8_t *encodedString,
        uint8_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle,
        const char *client, const char *file, int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_CreateDebug");
    status = SYSTEMSTRING_Create(encodedString, byteLength, encoding, language, clonable, handle);
    SYSTEMSTRING_DBG_EXIT(status);

    /* SYSTEM LEAK DETECTION */
    if( SYSTEMSTRING_STATUS_OK == status )
    {
        DIAG_LOG_WARN(SYSTEMSTRING_segId, ("DMS_SYS_MONITOR: SYSTEMSTRING_Create: handle=%#010x file='%s' line=%d", *handle, file, line));
    }

    return status;

}

SYSTEM_STATUS SYSTEMSTRING_CreateLongDebug(const uint8_t *encodedString,
        uint16_t byteLength,
        SYSTEMSTRING_Encoding encoding,
        SYSTEMLANG_ISO639 language,
        bool clonable, SYSTEMSTRING_Handle *handle,
        const char *client, const char *file, int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_CreateLongDebug");

    status = SYSTEMSTRING_CreateLong(encodedString, byteLength, encoding, language, clonable, handle);

    SYSTEMSTRING_DBG_EXIT(status);

    /* SYSTEM LEAK DETECTION */
    if( SYSTEMSTRING_STATUS_OK == status )
    {
        DIAG_LOG_WARN(SYSTEMSTRING_segId, ("DMS_SYS_MONITOR: SYSTEMSTRING_CreateLong: handle=%#010x file='%s' line=%d",
            *handle, file, line));
    }

    return status;
}

SYSTEM_STATUS SYSTEMSTRING_CloneDebug( SYSTEMSTRING_Handle handle, SYSTEMSTRING_Handle *clonedString,
        const char *client, const char *file, int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_CloneDebug");

    status = SYSTEMSTRING_Clone(handle, clonedString);

    SYSTEMSTRING_DBG_EXIT(status);

    /* SYSTEM LEAK DETECTION */
    if( SYSTEMSTRING_STATUS_OK == status )
    {
        DIAG_LOG_WARN(SYSTEMSTRING_segId, ("DMS_SYS_MONITOR: SYSTEMSTRING_Clone: handle=%#010x clone_handle=%#010x file='%s' line=%d",
            handle, *clonedString, file, line));
    }

    return status;
}


SYSTEM_STATUS SYSTEMSTRING_DeSerializeDebug(SYSTEMSTRING_Handle *handle,
                                       const uint8_t *buffer,
                                       uint32_t *bufferLength,
                                       const char *client, const char *file, int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_DeSerializeDebug");

    status = SYSTEMSTRING_DeSerialize(handle, buffer, bufferLength);

    SYSTEMSTRING_DBG_EXIT(status);

    /* SYSTEM LEAK DETECTION */
    if( SYSTEMSTRING_STATUS_OK == status )
    {
        DIAG_LOG_WARN(SYSTEMSTRING_segId, ("DMS_SYS_MONITOR: SYSTEMSTRING_DeSerialize: handle=%#010x file='%s' line=%d",
            *handle, file, line));
    }

    return status;
}

SYSTEM_STATUS SYSTEMSTRING_DestroyDebug(SYSTEMSTRING_Handle handle, const char *client,
                                         const char *file, int32_t line)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_OK;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_DestroyDebug");

    DIAG_LOG_WARN(SYSTEMSTRING_segId, ("DMS_SYS_MONITOR: SYSTEMSTRING_Destroy: handle=%#010x file='%s' line=%d", handle, file, line));
    status = SYSTEMSTRING_Destroy(handle);
    SYSTEMSTRING_DBG_EXIT(status);
    return status;
}

#endif /* SYSTEMSTRING_ALLOC_DEBUG */

SYSTEM_STATUS SYSTEMSTRING_ConvertToUpper(SYSTEMSTRING_Handle handle,
                                        SYSTEMSTRING_Handle *uppercaseString)
{
    SYSTEM_STATUS l_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEMSTRING_Handle_t *handleUpperTemp;
    register uint32_t size;
    bool Isinit = true;
    uint8_t *tempString = NULL;
    uint8_t *stringStartIndex = NULL;
    uint32_t l_index = 0U;
    SYSTEMSTRING_Handle_t * HandleTemp = (SYSTEMSTRING_Handle_t * )handle;

    SYSTEMSTRING_DBG_ENTER("SYSTEMSTRING_ConvertToUpper");

    /* MISRA */
    handle = handle;

    Isinit = SYSTEMSTRING_Is_Initialized();
    if(!Isinit)
    {
        SYSTEMSTRING_DBG_ERROR(("Systemstring is not initialised"));
    }
    else if ( (NULL == handle)||(NULL == uppercaseString) )
    {
        SYSTEMSTRING_DBG_ERROR(("Given String is NULL"));
        l_status = SYSTEMSTRING_STATUS_NULL_POINTER;
    }
    else if (SYSTEMSTRING_ENCODING_UTF8 != (SYSTEMSTRING_Encoding)(HandleTemp->header).encoding)
    {
        SYSTEMSTRING_DBG_ERROR(("ToUpper is not supported for this encoding: %0x", (HandleTemp->header).encoding));
        l_status = SYSTEMSTRING_STATUS_INVALID_PARAMETER;
    }
    else
    {
        size = ( uint32_t )((HandleTemp->header).byteLength  + (/*lint --e{545,413}*/SYSTEMSTRING_OBJECT_OFFSET) + ((HandleTemp->header).nbIndexbytes));

        handleUpperTemp = (SYSTEMSTRING_Handle_t *) MEMMAN_API_AllocStaticP(SYSTEMSTRING_PoolHandle, size);

        if (NULL == (void *) handleUpperTemp )
        {
            SYSTEMSTRING_DBG_ERROR(("Systemstring NO MEMORY"));
            l_status = SYSTEMSTRING_STATUS_NO_MEMORY;
        }
        else
        {
            handleUpperTemp->header = HandleTemp->header;
            handleUpperTemp->language = HandleTemp->language;
            if(((HandleTemp->header).nbIndexbytes > 0U) || ((HandleTemp->header).byteLength > 0U) )
            {
                memcpy(handleUpperTemp->object, HandleTemp->object,(size_t)(HandleTemp->header).nbIndexbytes);
                tempString = (handleUpperTemp->object) + (HandleTemp->header).nbIndexbytes;

                stringStartIndex = HandleTemp->object + (HandleTemp->header).nbIndexbytes;
                for(l_index = 0U; l_index < ((HandleTemp->header).byteLength); l_index++)
                {
                    *tempString = (uint8_t)toupper((int)*stringStartIndex);
                    tempString++;
                    stringStartIndex++;
                }
                *uppercaseString = handleUpperTemp;
                l_status = SYSTEMSTRING_STATUS_OK;
            }
        }
    }
    SYSTEMSTRING_DBG_EXIT(l_status);
    return l_status;

}


/****************************************************************************************************
                                Local FUNCTIONS
****************************************************************************************************/
static bool SYSTEMSTRING_Is_Initialized(void)
{
    if(systemstring_init_counter > 0U)
    {
        return true;
    }
    else
    {
        return false;
    }
    #if 0
        return (systemstring_init_counter > 0U);
    #endif
}











