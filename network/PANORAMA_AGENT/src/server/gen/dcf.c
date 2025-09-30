/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/
/*
	Data Collection Framework API implementation
*/

#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* For Linux's string.h */
#endif

#include <string.h>
#include <sys/types.h>
#include <semaphore.h>
#include <stdio.h>


#include "dcf.h"
#include "pan_common.h"

#include "pan_mt.h"
#include "pan_main.h"
#include "pan_conf.h"
#include "pan_utils.h"
#include "pan_db.h"
#include "rpa_man.h"

#include "libpan.h"
#include "pan_params.h"

#define PAN_PARAM_STR_MAX_LEN (100U)

static bool hasValChangeTrap(const PAN_PARAM_LOC *paramLoc);
static bool isValidType(PAN_DATATYPE_t type);

/************************************************************************/
/* Definitions and variables											*/
/************************************************************************/

PAN_DataSource* dsArray;
uint32_t numDataSources;
PAN_PARAM_METADATA*** paramsMD;
bool initComplete;

/************************************************************************/
/* Traps																*/
/* Assumptions:															*/
/* 1. Parameter is bound to one trap (listener/threshold)				*/
/* 2. No indexes in use													*/
/************************************************************************/

#define DCF_MAX_INSTANCE_INDEXES (4U)

#define DCF_MAX_TRAPS (10U)
static DCF_TRAP_CB	trapList[DCF_MAX_TRAPS];

#define DCF_MAX_VAL_CHANGE_LISTENERS (20U)
static struct DCF_VAL_CHANGE_LISTENERS{
	struct {
		DCF_TRAP_h		trapH;
		PAN_PARAM_LOC	paramLoc;
	} entries[DCF_MAX_VAL_CHANGE_LISTENERS];
	uint32_t size;
	uint32_t capacity;
} dcfValChangeListeners = { .size= 0U, .capacity = DCF_MAX_VAL_CHANGE_LISTENERS };

typedef struct DCF_TRAP_EVENT_DATA_Tag{
	DCF_TRAP_EVENT_t type;
	PAN_PARAM_LOC paramLoc;
	PAN_PARAM_VAL val;
} DCF_TRAP_EVENT_DATA;

static DCF_TRAP_EVENT_DATA currentTrapEvent;


/* The following struct is used to keep original values before setting new
 * values. */
typedef struct PAN_PARAM_VAL_LIST_TAG {
	struct PAN_PARAM_VAL_LIST_TAG *next;
	PAN_PARAM param;
	PAN_PARAM_IVECTOR_t iVec;
	PAN_ABSTRACT_DATA  aData;
} PAN_PARAM_VAL_LIST;

typedef struct DCF_SET_TRANSACTION_DATA_TAG
{
	SYSTEM_STATUS lastStat;
	char lastError[PAN_PARAM_MAX_STRLEN];
	bool isBegan;
	PAN_PARAM_VAL_LIST *old_values;
	bool dsInTransaction[PAN_GROUP_LAST];
} DCF_SET_TRANSACTION_DATA;

static DCF_SET_TRANSACTION_DATA dcfTransactData;
bool dsTransactionByDCF[PAN_GROUP_LAST];

#define E_TRANSACTION_FAILED(transData,errMsg,errArgs...) do{ \
	if (!IS_OK( (transData).lastStat )){ \
	snprintf( (transData).lastError ,sizeof( (transData).lastError) ,(errMsg), ##errArgs ); \
		PANOS_LOG_ERROR("%s", (transData).lastError );\
		E_GO; \
	}}while(0)

#ifdef PAN_SNMP
static bool autoPulling = false;
/************************************************************************/
/* Comparators														  */
/************************************************************************/

#define DCF_REL_GREATER		(0x1U)
#define DCF_REL_EQUAL		(0x2U)
#define DCF_REL_SMALLER		(0x4U)

/* Prototype of value comparator. Return values:
	DCF_REL_GREATER	if pValL > pValR
	DCF_REL_EQUAL	if pValL = pValR
	DCF_REL_SMALLER	if pValL < pValR
*/
typedef uint32_t (*DCF_COMPARATOR)(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR);

/* specific comparators by type */
static uint32_t uintCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR);
static uint32_t intCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR);
/* bool comparator TRUE > FALSE */
static uint32_t boolCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR);
/* string comparator if strings different DCF_REL_GREATER|DCF_REL_SMALLER is returned */
static uint32_t strCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR);

/************************************************************************/
/* thresholds															*/
/************************************************************************/

#define DCF_MAX_PAN_THRESHOLDS (20U)
static struct DCF_PAN_THRESHOLD_LIST{
	struct DCF_PAN_THRESHOLD_LIST_ENTRY{
		DCF_TRAP_h trapH;
		PAN_PARAM_LOC paramLoc;
		uint32_t expectedRel;
		DCF_COMPARATOR comparator;
		PAN_PARAM_VAL expectedVal;
	} entries[DCF_MAX_PAN_THRESHOLDS];
	uint32_t size;
	uint32_t capacity;
} dcfPanThresholdList = { .size= 0U, .capacity = DCF_MAX_PAN_THRESHOLDS };

#define DCF_MAX_DRIVER_THRESHLDS (10U)
static struct DRIVER_THRESHOLD_TRAPS{
	struct DRIVER_THRESHOLD_TRAPS_ENTRY{
		DCF_TRAP_h trapH;
		PAN_PARAM_LOC paramLoc;
	} entries[DCF_MAX_DRIVER_THRESHLDS];
	uint32_t size;
	uint32_t capacity;
} driverThresholdTraps = { .size = 0U, .capacity = DCF_MAX_DRIVER_THRESHLDS };
#endif /*PAN_SNMP*/
#define VAL_2_STR_MAX (5)
#define VAL_2_STR_LEN (20)
/************************************************************************/
/* Private funcs declarations and bodies								*/
/************************************************************************/

/* List handling */
/* verify that list has enough room for addition of one item */
#define LIST_VERIFY_ADD(l) E_SET((l).size < (l).capacity, stat, PAN_STATUS_FAILURE)
/* accessor to the next item to be added in a list */
#define LIST_ADDED_ENTRY(l) (l).entries[(l).size]
/* increase list size by one */
#define LIST_ADD_ENTRY(l) ((l).size)++
/* remove item from list */
#define LIST_REMOVE_ITEM(l, i) ((l).size)--; (l).entries[(i)] = (l).entries[(l).size]

static void mwTrapEvent(void *data);
static void triggerTrap(DCF_TRAP_h trapH, const DCF_TRAP_EVENT_DATA *pEventData);
static void getParamTypeAndIndexes(const char* strParamName, int32_t* indexCounter, PAN_DATATYPE_t* paramType);
static void oldParamVal_Store(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL paramVal);
static void oldParamVal_Free(bool unset);
#ifdef PAN_SNMP /* As long we don't have thresholds in TR069 */
static SYSTEM_STATUS addPanThreshold(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pVal);
static void checkThresholds(void);
static void pullSession(void *data);
#endif /*PAN_SNMP*/

char* DCF_Val2Str(PAN_PARAM param, const PAN_PARAM_VAL *pVal)
{

	static char str[VAL_2_STR_MAX * VAL_2_STR_LEN];
	static int strI = 0;

	char *rv = &str[VAL_2_STR_LEN * strI];
	strI = (strI + 1)%VAL_2_STR_MAX;

	switch(DCF_GetParamType(param, true))
	{
	case PAN_DATATYPE_uint32:
                snprintf(rv, VAL_2_STR_LEN, "%u", pVal->uint32);
		break;
	case PAN_DATATYPE_int32:
            snprintf(rv, VAL_2_STR_LEN, "%ld", (long int)pVal->int32);
		break;
	case PAN_DATATYPE_boolean:
		snprintf(rv, VAL_2_STR_LEN, "%s", (pVal->boolean ? "TRUE" : "FALSE"));
		break;
	case PAN_DATATYPE_string:
		rv = pVal->string.buf;
		break;
	case PAN_DATATYPE_dateTime:
		snprintf(rv, VAL_2_STR_LEN, "%lu", pVal->dateTime);
		break;
	case PAN_DATATYPE_panEnum:
            snprintf(rv, VAL_2_STR_LEN, "%s", DCF_Enum2Str(pVal->panEnum));
		break;
	default:
		snprintf(str, VAL_2_STR_LEN, "ERROR unknown type");
		break;
	}

	return rv;
}


const char* DCF_Enum2Str(PAN_ENUM panEnum)
{
	PANOS_DECLARE_FUNCTION("DCF_Enum2Str");

	E_AB_CND(panEnum <= dcfEnumValueDataTable.numRows);
	return dcfEnumValueDataTable.rows[panEnum].value;

E_EXIT:
	return "";
}
/** @brief Returns the enum of the specified enum value (string) of a parameter
	@param[in] str - the value of the parameter
	@param[in] panEnum - Enum ID
	@retval the enum ID of that value, or PAN_ENUM_NULL if not found
*/
PAN_ENUM DCF_Str2Enum(PAN_PARAM param, const char* str)
{
	const char* val1;
	PAN_ENUM enum1;
	for (enum1=DCF_Param2Enum(param); enum1>PAN_ENUM_NULL && enum1 <= dcfEnumValueDataTable.numRows && dcfEnumValueDataTable.rows[enum1].param == param; ++enum1)
	{
		val1=dcfEnumValueDataTable.rows[enum1].value;
		if (strncmp(val1,str,strlen(val1)+1u)==0)
		{
			return dcfEnumValueDataTable.rows[enum1].pan_enum;
		}
	}
	return PAN_ENUM_NULL;
}



PAN_ENUM DCF_Param2Enum(PAN_PARAM param)
{
	int i;
	for (i=0;i<dcfEnumValueDataTable.numRows;++i)
	{
		if(dcfParam2EnumTable.rows[i].param == param)
		{
			return dcfParam2EnumTable.rows[i].pan_enum;
		}
	}
	return PAN_ENUM_NULL;
}

static void mwTrapEvent(void *data)
{
	DCF_TRAP_EVENT_DATA eventData;
	uint32_t i;
	DCF_TRAP_h trapH = DCF_TRAP_NULL;

	PANOS_DECLARE_FUNCTION("mwTrapEvent");
	PAN_DATATYPE_t paramType;
	(void)memcpy(&eventData, data, sizeof(eventData));

	switch(eventData.type)
	{
#ifdef PAN_SNMP
	case DCF_TRAP_EVENT_TYPE_THRESHOLD:
		for (i = 0U ; i < driverThresholdTraps.size ; i++)
		{
                    if(PAN_UTIL_CompareParamLoc(&eventData.paramLoc, &driverThresholdTraps.entries[i].paramLoc) == 0)
                    {
			trapH = driverThresholdTraps.entries[i].trapH;
			PANOS_LOG_INFO("MW threshold param=%s handled by trapH=%u",
							  DCF_GetParamName(eventData.paramLoc.param), trapH);
			triggerTrap(trapH, &eventData);
                    }
		}
		break;
#endif /*PAN_SNMP*/
	case DCF_TRAP_EVENT_TYPE_VAL_CHANGE:
		for (i = 0U ; i < dcfValChangeListeners.size ; i++)
		{
		if(PAN_UTIL_CompareParamLoc(&eventData.paramLoc, &dcfValChangeListeners.entries[i].paramLoc) == 0)
		{
			trapH = dcfValChangeListeners.entries[i].trapH;
			PANOS_LOG_INFO("MW value change param=%s handled by trapH=%u",
							  DCF_GetParamName(eventData.paramLoc.param), trapH);
			triggerTrap(trapH, &eventData);
		}
		}
		break;

	default:
		PANOS_LOG_ERROR("unexpected event type=%u", eventData.type);
			break;
	}

	paramType = DCF_GetParamType(eventData.paramLoc.param, true);
	if (paramType == PAN_DATATYPE_string)
	{
		PANOS_VFree(eventData.val.string.buf);
	}
	return;
}

static void triggerTrap(DCF_TRAP_h trapH, const DCF_TRAP_EVENT_DATA *pEventData)
{
	uint32_t trapI = trapH - 1U;
	PANOS_DECLARE_FUNCTION("triggerTrap");

	if((trapH == DCF_TRAP_NULL) || (trapList[trapI] == NULL))
	{
		PANOS_LOG_ERROR("trapH=%u is NULL or cb is NULL", trapH);
	}
	else
	{
		currentTrapEvent = *pEventData;
		PANOS_LOG_INFO("calling trapH=%u", trapH);
		trapList[trapI](trapH, ((DCF_TRAP_EVENT_h)1U) ); /* currently, we save only 1 handle at currentTrapEvent,
														 therefore, the handle is unused, and not need to be generated */
	}
}

#ifdef PAN_SNMP
static uint32_t uintCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR)
{
	uint32_t rv;

	if(pValL->uint32 > pValR->uint32)
	{
		rv = DCF_REL_GREATER;
	}
	else if(pValL->uint32 < pValR->uint32)
	{
		rv = DCF_REL_SMALLER;
	}
	else
	{
		rv = DCF_REL_EQUAL;
	}

	return rv;
}

static uint32_t intCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR)
{
	uint32_t rv;

	if(pValL->int32 > pValR->int32)
	{
		rv = DCF_REL_GREATER;
	}
	else if(pValL->int32 < pValR->int32)
	{
		rv = DCF_REL_SMALLER;
	}
	else
	{
		rv = DCF_REL_EQUAL;
	}

	return rv;
}

static uint32_t boolCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR)
{
	PAN_PARAM_VAL lVal, rVal;

	/* normalize values */
	lVal.int32 = pValL->boolean ? 1 : 0;
	rVal.int32 = pValR->boolean ? 1 : 0;

	return intCompare(&lVal, &rVal);
}

static uint32_t strCompare(const PAN_PARAM_VAL *pValL, const PAN_PARAM_VAL *pValR)
{
	uint32_t rv = DCF_REL_EQUAL;

	if(strcmp(pValL->string.buf, pValR->string))
	{
		rv = DCF_REL_GREATER|DCF_REL_SMALLER;
	}

	return rv;
}

static SYSTEM_STATUS addPanThreshold(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PANMW_RELATION relation, const PAN_PARAM_VAL* pVal)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;

	PANOS_DECLARE_FUNCTION("addPanThreshold");

	LIST_VERIFY_ADD(dcfPanThresholdList);

	E_SET((DCF_GetParamType(param, true) != PAN_DATATYPE_string),
		  stat, PAN_STATUS_FAILURE);

	PANOS_LOG_INFO("threshold on param=%s rel=%d is implemented by PAN bound to trapH=%u",
					  DCF_GetParamName(param), relation, trapH);

	LIST_ADDED_ENTRY(dcfPanThresholdList).trapH = trapH;
	PAN_UTIL_InitParamLoc(&LIST_ADDED_ENTRY(dcfPanThresholdList).paramLoc, param, iVec);
	LIST_ADDED_ENTRY(dcfPanThresholdList).expectedVal = *pVal;

	switch(relation)
	{
	case PANMW_RELATION_EQ:
		LIST_ADDED_ENTRY(dcfPanThresholdList).expectedRel = DCF_REL_EQUAL;
		break;
	case PANMW_RELATION_NE:
		LIST_ADDED_ENTRY(dcfPanThresholdList).expectedRel = DCF_REL_GREATER|DCF_REL_SMALLER;
		break;
	case PANMW_RELATION_GT:
		LIST_ADDED_ENTRY(dcfPanThresholdList).expectedRel = DCF_REL_GREATER;
		break;
	case PANMW_RELATION_LT:
		LIST_ADDED_ENTRY(dcfPanThresholdList).expectedRel = DCF_REL_SMALLER;
		break;
	case PANMW_RELATION_GE:
		LIST_ADDED_ENTRY(dcfPanThresholdList).expectedRel = DCF_REL_GREATER|DCF_REL_EQUAL;
		break;
	case PANMW_RELATION_LE:
		LIST_ADDED_ENTRY(dcfPanThresholdList).expectedRel = DCF_REL_SMALLER|DCF_REL_EQUAL;
		break;
	default:
		PANOS_LOG_ERROR("param=%s unknown relation=%u", DCF_GetParamName(param), relation);
		stat = PAN_STATUS_FAILURE;
		E_GO_ERR("");
	}

	switch(DCF_GetParamType(param, true))
	{
	case PAN_DATATYPE_uint32:
	case PAN_DATATYPE_panEnum: /* usually only used for EQ/NE */
		LIST_ADDED_ENTRY(dcfPanThresholdList).comparator = uintCompare;
		break;
	case PAN_DATATYPE_int32:
		LIST_ADDED_ENTRY(dcfPanThresholdList).comparator = intCompare;
		break;
	case PAN_DATATYPE_boolean:
		LIST_ADDED_ENTRY(dcfPanThresholdList).comparator = boolCompare;
		break;
	case PAN_DATATYPE_string:
		LIST_ADDED_ENTRY(dcfPanThresholdList).comparator = strCompare;
		break;
	default:
		PANOS_LOG_ERROR("param=%s unknown type=%u", DCF_GetParamName(param), DCF_GetParamType(param, false));
		stat = PAN_STATUS_FAILURE;
		E_GO_ERR("");
	}

	LIST_ADD_ENTRY(dcfPanThresholdList);

	stat = PAN_STATUS_OK;

E_EXIT:

	return stat;
}

static void checkThresholds(void)
{
	uint32_t thresholdI, trapI;
	DCF_TRAP_h toTrigger[DCF_MAX_TRAPS] = {DCF_TRAP_NULL};
	PAN_PARAM params[DCF_MAX_TRAPS] = {PAN_PARAM_NULL};
	uint32_t numTraps = 0U;
	PAN_PARAM_VAL val;
	struct DCF_PAN_THRESHOLD_LIST_ENTRY *pThreshold;
	uint32_t cmpRes;
	DCF_TRAP_EVENT_DATA eventData;

	PANOS_DECLARE_FUNCTION("checkThresholds");

	for (thresholdI = 0U ; thresholdI < dcfPanThresholdList.size ; thresholdI++)
	{
		pThreshold = &(dcfPanThresholdList.entries[thresholdI]);
		for (trapI = 0U ; trapI < numTraps ; trapI++)
		{
			if(pThreshold->trapH == toTrigger[trapI])
			{
				break;
			}
		}

		if(trapI < numTraps)
		{
			/* trap already marked for trigger - cont to next */
			continue;
		}

		if(PAN_STATUS_OK != DCF_GetParamVal(pThreshold->paramLoc.param, pThreshold->paramLoc.indexes, &val))
		{
			PANOS_LOG_WARN("DCF_GetParamVal failed for %s", DCF_GetParamName(pThreshold->paramLoc.param));
			continue;
		}

		cmpRes = pThreshold->comparator(&val, &(pThreshold->expectedVal));

		if((pThreshold->expectedRel & cmpRes) != 0U)
		{
			PANOS_LOG_INFO("threshold on param=%s expectedRel=0x%x expectedVal=%s actualVal=%s actualRel=0x%x",
							  DCF_GetParamName(pThreshold->paramLoc.param), pThreshold->expectedRel,
							  DCF_Val2Str(pThreshold->paramLoc.param, &(pThreshold->expectedVal)),
							  DCF_Val2Str(pThreshold->paramLoc.param, &val), cmpRes);
			toTrigger[numTraps] = pThreshold->trapH;
			params[numTraps] = pThreshold->paramLoc.param;
			numTraps++;
		}
	}

	eventData.type = DCF_TRAP_EVENT_TYPE_THRESHOLD;

	for (trapI = 0U ; trapI < numTraps ; trapI++)
	{
		eventData.paramLoc = PAN_PARAM_LOC_INITIALIZER;
		eventData.paramLoc.param = params[trapI];
		triggerTrap(toTrigger[trapI], &eventData);
	}
}

static void pullSession(void *data)
{
	uint32_t pullInterval = 0U;
	PAN_MT_DELAYED_CALL_H delayedCallH;
	PANOS_DECLARE_FUNCTION("pullSession");
	checkThresholds();
	if(pullInterval)
	{
		(void)PAN_MT_DelayedCallByRef(pullSession, NULL, 1000U*pullInterval, &delayedCallH);
	}
}
#endif /*PAN_SNMP*/
char* param2str(PAN_PARAM param, const int32_t vector[], uint32_t dimension)
{
	static char rv[128];
	int i;
	int numIndexes = DCF_GetParamNumInstanceIndexes(param);
	char *pWrite;
        int bufSizeLeft = sizeof(rv);

	pWrite = rv;
	snprintf(pWrite, bufSizeLeft, "param=%s[%d] indexes=[", DCF_GetParamName(param), param);
        movePtr(&pWrite, &bufSizeLeft);
	if (NULL==vector)
	{
            snprintf(pWrite, bufSizeLeft, "NULL]");
            movePtr(&pWrite, &bufSizeLeft);
	}
	else
	{
		for(i = 0 ; i < numIndexes && i<dimension; i++)
                {
                    if(i > 0)
                    {
                        snprintf(pWrite, bufSizeLeft, ", ");
                        movePtr(&pWrite, &bufSizeLeft);
                    }
                    snprintf(pWrite, bufSizeLeft, "%ld", (long int)vector[i]);
                    movePtr(&pWrite, &bufSizeLeft);
                }
                snprintf(pWrite, bufSizeLeft, "]");
                movePtr(&pWrite, &bufSizeLeft);
	}
	return rv;
}

/************************************************************************/
/* Public															   */
/************************************************************************/
SYSTEM_STATUS DCF_Init(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	unsigned int i;
	PANOS_DECLARE_FUNCTION("DCF_Init");
	(void)memset(trapList, 0, sizeof(trapList));

	PANOS_LOG_FN_ENTRY();

	numDataSources=0U;

	for (i = 0U ; i < g_panParamMetadataTable.numRows ; i++)
	{
		if(PARAM_2_DS_ID(g_panParamMetadataTable.rows[i].param) > numDataSources)
		{
			numDataSources = PARAM_2_DS_ID(g_panParamMetadataTable.rows[i].param);
		}
	}

	numDataSources++;

	paramsMD = (PAN_PARAM_METADATA***)PANOS_CAlloc(numDataSources, sizeof(PAN_PARAM_METADATA**));
	E_SET(paramsMD != NULL, stat, PAN_STATUS_FAILURE);

	for (i = 0U ; i < numDataSources ; i++)
	{
		uint32_t j;
		uint32_t maxParamId = 0U;
		for (j = 0U ; j < g_panParamMetadataTable.numRows ; j++)
		{
			if(g_panParamMetadataTable.rows[j].param > maxParamId && PARAM_2_DS_ID(g_panParamMetadataTable.rows[j].param)==i)
			{
				maxParamId = g_panParamMetadataTable.rows[j].param;
                PANOS_LOG_INFO("DCF INIT maxParamId: %d, param %s DSID %d", maxParamId, g_panParamMetadataTable.rows[j].name, PARAM_2_DS_ID(g_panParamMetadataTable.rows[j].param));
			}
		}
		E_SET(maxParamId>0U, stat, PAN_STATUS_FAILURE);
		paramsMD[i] = (PAN_PARAM_METADATA**)PANOS_CAlloc(1+(maxParamId & DCF_PARAM_ID_MASK), sizeof(PAN_PARAM_METADATA*));
		E_SET(paramsMD[i] != NULL, stat, PAN_STATUS_FAILURE);
	}
	for (i = 0U ; i < g_panParamMetadataTable.numRows ; i++)
	{
            if (!isValidType(g_panParamMetadataTable.rows[i].paramType))
            {
                getParamTypeAndIndexes(g_panParamMetadataTable.rows[i].name, &(g_panParamMetadataTable.rows[i].numInstanceIndexes), &(g_panParamMetadataTable.rows[i].paramType));
                PANOS_LOG_INFO("Type and Index from PAN_PARAM param %s, num instances %d, paramType %d", g_panParamMetadataTable.rows[i].name, g_panParamMetadataTable.rows[i].numInstanceIndexes, g_panParamMetadataTable.rows[i].paramType);
            }
            else
            {
                PANOS_LOG_INFO("Type and Index from Param Str Name param %s, num instances %d, paramType %d", g_panParamMetadataTable.rows[i].name, g_panParamMetadataTable.rows[i].numInstanceIndexes, g_panParamMetadataTable.rows[i].paramType);
            }
            PARAM_2_PARAM_MD(g_panParamMetadataTable.rows[i].param) = &(g_panParamMetadataTable.rows[i]);
	}

	dsArray = PANOS_CAlloc(1+numDataSources, sizeof(PAN_DataSource));

	stat = PAN_STATUS_OK;
E_EXIT:
	return stat;
}

static bool isValidType(PAN_DATATYPE_t type)
{
    return ((type > PAN_DATATYPE_null) && (type < PAN_DATATYPE_last)) ? true:false;
}

static bool allInitialized(void)
{
	int i;
        bool ret = true;
	for (i=0; i <numDataSources; i++)
	{
		if (dsArray[i]==NULL)
		{
			ret=false;
		}
	}
        initComplete = ret;
	return ret;
}


typedef struct {
	PAN_PARAM_GROUP group;
        PAN_DataSource ds;
} group_and_sem;

static SYSTEM_STATUS PAN_RegisterDataSource_int(void* data)
{
	PAN_STAT stat = PAN_STATUS_OK;
        group_and_sem gs;
	PANOS_DECLARE_FUNCTION("PAN_RegisterDataSource_int");
        memcpy(&gs,data,sizeof(gs));
	PANOS_LOG_INFO("Registring DS %d/%d, group %d, name %s", gs.ds, numDataSources, gs.group, DCF_groupId2Name(gs.group));
	E_SET(gs.group < numDataSources, stat, PAN_STATUS_FAILURE);
	dsArray[gs.group]=gs.ds;
	dsTransactionByDCF[gs.group] =
		((gs.ds->beginSetSession==NULL || gs.ds->rollbackSetSession==NULL || gs.ds->commitSetSession==NULL) ) ? true : false;
	if (allInitialized())
	{
		RPA_MAN_Init();
	}
E_EXIT:
	return stat;
}


static SYSTEM_STATUS PAN_UnregisterDataSource_int(void *data)
{
	group_and_sem gs;
	memcpy(&gs, data, sizeof(gs));
	if (initComplete)
	{
		RPA_MAN_Term();
                initComplete = false;
	}
	return PAN_STATUS_OK;
}


void PAN_UnregisterDataSource(PAN_PARAM_GROUP paramGroup)
{
        group_and_sem gs = {.group=paramGroup, .ds = 0};
	PANOS_DECLARE_FUNCTION("PAN_UnregisterDataSource");
	E_CND(paramGroup < numDataSources);
	PAN_MT_Deasnychronize(PAN_UnregisterDataSource_int, &gs);
E_EXIT:
	return;
}

PAN_STAT PAN_RegisterDataSource(PAN_PARAM_GROUP paramGroup, PAN_DataSource ds)
{
    group_and_sem gs = {.group=paramGroup,.ds=ds};
	SYSTEM_STATUS stat =PAN_STATUS_FAILURE;
	PANOS_DECLARE_FUNCTION("PAN_UnregisterDataSource");
	E_CND(paramGroup < numDataSources);
	stat = PAN_MT_Deasnychronize(PAN_RegisterDataSource_int, &gs);
E_EXIT:
	return stat;
}

void DCF_Term(void)
{
	int i;

	for (i = 0 ; i < numDataSources ; i++)
	{
		PANOS_VZFree(paramsMD[i]);
		}

	PANOS_VZFree(paramsMD);
        for (i=0; i<numDataSources; i++)
        {
            	dsArray[i]=NULL;
        }

	PANOS_VFree(dsArray);
}
#ifdef PAN_SNMP
SYSTEM_STATUS DCF_DisableAutoPulling(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("DCF_DisableAutoPulling");

	if(autoPulling)
	{
		PANOS_LOG_INFO("turning auto pulling OFF");
		autoPulling = false;
	}
	else
	{
		PANOS_LOG_INFO("auto pulling already turned OFF");
	}

	return stat;
}

SYSTEM_STATUS DCF_EnableAutoPulling(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("DCF_EnableAutoPulling");

	if(autoPulling)
	{
		PANOS_LOG_INFO("auto pulling already turned ON");
	}
	else
	{
		PANOS_LOG_INFO("turning auto pulling ON");
		autoPulling = true;
		(void)PAN_MT_CallByRef(pullSession, NULL);
	}

	return stat;
}
#endif

SYSTEM_STATUS DCF_GetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{


	PAN_ABSTRACT_DATA aData = PAN_UTIL_aDATA_INITIALIZER;
	SYSTEM_STATUS ret;
        PAN_PARAM_VAL origParamVal  = *pParamVal;
	PANOS_DECLARE_FUNCTION("DCF_GetParamVal");
	PANOS_LOG_ASSERT(NULL != PARAM_2_DS(param));

	aData = PANDB_GetCachedParam(param, iVec);
	if (PAN_DATATYPE_string==aData.dt)
	{
		strncpy_safe(pParamVal->string.buf, aData.ds.string.buf, PAN_PARAM_MAX_STRLEN);
		PAN_UTIL_aData_free(&aData);
		ret = PAN_STATUS_OK;
	}
	else if (aData.dt!=PAN_DATATYPE_null)
	{
		*pParamVal = aData.ds;
		ret = PAN_STATUS_OK;
	}
	else
	{
                PANOS_LOG_INFO("Dispatching param: %d, ds %d", param, PARAM_2_DS_ID(param));
		ret = PARAM_2_DS(param)->getParamVal(PARAM_2_DS(param), param, iVec, pParamVal);
                if((PAN_DATATYPE_string == DCF_GetParamType(param,true)) && (origParamVal.string.buf != pParamVal->string.buf))
                {
                    strncpy_safe(origParamVal.string.buf, pParamVal->string.buf, origParamVal.string.len);
                    origParamVal.string.buf[origParamVal.string.len - 1] = '\0';
                }
	}

	return ret==PAN_STAT_OK? PAN_STATUS_OK: ret;
}

SYSTEM_STATUS DCF_BeginSetSession(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("DCF_BeginSetSession");
	E_AB_SET(dcfTransactData.isBegan == false, stat, PAN_STATUS_FAILURE); /* Make sure transaction not already began! */
	dcfTransactData.lastStat = PAN_STATUS_OK;
	dcfTransactData.lastError[0] = '\0';
	dcfTransactData.isBegan = true;
	dcfTransactData.old_values = NULL;
	memset(dcfTransactData.dsInTransaction,0,sizeof(dcfTransactData.dsInTransaction));
E_EXIT:
	return stat;
}

SYSTEM_STATUS DCF_SetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
	PAN_DataSource ds = PARAM_2_DS(param);
	uint32_t dsID = PARAM_2_DS_ID(param);
	PANOS_DECLARE_FUNCTION("DCF_SetParamVal");
	PANOS_LOG_ASSERT(NULL != ds);
	E_AB_SET(NULL != ds, dcfTransactData.lastStat, PAN_STATUS_FAILURE);
	E_AB_SET(dcfTransactData.isBegan, dcfTransactData.lastStat, PAN_STATUS_FAILURE); /* Make sure transaction began! */

	if (!IS_OK(dcfTransactData.lastStat))
	{
		PANOS_LOG_INFO("Transaction already failed, ignoring SetParamVal request");
		E_GO;
	}
	if (dsTransactionByDCF[dsID])
	{
		static char strParam[PAN_PARAM_MAX_STRLEN];
		PAN_PARAM_VAL oldParamVal = {.string={.buf = strParam, .len = sizeof(strParam)}};
		if (SYSTEM_STATUS_IS_OK(DCF_GetParamVal(param, iVec, &oldParamVal)))
		{
			oldParamVal_Store(param,iVec, oldParamVal);
		}
	}
	else
	{
		if(!dcfTransactData.dsInTransaction[dsID])
		{
			PANOS_LOG_INFO("Initiating SetParamVal Transaction group:%d", dsID);
			dcfTransactData.lastStat = ds->beginSetSession(ds);
			E_TRANSACTION_FAILED(dcfTransactData,"Initiating SetParamVal Transaction GROUP:%d failed!",dsID);
			dcfTransactData.dsInTransaction[dsID] = true;
		}
	}
	dcfTransactData.lastStat = ds->setParamVal(ds, param, iVec, pParamVal);
	E_TRANSACTION_FAILED(dcfTransactData, "SetParamVal failed! param:%d val:%s", param, DCF_Val2Str(param,pParamVal) );
E_EXIT:
	return dcfTransactData.lastStat;
}

static void oldParamVal_Store(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL paramVal)
{
	PAN_ABSTRACT_DATA aDataConst;
	aDataConst.ds = paramVal;
	aDataConst.dt = DCF_GetParamType(param,false);
	PAN_PARAM_VAL_LIST *tmp = PANOS_CAlloc(sizeof(PAN_PARAM_VAL_LIST),1);
	PANOS_DECLARE_FUNCTION("oldParamVal_Store");

	E_CND(tmp);
	tmp->param=param;
	memcpy(tmp->iVec,iVec,sizeof(PAN_PARAM_IVECTOR_t));
	PAN_UTIL_aData_cpy(&tmp->aData, &aDataConst);
	tmp->next = dcfTransactData.old_values;
	dcfTransactData.old_values = tmp;
E_EXIT:
	return;
}
static void oldParamVal_Free(bool unset)
{
	PAN_DataSource ds;
	PAN_PARAM_VAL_LIST* tmp;
	while (dcfTransactData.old_values)
	{
		tmp = dcfTransactData.old_values;
		if (unset)
		{
			ds = PARAM_2_DS(tmp->param);
			ds->setParamVal(ds, tmp->param, tmp->iVec, &(tmp->aData.ds));
		}
		PAN_UTIL_aData_free(&(tmp->aData));
		dcfTransactData.old_values = tmp->next;
		PANOS_VFree(tmp);
	}
}

void DCF_RollbackSetSession(const char** errorMessage)
{
	PAN_DataSource ds;
	uint32_t dsID;
	PANOS_DECLARE_FUNCTION("DCF_RollbackSetSession");
	PANOS_LOG_INFO("Rollback SetParamVal Transaction");
	E_AB(dcfTransactData.isBegan);

	for (dsID=0;dsID<PAN_GROUP_LAST;++dsID)
	{
		ds = dsArray[dsID];
		if(dcfTransactData.dsInTransaction[dsID])
		{
			ds->rollbackSetSession(ds);
		}
	}
	oldParamVal_Free(true);
	*errorMessage = dcfTransactData.lastError;
	dcfTransactData.isBegan=false;
E_EXIT:
	return;
}

SYSTEM_STATUS DCF_CommitSetSession(const char** errorMessage)
{
	PAN_DataSource ds;
	uint32_t dsID;
	PANOS_DECLARE_FUNCTION("DCF_CommitSetSession");
	PANOS_LOG_ASSERT(dcfTransactData.isBegan);
	PANOS_LOG_INFO("Initiating SetParamVal Commint - temporary (phase 1/2)");
	for (dsID=0;dsID<PAN_GROUP_LAST;++dsID)
	{
		ds = dsArray[dsID];
		if(dcfTransactData.dsInTransaction[dsID])
		{
			dcfTransactData.lastStat = ds->commitSetSession(ds, false, dcfTransactData.lastError);
			E_TRANSACTION_FAILED(dcfTransactData,"Committing (phase 1/2) SetParamVal Transaction group:%d failed!",dsID);
		}
	}

	PANOS_LOG_INFO("Initiating SetParamVal Commint - permenant (phase 2/2)");
	for (dsID=0;dsID<PAN_GROUP_LAST;++dsID)
	{
		ds = dsArray[dsID];
		if(dcfTransactData.dsInTransaction[dsID])
		{
			dcfTransactData.lastStat = ds->commitSetSession(ds, true, dcfTransactData.lastError);
			if(!IS_OK(dcfTransactData.lastStat))
			{
				PANOS_LOG_WARN("Committing (phase 2/2) SetParamVal Transaction group:%d failed! errorMsg=%d",dsID, dcfTransactData.lastError);
				dcfTransactData.lastError[0]='\0'; /* Reset lastError, as when this function end, lastError should be "" */
			}
		}
	}
E_EXIT:
	if (SYSTEM_STATUS_IS_OK(dcfTransactData.lastStat))
	{
		oldParamVal_Free(false);
		dcfTransactData.isBegan = false;
		dcfTransactData.lastStat = PAN_STAT_OK;
	}
	else
	{
		DCF_RollbackSetSession(errorMessage);
	}
	return dcfTransactData.lastStat;
}


PAN_DATATYPE_t DCF_GetParamType(PAN_PARAM param, bool primitiveType)
{
	PAN_DATATYPE_t ret;
	PANOS_DECLARE_FUNCTION("DCF_GetParamType");
	PANOS_LOG_ASSERT(PARAM_2_PARAM_MD(param) != NULL);
	ret = PARAM_2_PARAM_MD(param)->paramType;
	if (primitiveType && PAN_DATATYPE_hexbinary==ret)
	{
		ret = PAN_DATATYPE_string;
	}
	return ret;
}

const char* DCF_GetParamName(PAN_PARAM param)
{
	static char rv[128];

	PANOS_DECLARE_FUNCTION("DCF_GetParamName");

	memset(rv, 0, sizeof(rv));

	if(PARAM_2_PARAM_MD(param) != NULL)
	{
		snprintf(rv , sizeof(rv), "%s", PARAM_2_PARAM_MD(param)->name);
		PANOS_LOG_ASSERT(strlen(PARAM_2_PARAM_MD(param)->name)<128u);
	}
	else
	{
        PANOS_LOG_WARN("Returning 'UNKNOWN' param");
		snprintf(rv, sizeof(rv), "UNKNOWN[%u]", param);
	}

	return rv;
}

int32_t DCF_GetParamNumInstanceIndexes(PAN_PARAM param)
{
	PANOS_DECLARE_FUNCTION("DCF_GetParamNumInstanceIndexes");
	PANOS_LOG_ASSERT(PARAM_2_PARAM_MD(param) != NULL);
	return PARAM_2_PARAM_MD(param)->numInstanceIndexes;
}

SYSTEM_STATUS DCF_GetNextParamIndex(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, int32_t dimension, uint32_t *idx)
{
	SYSTEM_STATUS stat=PAN_STATUS_OK;
	uint32_t in_idx = *idx;
	PANOS_DECLARE_FUNCTION("DCF_GetNextParamIndex");
        PANOS_LOG_INFO("PARAM2DSID: %d", PARAM_2_DS_ID(param));
	PANOS_LOG_ASSERT(NULL != PARAM_2_DS(param));
	PANOS_LOG_ASSERT(NULL != PARAM_2_DS(param)->getNextIndex);
	stat = PARAM_2_DS(param)->getNextIndex(PARAM_2_DS(param), param, iVec, dimension, idx);
	PANOS_LOG_INFO("%s dimension=%d, idx=%d->%d stat=%x",
			param2str(param, iVec, dimension), dimension, in_idx, *idx,stat);
	return SYSTEM_STATUS_IS_OK(stat) ? PAN_STATUS_OK : PAN_STATUS_FAILURE;
}

SYSTEM_STATUS DCF_GetParamIndexRange(PAN_PARAM param, int32_t dimension, uint32_t *pFirstIndex, uint32_t *pNumInstances)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PAN_PARAM_IVECTOR_t vec = PAN_PARAM_IVECTOR_INITIALIZER;
	PANOS_DECLARE_FUNCTION("DCF_GetParamIndexRange");
	*pFirstIndex = 0U;
	*pNumInstances=0U;

	stat=DCF_GetNextParamIndex(param, vec, dimension, pFirstIndex);
	if (SYSTEM_STATUS_IS_OK(stat) && *pFirstIndex!=0U)
	{
		uint32_t idx=*pFirstIndex;
		do {
			stat=DCF_GetNextParamIndex(param, vec, dimension, &idx);
			(*pNumInstances)++;
		} while (SYSTEM_STATUS_IS_OK(stat) && idx!=0U);
	}
	PANOS_LOG_INFO("%s dimension=%d, first=%d, count=%d, stat=%x",
		 param2str(param, vec, dimension), dimension, *pFirstIndex, *pNumInstances, stat);
	return stat;
}

SYSTEM_STATUS DCF_TRAP_New(DCF_TRAP_CB cb, DCF_TRAP_h *pTrapH)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	uint32_t i;

	PANOS_DECLARE_FUNCTION("DCF_TRAP_New");

	*pTrapH = DCF_TRAP_NULL;

	for (i = 0U ; i < DCF_MAX_TRAPS ; i++)
	{
		if(trapList[i] == NULL)
		{
			trapList[i] = cb;
			*pTrapH = i+1U;
			break;
		}
	}
	E_SET(DCF_MAX_TRAPS >= i, stat, PAN_STATUS_FAILURE);

E_EXIT:

	return stat;
}

void DCF_TRAP_Delete(DCF_TRAP_h trapH)
{
	PANOS_DECLARE_FUNCTION("DCF_TRAP_Delete");

	PANOS_LOG_INFO("trapH=%u", trapH);

	if((trapH == 0U) || (trapH > DCF_MAX_TRAPS))
	{
		PANOS_LOG_ERROR("illegal trapH=%u is ignored", trapH);
	}
	else
	{
		trapList[trapH - 1U] = NULL;
#ifdef PAN_SNMP
		DCF_TRAP_RemoveThresholdConstraint(trapH, PAN_PARAM_NULL, NULL);
#endif
		DCF_TRAP_RemoveValChangeListener(trapH, PAN_PARAM_NULL, NULL);
	}
}
#ifdef PAN_SNMP
SYSTEM_STATUS DCF_TRAP_AddThresholdConstraint(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec,
						  PANMW_RELATION relation, const PAN_PARAM_VAL* pVal)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	bool driverThresholdEnabled = false;
	PAN_PARAM_LOC paramLoc;
	uint32_t i;
	PANOS_DECLARE_FUNCTION("DCF_TRAP_AddThresholdConstraint");

	PAN_UTIL_InitParamLoc(&paramLoc, param, iVec);

	for (i = 0U ; i < driverThresholdTraps.size ; i++)
	{
		if(PAN_UTIL_CompareParamLoc(&paramLoc, &driverThresholdTraps.entries[i].paramLoc) == 0)
		{
			E_CND(trapH == driverThresholdTraps.entries[i].trapH);
			PANOS_LOG_INFO("driver threshold param=%s already registered with trapH=%u", DCF_GetParamName(param), trapH);
			break;
		}
	}
	if(i < driverThresholdTraps.size)
	{
		/* nothing */
	}
	else if(PANMW_STAT_OK == PANMW_P2M_EnableDriverThreshold(param,iVec, relation, pVal))
	{
		driverThresholdEnabled = true;
		PANOS_LOG_INFO("threshold on param=%s rel=%d is supported by MW bound to trapH=%u",
			DCF_GetParamName(param), relation, trapH);
		LIST_VERIFY_ADD(driverThresholdTraps);
		LIST_ADDED_ENTRY(driverThresholdTraps).trapH = trapH;
		LIST_ADDED_ENTRY(driverThresholdTraps).paramLoc = paramLoc;
		LIST_ADD_ENTRY(driverThresholdTraps);
	}
	else
	{
		stat = addPanThreshold(trapH, param, iVec, relation, pVal);
		E(stat);
	}

	stat = PAN_STATUS_OK;

E_EXIT:

	if(stat != PAN_STATUS_OK)
	{
		if(driverThresholdEnabled)
		{
			PANMW_P2M_DisableDriverThreshold(param,iVec);
		}
	}

	return stat;
}

void DCF_TRAP_RemoveThresholdConstraint(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	uint32_t i;
	PAN_PARAM_LOC paramLoc = PAN_PARAM_LOC_INITIALIZER;

	PANOS_DECLARE_FUNCTION("DCF_TRAP_RemoveThresholdConstraint");

	if(param == PAN_PARAM_NULL)
	{
		PANOS_LOG_INFO("removing all thresholds for trap=%u", trapH);
	}
	else
	{
		PAN_UTIL_InitParamLoc(&paramLoc, param, iVec);
	}

	i = 0U;
	while(i < driverThresholdTraps.size)
	{
		if((driverThresholdTraps.entries[i].trapH == trapH) &&
			((param == PAN_PARAM_NULL) ||
			(PAN_UTIL_CompareParamLoc(&paramLoc, &driverThresholdTraps.entries[i].paramLoc)==0)))
		{
			LIST_REMOVE_ITEM(driverThresholdTraps, i);
		}
		else
		{
			i++;
		}
	}
}
#endif
static bool hasValChangeTrap(const PAN_PARAM_LOC* paramLoc)
{
	uint32_t i;
	bool rv = false;
	for (i = 0U ; i < dcfValChangeListeners.size ; i++)
	{
		if(PAN_UTIL_CompareParamLoc(paramLoc, &dcfValChangeListeners.entries[i].paramLoc) == 0)
		{
			rv = true;
			break;
		}
	}
	return rv;
}

SYSTEM_STATUS DCF_TRAP_AddValChangeListener(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	uint32_t i;
	PAN_PARAM_LOC paramLoc;

	PANOS_DECLARE_FUNCTION("DCF_TRAP_AddValChangeListener");

	PAN_UTIL_InitParamLoc(&paramLoc, param, iVec);

	if (!hasValChangeTrap(&paramLoc))
	{
		E_SET(PARAM_2_DS(param)->enableValChangeNotification != NULL, stat, PAN_STATUS_FAILURE);
		stat = PARAM_2_DS(param)->enableValChangeNotification(PARAM_2_DS(param), param, iVec);
		E(stat);
	}

	PANOS_LOG_INFO("trapH=%u is adding listener on param %s", trapH, DCF_GetParamName(param));

	for (i = 0U ; i < dcfValChangeListeners.size ; i++)
	{
		int paramLocsCompareResult = PAN_UTIL_CompareParamLoc(&paramLoc, &dcfValChangeListeners.entries[i].paramLoc);
		if((trapH == dcfValChangeListeners.entries[i].trapH) &&
			(paramLocsCompareResult == 0))
		{
			PANOS_LOG_INFO("parameter is already registered with trap");
			break;
		}
	}

	if(i == dcfValChangeListeners.size)
	{
		LIST_VERIFY_ADD(dcfValChangeListeners);
		LIST_ADDED_ENTRY(dcfValChangeListeners).trapH = trapH;
		LIST_ADDED_ENTRY(dcfValChangeListeners).paramLoc = paramLoc;
		LIST_ADD_ENTRY(dcfValChangeListeners);
	}

	stat = PAN_STATUS_OK;

E_EXIT:

	return stat;
}

void DCF_TRAP_RemoveValChangeListener(DCF_TRAP_h trapH, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PAN_PARAM_LOC paramLoc = PAN_PARAM_LOC_INITIALIZER;
	uint32_t i;

	PANOS_DECLARE_FUNCTION("DCF_TRAP_RemoveValChangeListener");

	if(param == PAN_PARAM_NULL)
	{
		PANOS_LOG_INFO("removing all listeners for trap=%u", trapH);
	}
	else
	{
		PAN_UTIL_InitParamLoc(&paramLoc, param, iVec);
	}

	i = 0U;
	while(i < dcfValChangeListeners.size)
	{
		/* Remove only listeners for this trap. If param is NULL - remove them all, else remove only
		the one specified */
		int paramLocCompareResult = PAN_UTIL_CompareParamLoc(&paramLoc, &dcfValChangeListeners.entries[i].paramLoc);
		if((dcfValChangeListeners.entries[i].trapH == trapH) &&
			((param == PAN_PARAM_NULL) ||
			(paramLocCompareResult == 0)))
		{
			paramLoc = dcfValChangeListeners.entries[i].paramLoc;
			LIST_REMOVE_ITEM(dcfValChangeListeners, i);
			if (!hasValChangeTrap(&paramLoc))
			{
				PARAM_2_DS(paramLoc.param)->disableValChangeNotification(PARAM_2_DS(paramLoc.param), paramLoc.param, NULL);
			}

		}
		else
		{
			i++;
		}
	}
}

DCF_TRAP_EVENT_t DCF_TRAP_EVENT_GetType(DCF_TRAP_EVENT_h eventH)
{
	return currentTrapEvent.type;
}

PAN_PARAM DCF_TRAP_EVENT_GetParam(DCF_TRAP_EVENT_h eventH)
{
	return currentTrapEvent.paramLoc.param;
}

const PAN_PARAM_VAL* DCF_TRAP_EVENT_GetParamVal(DCF_TRAP_EVENT_h eventH)
{
	return &currentTrapEvent.val;
}

void PAN_NotifyValChanged(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_ABSTRACT_DATA* pVal)
{
    PANMW_M2P_NotifyValChanged(param, iVec, &(pVal->ds));
}
/************************************************************************/
/* PANMW Public														 */
/************************************************************************/
void PANMW_M2P_NotifyValChanged(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pNewVal)
{
	DCF_TRAP_EVENT_DATA trapData;
	int numInstanceIndexes;
	PANOS_DECLARE_FUNCTION("PANMW_M2P_NotifyValChanged");
	E_CND(g_init_flag);
	E_CND(pNewVal);
	E_CND(param);
	PAN_DATATYPE_t paramType = DCF_GetParamType(param, true);
	memset(&trapData, 0, sizeof(trapData));
	PANOS_LOG_INFO("[PAN_API::PANMW_M2P]PANMW_M2P_NotifyValChanged %s newVal=%s",
		 param2str(param, iVec, 4), DCF_Val2Str(param, pNewVal));
	trapData.type = DCF_TRAP_EVENT_TYPE_VAL_CHANGE;
	trapData.paramLoc = PAN_PARAM_LOC_INITIALIZER;
	trapData.paramLoc.param = param;
	numInstanceIndexes=DCF_GetParamNumInstanceIndexes(param);
	if(numInstanceIndexes>0)
	{
		E_CND(iVec);
		memcpy(trapData.paramLoc.indexes, iVec, ((unsigned)numInstanceIndexes)*sizeof(int32_t));
	}
	if (paramType == PAN_DATATYPE_string)
	{
		trapData.val.string.buf = PANOS_StrDup(pNewVal->string.buf);
	}
	else
	{
		trapData.val = *pNewVal;
	}
	(void)PAN_MT_CallByVal(mwTrapEvent, &trapData, sizeof(trapData));

E_EXIT:
	return;
}

void PANMW_M2P_NotifyDriverThresholdCrossed(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	DCF_TRAP_EVENT_DATA trapData;
	int numInstanceIndexes;
	PANOS_DECLARE_FUNCTION("PANMW_M2P_NotifyDriverThresholdCrossed");
	E_CND(g_init_flag);
	E_CND(param);
	trapData.type = DCF_TRAP_EVENT_TYPE_THRESHOLD;
	trapData.paramLoc = PAN_PARAM_LOC_INITIALIZER;
	trapData.paramLoc.param = param;
	numInstanceIndexes=DCF_GetParamNumInstanceIndexes(param);
	if(numInstanceIndexes>0)
	{
		E_CND(iVec);
		memcpy(trapData.paramLoc.indexes, iVec, ((uint32_t)numInstanceIndexes)*sizeof(int32_t));
	}
	(void)PAN_MT_CallByVal(mwTrapEvent, &trapData, sizeof(trapData));
E_EXIT:
	return;
}

static void getParamTypeAndIndexes(const char* strParamName, int32_t* indexCounter, PAN_DATATYPE_t* paramType)
{
	char* separator = "_";
	char* token;
	int i = 0;
	char strToParse[PAN_PARAM_STR_MAX_LEN];

	*indexCounter = 0;
	strncpy_safe(strToParse, strParamName, sizeof(strToParse));
	token = (char*)strtok(strToParse, separator);
	while (token != NULL)
	{
		i++;
		if (i == 3)
		{
			switch(*token)
			{
				case 'S':
					*paramType = PAN_DATATYPE_string;
					break;
				case 'U':
					*paramType = PAN_DATATYPE_uint32;
					break;
				case 'B':
					*paramType = PAN_DATATYPE_boolean;
					break;
				case 'I':
					*paramType = PAN_DATATYPE_int32;
					break;
				case 'D':
					*paramType = PAN_DATATYPE_dateTime;
					break;
				case 'H':
					*paramType = PAN_DATATYPE_hexbinary;
					break;
                                case 'E':
					*paramType = PAN_DATATYPE_panEnum;
					break;
				default:
					*paramType = PAN_DATATYPE_null;
					break;
			}
		}
		if ((*token =='i') && (strlen(token) == 1))
		{
			(*indexCounter)++;
		}
		token = (char*)strtok(NULL, separator);
	}
        }

const char * DCF_groupId2Name(PAN_GROUP_t groupId)
{
	uint32_t i;
	const char * rv="";
	for (i=0U; i<PAN_GROUP_LAST;++i)
	{
		if (panGroupNameTable[i].group == groupId)
		{
			rv = panGroupNameTable[i].name;
			break;
		}
	}
	return rv;
}




