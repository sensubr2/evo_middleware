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

#include "kdg_dcf_cfg.h"
#include "kdg_acs_url.h"
#include "tr069_cfg.h"
#include "pan_params.h"
#include "set.h"
#include "pan_conf.h"
#include "pan_mt.h"
#include "pan_common.h"
#include "panmw.h"
#include "mt_cwmp.h"
#include "mt_cwmp_params_management_server.h"
#include "rg_conf_entries.h"
#include "cwmp_soap_strings.h"

typedef enum ACS_URL_FSM_EVENT_Tag{
	ACS_URL_FSM_EVENT_NULL = 0,
	ACS_URL_FSM_EVENT_SESSION_FAILURE,
	ACS_URL_FSM_EVENT_SESSION_SUCCESS,
	ACS_URL_FSM_EVENT_TIMEOUT,
	ACS_URL_FSM_EVENT_BC_ON,
	ACS_URL_FSM_EVENT_ACS_UNDEFINED,
	ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS
}ACS_URL_FSM_EVENT;


typedef struct ACS_URL_STATE_Tag ACS_URL_STATE;
struct ACS_URL_STATE_Tag{
	const char* name;
	const ACS_URL_STATE* (*eventHandler)(ACS_URL_FSM_EVENT e);
};

static const ACS_URL_STATE* initHandler(ACS_URL_FSM_EVENT e);
static const ACS_URL_STATE* waitToHandler(ACS_URL_FSM_EVENT e);
static const ACS_URL_STATE* waitBcHandler(ACS_URL_FSM_EVENT e);
static const ACS_URL_STATE* waitSessionHandler(ACS_URL_FSM_EVENT e);
static const ACS_URL_STATE* waitDefaultAcsHandler(ACS_URL_FSM_EVENT e);

/* state handlers */
static ACS_URL_STATE initState = {"init", initHandler};
static ACS_URL_STATE waitToState = {"waitTO", waitToHandler};
static ACS_URL_STATE waitBcState = {"waitBC", waitBcHandler};
static ACS_URL_STATE waitSessionState = {"waitSession", waitSessionHandler};
static ACS_URL_STATE waitDefaultAcsState = {"waitDefaultAcs", waitDefaultAcsHandler};

/* other funcs */
static SYSTEM_STATUS setNextDefaultUrl(void);
static void setTimer(void);
static void delTimer(void);
static bool kdgSessionTracker(bool successful);
static void bcTrapCB(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH);
static void timeoutCB(void *data);
static void fsmPost(ACS_URL_FSM_EVENT e);
static void urlFromBroadcastListener(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);

static uint32_t failureCounter = 0U;
static const ACS_URL_STATE *fsmState = NULL;
static PAN_MT_DELAYED_CALL_H timerH = PAN_MT_DELAYED_CALL_NULL;
static DCF_TRAP_h bcTrapH = DCF_TRAP_NULL;

static const ACS_URL_STATE* initHandler(ACS_URL_FSM_EVENT e)
{
	const ACS_URL_STATE* rv = &initState;
	PANOS_DECLARE_FUNCTION("initHandler");

	switch(e)
	{
	case ACS_URL_FSM_EVENT_SESSION_FAILURE:
		failureCounter++;
		PANOS_LOG_INFO("failureCounter=%u", failureCounter);
		setTimer();
		rv = &waitToState;
		break;
	case ACS_URL_FSM_EVENT_ACS_UNDEFINED:
		if(setNextDefaultUrl() == PAN_STATUS_OK){
			rv = &waitSessionState;
		}
		else{
			rv = &waitDefaultAcsState;
		}
		break;
	case ACS_URL_FSM_EVENT_SESSION_SUCCESS:
	case ACS_URL_FSM_EVENT_TIMEOUT:
	case ACS_URL_FSM_EVENT_BC_ON:
	case ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS:
	case ACS_URL_FSM_EVENT_NULL:
		/* do nothing */
	break;
	}
	return rv;
}

static const ACS_URL_STATE* waitToHandler(ACS_URL_FSM_EVENT e)
{
	const ACS_URL_STATE* rv = &waitToState;
	PAN_PARAM_VAL val;
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
	SYSTEM_STATUS stat;
	PANOS_DECLARE_FUNCTION("waitToHandler");

	switch(e)
	{
	case ACS_URL_FSM_EVENT_TIMEOUT:
	case ACS_URL_FSM_EVENT_BC_ON:
		stat = DCF_GetParamVal(PAN_PARAM_B_ACTIVE_LAN_AVAILABLE, iVec, &val);
		/* in case of error assuming BC is ON */
		if((stat != PAN_STATUS_OK) || (val.boolean)){
			mt_cwmp_retry_transaction();
			rv = &waitSessionState;
		}
		else{
			rv = &waitBcState;
		}
		break;
	case ACS_URL_FSM_EVENT_SESSION_SUCCESS:
		delTimer();
		failureCounter = 0U;
		rv = &initState;
		break;
	case ACS_URL_FSM_EVENT_ACS_UNDEFINED:
	case ACS_URL_FSM_EVENT_SESSION_FAILURE:
	case ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS:
	case ACS_URL_FSM_EVENT_NULL:
		/* do nothing */
	break;
	}
	return rv;
}

static const ACS_URL_STATE* waitBcHandler(ACS_URL_FSM_EVENT e)
{
	const ACS_URL_STATE* rv = &waitBcState;
	PANOS_DECLARE_FUNCTION("waitBcHandler");

	switch(e)
	{
	case ACS_URL_FSM_EVENT_SESSION_SUCCESS:
		failureCounter = 0U;
		rv = &initState;
		break;
	case ACS_URL_FSM_EVENT_BC_ON:
		mt_cwmp_retry_transaction();
		rv = &waitSessionState;
		break;
	case ACS_URL_FSM_EVENT_TIMEOUT:
	case ACS_URL_FSM_EVENT_ACS_UNDEFINED:
	case ACS_URL_FSM_EVENT_SESSION_FAILURE:
	case ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS:
	case ACS_URL_FSM_EVENT_NULL:
		/* do nothing */
	break;
	}
	return rv;
}

static const ACS_URL_STATE* waitSessionHandler(ACS_URL_FSM_EVENT e)
{
	const ACS_URL_STATE* rv = &waitSessionState;
	PANOS_DECLARE_FUNCTION("waitSessionHandler");

	PANOS_LOG_INFO("failureCounter:%d\tDISCOVERY_RETRIES:%d", failureCounter, PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_CWMP_ACS__DISCOVERY_RETRIES)->ds.uint32);
	switch(e)
	{
	case ACS_URL_FSM_EVENT_SESSION_SUCCESS:
		failureCounter = 0U;
		rv = &initState;
		break;
	case ACS_URL_FSM_EVENT_SESSION_FAILURE:
		if(failureCounter >= PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_CWMP_ACS__DISCOVERY_RETRIES)->ds.uint32){
			failureCounter = 0U;
			if(setNextDefaultUrl() == PAN_STATUS_OK){
				/* do nothing - wait in this state for the new session result */
			}
			else{
				rv = &waitDefaultAcsState;
			}
		}
		else{
			failureCounter++;
			PANOS_LOG_INFO("failureCounter=%u", failureCounter);
			setTimer();
			rv = &waitToState;
		}
		break;
	case ACS_URL_FSM_EVENT_BC_ON:
	case ACS_URL_FSM_EVENT_TIMEOUT:
	case ACS_URL_FSM_EVENT_ACS_UNDEFINED:
	case ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS:
	case ACS_URL_FSM_EVENT_NULL:
		/* do nothing */
	break;
	}
	return rv;
}

static const ACS_URL_STATE* waitDefaultAcsHandler(ACS_URL_FSM_EVENT e)
{
	const ACS_URL_STATE* rv = &waitDefaultAcsState;
	PANOS_DECLARE_FUNCTION("waitDefaultAcsHandler");

	switch(e)
	{
	case ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS:
		if(setNextDefaultUrl() == PAN_STATUS_OK){
			rv = &waitSessionState;
		}
		/* else - stay here */
		break;
	case ACS_URL_FSM_EVENT_SESSION_SUCCESS:
		failureCounter = 0U;
		rv = &initState;
		break;
	case ACS_URL_FSM_EVENT_SESSION_FAILURE:
	case ACS_URL_FSM_EVENT_BC_ON:
	case ACS_URL_FSM_EVENT_TIMEOUT:
	case ACS_URL_FSM_EVENT_ACS_UNDEFINED:
	case ACS_URL_FSM_EVENT_NULL:
		/* do nothing */
	break;
	}
	return rv;
}

static SYSTEM_STATUS setNextDefaultUrl(void)
{
	SYSTEM_STATUS stat = PAN_STATUS_FAILURE;
	const PANMW_ATTR_CODE_t urlSrcList[] = {
		PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL,
		PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL,
	};
	const uint32_t len = sizeof(urlSrcList)/sizeof(urlSrcList[0]);
	const char *pUrl;
	int tries = 0;
	PANMW_ATTR_CODE_t curSrc;
	static int lastTry = 0;

	PANOS_DECLARE_FUNCTION("setNextDefaultUrl");

	/* guarding next loop to evaluate at most all URL sources from the list above to avoid
	the case of an endless loop if no valid (legal) URL is available */
	for(tries = 0 ; tries < len ; tries++)
	{
		lastTry = (lastTry + 1)%len;
		curSrc = urlSrcList[lastTry];
		
		pUrl = PAN_CONF_ATTR_Get(curSrc)->ds.string.buf;
		if(*pUrl == '\0')
		{
			PANOS_LOG_INFO("URL from %s is not set", PAN_CONF_GetAttrName(curSrc));
			continue;
		}

		if(!mt_cwmp_param_management_server_set_acs_url(pUrl, NULL)){
			PANOS_LOG_INFO("new default ACS src=%s url=%s", PAN_CONF_GetAttrName(curSrc), pUrl);
			stat = PAN_STATUS_OK;
			break;
		}
		else{
			PANOS_LOG_INFO("BAD URL: %s", pUrl);
		}
	}
	return stat;
}

static void setTimer(void)
{
	uint32_t interval = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_CWMP_ACS__DISCOVERY_INTERVAL)->ds.uint32;
	PANOS_DECLARE_FUNCTION("setTimer");
	delTimer();
	PANOS_LOG_INFO("setting retry in %u seconds", interval);
	PAN_MT_DelayedCallByRef(timeoutCB, NULL, interval*1000U, &timerH);
}

static void delTimer(void)
{
	PANOS_DECLARE_FUNCTION("delTimer");
	if(timerH != PAN_MT_DELAYED_CALL_NULL)
	{
		PAN_MT_DelayedCallCancel(timerH);
		timerH = PAN_MT_DELAYED_CALL_NULL;
	}
}

static bool kdgSessionTracker(bool successful)
{
	PANOS_DECLARE_FUNCTION("kdgSessionTracker");

	PANOS_LOG_INFO("session status: %s", (successful ? "SUCCESS" : "FAILURE"));

	if(successful){
		fsmPost(ACS_URL_FSM_EVENT_SESSION_SUCCESS);
	}
	else if(NULL == set_get_path_str(PanConf, Scwmp "/" Sacs_url)){
		fsmPost(ACS_URL_FSM_EVENT_ACS_UNDEFINED);
		successful=true;
	}
	else{
		fsmPost(ACS_URL_FSM_EVENT_SESSION_FAILURE);
	}
	return !successful;
}

static void bcTrapCB(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH)
{
	PANOS_DECLARE_FUNCTION("bcTrapCB");
	if(DCF_TRAP_EVENT_GetParamVal(eventH)->boolean){
		PANOS_LOG_INFO("BC is ON");
		fsmPost(ACS_URL_FSM_EVENT_BC_ON);
	}
}

static void timeoutCB(void *data)
{
	fsmPost(ACS_URL_FSM_EVENT_TIMEOUT);
}

static void fsmPost(ACS_URL_FSM_EVENT e)
{
	const char* eStr = "UNKNOWN";
	const char* preState;
	PANOS_DECLARE_FUNCTION("fsmPost");

	switch(e)
	{
	case ACS_URL_FSM_EVENT_NULL:
		eStr = "NULL";
		break;
	case ACS_URL_FSM_EVENT_SESSION_FAILURE:
		eStr = "SESSION_FAILURE";
		break;
	case ACS_URL_FSM_EVENT_SESSION_SUCCESS:
		eStr = "SESSION_SUCCESS";
		break;
	case ACS_URL_FSM_EVENT_TIMEOUT:
		eStr = "TIMEOUT";
		break;
	case ACS_URL_FSM_EVENT_BC_ON:
		eStr = "BC_ON";
		break;
	case ACS_URL_FSM_EVENT_ACS_UNDEFINED:
		eStr = "ACS_UNDEFINED";
		break;
	case ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS:
		eStr = "NEW_DEFAULT_ACS";
		break;
	}

	preState = fsmState->name;
	PANOS_LOG_INFO("before event: state=%s event=%s", preState, eStr);
	fsmState = fsmState->eventHandler(e);
	PANOS_LOG_INFO("transition: %s --[ %s ]--> %s", preState, eStr, fsmState->name);
}

static void urlFromBroadcastListener(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue)
{
	PANOS_DECLARE_FUNCTION("urlFromBroadcastListener");
	if(PANMW_ATTR_CODE_S_CWMP_ACS__BROADCAST_DEFAULT_URL == attrCode)
	{
		PANOS_LOG_INFO("new URL from MW: %s", pValue->ds.string.buf);
		fsmPost(ACS_URL_FSM_EVENT_NEW_DEFAULT_ACS);
	}
}

void KDG_ACS_URL_Init(void* data){
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	int rv;
	PANOS_DECLARE_FUNCTION("KDG_ACS_URL_Init");

	fsmState = &initState;
	failureCounter = 0U;
	timerH = PAN_MT_DELAYED_CALL_NULL;
	bcTrapH = DCF_TRAP_NULL;

	rv = mt_cwmp_register_session_tracker(kdgSessionTracker); E_CND(rv == 0);
	stat = DCF_TRAP_New(bcTrapCB, &bcTrapH); E(stat);
	stat = DCF_TRAP_AddValChangeListener(bcTrapH, PAN_PARAM_B_ACTIVE_LAN_AVAILABLE, NULL); E(stat);
	stat = PAN_CONF_ATTR_RegisterChangeListener(urlFromBroadcastListener); E(stat);
	
	stat = PAN_STATUS_OK;

E_EXIT:

	if(stat != PAN_STATUS_OK)
	{
		KDG_ACS_URL_Term();
	}

	return;
}

void KDG_ACS_URL_Term(void){
	if(bcTrapH != DCF_TRAP_NULL){
		DCF_TRAP_Delete(bcTrapH);
		bcTrapH = DCF_TRAP_NULL;
	}

	if(timerH != PAN_MT_DELAYED_CALL_NULL)
	{
		PAN_MT_DelayedCallCancel(timerH);
		timerH = PAN_MT_DELAYED_CALL_NULL;
	}
}
