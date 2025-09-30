/*
Copyright (c) NDS Limited 2012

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
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "tr069_rpc_common.h"
#include "pan_params.h"
#include "rg_conf_entries.h"
#include "mt_cwmp.h"
#include "cwmp_soap_strings.h"
#include "cwmp_soap_encoder.h"
#include "proj_dcf_cfg.h"
#include "pan_common.h"
#include "pan_db.h"

extern SYSTEM_STATUS mt_req_server_rnc_Init(void);
extern void mt_req_server_rnc_Term(void);

/*============================================================================*\
  Description:
  Returns	:
  Parameters :
\*============================================================================*/
SYSTEM_STATUS TR069_CFG_Init(void)
{
	SYSTEM_STATUS	   sysStat = PAN_STATUS_OK;
	
	PANOS_DECLARE_FUNCTION("TR069_CFG_Init");
	PANOS_LOG_FN_ENTRY();

	sysStat = PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL, Scwmp "/" Sacs_url); E(sysStat);

	sysStat = mt_req_server_rnc_Init(); E(sysStat);

	sysStat = PAN_STATUS_OK;
E_EXIT :

	return sysStat;
}

void TR069_CFG_Term(void){
	mt_req_server_rnc_Term();
}

num2str_t g_tr069CfgCwmpEvents[] = {
	{X_NDS_COM_RESET_EVENT, "M X_NDS_COM_Reset"},
	{X_NDS_COM_UNEXPECTED_SHUTDOWN_EVENT, "M X_NDS__COM_UNEXPECTED_SHUTDOWN"},
};
lookup_t event_codes_proj_lookup = {.table = g_tr069CfgCwmpEvents, .len = ARRAY_SIZE(g_tr069CfgCwmpEvents)};

cwmp_session_methods_t g_tr069CfgRpcHandlers[] = {
	{.method_string = "X_NDS_COM_Reset", .func = X_NDS_COM_RESET_Handler},
	{ NULL }
};

static int32_t CurrentIPIndexes[] = {1};

struct TR069_CFG_GENERIC_PARAMS_Tag g_tr069CfgGenericParams =
{
	.currentIP = {PAN_PARAM_S_LAN_i_IP_ADRESS, CurrentIPIndexes},
	.devId_Manufacturer = {PAN_PARAM_S_STB_MANUFACTURER, NULL},
	.devId_ManufacturerOUI = {PAN_PARAM_S_INFO_MANUFACTURER_OUI, NULL},
	.devId_ProductClass = {VIRTUAL_PARAM_S_PRODUCT_CLASS, NULL},
	.devId_SerialNumber = {PAN_PARAM_S_STB_ID, NULL},
	
	/* Device info */
	.devInfo_HardwareVersion = {PAN_PARAM_S_STB_HW_VERSION, NULL},
	.devInfo_SoftwareVersion = {PAN_PARAM_S_STB_SW_VERSION, NULL},
	.devInfo_ModelName= {PAN_PARAM_S_STB_MODEL_NAME, NULL},
	.devInfo_DeviceStatus = {PAN_PARAM_S_STB_DEVICE_STATUS, NULL},
	.devInfo_DeviceSummary = {VIRTUAL_PARAM_S_DEVICE_SUMMARY, NULL},
};

const char *g_tr069CfgForcedInformParams[] =
{
	DEV_DeviceSummary,
	DEV_INFO_HardwareVersion,
	DEV_INFO_SoftwareVersion,
	MGMT_SERVER_ParameterKey,
	MGMT_SERVER_ConnectionRequestURL,
	NULL
};

const char *g_tr069CfgForcedActiveParams[] =
{
	NULL
};

static const char *stdParams[] = {
	DEV_INFO_HardwareVersion,
	DEV_INFO_Manufacturer,
	DEV_INFO_ManufacturerOUI,
	DEV_INFO_ModelName,
	DEV_INFO_ProductClass,
	DEV_INFO_SerialNumber,
	DEV_INFO_SoftwareVersion,
	DEV_INFO_DeviceStatus,
	DEV_INFO_Description,
	DEV_INFO_UpTime,
	DEV_DeviceSummary,
	MGMT_SERVER_URL,
	MGMT_SERVER_PeriodicInformEnable,
	MGMT_SERVER_PeriodicInformInterval,
	MGMT_SERVER_PeriodicInformTime,
	MGMT_SERVER_ParameterKey,
	MGMT_SERVER_ConnectionRequestURL,
	MGMT_SERVER_ConnectionRequestUsername,
	MGMT_SERVER_ConnectionRequestPassword,
	MGMT_SERVER_UpgradesManaged
};
TR069_CFG_STD_OBJ_LIST(stdParams);


