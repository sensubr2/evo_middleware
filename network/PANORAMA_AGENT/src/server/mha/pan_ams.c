/*
  Copyright (c) NDS Limited 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#include "pan_common.h"
#include "panmw.h"
#include "pan_enums.h"
#include "pan_params.h"
#include "dcf.h"
#include "pan_ams.h"
#include "ams_generic_API_.h"
#include <string.h>
extern size_t strnlen(const char *s, size_t maxlen);

#define E_WARN_STAT_RET(stat,func) do{ \
	if (!IS_OK((stat))){ \
		PANOS_LOG_ERROR("%s failed: stat=0x%x", (func), (stat));\
		(stat) = PAN_STATUS_FAILURE; \
	}}while(0)

#define STAT_TO_PAN_STATUS(status) (status) = (SYSTEM_STATUS_IS_OK(status))?PAN_STATUS_OK:PAN_STATUS_FAILURE

static PAN_STAT PAN_DS_AMS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val);
static PAN_STAT PAN_DS_AMS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal);
static PAN_STAT PAN_DS_AMS_getNextParamIndex(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex);
static PAN_STAT PAN_DS_AMS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);
static void PAN_DS_AMS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec);

static PAN_STAT PAN_DS_AMS_beginSetSession(PAN_DataSource self);
static void PAN_DS_AMS_rollbackSetSession(PAN_DataSource self);
static PAN_STAT PAN_DS_AMS_commitSetSession(PAN_DataSource self, bool complete, char* errorMessage);

struct PAN_DataSource_Tag amsDs = {
	.getParamVal = PAN_DS_AMS_GetParamVal,
	.beginSetSession = PAN_DS_AMS_beginSetSession,
	.setParamVal = PAN_DS_AMS_SetParamVal,
	.rollbackSetSession = PAN_DS_AMS_rollbackSetSession,
	.commitSetSession = PAN_DS_AMS_commitSetSession,
	.getNextIndex = PAN_DS_AMS_getNextParamIndex,
	.enableValChangeNotification = PAN_DS_AMS_enableValChangeNotification,
	.disableValChangeNotification = PAN_DS_AMS_disableValChangeNotification
};

typedef struct csv_mask_value_tag {
	char* csvVal;
	uint32_t maskVal;
} csv_mask_value;
static csv_mask_value eventClasses[]=
{
	{"LIVE",    0x00000001},
	{"PLAY",    0x00000002},
	{"DVR",     0x00000040},
	{"STB",     0x00000080},
	{"DIAG",    0x00000100},
	{"IAPP",    0x00000200},
	{"AIAPP",   0x00000400},
	{"XADS",    0x00000800},
	{"PDL",     0x00001000},
	{"VIEW",    0x00002000},
	{"PERSIST", 0x00008000},
	{NULL, 0x00000000},
};

static AMS_API_PARAM_NAME panParam2amsParam(PAN_PARAM param);
static SYSTEM_STATUS parseCSV2Mask(const char* cStr,csv_mask_value *values, uint32_t* maskVal);

AMS_API_PARAM_DATA_HANDLE panAmsHanlde = AMS_API_PARAM_DATA_HANDLE_NULL;

SYSTEM_STATUS PAN_DS_AMS_Init(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PAN_DS_AMS_Init");

	stat = AMS_API_Init(0); E(stat);
	
	PAN_RegisterDataSource(PAN_GROUP_AMS, &amsDs);

E_EXIT:
	STAT_TO_PAN_STATUS(stat);
	return stat;
}

void PAN_DS_AMS_Term(void)
{
	PANOS_DECLARE_FUNCTION("PAN_DS_AMS_Term");
	
	PAN_UnregisterDataSource(PAN_GROUP_AMS);
}

static PAN_STAT PAN_DS_AMS_GetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, PAN_PARAM_VAL *val)
{	
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PAN_DATATYPE_t paramType = DCF_GetParamType(param, true);
	PANOS_DECLARE_FUNCTION("PAN_DS_AMS_GetParamVal");

	switch(paramType)
	{
		case PAN_DATATYPE_uint32:
			val->uint32=5;
			break;
		case PAN_DATATYPE_string:
			val->string.len=0;
			val->string.buf="";
			break;
		case PAN_DATATYPE_boolean:
			val->boolean=false;
			break;
		case PAN_DATATYPE_panEnum:				
			val->panEnum=PAN_ENUM_AMS_ForwardMethod_Time_Based;
			break;
		default:
			PANOS_LOG_ERROR("unexpected type: param=%s stat=0x%x", DCF_GetParamName(param), stat);
			stat = PAN_STATUS_FAILURE;
	}
	return stat;
}
static SYSTEM_STATUS parseCSV2Mask(const char* cStr,csv_mask_value *values, uint32_t* maskVal)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	char* tok_r, *csvVal, *str;
	str=PANOS_StrDup(cStr);
	csvVal=strtok_r(str, ",", &tok_r);	
	int i;
	bool found;
	PANOS_DECLARE_FUNCTION("parseCSV2Mask");

	for (; csvVal!=NULL ; csvVal=strtok_r(NULL, ",", &tok_r))
	{
		found=false;
		for (i=0; values[i].csvVal != NULL; ++i)
		{
			if (strncmp(values[i].csvVal,csvVal,strlen(values[i].csvVal))==0)
			{
				(*maskVal)|=values[i].maskVal;
				found=true;
			}
		}
		if (!found)
		{
			PANOS_LOG_ERROR("Unknown value: %s", csvVal);
			stat = PAN_STATUS_FAILURE;
		}
	}
	PANOS_VFree(str);
	return stat;
}

static PAN_STAT PAN_DS_AMS_SetParamVal(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, const PAN_PARAM_VAL* pParamVal)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PAN_DATATYPE_t paramType = PAN_DATATYPE_null;
	AMS_API_PARAM_NAME amsParam = AMS_API_PARAM_LastValue;
	uint32_t eventClassesMask= 0U;
	PANOS_DECLARE_FUNCTION("PAN_DS_AMS_SetParamVal");

	E_AB_SET(panAmsHanlde!=AMS_API_PARAM_DATA_HANDLE_NULL,stat,PAN_STATUS_FAILURE);

	paramType = DCF_GetParamType(param, true);
	amsParam = panParam2amsParam(param);
	if (paramType == PAN_DATATYPE_null || amsParam == AMS_API_PARAM_LastValue )
	{
		PANOS_LOG_ERROR("panParam2amsParam/DCF_GetParamType failed: param=%s stat=0x%x", DCF_GetParamName(param), stat);
		stat = PAN_STATUS_FAILURE;
	}

	if (param== PAN_PARAM_S_AMS_EventClasses && SYSTEM_STATUS_IS_OK(stat))
	{		
		stat = parseCSV2Mask(pParamVal->string.buf,eventClasses, &eventClassesMask);
	}

	if (SYSTEM_STATUS_IS_OK(stat))
	{
		if (param == PAN_PARAM_S_AMS_EventClasses)
		{
			stat = AMS_API_SetU32Param(panAmsHanlde, amsParam, eventClassesMask);
		}
		else
		{
			switch(paramType)
			{
				case PAN_DATATYPE_uint32:
					stat = AMS_API_SetU32Param(panAmsHanlde,
												amsParam,
												pParamVal->uint32);
					break;
				case PAN_DATATYPE_string:
					stat = AMS_API_SetStringParam(panAmsHanlde,
												amsParam,
												strnlen(pParamVal->string.buf, PAN_PARAM_MAX_STRLEN-1U)+1U,
												(uint8_t*)pParamVal->string.buf);
					break;

				case PAN_DATATYPE_boolean:
					stat = AMS_API_SetU32Param(panAmsHanlde,
												amsParam,
												(pParamVal->boolean)?1U:0U);
					break;
				case PAN_DATATYPE_panEnum:				
					stat = AMS_API_SetU32Param(panAmsHanlde,
												amsParam,
												(pParamVal->panEnum==PAN_ENUM_AMS_ForwardMethod_Time_Based)?2:1);
					break;
				default:
					PANOS_LOG_ERROR("unexpected type: param=%s stat=0x%x", DCF_GetParamName(param), stat);
					stat = PAN_STATUS_FAILURE;				
			}
		}
	}
E_EXIT:
	STAT_TO_PAN_STATUS(stat);
	return stat;
}

static PAN_STAT PAN_DS_AMS_getNextParamIndex(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec, uint32_t dimension, uint32_t *pIndex)
{
	*pIndex=0U;
	return PAN_STATUS_OK;
}
static PAN_STAT PAN_DS_AMS_enableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	return PAN_STATUS_OK;
}
static void PAN_DS_AMS_disableValChangeNotification(PAN_DataSource self, PAN_PARAM param, const PAN_PARAM_IVECTOR_t iVec)
{
	/* Do nothing */
}

static AMS_API_PARAM_NAME panParam2amsParam(PAN_PARAM param)
{
	PANOS_DECLARE_FUNCTION("panParam2amsParam");
	switch(param)
	{
		case PAN_PARAM_S_AMS_EventClasses: return AMS_API_PARAM_CONFIG_EVENT_CLASS;
		case PAN_PARAM_U_AMS_ForwardEventCount: return AMS_API_PARAM_CONFIG_FORWARD_RECURRENCE;
		case PAN_PARAM_B_AMS_ForwardIfEmpty: return AMS_API_PARAM_CONFIG_NOTHING_TO_REPORT;
		case PAN_PARAM_U_AMS_ForwardInterval: return AMS_API_PARAM_CONFIG_FORWARD_RECURRENCE;
		case PAN_PARAM_E_AMS_ForwardMethod: return AMS_API_PARAM_CONFIG_FORWARD_METHOD;

		case PAN_PARAM_U_AMS_ForwardRandomization: return AMS_API_PARAM_CONFIG_FORWARD_RANDOMIZATION;
		case PAN_PARAM_U_AMS_ForwardTimeout: return AMS_API_PARAM_CONFIG_FORWARD_TIMEOUT;
		case PAN_PARAM_S_AMS_ForwardURL: return AMS_API_PARAM_CONFIG_FORWARD_URL;

		case PAN_PARAM_U_AMS_MinLiveViewingDuration: return AMS_API_PARAM_CONFIG_LIVE_MIN_DURATION;
		case PAN_PARAM_U_AMS_MinPlaybackDuration: return AMS_API_PARAM_CONFIG_PLAYBACK_MIN_DURATION;
		case PAN_PARAM_U_AMS_MinSpeedChangeDuration: return AMS_API_PARAM_CONFIG_SPEED_MIN_DURATION;
		case PAN_PARAM_U_AMS_SampleID: return AMS_API_PARAM_CONFIG_SAMPLE_ID;
	default:
		PANOS_LOG_WARN("unexpected param: param=%s", DCF_GetParamName(param));
		return AMS_API_PARAM_LastValue;
	}
	PANOS_LOG_WARN("unexpected param: param=%s", DCF_GetParamName(param));
	return AMS_API_PARAM_LastValue;
}

static PAN_STAT PAN_DS_AMS_beginSetSession(PAN_DataSource self)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PAN_DS_AMS_beginSetSession");

	E_AB_SET(panAmsHanlde==AMS_API_PARAM_DATA_HANDLE_NULL,stat,PAN_STATUS_FAILURE);

	stat = AMS_API_ParamDataCreate(&panAmsHanlde, AMS_API_REPORTING_COMP_MIDDLEWARE, AMS_API_EVENT_TYPE_CONFIGURATION);
	E_WARN_STAT_RET(stat,AMS_API_ParamDataCreate);

E_EXIT:
	return stat;
}

static PAN_STAT PAN_DS_AMS_commitSetSession(PAN_DataSource self, bool complete, char* errorMessage)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PAN_DS_AMS_commitSetSession");

	if(complete)
	{
		E_AB_SET(panAmsHanlde!=AMS_API_PARAM_DATA_HANDLE_NULL,stat,PAN_STATUS_FAILURE);
		
		stat = AMS_API_ParamDataProcessEvent(panAmsHanlde);
		E_WARN_STAT_RET(stat,AMS_API_ParamDataProcessEvent);
		PAN_DS_AMS_rollbackSetSession(self); /* to clean up AMS handle */
	}
E_EXIT:
	return stat;
}

static void PAN_DS_AMS_rollbackSetSession(PAN_DataSource self)
{
	PANOS_DECLARE_FUNCTION("PAN_DS_AMS_rollbackSetSession");
	E_AB_CND(panAmsHanlde!=AMS_API_PARAM_DATA_HANDLE_NULL);
	(void) AMS_API_ParamData_Destroy(panAmsHanlde);
	panAmsHanlde = AMS_API_PARAM_DATA_HANDLE_NULL;
E_EXIT:
	return;
}

