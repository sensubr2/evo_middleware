
/*Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

	


#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "pan_params.h"
#include "rg_conf_entries.h"				
#include "pan_conf.h"


static TR069_CFG_PARAM params[] = {
	{"Device.DeviceInfo.Manufacturer", PAN_PARAM_S_INFO_MANUFACTURER, "r", true},
	{"Device.DeviceInfo.ManufacturerOUI", PAN_PARAM_S_INFO_MANUFACTURER_OUI, "r", true},
	{"Device.DeviceInfo.ProductClass", PAN_PARAM_S_INFO_PRODUCT_CLASS, "r", true},
	{"Device.DeviceInfo.SerialNumber", PAN_PARAM_S_INFO_SERIAL_NUMBER, "r", true},
};


TR069_CFG_PARAM_LIST g_tr069CfgParamList = {
	.param = params,
	.num = sizeof(params)/sizeof(params[0])
};

static TR069_CFG_OBJECT objects[] = {
};


struct TR069_CFG_OBJECT_LIST g_tr069CfgObjectList = {
	.objects = objects,
	.len = sizeof(objects)/sizeof(objects[0])
};

cwmp_session_methods_t g_tr069CfgRpcHandlers[] = {
	{ NULL }
};

num2str_t g_tr069CfgCwmpEvents[0];
lookup_t event_codes_proj_lookup = {.table = g_tr069CfgCwmpEvents, .len = ARRAY_SIZE(g_tr069CfgCwmpEvents)};
				
struct TR069_CFG_GENERIC_PARAMS_Tag g_tr069CfgGenericParams = 
{
	.devId_Manufacturer = {PAN_PARAM_S_INFO_MANUFACTURER, NULL},
	.devId_ManufacturerOUI  = {PAN_PARAM_S_INFO_MANUFACTURER_OUI, NULL},
	.devId_ProductClass = {PAN_PARAM_S_INFO_PRODUCT_CLASS, NULL},
	.devId_SerialNumber = {PAN_PARAM_S_INFO_SERIAL_NUMBER, NULL},
	/* Device info */
};

const char *g_tr069CfgForcedInformParams[] = {
	NULL
};

const char * g_tr069CfgForcedActiveParams[] = {
	NULL
};

static TR069_CFG_NUMBER_PARAM numberParams[] = {
};


struct TR069_CFG_NUMBER_PARAM_LIST g_tr069CfgNumberParamsList = {
    .params = numberParams,
    .len = sizeof(numberParams)/sizeof(numberParams[0])
};


static const char *stdParams[] = {"Device.DeviceInfo.UpTime",
};
TR069_CFG_STD_OBJ_LIST(stdParams);
			   
SYSTEM_STATUS TR069_CFG_Init(void)
{
	PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL,  Scwmp "/" Sacs_url);
  	return   PAN_STATUS_OK;
}

void TR069_CFG_Term(void)
{
}

				

