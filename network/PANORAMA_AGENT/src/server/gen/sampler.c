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

#include <string.h>
#include "sampler.h"
#include "pan_common.h"
#include "pan_params.h"

#include "pan_mt.h"
#include "pan_db.h"
#include "pan_conf.h"

/* for the value of PAN_PARAM_D_PAN_DummyTimestamp */
#include "pan_params.h"

/* what triggers the sampler to perform a sample */
typedef enum _SAMPLE_TRIGGER_TYPE {
	SAMPLE_TRIGGER_TYPE_TIME_INTERVAL,
	SAMPLE_TRIGGER_TYPE_VAL_CHANGE,
} SAMPLE_TRIGGER_TYPE;

struct SAMPLER_t_Tag{
	   SAMPLE_TRIGGER_TYPE triggerType;
	   const SAMPLER_PARAM_TUPLE* schema;
	   SAMPLER_PARAM_TUPLE* expandedSchema;
	   PAN_PARAM_VAL** samples;
	   uint32_t* sampleErrMasks;
	   time_t* sampleTimeStamps;
	   char*** sampleStrVals;
	   uint32_t capacity;
	   uint32_t size;
	   uint32_t nextLine;
	   uint32_t interval;
	   uint32_t schemaSize;
	   uint32_t expandedSchemaSize;
           uint32_t loggingCounterOffset;
	   PAN_MT_DELAYED_CALL_H delayedCbH;
	   DCF_TRAP_h valChangeTrapH;	/* relevant only for val-change samplers */
	   SAMPLER_h handle;
    const char* name;
};

/*delayed call handle for reset interval function*/
static PAN_MT_DELAYED_CALL_H restoreLoggingIntervalH = PAN_MT_DELAYED_CALL_NULL;
static PAN_MT_DELAYED_CALL_H serializeSamplersTimer = PAN_MT_DELAYED_CALL_NULL;
extern void restoreLoggingInterval(void* data);
extern void notifyCounterChange(void* data);

typedef struct SAMPLER_t_Tag* SAMPLER_t;

#define SAMPLER_SCHEMA_MAX_NUM_OF_COLS  (32)

/* virtual PAN_PARAMs:
   these are 32 bits which are divided as follows -
   bits 31-28 : DCF data source
   bits 27-20 : sampler handle
   bits 19-16 : param type (e.g. single/average/min/max)
   bits 15-0  : column index in the sampler's schema */

#define SAMPLER_HANDLE_MASK		 (0xffU)
#define SAMPLER_HANDLE_OFFSET	   (20U)
#define SAMPLER_PARAM_TYPE_MASK	 (0xfU)
#define SAMPLER_PARAM_TYPE_OFFSET   (16U)
#define SAMPLER_COL_IDX_MASK		(0xffffU)
#define SAMPLER_COL_IDX_OFFSET	  (0U)

#define SAMPLER_HANDLE_2_PAN_PARAM(handle)	  ((handle & SAMPLER_HANDLE_MASK) << SAMPLER_HANDLE_OFFSET)
#define SAMPLER_PARAM_TYPE_2_PAN_PARAM(type)	((type & SAMPLER_PARAM_TYPE_MASK) << SAMPLER_PARAM_TYPE_OFFSET)
#define SAMPLER_COL_IDX_2_PAN_PARAM(idx)		((idx & SAMPLER_COL_IDX_MASK) << SAMPLER_COL_IDX_OFFSET)

#define VIRTUAL_PAN_PARAM(samplerH, paramType, colIdx)	   SAMPLER_HANDLE_2_PAN_PARAM(samplerH) | \
															 SAMPLER_PARAM_TYPE_2_PAN_PARAM(paramType) | \
															 SAMPLER_COL_IDX_2_PAN_PARAM(colIdx)

#define PAN_PARAM_2_SAMPLER_HANDLE(param)	   (((PAN_PARAM)(param >> SAMPLER_HANDLE_OFFSET)) & SAMPLER_HANDLE_MASK)
#define PAN_PARAM_2_SAMPLER_PARAM_TYPE(param)   (((PAN_PARAM)(param >> SAMPLER_PARAM_TYPE_OFFSET)) & SAMPLER_PARAM_TYPE_MASK)
#define PAN_PARAM_2_SAMPLER_COL_IDX(param)	  (((PAN_PARAM)(param >> SAMPLER_COL_IDX_OFFSET)) & SAMPLER_COL_IDX_MASK)

typedef enum _SAMPLER_PARAM_TYPE {
	SAMPLER_PARAM_TYPE_UNDEF,
	SAMPLER_PARAM_TYPE_SINGLE,
	SAMPLER_PARAM_TYPE_AVG,
	SAMPLER_PARAM_TYPE_MIN,
	SAMPLER_PARAM_TYPE_MAX,
	SAMPLER_PARAM_TYPE_TIMESTAMP,
	SAMPLER_PARAM_TYPE_WILDCARD_INSTANCE
} SAMPLER_PARAM_TYPE;

#define SAMPLER_AGG_FUNC_2_PARAM_TYPE(func) ( \
		(func == SAMPLER_AGG_FUNC_MIN) ? SAMPLER_PARAM_TYPE_MIN : \
		(func == SAMPLER_AGG_FUNC_MAX) ? SAMPLER_PARAM_TYPE_MAX : \
		(func == SAMPLER_AGG_FUNC_AVG) ? SAMPLER_PARAM_TYPE_AVG : \
										 SAMPLER_PARAM_TYPE_UNDEF)

#define PARAM_TYPE_2_SAMPLER_AGG_FUNC(type) ( \
		(type == SAMPLER_PARAM_TYPE_MIN) ? SAMPLER_AGG_FUNC_MIN : \
		(type == SAMPLER_PARAM_TYPE_MAX) ? SAMPLER_AGG_FUNC_MAX : \
		(type == SAMPLER_PARAM_TYPE_AVG) ? SAMPLER_AGG_FUNC_AVG : \
										   SAMPLER_AGG_FUNC_UNDEF)

#ifndef SAMPLER_ACCURACY_FACTOR
#define SAMPLER_ACCURACY_FACTOR (1)
#endif

#define SAMPLER_SEG_INVALID 0xffffffff
static PANOS_LOG_segHandle_t seg_pandb = 0;
#define SAMPLER_SEG_NAME "PAN_SAMP"

#define MAX_SAMPLERS (10)
static struct SAMPLER_t_Tag samplers[MAX_SAMPLERS];

static SAMPLER_h lastSamplerHandle = SAMPLER_NULL_h;

#define MAX_VAL_STR_LEN		 512

static SYSTEM_STATUS SAMPLER_GetSingleParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
static SYSTEM_STATUS SAMPLER_GetAggregateParamVal(PAN_PARAM param, SAMPLER_AGG_FUNC func, PAN_PARAM_VAL* pParamVal);
static SYSTEM_STATUS SAMPLER_GetTimestampVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal);
static PAN_PARAM_VAL* SAMPLER_GetValueObj(SAMPLER_t sampler, int row, int col);
static void SAMPLER_SetSampleAsInvalid(SAMPLER_t sampler, int row, int col);
static bool SAMPLER_IsSampleValid(SAMPLER_t sampler, int row, int col);
static SAMPLER_t SAMPLER_GetNewSampler(void);
static SAMPLER_t SAMPLER_FindByHandle(SAMPLER_h hSampler);
static SAMPLER_t SAMPLER_FindByTrapHandle(DCF_TRAP_h trapH);
static void SAMPLER_ValChangeCb(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH);
static void SAMPLER_TimeIntervalCb(void* data);
static void SAMPLER_Sample(SAMPLER_t sampler, SAMPLE_TRIGGER_TYPE triggerType, DCF_TRAP_EVENT_h eventH);
static void SAMPLER_SampleOneParam(SAMPLER_t sampler, uint32_t col, time_t ts,
		SAMPLE_TRIGGER_TYPE triggerType, DCF_TRAP_EVENT_h eventH);
static SAMPLER_PARAM_TUPLE* SAMPLER_BuildExpandedSchema(SAMPLER_t sampler);
static void SAMPLER_DestroyExpandedSchema(SAMPLER_t sampler);
static bool SAMPLER_AllocSamplesArr(SAMPLER_t sampler);
static void SAMPLER_FreeSamplesArr(SAMPLER_t sampler);
static uint32_t SAMPLER_GetSchemaSize(SAMPLER_t sampler);
static uint32_t SAMPLER_GetExpandedSchemaSize(SAMPLER_t sampler);
static PAN_PARAM_VAL SAMPLER_ParamSelect(PAN_PARAM_VAL val1, PAN_PARAM_VAL val2, SAMPLER_AGG_FUNC func);
static uint32_t SAMPLER_GetRowIdxInSamplesArr(SAMPLER_t sampler, uint32_t idx);
static bool SAMPLER_IsWildcardInstaceTuple(const SAMPLER_PARAM_TUPLE* pTuple);
static int32_t SAMPLER_FindParamInExpandedSchema(SAMPLER_t sampler, PAN_PARAM param, int32_t instanceIndex);
static void SAMPLER_Dump(SAMPLER_t sampler);
static void SAMPLER_Serialize(SAMPLER_t sampler);
static void SAMPLER_Deserialize(SAMPLER_t sampler);
static void serializeAllSamplers(void* data);

SYSTEM_STATUS SAMPLER_Init(void)
{
	SYSTEM_STATUS   inStat=PAN_STATUS_OK;
	SYSTEM_STATUS   outStat;

    PANOS_DECLARE_FUNCTION("SAMPLER_Init");
    PANOS_LOG_FN_ENTRY();

	/* samplers array. (Note: do this first, because cannot fail) */
	memset(samplers, 0, sizeof(samplers));

	/* segment for dumping samplers info */
	if (seg_pandb == SAMPLER_SEG_INVALID)
	{
		inStat = PANOS_SEG_Register(SAMPLER_SEG_NAME, &seg_pandb);
		E(inStat);
	}

        PANDB_Init();
	serializeAllSamplers(NULL);

E_EXIT:

	if (IS_OK(inStat))
	{
		outStat = PAN_STATUS_OK;
	}
	else
	{
		outStat = PAN_STATUS_FAILURE;
	}
	return outStat;
}

void SAMPLER_Term(void)
{
	int i;
	PANOS_DECLARE_FUNCTION("SAMPLER_Term");
    PANOS_LOG_FN_ENTRY();

	PANDB_Term();

	/* Verify closing Samplers */
	for (i = 0 ; i < MAX_SAMPLERS ; i++)
	{
		if (samplers[i].handle != SAMPLER_NULL_h){
			PANOS_LOG_WARN("SAMPLER wasn't released %d", samplers[i].handle);
			SAMPLER_Delete(samplers[i].handle);
		}
	}

        if (restoreLoggingIntervalH != PAN_MT_DELAYED_CALL_NULL)
	{
		PAN_MT_DelayedCallCancel(restoreLoggingIntervalH);
		restoreLoggingIntervalH = PAN_MT_DELAYED_CALL_NULL;
	}
        
	if (serializeSamplersTimer != PAN_MT_DELAYED_CALL_NULL)
	{
		PAN_MT_DelayedCallCancel(serializeSamplersTimer);
		serializeSamplersTimer = PAN_MT_DELAYED_CALL_NULL;
	}


	if (SAMPLER_SEG_INVALID != seg_pandb){
		PANOS_SEG_Unregister(seg_pandb);
		seg_pandb = SAMPLER_SEG_INVALID;
	}
	return;
}


void SAMPLER_Delete(SAMPLER_h sampler)
{
	SAMPLER_t   pSampler;

    PANOS_DECLARE_FUNCTION("SAMPLER_Delete");
    PANOS_LOG_FN_ENTRY();

	pSampler = SAMPLER_FindByHandle(sampler);
	E_CND(pSampler);

	pSampler->handle = SAMPLER_NULL_h;
	SAMPLER_DestroyExpandedSchema(pSampler);
	SAMPLER_FreeSamplesArr(pSampler);
	if (pSampler->delayedCbH != PAN_MT_DELAYED_CALL_NULL)
	{
		PAN_MT_DelayedCallCancel(pSampler->delayedCbH);
	}
	if (pSampler->triggerType == SAMPLE_TRIGGER_TYPE_VAL_CHANGE)
	{
		DCF_TRAP_Delete(pSampler->valChangeTrapH);
	}

E_EXIT:

	return;
}


uint32_t SAMPLER_GetSize(SAMPLER_h sampler)
{
	SAMPLER_t   pSampler;
	uint32_t	size;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetSize");
    PANOS_LOG_FN_ENTRY();

	pSampler = SAMPLER_FindByHandle(sampler);
	E_SET(pSampler, size, 0);
	size = pSampler->size;

E_EXIT:

	return size;
}


PAN_PARAM* SAMPLER_GetVirtualParams(SAMPLER_h sampler)
{
	SAMPLER_t			   pSampler;
	PAN_PARAM*			  params;
	bool					failureOccured = false;
	int					 i;
	int32_t				 colIdx;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetVirtualParams");
    PANOS_LOG_FN_ENTRY();

	pSampler = SAMPLER_FindByHandle(sampler);
	E_SET(pSampler, params, NULL);

	/* allocate memory for the virtual params */
	params = PANOS_CAlloc(pSampler->schemaSize + 1, sizeof(PAN_PARAM)); /* alloc one more - for null param */
	E_SET(params, failureOccured, true);

	/* build the virtual params */
	for (i = 0 ; i < pSampler->schemaSize ; i++)
	{
		colIdx = SAMPLER_FindParamInExpandedSchema(pSampler, pSampler->schema[i].param, WILDCARD_INSTANCE_INDEX);
		E_SET(colIdx >= 0, failureOccured, true);
		if (SAMPLER_IsWildcardInstaceTuple(&pSampler->schema[i]))
		{
			params[i] = VIRTUAL_PAN_PARAM(pSampler->handle, SAMPLER_PARAM_TYPE_WILDCARD_INSTANCE, colIdx);
		}
		else
		{
			params[i] = VIRTUAL_PAN_PARAM(pSampler->handle, SAMPLER_PARAM_TYPE_SINGLE, colIdx);
		}
        PANOS_LOG_INFO("params[%d] = 0x%x", i, params[i]);
	}

	/* null terminator param */
	params[pSampler->schemaSize] = PAN_PARAM_NULL;

E_EXIT:

	if (failureOccured)
	{
		PANOS_VZFree(params);
	}

	return params;
}


void SAMPLER_Wipe(SAMPLER_h sampler)
{
	SAMPLER_t   pSampler;

    PANOS_DECLARE_FUNCTION("SAMPLER_Wipe");
    PANOS_LOG_FN_ENTRY();

	pSampler = SAMPLER_FindByHandle(sampler);
	E_CND(pSampler);

	pSampler->size = 0;
	pSampler->nextLine = 0;

E_EXIT:

	return;
}


PAN_PARAM SAMPLER_GetTimestampParam(SAMPLER_h sampler)
{
    PANOS_DECLARE_FUNCTION("SAMPLER_GetTimestampParam");
    PANOS_LOG_FN_ENTRY();

	return VIRTUAL_PAN_PARAM(sampler, SAMPLER_PARAM_TYPE_TIMESTAMP, 0);
}


PAN_PARAM SAMPLER_NewAggregateParam(PAN_PARAM param, SAMPLER_AGG_FUNC func, bool accumulate)
{
	uint32_t	paramType;
	PAN_PARAM   newParam;

    PANOS_DECLARE_FUNCTION("SAMPLER_NewAggregateParam");
    PANOS_LOG_FN_ENTRY();

	paramType = SAMPLER_AGG_FUNC_2_PARAM_TYPE(func);
	E_SET(paramType != SAMPLER_PARAM_TYPE_UNDEF, newParam, PAN_PARAM_NULL);

	newParam = param | SAMPLER_PARAM_TYPE_2_PAN_PARAM(paramType);

E_EXIT:

	return newParam;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
SAMPLER_h SAMPLER_New(const char * name, const SAMPLER_PARAM_TUPLE *schema, uint32_t capacity, uint32_t sampleInterval, uint32_t sampleExpiration, SAMPLER_FLAGS flags)
{
	SAMPLER_t			   sampler;
	bool					failureOccured = false;

    PANOS_DECLARE_FUNCTION("SAMPLER_New");
    PANOS_LOG_FN_ENTRY();
	if (sampleExpiration!=SAMPLER_NO_EXPIRATION)
	{
    	PANOS_LOG_ERROR("expiration isn't implemented in sampler.c");
	}

	sampler = SAMPLER_GetNewSampler();
	E_SET(sampler, failureOccured, true);

	/* get a handle for the new sampler */
	lastSamplerHandle++;
	if (lastSamplerHandle == SAMPLER_NULL_h) {
		lastSamplerHandle++;
	}

	sampler->handle = lastSamplerHandle;
        /*this code is performed after interval is set, in SetInterval, therefore removed*/
	/*sampler->triggerType = sampleInterval==SAMPLER_PUSH_ONLY ? SAMPLE_TRIGGER_TYPE_VAL_CHANGE : SAMPLE_TRIGGER_TYPE_TIME_INTERVAL;*/
	sampler->schema = schema;
	sampler->capacity = capacity;
        /*se set the interval to be 0 here since sampling will be enabled later*/
	sampler->interval = 0;
	sampler->size = 0;
	sampler->nextLine = 0;
        sampler->loggingCounterOffset = 0;
	sampler->schemaSize = SAMPLER_GetSchemaSize(sampler);
	sampler->expandedSchemaSize = SAMPLER_GetExpandedSchemaSize(sampler);
	sampler->name = name;
        
	E_SET(sampler->expandedSchemaSize > 0, failureOccured, true);

        PANOS_LOG_INFO("sampler->handle = 0x%x", sampler->handle);

	sampler->expandedSchema = SAMPLER_BuildExpandedSchema(sampler);
	E_SET(sampler->expandedSchema, failureOccured, true);

	E_SET(SAMPLER_AllocSamplesArr(sampler), failureOccured, true);

	SAMPLER_Deserialize(sampler);

E_EXIT:

	if (failureOccured)
	{
		if (sampler)
		{
			SAMPLER_FreeSamplesArr(sampler);
		}
		return SAMPLER_NULL_h;
	}
	else
	{
		return sampler->handle;
	}
}


/******************************************************************************/
/*SYSTEM_STATUS SAMPLER_SetInterval (val, samplerHandle)*/
/*third parameter, restore, shows whether the inetrval is set or returned to it's defaultvalue*/
/*******************************************************************************/

SYSTEM_STATUS SAMPLER_SetInterval(uint32_t interval, time_t loggingEndDate, SAMPLER_h handle)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    SAMPLER_t pSampler;
    SYSTEM_STATUS sysStat = PAN_STATUS_OK;
    bool failureOccured = false;
    PANOS_DECLARE_FUNCTION("SAMPLER_SetInterval");

    pSampler = SAMPLER_FindByHandle(handle);
    E_CND(pSampler);

    if (interval != pSampler->interval)
    {
        pSampler->interval = interval;
        pSampler->triggerType = interval==SAMPLER_PUSH_ONLY ? SAMPLE_TRIGGER_TYPE_VAL_CHANGE : SAMPLE_TRIGGER_TYPE_TIME_INTERVAL;
        PANOS_LOG_INFO("Set new interval %d", interval);

        /*delete the previous sampling */
        if (pSampler->delayedCbH != PAN_MT_DELAYED_CALL_NULL)
        {
            PAN_MT_DelayedCallCancel(pSampler->delayedCbH);
        }
        /*restart sampling only if the inteval is not 0, which means sampling off*/
        if (pSampler->interval > 0)
        {
            stat = PAN_MT_CallByRef(SAMPLER_TimeIntervalCb, pSampler);
        }
        E(stat);
        pSampler->loggingCounterOffset = pSampler->nextLine;
        PANOS_LOG_INFO("offset: %d", pSampler->loggingCounterOffset);

    }
    if (pSampler->triggerType == SAMPLE_TRIGGER_TYPE_VAL_CHANGE)
    {
        /* val-change sampler - register to changes notifications */
        E_SET(pSampler->expandedSchemaSize == 1, failureOccured, true);
        sysStat = DCF_TRAP_New((DCF_TRAP_CB)SAMPLER_ValChangeCb, &pSampler->valChangeTrapH);
        E_SET(IS_OK(sysStat), failureOccured, true);
        PANOS_LOG_INFO("sampler->valChangeTrapH = 0x%x", pSampler->valChangeTrapH);
        sysStat = DCF_TRAP_AddValChangeListener(pSampler->valChangeTrapH, pSampler->schema[0].param, pSampler->schema[0].iVec);
        E_SET(IS_OK(sysStat), failureOccured, true);
    }
    else
    {
        //set timer for cancelling of the logging interval if logging end date is not in the past
        if (loggingEndDate >= PANOS_TIME_GetTime())
        {
            int duration = loggingEndDate - PANOS_TIME_GetTime();
            /*cancel the previous timer for restoring the logging interval*/
            if(restoreLoggingIntervalH != PAN_MT_DELAYED_CALL_NULL)
            {
                PAN_MT_DelayedCallCancel(restoreLoggingIntervalH);
            } 
            /*Set timer for logging interval end date*/
            stat = PAN_MT_DelayedCallByRef(restoreLoggingInterval, (void*)handle, duration*1000, &restoreLoggingIntervalH);
            /*set offset for windowFull counter*/
        }
    }
    
E_EXIT:
    if (failureOccured)
    {
	if (pSampler)
	{
            SAMPLER_FreeSamplesArr(pSampler);
	}
    }
    return stat;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
SYSTEM_STATUS SAMPLER_GetParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS	   sysStat;
	SAMPLER_PARAM_TYPE  paramType;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetParamVal");
    PANOS_LOG_FN_ENTRY();

    PANOS_LOG_INFO("param = 0x%08x", param);

	paramType = PAN_PARAM_2_SAMPLER_PARAM_TYPE(param);
	switch (paramType)
	{
		case SAMPLER_PARAM_TYPE_TIMESTAMP :
			sysStat = SAMPLER_GetTimestampVal(param, iVec, pParamVal);
			break;
		case SAMPLER_PARAM_TYPE_MIN :
		case SAMPLER_PARAM_TYPE_MAX :
		case SAMPLER_PARAM_TYPE_AVG :
			sysStat = SAMPLER_GetAggregateParamVal(param, PARAM_TYPE_2_SAMPLER_AGG_FUNC(paramType), pParamVal);
			break;
		default :
			sysStat = SAMPLER_GetSingleParamVal(param, iVec, pParamVal);
			break;
	}

	return sysStat;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SYSTEM_STATUS SAMPLER_GetSingleParamVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS	   outStat = PAN_STATUS_OK;
	SAMPLER_h		   samplerH;
	SAMPLER_t		   pSampler;
	uint32_t			col;
	uint32_t			row;
	PAN_PARAM_VAL*	  pTempVal;
	SAMPLER_PARAM_TYPE  paramType;
	PAN_PARAM		   realParam;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetSingleParamVal");
    PANOS_LOG_FN_ENTRY();

	samplerH = PAN_PARAM_2_SAMPLER_HANDLE(param);
	pSampler = SAMPLER_FindByHandle(samplerH);
	E_SET(pSampler, outStat, PAN_STATUS_FAILURE);

	realParam = pSampler->expandedSchema[PAN_PARAM_2_SAMPLER_COL_IDX(param)].param;
	paramType = PAN_PARAM_2_SAMPLER_PARAM_TYPE(param);
	switch (paramType)
	{
		case SAMPLER_PARAM_TYPE_WILDCARD_INSTANCE :
			col = SAMPLER_FindParamInExpandedSchema(pSampler, realParam, iVec[0]);
			E_SET(iVec[1] > 0 && iVec[1] <= pSampler->size, outStat, PAN_STATUS_FAILURE);
			row = SAMPLER_GetRowIdxInSamplesArr(pSampler, iVec[1] - 1);
			break;
		default :
			col = SAMPLER_FindParamInExpandedSchema(pSampler, realParam, WILDCARD_INSTANCE_INDEX);
			E_SET(iVec[0] > 0 && iVec[0] <= pSampler->size, outStat, PAN_STATUS_FAILURE);
			row = SAMPLER_GetRowIdxInSamplesArr(pSampler, iVec[0] - 1);
			break;
	}
    PANOS_LOG_INFO("row = %d, col = %d", row, col);
	pTempVal = SAMPLER_GetValueObj(pSampler, row, col);
	E_SET(pTempVal, outStat, PAN_STATUS_FAILURE);
	if (DCF_GetParamType(realParam, true) == PAN_DATATYPE_string){
		strcpy(pParamVal->string.buf, pTempVal->string.buf);
	}
	else{
		*pParamVal = *pTempVal;
	}

E_EXIT:

	return outStat;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SYSTEM_STATUS SAMPLER_GetAggregateParamVal(PAN_PARAM param, SAMPLER_AGG_FUNC func, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS   outStat = PAN_STATUS_OK;
	SAMPLER_h	   samplerH;
	SAMPLER_t	   pSampler;
	uint32_t		col;
	uint32_t		row;
	PAN_PARAM_VAL*  pCurrParamVal;
	uint32_t		nValidSamples = 0;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetAggregateParamVal");
    PANOS_LOG_FN_ENTRY();

	samplerH = PAN_PARAM_2_SAMPLER_HANDLE(param);
	pSampler = SAMPLER_FindByHandle(samplerH);
	E_SET(pSampler, outStat, PAN_STATUS_FAILURE);

	col = PAN_PARAM_2_SAMPLER_COL_IDX(param);
    PANOS_LOG_INFO("col = %d", col);
    PANOS_LOG_INFO("agg func = %d", func);
	switch (func)
	{
		case SAMPLER_AGG_FUNC_MIN :
		case SAMPLER_AGG_FUNC_MAX :

			/* check current val from DCF */
			if (IS_OK(DCF_GetParamVal(pSampler->expandedSchema[col].param, pSampler->expandedSchema[col].iVec, pParamVal)))
			{
				nValidSamples++;
			}
			else
			{
                PANOS_LOG_ERROR("getting current val from DCF failed");
			}

			/* go over the samples */
			for (row = 0 ; row < pSampler->size ; row++)
			{
                PANOS_LOG_INFO("row = %d", row);
				if (!SAMPLER_IsSampleValid(pSampler, row, col))
				{
                    PANOS_LOG_INFO("sample is not valid");
					continue;
				}
				pCurrParamVal = SAMPLER_GetValueObj(pSampler, row, col);
                E_AB_CND(pCurrParamVal);
                PANOS_LOG_INFO("current val = %d", pCurrParamVal->uint32);
				*pParamVal = SAMPLER_ParamSelect(*pParamVal, *pCurrParamVal, func);
				nValidSamples++;
			}

			E_SET(nValidSamples > 0, outStat, PAN_STATUS_FAILURE);

			break;

		case SAMPLER_AGG_FUNC_AVG :

			/* go over the samples */
			pParamVal->uint32 = 0;
            PANOS_LOG_INFO("sampler size = %d", pSampler->size);
			if (pSampler->size != 0)
			{
				for (row = 0 ; row < pSampler->size ; row++)
				{
                    PANOS_LOG_INFO("row = %d", row);
					if (!SAMPLER_IsSampleValid(pSampler, row, col))
					{
                        PANOS_LOG_INFO("sample is not valid");
						continue;
					}
					pCurrParamVal = SAMPLER_GetValueObj(pSampler, row, col);
                    E_AB_CND(pCurrParamVal);
                    PANOS_LOG_INFO("current val = %d", pCurrParamVal->uint32);
					pParamVal->uint32 += pCurrParamVal->uint32;
					nValidSamples++;
				}
				E_SET(nValidSamples > 0, outStat, PAN_STATUS_FAILURE);
				pParamVal->uint32 *= SAMPLER_ACCURACY_FACTOR;
				pParamVal->uint32 /= pSampler->size;
			}

			break;

		default :
			outStat = PAN_STATUS_FAILURE;
			break;

	}

    PANOS_LOG_INFO("agg val = %d", pParamVal->uint32);

E_EXIT:

	return outStat;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SYSTEM_STATUS SAMPLER_GetTimestampVal(PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS	   outStat = PAN_STATUS_OK;
	SAMPLER_h		   samplerH;
	SAMPLER_t		   pSampler;
	uint32_t			row;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetTimestampVal");
    PANOS_LOG_FN_ENTRY();

	samplerH = PAN_PARAM_2_SAMPLER_HANDLE(param);
	pSampler = SAMPLER_FindByHandle(samplerH);
	E_SET(pSampler, outStat, PAN_STATUS_FAILURE);

	E_SET(iVec[0] > 0 && iVec[0] <= pSampler->size, outStat, PAN_STATUS_FAILURE);
	row = SAMPLER_GetRowIdxInSamplesArr(pSampler, iVec[0] - 1);
    PANOS_LOG_INFO("row = %d", row);
	pParamVal->dateTime = pSampler->sampleTimeStamps[row];
    PANOS_LOG_INFO("timestamp = %d", pParamVal->dateTime);

E_EXIT:

	return outStat;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static PAN_PARAM_VAL* SAMPLER_GetValueObj(SAMPLER_t sampler, int row, int col)
{
	PAN_PARAM_VAL*  pVal = NULL;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetValueObj");

	E_CND(sampler);
	E_CND(sampler->samples);
	E_CND(row < sampler->capacity);
	E_CND(col < sampler->expandedSchemaSize);
      
	pVal = &sampler->samples[row][col];

E_EXIT:

	return pVal;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_SetSampleAsInvalid(SAMPLER_t sampler, int row, int col)
{
    PANOS_DECLARE_FUNCTION("SAMPLER_SetSampleAsInvalid");

	sampler->sampleErrMasks[row] |= (1u << col);
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static bool SAMPLER_IsSampleValid(SAMPLER_t sampler, int row, int col)
{
    PANOS_DECLARE_FUNCTION("SAMPLER_IsSampleValid");

	return !(sampler->sampleErrMasks[row] & (1u << col));
}


/*----------------------------------------------------------------------------*\
  Description: Gets a new sampler
  Returns	: New sampler, or NULL in case of failure
  Paremeters :
\*----------------------------------------------------------------------------*/
static SAMPLER_t SAMPLER_GetNewSampler(void)
{
	uint32_t	i;
	SAMPLER_t   pSampler = NULL;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetNewSampler");

	for (i = 0 ; i < MAX_SAMPLERS ; i++)
	{
		if (samplers[i].handle == SAMPLER_NULL_h)
		{
			pSampler = &samplers[i];
			break;
		}
	}
	return pSampler;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SAMPLER_t SAMPLER_FindByHandle(SAMPLER_h hSampler)
{
	uint32_t	i;
	SAMPLER_t   pSampler = NULL;

    PANOS_DECLARE_FUNCTION("SAMPLER_FindByHandle");

	for (i = 0 ; i < MAX_SAMPLERS ; i++)
	{
		if (samplers[i].handle == hSampler)
		{
			pSampler = &samplers[i];
			break;
		}
	}
	return pSampler;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SAMPLER_t SAMPLER_FindByTrapHandle(DCF_TRAP_h trapH)
{
	uint32_t	i;
	SAMPLER_t   pSampler = NULL;

    PANOS_DECLARE_FUNCTION("SAMPLER_FindByTrapHandle");

	for (i = 0 ; i < MAX_SAMPLERS ; i++)
	{
		if (samplers[i].triggerType == SAMPLE_TRIGGER_TYPE_VAL_CHANGE  &&
			samplers[i].valChangeTrapH == trapH)
		{
			pSampler = &samplers[i];
			break;
		}
	}
	return pSampler;
}


/*----------------------------------------------------------------------------*\
  Description: Callback which is called when a push param's value changes
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_ValChangeCb(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH)
{
	SAMPLER_t			   pSampler;

    PANOS_DECLARE_FUNCTION("SAMPLER_ValChangeCb");
    PANOS_LOG_FN_ENTRY();

	pSampler = SAMPLER_FindByTrapHandle(trapH);
	E_CND(pSampler);

	SAMPLER_Sample(pSampler, SAMPLE_TRIGGER_TYPE_VAL_CHANGE, eventH);

E_EXIT:

	return;
}


/*----------------------------------------------------------------------------*\
  Description: Callback which is called when sample time arrives
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_TimeIntervalCb(void* data)
{
	SAMPLER_t   sampler;

    PANOS_DECLARE_FUNCTION("SAMPLER_TimeIntervalCb");
    PANOS_LOG_FN_ENTRY();

	sampler = (SAMPLER_t)data;
	E_CND(sampler);

	SAMPLER_Sample(sampler, SAMPLE_TRIGGER_TYPE_TIME_INTERVAL, DCF_TRAP_EVENT_NULL);

	if (sampler->triggerType == SAMPLE_TRIGGER_TYPE_TIME_INTERVAL)
	{
		/* set timer for next sample */
		E(PAN_MT_DelayedCallByRef(SAMPLER_TimeIntervalCb, sampler, sampler->interval * 1000, &sampler->delayedCbH));
	}

E_EXIT:

	return;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_Sample(SAMPLER_t sampler, SAMPLE_TRIGGER_TYPE triggerType, DCF_TRAP_EVENT_h eventH)
{
	uint32_t	col;

    PANOS_DECLARE_FUNCTION("SAMPLER_Sample");
    PANOS_LOG_FN_ENTRY();

	sampler->sampleErrMasks[sampler->nextLine] = 0;

	sampler->sampleTimeStamps[sampler->nextLine] = PANOS_TIME_GetTime();
        PANOS_LOG_INFO("SAMPLER TIME STAMP: %d, next line: %d", sampler->sampleTimeStamps[sampler->nextLine], sampler->nextLine);

	for (col = 0 ; sampler->expandedSchema[col].param != PAN_PARAM_NULL ; col++)
	{
		SAMPLER_SampleOneParam(sampler, col, sampler->sampleTimeStamps[sampler->nextLine], triggerType, eventH);
	}

	/* increment nextLine & size */
	sampler->nextLine = (sampler->nextLine + 1) % sampler->capacity;
	if (sampler->size < sampler->capacity) {
		sampler->size++;
	}
        /*if counter should be changed update set and notify*/
        if (sampler->nextLine == sampler->loggingCounterOffset)
        {
            PANOS_LOG_INFO("Calling fulll counter notification offset: %d", sampler->nextLine);
            (void)PAN_MT_CallByVal(notifyCounterChange, NULL, 0);
        }

	SAMPLER_Dump(sampler);

	return;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_SampleOneParam(SAMPLER_t sampler, uint32_t col, time_t ts,
		SAMPLE_TRIGGER_TYPE triggerType, DCF_TRAP_EVENT_h eventH)
{
	static char			 buf[MAX_VAL_STR_LEN + 1];
	PAN_PARAM_VAL*		  pParamVal;
	const PAN_PARAM_VAL*		  pTrapEventVal;
	SAMPLER_PARAM_TUPLE*	pTuple;
	SYSTEM_STATUS		   sysStat;

    PANOS_DECLARE_FUNCTION("SAMPLER_SampleOneParam");
    PANOS_LOG_FN_ENTRY();

	pParamVal = SAMPLER_GetValueObj(sampler, sampler->nextLine, col);
	E_CND(pParamVal);

	pTuple = &sampler->expandedSchema[col];

	if (DCF_GetParamType(pTuple->param, true) == PAN_DATATYPE_string)
	{
		/* the param-val needs to point to a string buffer */
		pParamVal->string.buf = buf;
                pParamVal->string.len = MAX_VAL_STR_LEN + 1;
	}

	switch (triggerType)
	{
		case SAMPLE_TRIGGER_TYPE_TIME_INTERVAL :
			sysStat = DCF_GetParamVal(pTuple->param, pTuple->iVec, pParamVal);
			if (!IS_OK(sysStat))
			{
                PANOS_LOG_ERROR("DCF_GetParamVal() failed");
				SAMPLER_SetSampleAsInvalid(sampler, sampler->nextLine, col);
			}
			break;

		case SAMPLE_TRIGGER_TYPE_VAL_CHANGE:
			pTrapEventVal = DCF_TRAP_EVENT_GetParamVal(eventH);
			*pParamVal = *pTrapEventVal;
			break;
	}

	if (DCF_GetParamType(pTuple->param, true) == PAN_DATATYPE_string)
	{
		PANOS_VFree(sampler->sampleStrVals[sampler->nextLine][col]);
		sampler->sampleStrVals[sampler->nextLine][col] = PANOS_StrDup(buf);
        PANOS_LOG_INFO("New string val = <%s>", sampler->sampleStrVals[sampler->nextLine][col]);
		pParamVal->string.buf = sampler->sampleStrVals[sampler->nextLine][col];
                PANOS_LOG_INFO("New string val = <%s>, row:%d, col:%d", sampler->samples[sampler->nextLine][col], sampler->nextLine, col);
	}

E_EXIT:

	return;
}


/*----------------------------------------------------------------------------*\
  Description: Builds the expanded schema by expanding the wildcard params
			   Assumption - the sampler's expanded schema size is valid
					when this func is called
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static SAMPLER_PARAM_TUPLE* SAMPLER_BuildExpandedSchema(SAMPLER_t sampler)
{
	bool					   failureOccured = false;
	const SAMPLER_PARAM_TUPLE* pSrcTuple;
	SAMPLER_PARAM_TUPLE*	   pDstTuple;
	uint32_t				   tmp;
	uint32_t				   i;
        uint32_t                          numInstances = 0;
	SYSTEM_STATUS			  sysStat;

    PANOS_DECLARE_FUNCTION("SAMPLER_BuildExpandedSchema");
    PANOS_LOG_FN_ENTRY();

    sampler->expandedSchema = PANOS_CAlloc((sampler->expandedSchemaSize + 1), sizeof(SAMPLER_PARAM_TUPLE)); /* alloc one more - for null param */
    E_SET(sampler->expandedSchema, failureOccured, true);

    sysStat = DCF_GetParamIndexRange(sampler->schema[0].param, 0, &tmp, &numInstances);
    E_SET(IS_OK(sysStat), failureOccured, true);
    PANOS_LOG_INFO("wildcard instances of param %d = %d", sampler->schema[0].param, numInstances);


    for (pSrcTuple = sampler->schema, pDstTuple = sampler->expandedSchema;
		 pSrcTuple  &&  pSrcTuple->param != PAN_PARAM_NULL ;
                 pSrcTuple++)
	{
            int numIndexes = DCF_GetParamNumInstanceIndexes(pSrcTuple->param);
            if (numIndexes == 0)
            {
                pDstTuple->param = pSrcTuple->param;
		pDstTuple->iVec[0] = 1U;
		pDstTuple++;
            }
            else
            {
                for (i = 0U ; i < numInstances ; i++)
                {
                    pDstTuple->param = pSrcTuple->param;
                    pDstTuple->iVec[0] = i + 1U;
                    pDstTuple++;
                }
            }
	}

	/* null terminator param */
	sampler->expandedSchema[sampler->expandedSchemaSize].param = PAN_PARAM_NULL;

E_EXIT :

	if (failureOccured)
	{
		PANOS_VZFree(sampler->expandedSchema);
	}

	return sampler->expandedSchema;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_DestroyExpandedSchema(SAMPLER_t sampler)
{
    PANOS_DECLARE_FUNCTION("SAMPLER_DestroyExpandedSchema");
	PANOS_VZFree(sampler->expandedSchema);
}


/*----------------------------------------------------------------------------*\
  Description: Allocates the samples array for the given sampler
			   Assumption - the sampler's schema and capacity are valid
					when this func is called
  Returns	: true if succeeded, false otherwise
  Paremeters :
\*----------------------------------------------------------------------------*/
static bool SAMPLER_AllocSamplesArr(SAMPLER_t sampler)
{
	uint32_t				i;
	bool					failureOccured = false;

    PANOS_DECLARE_FUNCTION("SAMPLER_AllocSamplesArr");
    PANOS_LOG_FN_ENTRY();

    PANOS_LOG_INFO("Num of columns to allocate = %d", sampler->expandedSchemaSize);
	E_SET(sampler->expandedSchemaSize > 0  &&  sampler->expandedSchemaSize <= SAMPLER_SCHEMA_MAX_NUM_OF_COLS, failureOccured, true);

	/* alloc the samples array */
	sampler->samples = PANOS_CAlloc(sampler->capacity, sizeof(PAN_PARAM_VAL*));
	E_SET(sampler->samples, failureOccured, true);
	for (i = 0 ; i < sampler->capacity ; i++)
	{
		sampler->samples[i] = PANOS_CAlloc(sampler->expandedSchemaSize, sizeof(PAN_PARAM_VAL));
		E_SET(sampler->samples[i], failureOccured, true);
	}

	/* alloc the sample-errors array */
	sampler->sampleErrMasks = PANOS_CAlloc(sampler->capacity, sizeof(uint32_t));
	E_SET(sampler->sampleErrMasks, failureOccured, true);

	/* alloc the sample-timestamps array */
	sampler->sampleTimeStamps = PANOS_CAlloc(sampler->capacity, sizeof(time_t));
	E_SET(sampler->sampleTimeStamps, failureOccured, true);

	/* alloc the sample-str-vals array */
	sampler->sampleStrVals = PANOS_CAlloc(sampler->capacity, sizeof(char**));
	E_SET(sampler->sampleStrVals, failureOccured, true);
	for (i = 0 ; i < sampler->capacity ; i++)
	{
		sampler->sampleStrVals[i] = PANOS_CAlloc(sampler->expandedSchemaSize, sizeof(char*));
		E_SET(sampler->sampleStrVals[i], failureOccured, true);
	}

E_EXIT:

	return (!failureOccured);
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_FreeSamplesArr(SAMPLER_t sampler)
{
	int		 i;
	int		 j;

    PANOS_DECLARE_FUNCTION("SAMPLER_FreeSamplesArr");

	if (sampler->samples)
	{
		for (i = 0 ; i < sampler->capacity ; i++)
		{
			PANOS_VZFree(sampler->samples[i]);
		}
	}
	PANOS_VZFree(sampler->samples);
	PANOS_VZFree(sampler->sampleErrMasks);
	PANOS_VZFree(sampler->sampleTimeStamps);

	if (sampler->sampleStrVals)
	{
		for (i = 0 ; i < sampler->capacity ; i++)
		{
			if (sampler->sampleStrVals[i])
			{
				for (j = 0 ; j < sampler->expandedSchemaSize ; j++)
				{
					PANOS_VZFree(sampler->sampleStrVals[i][j]);
				}
				PANOS_VZFree(sampler->sampleStrVals[i]);
			}
		}
	}
	PANOS_VZFree(sampler->sampleStrVals);
}


/*----------------------------------------------------------------------------*\
  Description: Gets the number of tuples in the given sampler's schema
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static uint32_t SAMPLER_GetSchemaSize(SAMPLER_t sampler)
{
	const SAMPLER_PARAM_TUPLE*	pTuple;
	uint32_t				nTuples;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetSchemaSize");
    PANOS_LOG_FN_ENTRY();

	for (pTuple = sampler->schema, nTuples = 0 ;
		 pTuple  &&  pTuple->param != PAN_PARAM_NULL ;
		 pTuple++, nTuples++);

    PANOS_LOG_INFO("num of columns = %d", nTuples);
	return nTuples;
}


/*----------------------------------------------------------------------------*\
  Description: Gets the number of tuples in the given sampler's expanded schema
			   (i.e. when expanding the wildcard tuples)
  Returns	: Number of tuples, 0 in case of failure
  Paremeters :
\*----------------------------------------------------------------------------*/
static uint32_t SAMPLER_GetExpandedSchemaSize(SAMPLER_t sampler)
{
	SYSTEM_STATUS	     sysStat;
	uint32_t	     nTuples = 0;
        uint32_t             numInstances = 0;
	uint32_t	     tmp;
        uint32_t             i = 0;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetExpandedSchemaSize");
    PANOS_LOG_FN_ENTRY();
    sysStat = DCF_GetParamIndexRange(sampler->schema[0].param, 0, &tmp, &numInstances);
    E_SET(IS_OK(sysStat), nTuples, 0);


    for (i=0; i<sampler->schemaSize; i++)
    {
	int numIndexes = DCF_GetParamNumInstanceIndexes(sampler->schema[i].param);
        if (numIndexes == 0)
        {
            nTuples += 1;
        }
        else
        {
            nTuples += numInstances;
        }
    }

E_EXIT :

        PANOS_LOG_INFO("num of columns = %d", nTuples);
	return (uint32_t)nTuples;
}


/*----------------------------------------------------------------------------*\
  Description: Selects from two param-vals according to the given aggregation-func
			   Assumption - aggregation-func is MIN/MAX
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static PAN_PARAM_VAL SAMPLER_ParamSelect(PAN_PARAM_VAL val1, PAN_PARAM_VAL val2, SAMPLER_AGG_FUNC func)
{
	PAN_PARAM_VAL res;

    PANOS_DECLARE_FUNCTION("SAMPLER_ParamSelect");

	if (func == SAMPLER_AGG_FUNC_MIN) {
		res = (val1.uint32 < val2.uint32) ? val1 : val2;
	}
	else {
		res = (val1.uint32 > val2.uint32) ? val1 : val2;
	}

	return res;
}


/*----------------------------------------------------------------------------*\
  Description: Returns the index of the wanted row in the samples array
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static uint32_t SAMPLER_GetRowIdxInSamplesArr(SAMPLER_t sampler, uint32_t idx)
{
	uint32_t		firstRow;
	uint32_t		row;

    PANOS_DECLARE_FUNCTION("SAMPLER_GetRowIdxInSamplesArr");

	firstRow = sampler->size < sampler->capacity ? 0 : sampler->nextLine;
	row = (firstRow + idx) % sampler->capacity;

	return row;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static bool SAMPLER_IsWildcardInstaceTuple(const SAMPLER_PARAM_TUPLE* pTuple)
{
    PANOS_DECLARE_FUNCTION("SAMPLER_IsWildcardInstaceTuple");

	return (pTuple->iVec[0] == WILDCARD_INSTANCE_INDEX);
}


/*----------------------------------------------------------------------------*\
  Description: Finds column with the specified param and instance-index
			   within the expanded schema
			   If instance-index is WILDCARD_INSTANCE_INDEX, the first column with
			   the specified param is returned
  Returns	: -1 in case of failure
  Paremeters :
\*----------------------------------------------------------------------------*/
static int32_t SAMPLER_FindParamInExpandedSchema(SAMPLER_t sampler, PAN_PARAM param, int32_t instanceIndex)
{
    int32_t i;
    int32_t rv = -1;
    int numIndexes = DCF_GetParamNumInstanceIndexes(param);

    PANOS_DECLARE_FUNCTION("SAMPLER_FindParamInExpandedSchema");
    PANOS_LOG_FN_ENTRY();
    PANOS_LOG_INFO("NUM INDEXES %d param %d", numIndexes, param);
    /*check whether numbr of instances of this param is 1*/

    
	for (i = 0 ; i < sampler->expandedSchemaSize ; i++)
	{
        PANOS_LOG_INFO("expandedSchema[%d] - param = 0x%x, iVec[0] = %d",
                i, sampler->expandedSchema[i].param, sampler->expandedSchema[i].iVec[0]);

		if (sampler->expandedSchema[i].param == param)
		{
			if (instanceIndex == WILDCARD_INSTANCE_INDEX  ||
				instanceIndex == sampler->expandedSchema[i].iVec[0] || numIndexes == 0)
			{
				break;
			}
		}
	}

	if (i < sampler->expandedSchemaSize)
	{
		rv = i;
	}

    PANOS_LOG_INFO("rv = %d", rv);
	return rv;
}


/*----------------------------------------------------------------------------*\
  Description:
  Returns	:
  Paremeters :
\*----------------------------------------------------------------------------*/
static void SAMPLER_Dump(SAMPLER_t sampler)
{
	SAMPLER_PARAM_TUPLE*	pTuple;
	uint32_t				col;
	uint32_t				row;
	PAN_PARAM_VAL*		  pParamVal;

    PANOS_DECLARE_FUNCTION("SAMPLER_Dump");

    E_CND(sampler);

    PANOS_SEG_INFO(seg_pandb, "Sampler:");
    PANOS_SEG_INFO(seg_pandb, "handle = 0x%x, capacity = %d, size = %d, nextLine = %d, interval = %d",
            sampler->handle, sampler->capacity, sampler->size, sampler->nextLine, sampler->interval);
    PANOS_SEG_INFO(seg_pandb, "samples = ");
    for (pTuple = sampler->expandedSchema, col = 0 ;
		 pTuple  &&  pTuple->param != PAN_PARAM_NULL ;
		 pTuple++, col++)
    {
        PANOS_SEG_INFO(seg_pandb, "\ttuple {%d,%d} :", pTuple->param, pTuple->iVec[0]);
	for (row = 0 ; row < sampler->capacity ; row++)
	{
            pParamVal = SAMPLER_GetValueObj(sampler, row, col);
            PANOS_SEG_INFO(seg_pandb, "\t\tsample in row %d = %s (%s)",
            row, DCF_Val2Str(pTuple->param, pParamVal), SAMPLER_IsSampleValid(sampler, row, col) ? "valid" : "invalid");
	}
    }

    PANOS_SEG_INFO(seg_pandb, "data per row = ");
    for (row = 0 ; row < sampler->capacity ; row++)
    {
        PANOS_SEG_INFO(seg_pandb, "\trow %d : timestamp (secs) = %d, err mask = 0x%x",
        row, sampler->sampleTimeStamps[row], sampler->sampleErrMasks[row]);
    }

E_EXIT:

	return ;
}

static void SAMPLER_Serialize(SAMPLER_t sampler)
{
    /* sampleErrMasks is ignored. Applicable only to aggregate params which are not required */
    /* pushing every row with all params plus original */
    PANDB_SampledParam rowParams[sampler->expandedSchemaSize + 1];
    uint32_t rowIdx;
    uint32_t colIdx;
    uint32_t minSampleID, count;
    PANOS_DECLARE_FUNCTION("SAMPLER_Serialize");
    
    PANOS_LOG_INFO("serializing sampler %s", sampler->name);

    /* setting 7 day timedepth to practically disable it */
    PANDB_SetSamplerAttrib(sampler->handle, PANDB_ATTRIB_TimeDepth, 7 * 24 * 60 * 60, true);
    /* setting max items to 0 to purge all existing data */
    PANDB_SetSamplerAttrib(sampler->handle, PANDB_ATTRIB_MaxItems, 0, true);
    /* dummy call to invoke DB cleanup */
    PANDB_GetSampleIdRange(sampler->handle, &minSampleID, &count);
    /* reset max items */
    PANDB_SetSamplerAttrib(sampler->handle, PANDB_ATTRIB_MaxItems, sampler->size, true);

    for(rowIdx = 0U ; rowIdx < sampler->size ; rowIdx++)
    {
	for(colIdx = 0U ; colIdx < sampler->expandedSchemaSize ; colIdx++)
	{
	    rowParams[colIdx].param = sampler->expandedSchema[colIdx].param;
	    memcpy(rowParams[colIdx].indexes, sampler->expandedSchema[colIdx].iVec, sizeof(PAN_PARAM_IVECTOR_t));
	    rowParams[colIdx].val.dt = DCF_GetParamType(sampler->expandedSchema[colIdx].param, true);
	    rowParams[colIdx].val.ds = sampler->samples[rowIdx][colIdx];
            PANOS_LOG_INFO("serializing - adding param %d, row %d, column %d", rowParams[colIdx].param, rowIdx, colIdx);
	}
	/* inserting timestamp in last position */
	rowParams[colIdx].param = PAN_PARAM_D_PAN_DummyTimestamp;
	memset(&rowParams[colIdx].indexes, 0, sizeof(PAN_PARAM_IVECTOR_t));
	rowParams[colIdx].val.dt = PAN_DATATYPE_uint32;
	rowParams[colIdx].val.ds.uint32 = sampler->sampleTimeStamps[rowIdx];

	PANDB_PutHistoryData(sampler->handle, 0, rowParams, ARRAY_SIZE(rowParams));
    }
}

static void SAMPLER_Deserialize(SAMPLER_t sampler)
{
    /* sampleErrMasks is ignored. Applicable only to aggregate params which are not required */
    uint32_t rowIdx;
    uint32_t colIdx;
    uint32_t minSampleID, count;
    PAN_ABSTRACT_DATA aData;
    PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
    time_t minTS = 0;
    PANOS_DECLARE_FUNCTION("SAMPLER_Deserialize");

    PANDB_GetSampleIdRange(sampler->handle, &minSampleID, &count);

    for(rowIdx = 0U ; rowIdx < sampler->capacity && rowIdx < count ; rowIdx++)
    {
	for(colIdx = 0U ; colIdx < sampler->expandedSchemaSize ; colIdx++)
	{
	    aData = PANDB_GetHistoryData(
		sampler->handle, minSampleID+rowIdx, 
		sampler->expandedSchema[colIdx].param,
		sampler->expandedSchema[colIdx].iVec);
            /*if no record found, datatype is supposed to be NULL*/
            if (PAN_DATATYPE_null == aData.dt)
            {
                PANOS_LOG_INFO("Invalid data type, row=%d, col=%d", rowIdx, colIdx);
                continue;
            }
            else /*meaning found valid record*/
            {
             	sampler->samples[rowIdx][colIdx] = aData.ds;
                if(PAN_DATATYPE_string == aData.dt)//DCF_GetParamType(sampler->expandedSchema[colIdx].param, true))
                {
                    sampler->sampleStrVals[rowIdx][colIdx] = aData.ds.string.buf;
                    PANOS_LOG_INFO("Deserializing row=%d, col=%d, value = %s", rowIdx, colIdx, sampler->samples[rowIdx][colIdx].string.buf);
                }
            }
            
	}
	sampler->sampleTimeStamps[rowIdx] = PANDB_GetHistoryData(
	    sampler->handle, minSampleID+rowIdx, PAN_PARAM_D_PAN_DummyTimestamp, iVec).ds.uint32;

	if((0 == minTS) || (minTS > sampler->sampleTimeStamps[rowIdx]))
	{
	    minTS = sampler->sampleTimeStamps[rowIdx];
	    sampler->nextLine = rowIdx;
	    sampler->loggingCounterOffset = rowIdx;
	}
    }

    sampler->size = rowIdx;

    if(sampler->size < sampler->capacity)
    {
	sampler->nextLine = sampler->size;
	sampler->loggingCounterOffset = 0U;
    }
}

static void serializeAllSamplers(void* data)
{
    int i;

    for(i = 0 ; i < MAX_SAMPLERS ; i++)
    {
	if(SAMPLER_NULL_h != samplers[i].handle){
	    SAMPLER_Serialize(&samplers[i]);
	}
    }

    if(0U != PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_SAMPLER__FLUSH_INTERVAL)->ds.uint32)
    {
	PAN_MT_DelayedCallByRef(serializeAllSamplers, NULL, 
				1000*PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_SAMPLER__FLUSH_INTERVAL)->ds.uint32, 
				&serializeSamplersTimer);    
    }
    
}

/*************************************************************************************************/

const char * MW_GetSamplerName(PANDB_Sampler sampler)
{
    return SAMPLER_FindByHandle(sampler)->name;    
}

