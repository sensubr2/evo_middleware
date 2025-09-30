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

#include "dcf.h"
#include "mwds.h"
#include "pan_common.h"

#ifdef PAN_CFG_AMS_DS
#include "pan_ams.h"
#endif /*PAN_CFG_AMS_DS*/
#ifdef PAN_CFG_DB_DS
#include "dbds.h"
#endif /*PAN_CFG_DB_DS*/

#include "pan_mt.h"
#include "pan_main.h"
#include "pan_conf.h"
#include "pan_utils.h"
#include "pan_params.h"

#include "libpan.h"

#include "panmw.h"
#include "pan_tracker.h"

extern void PAN_CMD_Term(void);
extern void PAN_DS_Term(void);
extern SYSTEM_STATUS PAN_DS_Init(void);
extern SYSTEM_STATUS PAN_CMD_Init(void);
extern void PAN_CMD_Failure_Response (PANMW_REQ_H reqH, PANMW_STAT status);


/************************************************************************/
/* MW data source														*/
/************************************************************************/

void MWDS_Term(void);
static PAN_STAT MWDS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val);
static PAN_STAT MWDS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);
static PAN_STAT MWDS_getNextParamIndex(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex);
static PAN_STAT MWDS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);
static void MWDS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);
static SYSTEM_STATUS PANMW_PanTerm(void* data);
static SYSTEM_STATUS PANMW_PanInit(void* data);

struct PAN_DataSource_Tag mwDs = {
	.getParamVal=MWDS_GetParamVal,
	.setParamVal=MWDS_SetParamVal,
	.getNextIndex=MWDS_getNextParamIndex,
	.enableValChangeNotification=MWDS_enableValChangeNotification,
	.disableValChangeNotification=MWDS_disableValChangeNotification
};

typedef struct MWDS_GET_PARAM_DATA_Tag{
	PAN_PARAM_VAL *pVal;
	PAN_PARAM param;
} MWDS_GET_PARAM_DATA;

/* set default timeout - can be overridden by makefile */
#ifndef PAN_DCF_TIMEOUT
#define PAN_DCF_TIMEOUT (5) /* secs */
#endif /*PAN_DCF_TIMEOUT*/

static struct MW_REQ_DATA{
	PANOS_SEM_t lock;
	/* fields of current request */
	PANMW_REQ_H currentReqH;
	PANOS_SEM_t wait;
	void *data;
	int signalled;
	PANMW_STAT stat;
} mwReqData = { .currentReqH = PANMW_REQ_H_ILLEGAL };

/* funcs called only within PAN MT */
static PANMW_REQ_H MW_REQ_Create(void *data);
static PANMW_STAT MW_REQ_Wait(PANMW_REQ_H reqH);
/* funcs that can be called anywhere */
static void* MW_REQ_LockAndGetData(PANMW_REQ_H reqH);
static void MW_REQ_Signal(PANMW_REQ_H reqH, PANMW_STAT stat, int locked);

/*not used - warning*/
/*static PANMW_REQ_H mwActiveParamListReqH = PANMW_REQ_H_ILLEGAL;*/

SYSTEM_STATUS MWDS_Init(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	int rv;
	PANOS_DECLARE_FUNCTION("MWDS_Init");

	rv = PANOS_SEM_Create(&(mwReqData.lock), PAN_UTIL_GetSemName(), 1U); E_CND(!rv);
	rv = PANOS_SEM_Create(&(mwReqData.wait), PAN_UTIL_GetSemName(), 1U); E_CND(!rv);
	stat = PAN_STATUS_OK;

	PAN_RegisterDataSource(PAN_GROUP_MW, &mwDs);
	(void)PAN_CONF_ATTR_RegisterPANMWChangeListener(PANMW_P2M_NotifyAttrValue);

E_EXIT:

	return stat;
}

PANMW_STAT PANMW_M2P_PanTerm(void)
{    
    SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_SEM_Destroy(&(mwReqData.lock));
	PANOS_SEM_Destroy(&(mwReqData.wait));
    stat = PAN_MT_Deasnychronize(PANMW_PanTerm, NULL);
    stat = PAN_Term();
    return PAN_STATUS_OK;
}

static SYSTEM_STATUS PANMW_PanTerm(void* data)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK; 
#ifdef PAN_CFG_DB_DS
	PANMW_TRACKER_Term();
	DBDS_Term();
#endif /*PAN_CFG_DB_DS*/
	PROJ_DS_Term();
	PAN_DS_Term();
#ifdef PAN_CFG_AMS_DS
	PAN_DS_AMS_Term();
#endif /*PAN_CFG_AMS_DS*/
	MWDS_Term();
	PAN_CMD_Term();
        return stat;
}

PANMW_STAT PANMW_M2P_PanInit(const PANMW_ATTRIB_T *attrib, uint32_t numAttrib)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("PANMW_M2P_PanInit");
    stat = (PANMW_STAT)PAN_Init(attrib, numAttrib); E(stat);
    stat = PAN_MT_Deasnychronize(PANMW_PanInit, NULL);
E_EXIT:
	return SYSTEM_STATUS_IS_OK(stat) ? PANMW_STAT_OK : PANMW_STAT_ERR;
}


static SYSTEM_STATUS  PANMW_PanInit(void* data)
{
	PANOS_DECLARE_FUNCTION("PANMW_PanInit");
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	stat = PAN_CMD_Init(); E(stat);
	stat = MWDS_Init(); E(stat);
#ifdef PAN_CFG_AMS_DS
	stat = PAN_DS_AMS_Init(); E(stat);
#endif /*PAN_CFG_AMS_DS*/
        stat = PAN_DS_Init(); E(stat);
        stat = PROJ_DS_Init(); E(stat);
#ifdef PAN_CFG_DB_DS
	stat = PAN_TRACKER_Init(); E(stat);
	stat = DBDS_Init(); E(stat);
#endif /*PAN_CFG_DB_DS*/
E_EXIT:
	return stat;
}

void MWDS_Term(void)
{
	PANOS_DECLARE_FUNCTION("MWDS_Term");
	
	PAN_UnregisterDataSource(PAN_GROUP_MW);

	/*sem_destroy(&mwDsData.lock); E_CND(!rv);*/ /*TODO: fix that*/
	/* sem_destroy(&mwReqData.lock); */
	/* sem_destroy(&mwReqData.wait); */
}

static PAN_STAT MWDS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	PANMW_STAT reqStat;
	PANMW_REQ_H reqH = 0U;
	MWDS_GET_PARAM_DATA getParamData = {.param = param,	.pVal = val};
	PAN_PARAM_IVECTOR_t locIVec = PAN_PARAM_IVECTOR_INITIALIZER;

	PANOS_DECLARE_FUNCTION("MWDS_GetParamVal");

	reqH = MW_REQ_Create(&getParamData);
	E_CND (reqH != PANMW_REQ_H_ILLEGAL);

	if(DCF_GetParamNumInstanceIndexes(param) > 0)
	{
		memcpy(locIVec, iVec, sizeof(locIVec));
	}

	PANOS_LOG_INFO("[PAN_API::PANMW_P2M]PANMW_P2M_GetParam %s reqH=0x%x", param2str(param, locIVec, 4), reqH);
	(void)PANMW_P2M_GetParam(reqH, param, locIVec);
	reqStat = MW_REQ_Wait(reqH);
	E_SET(reqStat == PANMW_STAT_OK, stat, PAN_STATUS_FAILURE);

	stat = PAN_STATUS_OK;

E_EXIT:

	if(stat != PAN_STATUS_OK)
	{
		PANOS_LOG_ERROR("param=%s reqH=%u - ERROR", DCF_GetParamName(param), reqH);
		stat = PAN_STATUS_FAILURE;
	}

	return stat;
}

static PAN_STAT MWDS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	PANMW_REQ_H reqH = MW_REQ_Create(NULL);
	PANMW_STAT reqStat;

	PANOS_DECLARE_FUNCTION("MWDS_SetParamVal");

	PANOS_LOG_INFO("[PAN_API::PANMW_P2M]PANMW_P2M_SetParamVal %s reqH=0x%x value=%s",
			param2str(param, iVec, 4), reqH, DCF_Val2Str(param, pParamVal));

	(void)PANMW_P2M_SetParam(reqH, param, iVec, pParamVal);
	reqStat = MW_REQ_Wait(reqH);
	E_SET(reqStat == PANMW_STAT_OK, stat, PAN_STATUS_FAILURE);

	stat = PAN_STATUS_OK;

E_EXIT:

	if(stat != PAN_STATUS_OK)
	{
		PANOS_LOG_ERROR("param=%s reqH=%u - ERROR", DCF_GetParamName(param), reqH);
		stat = PAN_STATUS_FAILURE;
	}

	return stat;
}

static PAN_STAT MWDS_getNextParamIndex(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex)
{
	static uint32_t first, count;
	SYSTEM_STATUS stat=PAN_STATUS_OK;
	uint32_t in_idx = *pIndex;

	PANOS_DECLARE_FUNCTION("MWDS_getNextParamIndex");

	if (*pIndex==0)
	{
		PANOS_LOG_INFO("calling MW for param=%s", DCF_GetParamName(param));
		stat = PANMW_P2M_GetIndexRange(param, dimension, &first, &count);
		if(!SYSTEM_STATUS_IS_OK(stat))
		{
			PANOS_LOG_ERROR("error %u!=%u", stat, PAN_STATUS_OK);
			count = 0U;
			*pIndex= 0U;
		}
		else if (0U!=count)
		{
			*pIndex = first;
		}
		else
		{
			*pIndex = 0U;
		}
	}
	else if (count==0U || *pIndex==count+first-1U)
	{
		*pIndex = 0U;
	}
	else
	{
		(*pIndex)++;
	}
	PANOS_LOG_INFO("%s dimension=%d, first=%d, count=%d, pIndex=%d->%d",
			param2str(param, iVec, dimension), dimension, first, count, in_idx, *pIndex);
	return stat;
}

static PAN_STAT MWDS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	SYSTEM_STATUS panmwStat;
	PANOS_DECLARE_FUNCTION("MWDS_enableValChangeNotification");
	PANOS_LOG_INFO("[PAN_API::PANMW_P2M]PANMW_P2M_EnableValChangeNotification %s",
			param2str(param, iVec, 4));

	panmwStat = PANMW_P2M_EnableValChangeNotification(param, iVec);
	if(PANMW_STAT_OK == panmwStat){
		stat = PAN_STATUS_OK;
	}
	else if(PANMW_STAT_NOT_SUPPORTED == panmwStat){
		stat = PAN_STATUS_UNSUPPORTED;
	}
	else{
		stat = PAN_STATUS_FAILURE;
	}
	E(stat);

E_EXIT:

	return stat;
}

static void MWDS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	PANOS_DECLARE_FUNCTION("MWDS_disableValChangeNotification");
	PANOS_LOG_INFO("[PAN_API::PANMW_P2M]PANMW_P2M_DisableValChangeNotification %s",
			param2str(param, iVec, 4));

	PANMW_P2M_DisableValChangeNotification(param, iVec);
}

static PANMW_REQ_H MW_REQ_Create(void *data)
{
	PANMW_REQ_H rv;
	(void)PANOS_SEM_Wait(&(mwReqData.lock));
	mwReqData.currentReqH = PAN_UTIL_GenerateReqH(MODULE_DCF);
	rv = mwReqData.currentReqH;
	mwReqData.data = data;
	mwReqData.signalled = 0;
	(void)PANOS_SEM_Destroy(&(mwReqData.wait));
	(void)PANOS_SEM_Create(&(mwReqData.wait), PAN_UTIL_GetSemName(), 0U);
	(void)PANOS_SEM_Post(&(mwReqData.lock));
	return rv;
}

static PANMW_STAT MW_REQ_Wait(PANMW_REQ_H reqH)
{
	PANMW_STAT stat;
	int rv;

	PANOS_DECLARE_FUNCTION("MW_REQ_Wait");

	E_SET(reqH == mwReqData.currentReqH, stat, PANMW_STAT_ERR);

	rv = PANOS_SEM_TimedWait(&(mwReqData.wait), ((uint32_t)PAN_DCF_TIMEOUT)*1000U);
	if(rv)
	{
		/* In case of timeout: signal an error and call wait again. The reason for the
		   signal is to avoid race-conditions of late true signaling. The second
		   wait() is promised to return immediately since we just signaled. */
		PANOS_LOG_INFO("request timeout");
		MW_REQ_Signal(reqH, PANMW_STAT_ERR, 0);
		stat = MW_REQ_Wait(reqH);
	}
	else
	{
		stat = mwReqData.stat;
	}

E_EXIT:

	return stat;
}

/* funcs that can be called anywhere */

/* Locks the request object and returns the data attached to it. Returns non-NULL
   value only if request is still alive. If finished successfully (non-NULL returned)
   the request is locked until MW_REQ_Signal is called with the flag indicating the
   request is already locked
   */
static void* MW_REQ_LockAndGetData(PANMW_REQ_H reqH)
{
	void *ret = NULL;
	PANOS_DECLARE_FUNCTION("MW_REQ_LockAndGetData");
	(void)PANOS_SEM_Wait(&(mwReqData.lock));
	PANOS_LOG_INFO("reqH=0x%x currentReqH=0x%x signalled=%d",
			reqH, mwReqData.currentReqH, mwReqData.signalled);
	if((reqH != mwReqData.currentReqH) || (mwReqData.signalled))
	{
		(void)PANOS_SEM_Post(&(mwReqData.lock));
	}
	else
	{
		ret = mwReqData.data;
	}
	return ret;
}

static void MW_REQ_Signal(PANMW_REQ_H reqH, PANMW_STAT stat, int locked)
{
	PANOS_DECLARE_FUNCTION("MW_REQ_Signal");
	if(!locked)
	{
		(void)PANOS_SEM_Wait(&(mwReqData.lock));
	}

	if((reqH == mwReqData.currentReqH) && (!mwReqData.signalled))
	{
		PANOS_LOG_INFO("signaling stat=%u", stat);
		mwReqData.stat = stat;
		mwReqData.signalled = 1;
		(void)PANOS_SEM_Post(&(mwReqData.wait));
	}

	(void)PANOS_SEM_Post(&(mwReqData.lock));
}

void PANMW_M2P_SetParam_Response(PANMW_REQ_H reqH)
{
	PANOS_DECLARE_FUNCTION("PANMW_M2P_SetParam_Response");
	E_CND(g_init_flag);
	MW_REQ_Signal(reqH, PANMW_STAT_OK, 0);
E_EXIT:
	return;
}

void PANMW_M2P_ParamListCreate_Response(PANMW_REQ_H reqH, uint32_t len)
{
	PANOS_DECLARE_FUNCTION("PANMW_M2P_ParamListCreate_Response");
	E_CND(g_init_flag);
	MW_REQ_Signal(reqH, PANMW_STAT_OK, 0);
E_EXIT:
	return;
}

void PANMW_M2P_GetParam_Response(PANMW_REQ_H reqH, const PAN_PARAM_VAL* pVal)
{
	MWDS_GET_PARAM_DATA *pData = NULL;
	uint32_t len;
	PANOS_DECLARE_FUNCTION("PANMW_M2P_GetParam_Response");

	E_CND(g_init_flag);
	E_CND(pVal);

	pData = (MWDS_GET_PARAM_DATA *)MW_REQ_LockAndGetData(reqH);

	if(pData)
	{
		PAN_DATATYPE_t paramType = DCF_GetParamType(pData->param, true);
		PANOS_LOG_INFO("[PAN_API::PANMW_M2P]PANMW_M2P_GetParam_Response param=%s[0x%x] reqH=0x%x val=%s",
				DCF_GetParamName(pData->param), pData->param, reqH, DCF_Val2Str(pData->param, pVal));

		if(paramType == PAN_DATATYPE_string)
		{
			if(pVal->string.buf == NULL)
			{
				pData->pVal->string.buf[0] = '\0';
			}
			else
			{
				len = strnlen(pVal->string.buf, PAN_PARAM_MAX_STRLEN-1U);
				(void) memcpy(pData->pVal->string.buf, pVal->string.buf, (size_t) len);
				pData->pVal->string.buf[len] = '\0';
			}
		}
		else
		{
			*(pData->pVal) = *pVal;
		}
		MW_REQ_Signal(reqH, PANMW_STAT_OK, 1);
	}

E_EXIT:
	return;
}

void MW_Failure_Response(PANMW_REQ_H reqH, PANMW_STAT status)
{
	PANOS_DECLARE_FUNCTION("MW_Failure_Response");
	E_CND(g_init_flag);
	PANOS_LOG_WARN("[PAN_API::PANMW_M2P]PANMW_M2P_Failure_Response reqH=0x%x status=%u",
			reqH, status);
	MW_REQ_Signal(reqH, status, 0);
E_EXIT:
	return;
}

void PANMW_M2P_Failure_Response(PANMW_REQ_H reqH, PANMW_STAT status)
{
#ifdef PAN_LEGACY_RPC
	uint32_t module = MODULE_INVALID;
	
	PANOS_DECLARE_FUNCTION("PANMW_M2P_Failure_Response");

	E_CND(g_init_flag);

	PANOS_LOG_INFO("error response for reqH=0x%x status=%u", reqH, status);
	
	module = PAN_UTIL_GetModuleFromReqH (reqH);
	switch (module)
	{
	case MODULE_DCF:
#endif
		MW_Failure_Response(reqH, status);
#ifdef PAN_LEGACY_RPC
		break;

	case MODULE_PAN_CMD:
		PAN_CMD_Failure_Response(reqH, status);
		break;

	default:
		PANOS_LOG_FATAL("invalid module in ReqH=0x%x. Failure ingnored", reqH);
		break;
	}

E_EXIT:
	return;
#endif
}

