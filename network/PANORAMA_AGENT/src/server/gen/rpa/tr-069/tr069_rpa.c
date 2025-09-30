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
	RPA implementation for TR-069
*/

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include "pan_common.h"
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "pan_dynamic_dm.h"

#include <string.h>
#include "main/mt_cwmp.h"
#include "cwmp_params.h"
#include "cwmp_soap_strings.h"
#include "../util/rg_error.h"
#include "set.h"
#include "rpa_man.h"
#include "pan_cmd.h"
#include "main/mt_cwmp_params.h"

#include "dcf.h"
#include "pan_conf.h"
#include "panmw.h"
#include "pan_mt.h"
#include "pan_db.h"
#define SYSTEMITC_API_MAX_PAYLOAD_SIZE			(500U) /*!< @brief The maximum size of message payload that can be passed across ITC */

#include "tms_msg_target_ids.h"
#include "ns.h"
#include "rnc_cfg.h"

/*#include "apidlddg.h"
#include "diagnostics.h"*/


/* built-in objects */
#include "mt_cwmp_params_management_server.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

typedef struct TR069_RPA_ACTIVE_PARAM_LISTENER_Tag TR069_RPA_ACTIVE_PARAM_LISTENER;
struct TR069_RPA_ACTIVE_PARAM_LISTENER_Tag{
	DCF_TRAP_h trapH;
	char *name;
	TR069_RPA_ACTIVE_PARAM_LISTENER *next;
};

#define TR069_RPA_READY_DATAMODEL 0x1U
#define TR069_RPA_READY_NETWORK 0x2U
#define TR069_RPA_READY_FOR_CWMP (TR069_RPA_READY_NETWORK | TR069_RPA_READY_DATAMODEL)

/*****************************************************************************/
/*  static method bodies													 */
/*****************************************************************************/

static cwmp_param_type_t type_dcf_2_cwmp(PAN_DATATYPE_t t);
static cwmp_param_value_t tr069_rpa_getParam(cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);
static cwmp_param_status_t tr069_rpa_setParam(cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err);
static cwmp_param_value_t tr069_rpa_getParamNumInstances(cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);

/** @brief Callback called by the DCF when a value selected for monitoring has changed */
static void   tr069_rpa_dcf_value_change_cb(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH);

static u32 tr069_rpa_get_next_index(struct cwmp_param_handler_t *param,
										 uint32_t indexes[MAX_CWMP_INDEXES], uint32_t prev);
static void tr069_rpa_openMethods(void *cwmp);
static void tr069_rpa_closeMethods(void *cwmp);
static void free_next_listener(TR069_RPA_ACTIVE_PARAM_LISTENER *listener);
/* Toggle cwmp, as either DM (TR069_RPA_READY_DATAMODEL) or Network (TR069_RPA_READY_NETWORK) is un/ready */
static void toggle_cwmp(bool active, uint32_t readyEvent);
static void TR069_RPA_ATTR_Listener(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue);
static void cwmpIndexesToIvec(const u32 indexes[MAX_CWMP_INDEXES], PAN_PARAM_IVECTOR_t iVec);

/*****************************************************************************\
  Variables
\*****************************************************************************/

static cwmp_param_handler_t *rpa_param_handlers = NULL;


static cwmp_method_ops_t tr069_rpa_method_ops;

static TR069_RPA_ACTIVE_PARAM_LISTENER tr069_rpa_active_param_listener_root = {.next=NULL};

extern const char* currentIpParamName;

/************************************************************************/
/* static funcs								*/
/************************************************************************/

static cwmp_param_type_t type_dcf_2_cwmp(PAN_DATATYPE_t t)
{
	cwmp_param_type_t rv;
	PANOS_DECLARE_FUNCTION("type_dcf_2_cwmp");
	switch(t)
	{
	case PAN_DATATYPE_uint32: rv = CWMP_PARAM_TYPE_UNSIGNED_INT; break;
	case PAN_DATATYPE_int32: rv = CWMP_PARAM_TYPE_INT; break;
	case PAN_DATATYPE_boolean: rv = CWMP_PARAM_TYPE_BOOLEAN; break;
	case PAN_DATATYPE_string: rv = CWMP_PARAM_TYPE_STRING; break;	
	case PAN_DATATYPE_hexbinary: rv = CWMP_PARAM_TYPE_HEXBINARY; break;
	case PAN_DATATYPE_dateTime: rv = CWMP_PARAM_TYPE_DATETIME; break;
	case PAN_DATATYPE_panEnum: rv = CWMP_PARAM_TYPE_STRING; break;
	default:
		PANOS_LOG_FATAL("unexpected DCF type=%d", t);
		rv = CWMP_PARAM_TYPE_UNDEF;
		break;
	}
	return rv;
}

static cwmp_param_value_t tr069_rpa_getParam(cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	DataModelItem_t* pParam;
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
	cwmpIndexesToIvec(indexes, iVec);
	pParam = (DataModelItem_t*)param->data;
	return tr069_rpa_getDCFParam(pParam->param, iVec, err, param->name);
}

static cwmp_param_status_t tr069_rpa_setParam(cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err)
{
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
	DataModelItem_t* pParam;
	cwmpIndexesToIvec(indexes, iVec);
	pParam = (DataModelItem_t*)param->data;
	return tr069_rpa_setDCFParam(pParam->param, iVec, value, err);
}

static cwmp_param_value_t tr069_rpa_getParamNumInstances(cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	SYSTEM_STATUS stat;
	uint32_t cur=0u;
	cwmp_param_value_t rv = { };
	DataModelItem_t* pParam = (DataModelItem_t*)param->data;
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;

	PANOS_DECLARE_FUNCTION("tr069_rpa_getParamNumInstances");

	rv.uint32 = 0u;
	cwmpIndexesToIvec(indexes, iVec);

	while((stat=DCF_GetNextParamIndex(pParam->param, iVec, (int32_t)pParam->instanceResolverIdx, &cur))==PAN_STATUS_OK &&
		  cur!=0U)
	{
		rv.uint32++;
	}
	if(stat != PAN_STATUS_OK)
	{
		rv.uint32 = 0U;
		cwmp_error_set(err, CWMP_ERR_INTERNAL_ERROR, "failed to retrieve param num of instances");
	}

	return rv;
}

static void tr069_rpa_dcf_value_change_cb(DCF_TRAP_h trapH, DCF_TRAP_EVENT_h eventH)
{
	TR069_RPA_ACTIVE_PARAM_LISTENER *listener = NULL;
	
	PANOS_DECLARE_FUNCTION("tr069_rpa_dcf_value_change_cb");

	for(listener = tr069_rpa_active_param_listener_root.next ; listener != NULL ; listener = listener->next)
	{
		if(listener->trapH == trapH)
		{
			mt_cwmp_trigger_value_change(listener->name, DCF_Val2Str(DCF_TRAP_EVENT_GetParam(eventH),DCF_TRAP_EVENT_GetParamVal(eventH)));
			break;
		}
	}
}

static u32 tr069_rpa_get_next_index(struct cwmp_param_handler_t *param,
										 uint32_t indexes[MAX_CWMP_INDEXES], uint32_t prev)
{
	u32 ret = prev;
	SYSTEM_STATUS stat;
	DataModelItem_t* pParam = (DataModelItem_t*)param->data;
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
	PANOS_DECLARE_FUNCTION("tr069_rpa_get_next_index");

	cwmpIndexesToIvec(indexes, iVec);

	PANOS_LOG_INFO("param=%s, indexes=%p, param->param=%d", param->name, indexes, pParam->param);

	stat = DCF_GetNextParamIndex(pParam->param, iVec, (int32_t)pParam->instanceResolverIdx, &ret);

	if(stat != PAN_STATUS_OK)
	{
		PANOS_LOG_ERROR("DCF_GetParamIndexRange() failed");
		ret = 0;
	}

	return ret;
}

/* Open all methods */
static void tr069_rpa_openMethods(void *cwmp)
{
	cwmp_session_methods_t *pMethod;

	for(pMethod = g_tr069CfgRpcHandlers ; pMethod->method_string != NULL ; pMethod++)
	{
		pMethod->context = cwmp;
		pMethod->is_response = 0;
	}
}

/* Close all methods */
static void tr069_rpa_closeMethods(void *cwmp)
{
	/* Nothing to do in teardown*/
	return;
}

static void free_next_listener(TR069_RPA_ACTIVE_PARAM_LISTENER *listener)
{
	TR069_RPA_ACTIVE_PARAM_LISTENER *toFree = listener->next;
	if(toFree)
	{
		listener->next = toFree->next;
		DCF_TRAP_Delete(toFree->trapH);
		PANOS_VFree(toFree->name);
		PANOS_VFree(toFree);
	}
}

/*****************************************************************************\
  Functions implementation
\*****************************************************************************/

const char* tr069_rpa_get_current_ip(void)
{
	char *rv = NULL;
	static char buf[PAN_PARAM_MAX_STRLEN];
	PAN_PARAM_VAL param_val;
        PAN_PARAM ipPanParam = PAN_PARAM_NULL;
        int32_t ipIndexes[] = {1};

	PANOS_DECLARE_FUNCTION("tr069_rpa_get_current_ip");

	param_val.string.buf = buf;
        param_val.string.len = PAN_PARAM_MAX_STRLEN;
        getPanParamFromDMTable(currentIpParamName, &ipPanParam);
        E_CND(ipPanParam != PAN_PARAM_NULL);
	if(PAN_STATUS_OK != DCF_GetParamVal(ipPanParam, ipIndexes, &param_val))
	{
		PANOS_LOG_ERROR("Failed getting current IP address");
	}
	else
	{
		rv = buf;
                }
E_EXIT:
	return rv;
}

void tr069_rpa_registerParams(cwmp_param_t *t)
{

	cwmp_params_register(t, rpa_param_handlers);	
}

void tr069_rpa_unregisterParams(cwmp_param_t *t)
{
	PANOS_DECLARE_FUNCTION("tr069_rpa_unregisterParams");

	cwmp_params_unregister(t, rpa_param_handlers);
}

int tr069_rpa_set_param_notification(cwmp_param_handler_t *handler, u32 indexes[MAX_CWMP_INDEXES],
									 int n_indexes, uint32_t notification)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    int rv = -1;
    DataModelItem_t *pCfgParam = (DataModelItem_t*)handler->data;
    TR069_RPA_ACTIVE_PARAM_LISTENER *listener = NULL;
    char *paramName = cwmp_param_instance_name(handler->name, indexes, n_indexes);
    PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;
    PANOS_DECLARE_FUNCTION("tr069_rpa_set_param_notification");

    E_CND(NULL!=paramName);

    if (handler->flags & CWMP_FLAG_TR069_RPA){

	PANOS_LOG_INFO("param %s notification=%d", paramName, notification);

	for(listener = &tr069_rpa_active_param_listener_root ; listener->next != NULL ; listener = listener->next)
	{
	    if(!strcmp(listener->next->name, paramName))
	    {
		PANOS_LOG_INFO("param %s found in active params list", paramName);
		break;
	    }
	}

	if(notification == CWMP_NOTIFICATION_ACTIVE)
	{
	    if(listener->next)
	    {
		PANOS_LOG_INFO("param %s already registered", paramName);
	    }
	    else
	    {
		cwmpIndexesToIvec(indexes, iVec);
		listener->next = (TR069_RPA_ACTIVE_PARAM_LISTENER*)PANOS_CAlloc(1u, sizeof(TR069_RPA_ACTIVE_PARAM_LISTENER));
		E_CND(listener->next != NULL);
		listener->next->name = paramName;
		/* to avoid cleanup */
		paramName = NULL;
		stat = DCF_TRAP_New(tr069_rpa_dcf_value_change_cb, &listener->next->trapH);
		E(stat);
		stat = DCF_TRAP_AddValChangeListener(listener->next->trapH, pCfgParam->param, iVec);
		E(stat);
	    }
	    /* to avoid cleanup */
	    listener = NULL;
	}
	/* if this is a transition to passive and listener has been found, it will be cleaned up in the
	   EXIT clause sine listener is not null and so is listener->next */
    }
    else{
	/* active notifications are only supported for MW params */
	E_CND(notification != CWMP_NOTIFICATION_ACTIVE);
    }

    stat = PAN_STATUS_OK;
		
E_EXIT:

    switch(stat){
	case PAN_STATUS_OK:
	    rv = CWMP_ERR_NO_ERROR;
	    break;
	case PAN_STATUS_UNSUPPORTED:
	    rv = CWMP_ERR_REQUEST_REJECTED;
	    break;
	default:
	    rv = CWMP_ERR_INTERNAL_ERROR;
	    break;
    }

    if(listener)
    {
	free_next_listener(listener);
    }
    PANOS_VFree(paramName);

    return rv;
}

int tr069_rpa_verifyParameterIndexes(const cwmp_param_handler_t *handler, const u32 indexes[MAX_CWMP_INDEXES], int n_indexes)
{ 
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    int rv = 0;
    uint32_t firstIndex;
    uint32_t numInstances;
    int i;

    PANOS_DECLARE_FUNCTION("tr069_rpa_verifyParameterIndexes");

    if(handler->u.simple_cb.get==tr069_rpa_getParam)
    {
	for(i = 0 ; i < n_indexes ; i++)
	{
	    stat = DCF_GetParamIndexRange(((DataModelItem_t*)handler->data)->param, 
					  i, &firstIndex, &numInstances);
	    if( (PAN_STATUS_OK != stat) ||
		(indexes[i] < firstIndex) ||
		(indexes[i] >= (firstIndex + numInstances)))
	    {
		PANOS_LOG_INFO("verification failed param=%s stat=%sOK dim=%d index=%d first=%d numInstances=%d", 
			       DCF_GetParamName(((DataModelItem_t*)handler->data)->param),
			       stat == PAN_STATUS_OK ? "" : "N", i, indexes[i], firstIndex, numInstances);
		rv = -1;
		break;
	    }
					  
	}
    }
    return rv;
}


cwmp_param_value_t tr069_rpa_getDCFParam(PAN_PARAM param, const int32_t *indexes, cwmp_error_t *err, const char *tr069_param_name)
{
	SYSTEM_STATUS stat;
	static char strParam[PAN_PARAM_MAX_STRLEN];
	PAN_PARAM_VAL val = {.string={.buf = strParam, .len = sizeof(strParam)}};
	cwmp_param_value_t rv = {};
	PAN_PARAM_IVECTOR_t iVec = PAN_PARAM_IVECTOR_INITIALIZER;

	PANOS_DECLARE_FUNCTION("tr069_rpa_getDCFParam");

	PANOS_LOG_INFO("TR069_param=%s pan_param=0x%x", tr069_param_name, param);
	if(indexes){
		memcpy(&iVec, indexes, sizeof(iVec));
	}
	stat = DCF_GetParamVal(param, iVec, &val);
	if(stat == PAN_STATUS_OK)
	{
		switch(DCF_GetParamType(param, true))
		{
		case PAN_DATATYPE_uint32: rv.uint32 = val.uint32; break;
		case PAN_DATATYPE_int32: rv.int32 = val.int32; break;
		case PAN_DATATYPE_boolean: rv.boolean = val.boolean ? 1 : 0; break;
		case PAN_DATATYPE_string: rv.string = PANOS_StrDup(val.string.buf); break;
		case PAN_DATATYPE_hexbinary: rv.string = PANOS_StrDup(val.string.buf); break;
		case PAN_DATATYPE_dateTime: rv.date = val.dateTime; break;
		case PAN_DATATYPE_panEnum: rv.string = PANOS_StrDup(DCF_Enum2Str(val.panEnum)); break;
		default:
			PANOS_LOG_FATAL("unexpected DCF type=%d param=%u",
				DCF_GetParamType(param, true), param);
			cwmp_error_set(err, CWMP_ERR_INVALID_PARM_TYPE, "invalid param type");
			break;
		}
	}
	else
	{
		cwmp_error_set(err, CWMP_ERR_INTERNAL_ERROR, "failed param: %s", tr069_param_name);
	}

	return rv;
}

cwmp_param_status_t tr069_rpa_setDCFParam(PAN_PARAM param, const int32_t *indexes, cwmp_param_value_t value, cwmp_error_t *err)
{
	PAN_PARAM_VAL panVal;
	
	PANOS_DECLARE_FUNCTION("tr069_rpa_setDCFParam");

	switch(DCF_GetParamType(param, true))
	{
	case PAN_DATATYPE_uint32: panVal.uint32 = value.uint32; break;
	case PAN_DATATYPE_int32: panVal.int32 = value.int32; break;
	case PAN_DATATYPE_boolean: panVal.boolean = value.boolean ? true : false ; break;
	case PAN_DATATYPE_string: panVal.string.buf = value.string; break;
	case PAN_DATATYPE_dateTime: panVal.dateTime = value.date; break;
	case PAN_DATATYPE_panEnum: panVal.panEnum = DCF_Str2Enum(param, value.string); break;
	default:
		PANOS_LOG_FATAL("unexpected DCF type=%d param=%u",
			DCF_GetParamType(param, true), param);
		cwmp_error_set(err, CWMP_ERR_INVALID_PARM_NAME, "invalid param name");
		E_GO_ERR("unexpected DCF type");
		break;
	}

	if(DCF_SetParamVal(param, indexes, &panVal) != PAN_STATUS_OK)
	{
		cwmp_error_set(err, CWMP_ERR_INVALID_PARM_VAL, "set param failure");
	}
E_EXIT:

	return CWMP_PARAM_STATUS_OK;
}

#define PARAM_MAX_LENGTH                     (256)

SYSTEM_STATUS TR069_RPA_Init(void)
{
	SYSTEM_STATUS status = PAN_STATUS_OK;
	uint32_t i;
	cwmp_param_handler_t *pNewLine = NULL;
    DataModelItem_t* pItem = NULL;
       // SamplerItem_t *pSamplerItem = NULL;
    int numDMItems;
/*    DIAGNOSTICS_CA  ca_diagnostics = {0};
    UBYTE card_id[PARAM_MAX_LENGTH]= {0};*/
	
    NS_MSG_EVENT_LISTENER_H listener_h = {0};


	const PAN_ATTR_VAL *pCwmpDisable;
	
	PANOS_DECLARE_FUNCTION("TR069_RPA_Init");
#ifdef PAN_SNMP
	(void)DCF_EnableAutoPulling();
#endif

	/* - load default values into set */
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP_ACS__USERNAME, Scwmp "/" Susername); E(status);
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP_ACS__PASSWORD, Scwmp "/" Spassword); E(status);
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_ENABLED, Scwmp "/" Speriodic_inform "/" Senabled); E(status);
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_U_CWMP__PERIODIC_INFORM_INTERVAL, Scwmp "/" Speriodic_inform "/" Sinterval); E(status);
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP__CONN_REQ_USERNAME, Scwmp "/" Sconn_req_username); E(status);
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP__CONN_REQ_PASSWORD, Scwmp "/" Sconn_req_password); E(status);
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP__CONN_REQ_REALM, Scwmp "/" Sconn_req_realm); E(status);
	status = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_U_CWMP__CONN_REQ_PORT, Scwmp "/" Sconn_req_port); E(status);

	/* - handle PANMW_ATTR_CODE_B_CWMP__DISABLED */
	pCwmpDisable = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_B_CWMP__DISABLED);
	toggle_cwmp(!(pCwmpDisable->ds.boolean), TR069_RPA_READY_NETWORK);
	status = PAN_CONF_ATTR_RegisterChangeListener(TR069_RPA_ATTR_Listener); E(status);	

	E(status);
	
	/* allocate according to config table plus one for null terminator */
        status = PAN_DM_Init();
     	E(status);
        numDMItems = getTotalItemsNum();
        if (numDMItems > 0)
        {
            rpa_param_handlers = PANOS_CAlloc(numDMItems+1, sizeof(cwmp_param_handler_t));
            E_SET(rpa_param_handlers != NULL, status, PAN_STATUS_FAILURE);

            tr069_rpa_active_param_listener_root.next = NULL;
            PANOS_LOG_INFO("Start Loading parameters from data model, items num: %d", numDMItems);
            pNewLine = &rpa_param_handlers[0];
            pItem = getNextDataModelItem();  
        }
        else /*Meaning for some reason we failed to load the data model*/
        {
            pItem = NULL; /*no params will be registered, panorama will only do remote actions */
            PANOS_LOG_FATAL("Failed to load Data Model");
        }
       
        while (pItem!= NULL)
        {
            pNewLine->name = pItem->name;
            pNewLine->data = pItem;
            switch (pItem->type)
            {
                case DM_PARAM:
                {
                    PANOS_LOG_INFO("param processing for %s", pNewLine->name);
		    pNewLine->type = type_dcf_2_cwmp(DCF_GetParamType(pItem->param, false));
                    /* TBD hard coded values */
                    pNewLine->access = CWMP_PARAM_ACCESS_NONE;
                    if (pItem->dmFlags & DM_FLAG_ACCESS_READ)
                    { 
			pNewLine->access |= CWMP_PARAM_ACCESS_READ;
                    }
                    if (pItem->dmFlags & DM_FLAG_ACCESS_WRITE)
                    {
			pNewLine->access |= CWMP_PARAM_ACCESS_WRITE;
                    }
                    pNewLine->notification = (pItem->dmFlags & DM_FLAG_NOTIFICATION_SUPPORTED)? CWMP_NOTIFY_NONE : CWMP_NOTIFY_DISABLED;
                    if (pItem->dmFlags & DM_FLAG_FORCED_INFORM)
                    {
                        pNewLine->notification |= CWMP_NOTIFY_FORCE_INFORM;
                        PANOS_LOG_INFO("FORCED INFORM PARAM %s", pNewLine->name);
                    }
                    pNewLine->u.simple_cb.get = tr069_rpa_getParam;
                    pNewLine->u.simple_cb.set = tr069_rpa_setParam;
                    pNewLine->flags = CWMP_FLAG_TR069_RPA;
                    break;
                }
                case DM_OBJECT:
                {
                    PANOS_LOG_INFO("adding object=%s at %p, param: %u", pItem->name, pNewLine, pItem->param);
                    pNewLine->access = CWMP_PARAM_ACCESS_READ;
                    pNewLine->notification = (pItem->dmFlags & DM_FLAG_NOTIFICATION_SUPPORTED)? CWMP_NOTIFY_NONE : CWMP_NOTIFY_DISABLED;
                    pNewLine->delete = NULL;
                    if(pItem->param == PAN_PARAM_NULL)
                    {
			pNewLine->type = CWMP_PARAM_TYPE_OBJECT;
			pNewLine->u.object_cb.is_exists = cwmp_params_always_exists;
                    }
                    else
                    {
       			pNewLine->type = CWMP_PARAM_TYPE_MULTI_INSTANCE_OBJECT;
			pNewLine->u.multi_instance_object_cb.is_exists = cwmp_params_always_exists;
			pNewLine->u.multi_instance_object_cb.get_next_index = tr069_rpa_get_next_index;
                    }
                    break;
                }
                case DM_NUMBER_PARAM:
                {
                    PANOS_LOG_INFO("adding number-param=%s", pItem->name);
		    pNewLine->access = CWMP_PARAM_ACCESS_READ;
		    pNewLine->notification = CWMP_NOTIFY_DISABLED;
		    pNewLine->delete = NULL;
                    pNewLine->type = CWMP_PARAM_TYPE_UNSIGNED_INT;
                    pNewLine->u.simple_cb.get = tr069_rpa_getParamNumInstances;
                    break;
                }
                default:
                    break;
            }
            pNewLine++;
            pItem = getNextDataModelItem();
        }
        
	tr069_rpa_method_ops.open_methods = tr069_rpa_openMethods;
	tr069_rpa_method_ops.close_methods = tr069_rpa_closeMethods;
	tr069_rpa_method_ops.method_table = g_tr069CfgRpcHandlers;
	mt_cwmp_method_ops_register(&tr069_rpa_method_ops);

    if (numDMItems > 0)
    {
        pNewLine->name = NULL;
        toggle_cwmp(true, TR069_RPA_READY_DATAMODEL);
    }

	status = PAN_STATUS_OK;

E_EXIT:

	return status;
}

static void toggle_cwmp(bool toActive, uint32_t readyEvent )
{
	static bool isActive=false;
	static uint32_t readyBitMask=0U;
	PANOS_DECLARE_FUNCTION("toggle_cwmp");
	/* - Toggle bits on/off in the ready-bitmask */
	readyBitMask|=readyEvent;
	if (!toActive)
	{
		readyBitMask-=readyEvent;
	} else{}
	PANOS_LOG_INFO("cwmp isActive=%d toActive=%d readyEvent=%d readyBitMask=%d",(isActive)?1:0,(toActive)?1:0,readyEvent,readyBitMask);
	/* - Toggle cwmp on/off, if all is ready */
	if (toActive && !isActive && (readyBitMask == TR069_RPA_READY_FOR_CWMP))
	{
		PANOS_LOG_INFO("loading mt_cwmp");
		mt_cwmp_open();
		mt_cwmp_startup();
		isActive=true;
	}
	else if (!toActive && isActive && (readyBitMask !=TR069_RPA_READY_FOR_CWMP) )
	{
		PANOS_LOG_INFO("killing mt_cwmp");
		mt_cwmp_shutdown();
		mt_cwmp_close();
		isActive=false;
	}
	else
	{
		PANOS_LOG_INFO("nothing to do");
	}
}

static void TR069_RPA_ATTR_Listener(PANMW_ATTR_CODE_t attrCode, const PAN_ATTR_VAL *pValue){
    cwmp_error_t err;

    memset(&err, 0, sizeof(err));

    if (attrCode==PANMW_ATTR_CODE_B_CWMP__DISABLED && (pValue->dt== PAN_DATATYPE_boolean))
    {
	toggle_cwmp(!(pValue->ds.boolean), TR069_RPA_READY_NETWORK);
    }
    if (PANMW_ATTR_CODE_S_CWMP_ACS__ACTIVE_URL == attrCode)
    {
	mt_cwmp_param_management_server_set_acs_url(pValue->ds.string.buf, &err);
	if(CWMP_ERR_INVALID_PARM_VAL == err.code)
	{
	    mt_cwmp_param_management_server_set_acs_url("",NULL);
	}
	cwmp_error_clear (&err);
    }
}


static void cwmpIndexesToIvec(const u32 indexes[MAX_CWMP_INDEXES], PAN_PARAM_IVECTOR_t iVec)
{
    int i;
    for( i = 0 ; i < MAX_CWMP_INDEXES ; i++ )
    {
	if(0U == indexes[i]){
	    break;
	}
	iVec[i] = (int32_t)indexes[i];
    }
}

SYSTEM_STATUS TR069_RPA_Term(void){
	toggle_cwmp(false, TR069_RPA_READY_DATAMODEL);
	mt_cwmp_method_ops_unregister(&tr069_rpa_method_ops);
	while(tr069_rpa_active_param_listener_root.next)
	{
		free_next_listener(&tr069_rpa_active_param_listener_root);
	}
        PAN_DM_Term();
	PANOS_VZFree(rpa_param_handlers);
	return PAN_STATUS_OK;
}

void TR069_RPA_NotifyConReq(void *data){
	mt_cwmp_init_transaction(CWMP_EVENT_CODE_CONNECTION_REQUEST, NULL);
}

#if 0 /*ylevi: TODO: old functions to link cwmp to DCF - fix those and enable them - for KDG phase 2*/
static void tr069_rpa_dcfParamChangedListener(....){
	p_cwmp_test_ops->changed(p_cwmp_test_rg_entity);
}

param template
{ <name-str>, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, 0, NULL, { .simple_cb = { dhcps_lease_param_get } }, Shostname},

#define RPA_HANDLER(name, param)
#endif /* 0 */
