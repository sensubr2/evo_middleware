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

#ifndef __TR069_RPA_H__
#define __TR069_RPA_H__

#include "cwmp_params.h"
#include "panmw_common.h"

/* Standard object parameter names */
#define Sdevice "Device"
#define Smgmt_server "ManagementServer"
#define Sdev_info "DeviceInfo"

#define MGMT_SERVER_PRE Sdevice "." Smgmt_server "."
#define DEV_INFO_PRE Sdevice "." Sdev_info "."

#define DEV_INFO_AdditionalSoftwareVersion DEV_INFO_PRE "AdditionalSoftwareVersion"
#define DEV_INFO_EnabledOptions DEV_INFO_PRE "EnabledOptions"

#define DEV_INFO_HardwareVersion DEV_INFO_PRE "HardwareVersion"
#define DEV_INFO_Manufacturer DEV_INFO_PRE "Manufacturer"
#define DEV_INFO_ManufacturerOUI DEV_INFO_PRE "ManufacturerOUI"
#define DEV_INFO_ModelName DEV_INFO_PRE "ModelName"
#define DEV_INFO_ProductClass DEV_INFO_PRE "ProductClass"

#define DEV_INFO_AdditionalHardwareVersion DEV_INFO_PRE "AdditionalHardwareVersion"
#define DEV_INFO_Description DEV_INFO_PRE "Description"
#define DEV_INFO_DeviceStatus DEV_INFO_PRE "DeviceStatus"
#define DEV_INFO_ProvisioningCode DEV_INFO_PRE "ProvisioningCode"
#define DEV_INFO_SerialNumber DEV_INFO_PRE "SerialNumber"
#define DEV_INFO_SoftwareVersion DEV_INFO_PRE "SoftwareVersion"
#define DEV_INFO_UpTime DEV_INFO_PRE "UpTime"

#define DEV_DeviceSummary Sdevice ".DeviceSummary"

#define MGMT_SERVER_URL MGMT_SERVER_PRE "URL"
#define MGMT_SERVER_Username MGMT_SERVER_PRE "Username"
#define MGMT_SERVER_Password MGMT_SERVER_PRE "Password"
#define MGMT_SERVER_PeriodicInformEnable MGMT_SERVER_PRE "PeriodicInformEnable"
#define MGMT_SERVER_PeriodicInformInterval MGMT_SERVER_PRE "PeriodicInformInterval"
#define MGMT_SERVER_PeriodicInformTime MGMT_SERVER_PRE "PeriodicInformTime"
#define MGMT_SERVER_ParameterKey MGMT_SERVER_PRE "ParameterKey"
#define MGMT_SERVER_ConnectionRequestURL MGMT_SERVER_PRE "ConnectionRequestURL"
#define MGMT_SERVER_ConnectionRequestUsername MGMT_SERVER_PRE "ConnectionRequestUsername"
#define MGMT_SERVER_ConnectionRequestPassword MGMT_SERVER_PRE "ConnectionRequestPassword"
#define MGMT_SERVER_UpgradesManaged MGMT_SERVER_PRE "UpgradesManaged"

const char* tr069_rpa_get_current_ip(void);
void tr069_rpa_registerParams(cwmp_param_t *t);
void tr069_rpa_unregisterParams(cwmp_param_t *t);
int tr069_rpa_set_param_notification(cwmp_param_handler_t *handler, u32 indexes[MAX_CWMP_INDEXES],
									 int n_indexes, uint32_t notification);
int tr069_rpa_paramListCreate(cwmp_param_handler_t* const * const handlers, int num_handlers);
void tr069_rpa_paramListDestroy(void);
int tr069_rpa_verifyParameterIndexes(const cwmp_param_handler_t *handler, const u32 indexes[MAX_CWMP_INDEXES], int n_indexes);

/* TR-069 RPA's get/set, exposed for the benefit of external param handlers */
cwmp_param_value_t tr069_rpa_getDCFParam(PAN_PARAM param, const int32_t *indexes, cwmp_error_t *err, const char *tr069_param_name);
cwmp_param_status_t tr069_rpa_setDCFParam(PAN_PARAM param, const int32_t *indexes, cwmp_param_value_t value, cwmp_error_t *err);

/*  Implemented by Device Info Object module */ 
void tr069_device_info_object_init(void);
/* The first item in the array is expected to be the object's handler*/
extern const cwmp_param_handler_t* tr069_device_info_handlers;

void getPanParamFromDMTable(const char* str, PAN_PARAM* param);

#endif /* __TR069_RPA_H__ */

