#include <string.h>
#include "pan_common.h"
#include "panmw.h"
#include "pan_params.h"
#include "dcf.h"

static PAN_PARAM_METADATA gen_params[] = {
 
{PAN_PARAM_S_INFO_MANUFACTURER, "PAN_PARAM_S_INFO_MANUFACTURER", PAN_DATATYPE_string, 0},
{PAN_PARAM_S_INFO_MANUFACTURER_OUI, "PAN_PARAM_S_INFO_MANUFACTURER_OUI", PAN_DATATYPE_string, 0},
{PAN_PARAM_S_INFO_PRODUCT_CLASS, "PAN_PARAM_S_INFO_PRODUCT_CLASS", PAN_DATATYPE_string, 0},
{PAN_PARAM_S_INFO_SERIAL_NUMBER, "PAN_PARAM_S_INFO_SERIAL_NUMBER", PAN_DATATYPE_string, 0},

/* AMS group parameters 
{PAN_PARAM_S_AMS_EventClasses, "PAN_PARAM_S_AMS_EventClasses"},
{PAN_PARAM_U_AMS_ForwardEventCount, "PAN_PARAM_U_AMS_ForwardEventCount"},
{PAN_PARAM_B_AMS_ForwardIfEmpty, "PAN_PARAM_B_AMS_ForwardIfEmpty"},
{PAN_PARAM_U_AMS_ForwardInterval, "PAN_PARAM_U_AMS_ForwardInterval"},
{PAN_PARAM_E_AMS_ForwardMethod, "PAN_PARAM_E_AMS_ForwardMethod"},
{PAN_PARAM_U_AMS_ForwardRandomization, "PAN_PARAM_U_AMS_ForwardRandomization"},
{PAN_PARAM_U_AMS_ForwardTimeout, "PAN_PARAM_U_AMS_ForwardTimeout"},
{PAN_PARAM_S_AMS_ForwardURL, "PAN_PARAM_S_AMS_ForwardURL"},
{PAN_PARAM_U_AMS_MinLiveViewingDuration, "PAN_PARAM_U_AMS_MinLiveViewingDuration"},
{PAN_PARAM_U_AMS_MinPlaybackDuration, "PAN_PARAM_U_AMS_MinPlaybackDuration"},
{PAN_PARAM_U_AMS_MinSpeedChangeDuration, "PAN_PARAM_U_AMS_MinSpeedChangeDuration"},
{PAN_PARAM_U_AMS_SampleID, "PAN_PARAM_U_AMS_SampleID"},
*/
/* PAN group parameters */
{PAN_PARAM_S_PAN_DeviceSummary, "PAN_PARAM_S_PAN_DeviceSummary", PAN_DATATYPE_string, 0},
{PAN_PARAM_S_PAN_Description, "PAN_PARAM_S_PAN_Description", PAN_DATATYPE_string, 0},
{PAN_PARAM_E_PAN_DeviceStatus, "PAN_PARAM_E_PAN_DeviceStatus", PAN_DATATYPE_panEnum, 0},
{PAN_PARAM_S_PAN_ProductClass, "PAN_PARAM_S_PAN_ProductClass", PAN_DATATYPE_string, 0},
{PAN_PARAM_U_PAN_UpTime, "PAN_PARAM_U_PAN_UpTime", PAN_DATATYPE_uint32, 0},
{PAN_PARAM_S_PAN_ConnectionRequestPassword, "PAN_PARAM_S_PAN_ConnectionRequestPassword", PAN_DATATYPE_string, 0},
{PAN_PARAM_S_PAN_ConnectionRequestURL, "PAN_PARAM_S_PAN_ConnectionRequestURL", PAN_DATATYPE_string, 0},
{PAN_PARAM_S_PAN_ConnectionRequestUsername, "PAN_PARAM_S_PAN_ConnectionRequestUsername", PAN_DATATYPE_string, 0},
{PAN_PARAM_S_PAN_ParameterKey, "PAN_PARAM_S_PAN_ParameterKey", PAN_DATATYPE_string, 0},
{PAN_PARAM_B_PAN_PeriodicInformEnable, "PAN_PARAM_B_PAN_PeriodicInformEnable", PAN_DATATYPE_boolean, 0},
{PAN_PARAM_U_PAN_PeriodicInformInterval, "PAN_PARAM_U_PAN_PeriodicInformInterval", PAN_DATATYPE_uint32, 0},
{PAN_PARAM_D_PAN_PeriodicInformTime, "PAN_PARAM_D_PAN_PeriodicInformTime", PAN_DATATYPE_dateTime, 0},
{PAN_PARAM_S_PAN_URL, "PAN_PARAM_S_PAN_URL", PAN_DATATYPE_string, 0},
{PAN_PARAM_B_PAN_UpgradesManaged, "PAN_PARAM_B_PAN_UpgradesManaged", PAN_DATATYPE_boolean, 0},
};


struct PAN_PARAM_METADATA_TABLE g_panParamMetadataTable = {
    .rows = gen_params,
    .numRows = sizeof(gen_params)/sizeof(gen_params[0])
};

PAN_GROUP_NAME_t panGroupNameTable[PAN_GROUP_LAST] = {
{ PAN_GROUP_MW                   , "MW" },
{ PAN_GROUP_PAN                  , "PAN" },
};


