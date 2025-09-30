/* LICENSE_CODE JUNGO */

#ifndef _MT_CWMP_PARAMS_MANAGEMENT_SERVER_H_
#define _MT_CWMP_PARAMS_MANAGEMENT_SERVER_H_

#include "mt_cwmp_params.h"

#define PON_management_server PON_device "ManagementServer."

#define PN_periodic_inform_enable PON_management_server "PeriodicInformEnable"
#define PN_periodic_inform_interval PON_management_server "PeriodicInformInterval"
#define PN_periodic_inform_time PON_management_server "PeriodicInformTime"


#define PN_url PON_management_server "URL"
#define PN_connection_request_URL PON_management_server "ConnectionRequestURL"
#define PN_connection_request_username PON_management_server "ConnectionRequestUsername"
#define PN_connection_request_password PON_management_server "ConnectionRequestPassword"
#define PN_parameter_key PON_management_server "ParameterKey"
#define PN_upgrade_managed PON_management_server "UpgradeManaged"
#define PN_username PON_management_server "Username"
#define PN_password PON_management_server "Password"

/* handlers array - first item is expected to be the object's handler */
extern const cwmp_param_handler_t* management_server_handlers;

int mt_cwmp_param_management_server_set_acs_url(const char *acs_url, cwmp_error_t *err);
void mt_cwmp_param_management_server_url_update(const char* url);
int mt_cwmp_param_management_server_set_acs_url(const char *acs_url, cwmp_error_t *err);

#endif

