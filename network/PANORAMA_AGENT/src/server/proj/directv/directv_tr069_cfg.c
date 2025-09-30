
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
 {"Device.DeviceInfo.SoftwareVersion",                                      	PAN_PARAM_S_INFO_SW_VERSION,                                   "r", false },
 {"Device.DeviceInfo.X_NDS_COM_APPVersion",                                 	PAN_PARAM_S_X_NDS_COM_APPVERSION,                              "r", false },
 {"Device.DeviceInfo.X_NDS_COM_DRMVersion",                                 	PAN_PARAM_S_X_NDS_COM_DRMVERSION,                              "r", false },
 {"Device.DeviceInfo.X_NDS_COM_SDKVersion",                                 	PAN_PARAM_S_X_NDS_COM_SDKVERSION,                              "r", false },
 {"Device.X_NDS_COM_Obj.3G.IPAddress",                                      	PAN_PARAM_S_3G_IPADDRESS,                                      "r", false },
 {"Device.X_NDS_COM_Obj.ActiveMACAddress",                                  	PAN_PARAM_S_ACTIVE_MACADDRESS,                                 "r", false },
 {"Device.X_NDS_COM_Obj.IP_ConnectionType",                                 	PAN_PARAM_S_IP_CONNECTION_TYPE,                                "r", false },
 {"Device.X_NDS_COM_Obj.Screen.InputCapabilities",                          	PAN_PARAM_S_SCREEN_INPUT_CAPABILITIES,                         "r", false },
 {"Device.X_NDS_COM_Obj.Screen.Orientation",                                	PAN_PARAM_S_SCREEN_ORIENTATION,                                "r", false },
 {"Device.X_NDS_COM_Obj.Screen.Resolution",                                 	PAN_PARAM_S_SCREEN_RESOLUTION,                                 "r", false },
 {"Device.X_NDS_COM_Obj.SystemInfo.Cpu",                                    	PAN_PARAM_S_SYSTEM_INFO_CPU,                                   "r", false },
 {"Device.X_NDS_COM_Obj.SystemInfo.OS",                                     	PAN_PARAM_S_SYSTEM_INFO_OS,                                    "r", false },
 {"Device.X_NDS_COM_Obj.User.AccountId",                                    	PAN_PARAM_S_USER_ACCOUNT_ID,                                   "r", false },
 {"Device.X_NDS_COM_Obj.User.Location",                                     	PAN_PARAM_S_USER_LOCATION,                                     "r", false },
 {"Device.X_NDS_COM_Obj.WLAN.ConnectionSpeed",                              	PAN_PARAM_U_WLAN_CONNECTION_SPEED,                             "r", false },
 {"Device.X_NDS_COM_Obj.WLAN.Encryption",                                   	PAN_PARAM_S_WLAN_ENCRYPTION,                                   "r", false },
 {"Device.X_NDS_COM_Obj.WLAN.IPAddress",                                    	PAN_PARAM_S_WLAN_IPADDRESS,                                    "r", false },
 {"Device.X_NDS_COM_Obj.WLAN.MACAddress",                                   	PAN_PARAM_S_WLAN_MACADDRESS,                                   "r", false },
 {"Device.X_NDS_COM_Obj.WLAN.SSID",                                         	PAN_PARAM_U_WLAN_SSID,                                         "r/w", false },
 {"Device.X_NDS_COM_Obj.WLAN.SignalStrength",                               	PAN_PARAM_U_WLAN_SIGNAL_STRENGTH,                              "r", false },
};


TR069_CFG_PARAM_LIST g_tr069CfgParamList = {
    .param = params,
    .num = sizeof(params)/sizeof(params[0])
};

static TR069_CFG_SAMPLER samplers[] = {
	{
		.sampler=PAN_SAMPLER_EVENT_LOG,
		.objects = { "Device.X_NDS_COM_Obj.EventLog.", 
				     "Device.X_NDS_COM_Obj.EventLog.%u." 
				   },
		.params = {
		           { "Device.X_NDS_COM_Obj.EventLog.%u.EventCode", PAN_PARAM_S_EVENT_CODE},
  	               { "Device.X_NDS_COM_Obj.EventLog.%u.EventDescription", PAN_PARAM_S_EVENT_DESCRIPTION},
                   { "Device.X_NDS_COM_Obj.EventLog.%u.Timestamp", PANDB_TimeStamp},
            	   { NULL, PAN_PARAM_NULL }
				  },
		.attribs = {
		             { "Device.X_NDS_COM_Obj.EventLogLastRead", PANDB_ATTRIB_LastRead},
               		 { "Device.X_NDS_COM_Obj.EventLogNumberOfEntries", PANDB_ATTRIB_NumItems},
          			 { NULL, PANDB_ATTRIB_NULL}
				   },
		.sampleIndex=0U,
	},
	{
		.sampler=PAN_SAMPLER_PERFORMANCE_LOG,
		.objects = { "Device.X_NDS_COM_Obj.PerformanceLog.", 
               		  "Device.X_NDS_COM_Obj.PerformanceLog.%u." 
				   },
		.params = {
		            { "Device.X_NDS_COM_Obj.PerformanceLog.%u.ConnectionType", PAN_PARAM_S_CONNECTION_TYPE},
         			{ "Device.X_NDS_COM_Obj.PerformanceLog.%u.ContentSource", PAN_PARAM_S_CONTENT_SOURCE},
        			{ "Device.X_NDS_COM_Obj.PerformanceLog.%u.Bitrate", PAN_PARAM_I_BITRATE},
		        	{ "Device.X_NDS_COM_Obj.PerformanceLog.%u.BandWidth", PAN_PARAM_I_BANDWIDTH},
        			{ "Device.X_NDS_COM_Obj.PerformanceLog.%u.BufferDuration", PAN_PARAM_I_BUFFER_DURATION},
		        	{ "Device.X_NDS_COM_Obj.PerformanceLog.%u.Timestamp", PANDB_TimeStamp},
        			{ NULL, PAN_PARAM_NULL}
				  },
		.attribs = {
		            { "Device.X_NDS_COM_Obj.PerformanceLogLastRead", PANDB_ATTRIB_LastRead},
        			{ "Device.X_NDS_COM_Obj.PerformanceLogNumberOfEntries", PANDB_ATTRIB_NumItems},
           			{ NULL, PANDB_ATTRIB_NULL}
				   },
		.sampleIndex=0U,
	},
};

struct TR069_CFG_SAMPLER_LIST g_samplerList = {
	.objects=samplers,
	.len=sizeof(samplers)/sizeof(samplers[0]),
};

static TR069_CFG_OBJECT objects[] = {
{"Device.DeviceInfo.", PAN_PARAM_NULL, 0},
{"Device.ManagementServer.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.User.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.WLAN.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.SystemInfo.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.3G.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.Screen.", PAN_PARAM_NULL, 0},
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
};

const char *g_tr069CfgForcedInformParams[] = {
	"Device.DeviceInfo.Manufacturer",
	"Device.DeviceInfo.ManufacturerOUI",
	"Device.DeviceInfo.ProductClass",
	"Device.DeviceInfo.SerialNumber",
	"Device.DeviceInfo.HardwareVersion",
	"Device.DeviceInfo.SoftwareVersion",
	"Device.DeviceInfo.X_NDS_COM_DRMVersion",
	"Device.DeviceInfo.X_NDS_COM_APPVersion",
	"Device.DeviceInfo.X_NDS_COM_SDKVersion",
	"Device.DeviceInfo.ProvisioningCode",
	"Device.DeviceInfo.UpTime",
	"Device.ManagementServer.URL",
	"Device.ManagementServer.ParameterKey",
	"Device.ManagementServer.ConnectionRequestURL",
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


static const char *stdParams[] = {
		DEV_INFO_SoftwareVersion,
		MGMT_SERVER_ConnectionRequestURL,
		DEV_INFO_Description,
		DEV_INFO_SerialNumber,
		MGMT_SERVER_UpgradesManaged,
		MGMT_SERVER_ParameterKey,
		DEV_INFO_Manufacturer,
		MGMT_SERVER_Username,
		DEV_INFO_ModelName,
		MGMT_SERVER_PeriodicInformInterval,
		MGMT_SERVER_PeriodicInformEnable,
		DEV_INFO_ProductClass,
		DEV_INFO_ProvisioningCode,
		MGMT_SERVER_PeriodicInformTime,
		DEV_INFO_AdditionalSoftwareVersion,
		MGMT_SERVER_ConnectionRequestUsername,
		MGMT_SERVER_URL,
		MGMT_SERVER_ConnectionRequestPassword,
		DEV_INFO_ManufacturerOUI,
		DEV_INFO_HardwareVersion,
		MGMT_SERVER_Password,
};
TR069_CFG_STD_OBJ_LIST(stdParams);

SYSTEM_STATUS TR069_CFG_Init(void)
{
    PAN_CONF_ATTR_LoadDefault(PANMW_ATTR_CODE_S_CWMP_ACS__DEFAULT_URL,  Scwmp "/" Sacs_url);
    return PAN_STATUS_OK;
}

void TR069_CFG_Term(void)
{
}

                

