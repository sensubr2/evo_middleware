/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/*===========================================================================*\
	PANOARAMA main thread functions
\*===========================================================================*/


/*****************************************************************************\
  Include files
\*****************************************************************************/

#include "pan_utils.h"
#include "pan_common.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "panmw.h"
#include "dcf.h"
#include "pan_cmd.h"
#include "pan_main.h" /* for init flag */

/*****************************************************************************\
  Definitions
\*****************************************************************************/

#define MSEC_TO_SEC  (1000U)
#define NSEC_TO_MSEC 1000000U
#define NSEC_TO_SEC	 1000000000
#define DATE_FORMAT "%Y-%m-%dT%H:%M:%SZ"

/******************************************************************************\
  \Variables
\******************************************************************************/

static uint32_t reqH_counter = 0U;
static PAN_PARAM_LOC panParamLocInit;
const PAN_PARAM_LOC* _panParamLocInit = &panParamLocInit;

static uint32_t f_sem_number = 0;
static char f_sem_name[11];

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

char * PAN_UTIL_GetSemName(void)
{
	int i;
	f_sem_number ++;
	i = snprintf(f_sem_name, 10, "%d", f_sem_number);
	f_sem_name[i] = '\0';

	return f_sem_name;
}

/*===========================================================================*/
PANMW_REQ_H PAN_UTIL_GenerateReqH(uint32_t module_id)
{
	PANMW_REQ_H reqH = PANMW_REQ_H_ILLEGAL;
	
	PANOS_DECLARE_FUNCTION("PAN_GenerateReqH");

	E_CND ((module_id == MODULE_DCF) || (module_id == MODULE_PAN_CMD));
	
	/* increase counter and set handle to counter value */
	if (reqH_counter < 0x00FFFFFFu) {
	reqH_counter ++;
	} else {
		reqH_counter = 1u;
	}

	/* set MSB to be module id  */
	reqH = reqH_counter | ((uint32_t)module_id << 24);
	
E_EXIT:

	return reqH;
}

#ifdef PAN_LEGACY_RPC
/*===========================================================================*/
uint32_t PAN_UTIL_GetModuleFromReqH (PANMW_REQ_H reqH)
{
	return ((0xFF000000 & reqH) >> 24);
}
#endif

/*===========================================================================*/

const char* PAN_UTIL_PanmwStat2Str(PANMW_STAT status)
{
	const char* name = "";
	static char rv[64];

	switch(status)
	{
	case PANMW_STAT_OK: name="PANMW_STAT_OK"; break;
	case PANMW_STAT_ERR: name="PANMW_STAT_ERR"; break;
	case PANMW_STAT_NOT_SUPPORTED: name="PANMW_STAT_NOT_SUPPORTED"; break;
	case PANMW_STAT_INVALID_ARGUMENTS: name="PANMW_STAT_INVALID_ARGUMENTS"; break;
	case PANMW_STAT_INVALID_INSTANCE_NUMBER: name="PANMW_STAT_INVALID_INSTANCE_NUMBER"; break;
	case PANMW_STAT_FAILED_TO_RETRIVE_DATA: name="PANMW_STAT_FAILED_TO_RETRIVE_DATA"; break;
	default: name="UNKNOWN"; break;
	}

	(void)snprintf(rv, sizeof(rv), "%s(%u)", name, status);
	return rv;
}

/*===============================================================================*/


void PAN_UTIL_InitParamLoc(PAN_PARAM_LOC *pParamLoc, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	*pParamLoc = PAN_PARAM_LOC_INITIALIZER;
	pParamLoc->param = param;
	if(iVec){
	memcpy(pParamLoc->indexes, iVec, sizeof(PAN_PARAM_IVECTOR_t));
	}
}

/*===========================================================================*/
int PAN_UTIL_CompareParamLoc(const PAN_PARAM_LOC *pParamLocL, const PAN_PARAM_LOC *pParamLocR)
{
	return memcmp(pParamLocL, pParamLocR, sizeof(PAN_PARAM_LOC));
}

/*===========================================================================*/
int PAN_UTIL_aData_cmp(const PAN_ABSTRACT_DATA *o1, const PAN_ABSTRACT_DATA *o2)
{
	uint8_t tmp = o1->dt - o2->dt;
	int rv = (int)tmp;
	if(!rv)
	{
		switch(o1->dt)
		{
			case PAN_DATATYPE_string:
				rv = strcmp(o1->ds.string.buf, o2->ds.string.buf);
				break;
			default:
				rv = memcmp(o1, o2, sizeof(PAN_ABSTRACT_DATA));
				break;
		}
	}
	return rv;
}

void PAN_UTIL_aData_cpy(PAN_ABSTRACT_DATA *to, const PAN_ABSTRACT_DATA *from)
{
	switch(from->dt)
	{
		case PAN_DATATYPE_string:
			to->ds.string.buf = PANOS_StrDup(from->ds.string.buf);
			to->dt = from->dt;
			break;
		default:
			*to = *from;
			break;
	}
}

void PAN_UTIL_aData_free(PAN_ABSTRACT_DATA *aData)
{
	switch(aData->dt)
	{
		case PAN_DATATYPE_string:
			PANOS_VFree(aData->ds.string.buf);
			break;
		default:
			break;
	}
	/* to avoid double free */
	aData->dt = PAN_DATATYPE_null;
}


#define MAX_aDATA_STR 4U /* must be a power of 2 */
#define aDATA_STR_LEN 256U
const char* PAN_UTIL_aData_toString(const PAN_ABSTRACT_DATA *aData)
{
	static char buf[aDATA_STR_LEN*MAX_aDATA_STR];
	static unsigned int idx = 0U;
	char *rv = &buf[idx*aDATA_STR_LEN];
	
	/* increment idx and limit it to buffer range */
	idx++;
	idx &= (MAX_aDATA_STR-1U);
	
	switch(aData->dt)
	{
	case PAN_DATATYPE_int32:
		(void) snprintf(rv, aDATA_STR_LEN, "%d", (int32_t) (aData->ds.int32) );
		break;
	case PAN_DATATYPE_uint32:
		(void) snprintf(rv, aDATA_STR_LEN, "%u (0x%x)", aData->ds.uint32, aData->ds.uint32);
		break;
	case PAN_DATATYPE_boolean:
		(void) snprintf(rv, aDATA_STR_LEN, "%s", (aData->ds.boolean ? "true" : "false"));
		break;
	case PAN_DATATYPE_string:
		(void) snprintf(rv, aDATA_STR_LEN, "%s", aData->ds.string.buf);
		break;
	case PAN_DATATYPE_dateTime:
		(void) strftime(rv, aDATA_STR_LEN, DATE_FORMAT, gmtime(&(aData->ds.dateTime)));
		break;
		case PAN_DATATYPE_panEnum:
		(void) snprintf(rv, aDATA_STR_LEN, "%s", DCF_Enum2Str(aData->ds.panEnum));
		break;
	default:
		(void) snprintf(rv, aDATA_STR_LEN, "unknown type %u", aData->dt);
		break;
	}
	return rv;
}

int32_t PAN_UTIL_GetSignedLongFromString ( const void* tmp)
{
	uint32_t value = 0u;
	int32_t retVal = 0;
	uint8_t len = (uint8_t)sizeof(uint32_t);
	const unsigned char * stringValue = (const unsigned char *) tmp;

	PANOS_DECLARE_FUNCTION("PAN_UTIL_GetLongFromString");

	while(len--){
		value = (uint32_t)((value << 8U) | *stringValue++);
	}

	retVal = (int32_t)value;

	return retVal;

}

SYSTEM_STATUS PAN_UTILS_CheckMemoryPool(void* pool, unsigned int segment, int is_expect_all_free)
{
	SYSTEM_STATUS					status  = PAN_STATUS_OK;
#if (defined(MEMMAN_FORCE_ALLOC_DEBUG) && defined(PAN_CC_MW_fusion) && defined(DEBUG))
	uint32_t						total_size;
	uint32_t						free_size;
	uint32_t						max_alloc_size;
	uint32_t						curr_alloc_size;
	uint32_t						diag_level = (uint32_t)DIAG_CMN_TRACE_INFO;
	const char*						formALL = "Check %s MemPoll: t %d, u %d, f %d, max alloc %d";
	const char*						formTotalAndFree = "Check %s MemPoll: t&f %d, max alloc %d";
	char							title[MEMMAN_API_MAX_POOL_NAME_LEN];
	MEMMAN_API_MemoryPoolHandle*	pPool = (MEMMAN_API_MemoryPoolHandle*)pool;
	DIAG_LOG_uiSegmentId_t			dlsID = (DIAG_LOG_uiSegmentId_t)segment;
	PANOS_DECLARE_FUNCTION("PAN_UTILS_CheckMemoryPool");
	UNUSED_ON_RELEASE(dlsID);
	UNUSED_ON_RELEASE_CONST(formALL, dlsID);
	UNUSED_ON_RELEASE_CONST(formTotalAndFree, dlsID);

	MEMMAN_API_MemoryPoolGetNameP(pPool, title);
	total_size = MEMMAN_API_GetMemorySizeP( pPool, MEMMAN_API_MemInfoPoolTotalSize );
	free_size = MEMMAN_API_GetMemorySizeP( pPool, MEMMAN_API_MemInfoPoolFreeSize );
	max_alloc_size = MEMMAN_API_GetMemorySizeP( pPool, MEMMAN_API_MemInfoMaxAllocatedSize );
	curr_alloc_size = total_size - free_size;

	if( max_alloc_size >= total_size )
	{
		diag_level = (uint32_t)DIAG_CMN_TRACE_FATAL;
	}
	else if( ( 0u != curr_alloc_size ) && ( true == is_expect_all_free ) )
	{
		MEMMAN_API_CheckMemoryP(pPool, MEMMAN_API_MEMSTATUS_USED);
		diag_level = (uint32_t)DIAG_CMN_TRACE_ERROR;
	}
	else if ( ( total_size - 512u ) <= max_alloc_size )
	{
		diag_level = (uint32_t)DIAG_CMN_TRACE_WARN;
	}
	else
	{
		diag_level = (uint32_t)DIAG_CMN_TRACE_INFO;
	}
	switch( diag_level )
	{
	case DIAG_CMN_TRACE_FATAL:
		DIAG_LOG_FATAL(dlsID, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size ) );
		status  = PAN_STATUS_FAILURE;
		break;
	case DIAG_CMN_TRACE_ERROR:
		DIAG_LOG_ERROR(dlsID, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size ) );
		status  = PAN_STATUS_FAILURE;
		break;
	case DIAG_CMN_TRACE_WARN:
		if( true == is_expect_all_free )
		{
			DIAG_LOG_WARN(dlsID, (formTotalAndFree, title, total_size, max_alloc_size ) );
		}
		else
		{
			DIAG_LOG_WARN(dlsID, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size ) );
		}
		break;
	case DIAG_CMN_TRACE_INFO:
	default:
		if( true == is_expect_all_free )
		{
			DIAG_LOG_INFO(dlsID, (formTotalAndFree, title, total_size, max_alloc_size ) );
		}
		else
		{
			DIAG_LOG_INFO(dlsID, (formALL, title, total_size, curr_alloc_size, free_size, max_alloc_size ) );
		}
		break;
	}
#endif
	return status;
}

void PAN_UTILS_AddMsecs(struct timespec *timeout, uint32_t msec)
{
	uint32_t sec = msec / MSEC_TO_SEC;
	uint32_t msec_left = msec - (sec*MSEC_TO_SEC);
	uint32_t nsec_add = msec_left*NSEC_TO_MSEC;


	timeout->tv_sec += (time_t)sec;
	timeout->tv_nsec += (long)nsec_add;

	if (timeout->tv_nsec >= NSEC_TO_SEC)
	{
		timeout->tv_nsec -= NSEC_TO_SEC;
		timeout->tv_sec += 1;
	}
}

int32_t PAN_UTILS_GetTimeDiff(struct timespec time1,struct timespec time2)
{
	return ((int32_t)((time2.tv_sec - time1.tv_sec)*((int32_t)MSEC_TO_SEC))
		  + (int32_t)((time2.tv_nsec-time1.tv_nsec)/((int32_t)NSEC_TO_MSEC)));
}

SYSTEM_STATUS PAN_URL_MkIndex(const char* url, uint32_t len, PAN_URL_INDEX *pUrlIndex)
{
    SYSTEM_STATUS st = PAN_STATUS_OK;
    uint32_t idx = 0U;
    PAN_URL_FIELD *pCurrent, emptyField = {NULL, 0U};

    PANOS_DECLARE_FUNCTION("PAN_URL_MkIndex");

    memset(pUrlIndex, 0, sizeof(*pUrlIndex));

    /* parse protocol - ends by indentifying '//' */
    pUrlIndex->protocol.ptr = &url[idx];
    for( ; idx < len ; ++idx)
    {
	if(':' == url[idx])
	{
	    pUrlIndex->protocol.len = idx;
	    break;
	}
    }

    E_SET(idx + 2U < len, st, PAN_STATUS_FAILURE);
    ++idx;
    E_SET('/' == url[idx], st, PAN_STATUS_FAILURE);
    ++idx;
    E_SET('/' == url[idx], st, PAN_STATUS_FAILURE);
    ++idx;

    pCurrent = &(pUrlIndex->host);

    for( ; idx < len ; ++idx)
    {
	if(NULL == pCurrent->ptr){
	    pCurrent->ptr = &url[idx];
	}

	if(':' == url[idx])
	{
	    pCurrent = &(pUrlIndex->port);
	    
	}
	else if('@' == url[idx])
	{
	    pUrlIndex->username = pUrlIndex->host;
	    pUrlIndex->password = pUrlIndex->port;
	    pUrlIndex->host = emptyField;
	    pUrlIndex->port = emptyField;
	    pCurrent = &(pUrlIndex->host);
	}
	else if('/' == url[idx])
	{
	    break;
	}
	else{
	    ++(pCurrent->len);
	}
    }

    E_SET(0U != pUrlIndex->host.len, st, PAN_STATUS_FAILURE);

    /* further validations: port include only digits etc. */

    st = PAN_STATUS_OK;

E_EXIT:
    return st;
}
/*safe srtncpy - checks that the length of the copied string is less then the length of the buffer*/
void strncpy_safe(char target[], const char* source, int maxLength)
{
	PANOS_DECLARE_FUNCTION("strncpy_safe");
    PANOS_LOG_ASSERT(strlen(source) < maxLength);
    strncpy(target, source, maxLength);
    target[maxLength-1] = '\0';
}

void movePtr(char** bufPtr, int* sizeLeft)
{
	int sizeToMove = strlen(*bufPtr);
    (*sizeLeft) -= sizeToMove;
    (*bufPtr) += sizeToMove;
}

void writeBuf(char** bufPtr, const char* source, int *bufLen)
{
    strncpy_safe(*bufPtr, source, *bufLen);
    movePtr(bufPtr, bufLen);
}

void writeChar(char** bufPtr, char source, int *bufLen)
{
    PANOS_DECLARE_FUNCTION("writeChar");
    PANOS_LOG_ASSERT(*bufLen > 0);
    **bufPtr = source;
    (*bufLen)--;
    (*bufPtr)++;
}

SYSTEM_STATUS PAN_UTILS_MakeCSV(char* str, size_t size, const PAN_TaggedData* data, size_t num_items)
{
    PANOS_DECLARE_FUNCTION("PAN_UTILS_MakeCSV");
	size_t i = 0U;
	int bufSizeLeft = size;
	char * pWrite = str;
	static char bufDate[40];
        str[0] = '\0';
	for (i = 0U; i < num_items; i++)
	{
		if (data[i].val.ds.int32 == 0)
		{
			continue;
		}
		if (i > 0U)
		{
			writeChar(&pWrite, ',', &bufSizeLeft);
		}
		switch (data[i].val.dt)
		{
			case PAN_DATATYPE_int32: snprintf(pWrite, bufSizeLeft, "%s=%d", data[i].tag, data[i].val.ds.int32); break;
			case PAN_DATATYPE_uint32: snprintf(pWrite, bufSizeLeft, "%s=%u", data[i].tag, data[i].val.ds.uint32); break;
			case PAN_DATATYPE_dateTime:
				(void) strftime(bufDate, sizeof(bufDate), DATE_FORMAT, gmtime(&(data[i].val.ds.dateTime)));
				snprintf(pWrite, bufSizeLeft, "%s=%s", data[i].tag, bufDate); break;
			case PAN_DATATYPE_string:
			case PAN_DATATYPE_hexbinary:
			case PAN_DATATYPE_panEnum:
					{
						const char* tmp;
						tmp = (data[i].val.dt==PAN_DATATYPE_panEnum)? DCF_Enum2Str(data[i].val.ds.panEnum) : data[i].val.ds.string.buf;
						snprintf(pWrite, bufSizeLeft, "%s=\"", data[i].tag);
						movePtr(&pWrite, &bufSizeLeft);
						while (*tmp!=0)
						{
							writeChar(&pWrite, *tmp, &bufSizeLeft);
							if (*tmp=='\"')
							{
								writeChar(&pWrite, '\"', &bufSizeLeft);
							}
							tmp++;
						}
						writeChar(&pWrite, '\"', &bufSizeLeft);
						*pWrite=0;
						break;
					}
			default: PANOS_LOG_ASSERT(0); break;
		}
		movePtr(&pWrite, &bufSizeLeft);
	}
	return PAN_STATUS_OK;
}

void panParamString2Hex(char* out16, const void* in256, uint32_t len)
{
	static char string2Hex[] = {'0','1','2','3','4','5','6','7','8','9','a','b','c','d','e','f'};
	uint32_t i=0U;
	static const int base = 16;
	const unsigned char* uin256 = (const unsigned char*) in256;
	PANOS_DECLARE_FUNCTION("panParamString2Hex");
	if ((in256==NULL) || (out16==NULL))
	{
		PANOS_LOG_ERROR("!!! string not initialized!");
		return;
	}
	for (i=0U;i<len;i++)
	{
		*out16 = string2Hex[uin256[i]/base];
		++out16;
		*out16 = string2Hex[uin256[i]%base];
		++out16;
	}
	*out16='\0';
}

const char* PAN_LOOKUP_Get(lookup_t lookupObject, uint32_t key)
{
	const char* rv="";	
	uint32_t i;
	for (i=0U; i < lookupObject.len; ++i)
	{
		if (lookupObject.table[i].key == key)
		{
			rv = lookupObject.table[i].value;
			break;
		}
	}
	return rv;
}

uint32_t PAN_LOOKUP_GetKey(lookup_t lookupObject, const char* value, uint32_t defaultKey)
{
	uint32_t i;
	uint32_t rv = defaultKey;
	for (i=0U; i<lookupObject.len; ++i)
	{
		if (strcmp(lookupObject.table[i].value, value) == 0)
		{
			rv = lookupObject.table[i].key;
			break;
		}
	}
	return rv;
}



