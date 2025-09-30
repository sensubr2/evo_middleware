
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
#if 0
 {"Device.X_NDS_COM_Obj.MemoryStatus.Total",                                    PAN_PARAM_U_MEMORY_STATUS_TOTAL,                               "r", false},
 {"Device.X_NDS_COM_Obj.MemoryStatus.Free",										PAN_PARAM_U_MEMORY_STATUS_FREE,	                               "r", false},
 {"Device.X_NDS_COM_Obj.ProcessStatus.CPUUsage",                                PAN_RARAM_U_PROCESS_STATUS_PROCESS_CPU_USAGE,                  "r", false},
 {"Device.X_NDS_COM_Obj.ProcessStatus.Process.%u.PID",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_PID,                        "r", false},
 {"Device.X_NDS_COM_Obj.ProcessStatus.Process.%u.Command",				    PAN_RARAM_U_PROCESS_STATUS_PROCESS_COMMAND,                    "r", false},
 {"Device.X_NDS_COM_Obj.ProcessStatus.Process.%u.Size",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_SIZE,                       "r", false},
 {"Device.X_NDS_COM_Obj.ProcessStatus.Process.%u.Priority",				    PAN_RARAM_U_PROCESS_STATUS_PROCESS_PRIORITY,                   "r", false},
 {"Device.X_NDS_COM_Obj.ProcessStatus.Process.%u.CPUTime",					PAN_RARAM_U_PROCESS_STATUS_PROCESS_CPU_TIME,                   "r", false},
 {"Device.X_NDS_COM_Obj.ProcessStatus.Process.%u.State",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},

 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.Enable",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.RestTime",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.Name",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.Value",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.LastUpdate",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.MinValue",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.MinTime",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.MaxValue",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.TemperatureStatus.TemperatureSensor.%u.MaxTime",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},

 {"Device.X_NDS_COM_Obj.SupportedDataModel",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},

 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.CPUType",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.OSType",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.OSVersion",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.VideoCardModel",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.VideoMemory",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.VideoCardDriver",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.Broswers.%u.Version",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.HostProfile.HostEvent",							PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 
 {"Device.X_NDS_COM_Obj.PCShow.PCShowClient.Version",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
 {"Device.X_NDS_COM_Obj.PCShow.PCShowClient.ClientEvent",						PAN_RARAM_U_PROCESS_STATUS_PROCESS_STATE,                      "r", false},
#endif
 {"Device.X_NDS_COM_Obj.History.AppCrashes.LastRead",                       	PAN_PARAM_U_HISTORY_APP_CRASHES_LAST_READ,                     "rw", false },
 {"Device.X_NDS_COM_Obj.History.AppCrashes.Log.%u.Time",                    	PAN_PARAM_D_HISTORY_APP_CRASHES_LOG_i_TIME,                    "r", false },
 {"Device.X_NDS_COM_Obj.History.BitRate.LastRead",                          	PAN_PARAM_U_HISTORY_BIT_RATE_LAST_READ,                        "rw", false },
 {"Device.X_NDS_COM_Obj.History.BitRate.Log.%u.Time",                       	PAN_PARAM_D_HISTORY_BIT_RATE_LOG_i_TIME,                       "r", false },
 {"Device.X_NDS_COM_Obj.History.BitRate.Log.%u.Value",                      	PAN_PARAM_U_HISTORY_BIT_RATE_LOG_i_VALUE,                      "r", false },
 {"Device.X_NDS_COM_Obj.History.CatalogRetrievalDuration.LastRead",         	PAN_PARAM_U_HISTORY_CATALOG_RETRIEVAL_DURATION_LAST_READ,      "rw", false },
 {"Device.X_NDS_COM_Obj.History.CatalogRetrievalDuration.Log.%u.Time",      	PAN_PARAM_D_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_TIME,     "r", false },
 {"Device.X_NDS_COM_Obj.History.CatalogRetrievalDuration.Log.%u.Value",     	PAN_PARAM_U_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_VALUE,    "r", false },
 {"Device.X_NDS_COM_Obj.History.CdnErrors.LastRead",                        	PAN_PARAM_U_HISTORY_CDN_ERRORS_LAST_READ,                      "rw", false },
 {"Device.X_NDS_COM_Obj.History.CdnErrors.Log.%u.Time",                     	PAN_PARAM_D_HISTORY_CDN_ERRORS_LOG_i_TIME,                     "r", false },
 {"Device.X_NDS_COM_Obj.History.ChCh.LastRead",                             	PAN_PARAM_U_HISTORY_CH_CH_LAST_READ,                           "rw", false },
 {"Device.X_NDS_COM_Obj.History.ChCh.Log.%u.Time",                          	PAN_PARAM_D_HISTORY_CH_CH_LOG_i_TIME,                          "r", false },
 {"Device.X_NDS_COM_Obj.History.ChCh.Log.%u.Value",                         	PAN_PARAM_U_HISTORY_CH_CH_LOG_i_VALUE,                         "r", false },
 {"Device.X_NDS_COM_Obj.History.ConcurrencyErrors.LastRead",                	PAN_PARAM_U_HISTORY_CONCURRENCY_ERRORS_LAST_READ,              "rw", false },
 {"Device.X_NDS_COM_Obj.History.ConcurrencyErrors.Log.%u.Time",             	PAN_PARAM_D_HISTORY_CONCURRENCY_ERRORS_LOG_i_TIME,             "r", false },
 {"Device.X_NDS_COM_Obj.History.D3ModemCheckErrors.LastRead",               	PAN_PARAM_U_HISTORY_D3_MODEM_CHECK_ERRORS_LAST_READ,           "rw", false },
 {"Device.X_NDS_COM_Obj.History.D3ModemCheckErrors.Log.%u.Time",            	PAN_PARAM_D_HISTORY_D3_MODEM_CHECK_ERRORS_LOG_i_TIME,          "r", false },
 {"Device.X_NDS_COM_Obj.History.DroppedFrames.LastRead",                    	PAN_PARAM_U_HISTORY_DROPPED_FRAMES_LAST_READ,                  "rw", false },
 {"Device.X_NDS_COM_Obj.History.DroppedFrames.Log.%u.Time",                 	PAN_PARAM_D_HISTORY_DROPPED_FRAMES_LOG_i_TIME,                 "r", false },
 {"Device.X_NDS_COM_Obj.History.DroppedFrames.Log.%u.Value",                	PAN_PARAM_U_HISTORY_DROPPED_FRAMES_LOG_i_VALUE,                "r", false },
 {"Device.X_NDS_COM_Obj.History.ErrorsStat.LastRead",                       	PAN_PARAM_U_HISTORY_ERRORS_STAT_LAST_READ,                     "rw", false },
 {"Device.X_NDS_COM_Obj.History.ErrorsStat.Log.%u.Time",                    	PAN_PARAM_D_HISTORY_ERRORS_STAT_LOG_i_TIME,                    "r", false },
 {"Device.X_NDS_COM_Obj.History.ErrorsStat.Log.%u.Value",                   	PAN_PARAM_S_HISTORY_ERRORS_STAT_LOG_i_VALUE,                   "r", false },
 {"Device.X_NDS_COM_Obj.History.InHomeErrors.LastRead",                     	PAN_PARAM_U_HISTORY_IN_HOME_ERRORS_LAST_READ,                  "rw", false },
 {"Device.X_NDS_COM_Obj.History.InHomeErrors.Log.%u.Time",                  	PAN_PARAM_D_HISTORY_IN_HOME_ERRORS_LOG_i_TIME,                 "r", false },
 {"Device.X_NDS_COM_Obj.History.LaunchDuration.LastRead",                   	PAN_PARAM_U_HISTORY_LAUNCH_DURATION_LAST_READ,                 "rw", false },
 {"Device.X_NDS_COM_Obj.History.LaunchDuration.Log.%u.Time",                	PAN_PARAM_D_HISTORY_LAUNCH_DURATION_LOG_i_TIME,                "r", false },
 {"Device.X_NDS_COM_Obj.History.LaunchDuration.Log.%u.Value",               	PAN_PARAM_U_HISTORY_LAUNCH_DURATION_LOG_i_VALUE,               "r", false },
 {"Device.X_NDS_COM_Obj.History.LoginDuration.LastRead",                    	PAN_PARAM_U_HISTORY_LOGIN_DURATION_LAST_READ,                  "rw", false },
 {"Device.X_NDS_COM_Obj.History.LoginDuration.Log.%u.Time",                 	PAN_PARAM_D_HISTORY_LOGIN_DURATION_LOG_i_TIME,                 "r", false },
 {"Device.X_NDS_COM_Obj.History.LoginDuration.Log.%u.Value",                	PAN_PARAM_U_HISTORY_LOGIN_DURATION_LOG_i_VALUE,                "r", false },
 {"Device.X_NDS_COM_Obj.History.MbTransfered.LastRead",                     	PAN_PARAM_U_HISTORY_MB_TRANSFERED_LAST_READ,                   "rw", false },
 {"Device.X_NDS_COM_Obj.History.MbTransfered.Log.%u.Time",                  	PAN_PARAM_D_HISTORY_MB_TRANSFERED_LOG_i_TIME,                  "r", false },
 {"Device.X_NDS_COM_Obj.History.MbTransfered.Log.%u.Value",                 	PAN_PARAM_U_HISTORY_MB_TRANSFERED_LOG_i_VALUE,                 "r", false },
 {"Device.X_NDS_COM_Obj.History.SegmentDownloaded.LastRead",                	PAN_PARAM_U_HISTORY_SEGMENT_DOWNLOADED_LAST_READ,              "rw", false },
 {"Device.X_NDS_COM_Obj.History.SegmentDownloaded.Log.%u.Time",             	PAN_PARAM_D_HISTORY_SEGMENT_DOWNLOADED_LOG_i_TIME,             "r", false },
 {"Device.X_NDS_COM_Obj.History.SegmentDownloaded.Log.%u.Value",            	PAN_PARAM_U_HISTORY_SEGMENT_DOWNLOADED_LOG_i_VALUE,            "r", false },
 {"Device.X_NDS_COM_Obj.History.Stalls.LastRead",                           	PAN_PARAM_U_HISTORY_STALLS_LAST_READ,                          "rw", false },
 {"Device.X_NDS_COM_Obj.History.Stalls.Log.%u.Time",                        	PAN_PARAM_D_HISTORY_STALLS_LOG_i_TIME,                         "r", false },
 {"Device.X_NDS_COM_Obj.History.Stalls.Log.%u.Value",                       	PAN_PARAM_U_HISTORY_STALLS_LOG_i_VALUE,                        "r", false },
};

static TR069_CFG_OBJECT objects[] = {
{"Device.X_NDS_COM_Obj.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.SegmentDownloaded.Log.", PAN_PARAM_D_HISTORY_SEGMENT_DOWNLOADED_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.SegmentDownloaded.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.AppCrashes.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.LoginDuration.Log.", PAN_PARAM_D_HISTORY_LOGIN_DURATION_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.LoginDuration.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.ConcurrencyErrors.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.ErrorsStat.Log.", PAN_PARAM_D_HISTORY_ERRORS_STAT_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.ErrorsStat.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.BitRate.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.Stalls.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.CdnErrors.Log.", PAN_PARAM_D_HISTORY_CDN_ERRORS_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.CdnErrors.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.ChCh.Log.", PAN_PARAM_D_HISTORY_CH_CH_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.ChCh.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.SegmentDownloaded.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.LaunchDuration.Log.", PAN_PARAM_U_HISTORY_LAUNCH_DURATION_LOG_i_VALUE, 0},
{"Device.X_NDS_COM_Obj.History.LaunchDuration.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.DroppedFrames.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.CatalogRetrievalDuration.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.InHomeErrors.Log.", PAN_PARAM_D_HISTORY_IN_HOME_ERRORS_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.InHomeErrors.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.BitRate.Log.", PAN_PARAM_U_HISTORY_BIT_RATE_LOG_i_VALUE, 0},
{"Device.X_NDS_COM_Obj.History.BitRate.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.MbTransfered.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.ConcurrencyErrors.Log.", PAN_PARAM_D_HISTORY_CONCURRENCY_ERRORS_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.ConcurrencyErrors.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.Stalls.Log.", PAN_PARAM_U_HISTORY_STALLS_LOG_i_VALUE, 0},
{"Device.X_NDS_COM_Obj.History.Stalls.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.D3ModemCheckErrors.Log.", PAN_PARAM_D_HISTORY_D3_MODEM_CHECK_ERRORS_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.D3ModemCheckErrors.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.ErrorsStat.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.LoginDuration.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.CdnErrors.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.DroppedFrames.Log.", PAN_PARAM_U_HISTORY_DROPPED_FRAMES_LOG_i_VALUE, 0},
{"Device.X_NDS_COM_Obj.History.DroppedFrames.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.InHomeErrors.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.ChCh.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.LaunchDuration.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.MbTransfered.Log.", PAN_PARAM_D_HISTORY_MB_TRANSFERED_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.MbTransfered.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.D3ModemCheckErrors.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.CatalogRetrievalDuration.Log.", PAN_PARAM_D_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.CatalogRetrievalDuration.Log.%u.", PAN_PARAM_NULL, 0},
{"Device.X_NDS_COM_Obj.History.AppCrashes.Log.", PAN_PARAM_D_HISTORY_APP_CRASHES_LOG_i_TIME, 0},
{"Device.X_NDS_COM_Obj.History.AppCrashes.Log.%u.", PAN_PARAM_NULL, 0},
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
	{"Device.X_NDS_COM_Obj.History.CatalogRetrievalDuration.LogNumberOfEntries", PAN_PARAM_D_HISTORY_CATALOG_RETRIEVAL_DURATION_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.SegmentDownloaded.LogNumberOfEntries", PAN_PARAM_D_HISTORY_SEGMENT_DOWNLOADED_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.InHomeErrors.LogNumberOfEntries", PAN_PARAM_D_HISTORY_IN_HOME_ERRORS_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.BitRate.LogNumberOfEntries", PAN_PARAM_D_HISTORY_BIT_RATE_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.ChCh.LogNumberOfEntries", PAN_PARAM_D_HISTORY_CH_CH_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.CdnErrors.LogNumberOfEntries", PAN_PARAM_D_HISTORY_CDN_ERRORS_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.LaunchDuration.LogNumberOfEntries", PAN_PARAM_D_HISTORY_LAUNCH_DURATION_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.DroppedFrames.LogNumberOfEntries", PAN_PARAM_D_HISTORY_DROPPED_FRAMES_LOG_i_TIME , 0U},
	{"Device.X_NDS_COM_Obj.History.Stalls.LogNumberOfEntries", PAN_PARAM_D_HISTORY_STALLS_LOG_i_TIME , 0U},
	{"Device.X_NDS_COM_Obj.History.D3ModemCheckErrors.LogNumberOfEntries", PAN_PARAM_D_HISTORY_D3_MODEM_CHECK_ERRORS_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.AppCrashes.LogNumberOfEntries", PAN_PARAM_D_HISTORY_APP_CRASHES_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.ErrorsStat.LogNumberOfEntries", PAN_PARAM_D_HISTORY_ERRORS_STAT_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.LoginDuration.LogNumberOfEntries", PAN_PARAM_D_HISTORY_LOGIN_DURATION_LOG_i_TIME , 0U},
	{"Device.X_NDS_COM_Obj.History.ConcurrencyErrors.LogNumberOfEntries", PAN_PARAM_D_HISTORY_CONCURRENCY_ERRORS_LOG_i_TIME, 0U},
	{"Device.X_NDS_COM_Obj.History.MbTransfered.LogNumberOfEntries", PAN_PARAM_D_HISTORY_MB_TRANSFERED_LOG_i_TIME, 0U},
};


struct TR069_CFG_NUMBER_PARAM_LIST g_tr069CfgNumberParamsList = {
    .params = numberParams,
    .len = sizeof(numberParams)/sizeof(numberParams[0])
};


static const char *stdParams[] = {
		MGMT_SERVER_Password,
	   DEV_INFO_Manufacturer,
		MGMT_SERVER_Username,
       DEV_INFO_ProductClass,
		MGMT_SERVER_URL,
		MGMT_SERVER_PeriodicInformInterval,
		DEV_INFO_ManufacturerOUI,
		DEV_INFO_SerialNumber,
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

				

