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

#include <time.h>

#include "pan_common.h"

#include "tr069_cfg.h"
#include "tr069_rpa.h"
#include "cwmp_params.h"
#include "mt_cwmp_params.h"
#include "rg_conf_entries.h"
#include "dcf.h"

struct timespec StartTime;

static cwmp_param_status_t DevInfo_SetProvCode(cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err);

/* Param 'getters' */
static cwmp_param_value_t DevInfo_GetFixedStrParam(
		cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);
static cwmp_param_value_t DevInfo_GetUpTime(
		cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);
static cwmp_param_value_t DevInfo_GetGenericParam(
		cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err);

static cwmp_param_value_t DevInfo_GetFixedStrParam(
		cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	cwmp_param_value_t ret;
	ret.string = PANOS_StrDup(param->data);
	return ret;
}

static cwmp_param_value_t DevInfo_GetUpTime(
		cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	long tmp;
	cwmp_param_value_t rv;
	struct timespec currentT;

	PANOS_TIME_GetRTC(&currentT);
	tmp = currentT.tv_sec - StartTime.tv_sec;
	rv.uint32 = (unsigned)tmp;
	return rv;
}

static cwmp_param_value_t DevInfo_GetGenericParam(
		cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_error_t *err)
{
	TR069_CFG_PARAM_MAP *pParamMap =  (TR069_CFG_PARAM_MAP*)param->data;
	cwmp_param_value_t ret;
	if((pParamMap == NULL) || (pParamMap->param == PAN_PARAM_NULL)){
		ret.string = PANOS_StrDup("");
	}
	else{
		ret = tr069_rpa_getDCFParam(pParamMap->param, pParamMap->indexes, err, param->name);
	}
	return ret;
}

static cwmp_param_status_t DevInfo_SetProvCode(
		cwmp_param_handler_t *param, u32 indexes[MAX_CWMP_INDEXES], cwmp_param_value_t value, cwmp_error_t *err)
{
	PAN_ATTR_VAL attrVal;
	attrVal.dt = PAN_DATATYPE_string;
	attrVal.ds.string.buf = value.string;
	PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_S_PROV_CODE, &attrVal);
	return mt_cwmp_param_gen_set(param, indexes, value, err);
}

/* Handlers Array */
static char emptyStr[] = "";

static cwmp_param_handler_t DevInfo_Handlers[] = {
	{ Sdevice "." Sdev_info ".", CWMP_PARAM_TYPE_OBJECT, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .object_cb = { cwmp_params_always_exists } } },

	/* Fixed Strings */
	{ DEV_INFO_AdditionalSoftwareVersion, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetFixedStrParam } }, emptyStr },
	{ DEV_INFO_EnabledOptions, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetFixedStrParam } }, emptyStr },
	{ DEV_INFO_DeviceStatus, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetFixedStrParam } }, "Up" },

	/* Generic Params from DCF */
/*	{ DEV_INFO_HardwareVersion, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devInfo_HardwareVersion },
	{ DEV_INFO_Manufacturer, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devId_Manufacturer },
	{ DEV_INFO_ManufacturerOUI, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devId_ManufacturerOUI },
	{ DEV_INFO_ModelName, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devInfo_ModelName },
	{ DEV_INFO_ProductClass, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devId_ProductClass },
	{ DEV_INFO_AdditionalHardwareVersion, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devInfo_AdditionalHardwareVersion },
	{ DEV_INFO_SerialNumber, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devId_SerialNumber },
	{ DEV_INFO_SoftwareVersion, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devInfo_SoftwareVersion },

	{ DEV_DeviceSummary, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
        { .simple_cb = { DevInfo_GetGenericParam } }, &g_tr069CfgGenericParams.devInfo_DeviceSummary},*/
	
	/* other */
	{ DEV_INFO_ProvisioningCode, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ_WRITE, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { mt_cwmp_param_gen_get, DevInfo_SetProvCode } }, Scwmp "/" Sprovisioning_code },
	{ DEV_INFO_Description, CWMP_PARAM_TYPE_STRING, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { mt_cwmp_param_gen_get } }, Snon_persistent "/" Scpe_description },
	{ DEV_INFO_UpTime, CWMP_PARAM_TYPE_UNSIGNED_INT, CWMP_PARAM_ACCESS_READ, CWMP_NOTIFY_DISABLED, NULL,
		{ .simple_cb = { DevInfo_GetUpTime } }, NULL },

	{ NULL }
};

const cwmp_param_handler_t* tr069_device_info_handlers = DevInfo_Handlers;

void tr069_device_info_object_init(void)
{
	cwmp_param_handler_t *handler_itr = DevInfo_Handlers;
	TR069_CFG_PARAM_MAP *pParamMap;
	PAN_ATTR_VAL attrVal;

	PANOS_DECLARE_FUNCTION("tr069_device_info_object_init");

	for(handler_itr = DevInfo_Handlers ; handler_itr->name != NULL ; handler_itr++)
	{
		if(handler_itr->type != CWMP_PARAM_TYPE_STRING){
			continue;
		}

		if(handler_itr->u.simple_cb.get != DevInfo_GetGenericParam){
			continue;
		}

		pParamMap = (TR069_CFG_PARAM_MAP*)(handler_itr->data);
		PANOS_LOG_INFO("param_mapping %s %s %u", handler_itr->name,
				DCF_GetParamName(pParamMap->param), pParamMap->param);
	}

	PANOS_TIME_GetRTC(&StartTime);
	attrVal.dt = PAN_DATATYPE_string;
	attrVal.ds.string.buf = set_get_path_strz(rg_conf, Scwmp "/" Sprovisioning_code);
	PAN_CONF_ATTR_Set(PANMW_ATTR_CODE_S_PROV_CODE, &attrVal);
	PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_GENERIC__CPE_DESCRIPTION, Snon_persistent "/" Scpe_description);
}

