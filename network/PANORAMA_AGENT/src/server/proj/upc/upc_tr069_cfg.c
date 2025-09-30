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

#include <string.h>
#include "tr069_rpa.h"
#include "tr069_cfg.h"
#include "pan_params.h"
#include "rg_conf_entries.h"
#include "mt_cwmp.h"
#include "cwmp_soap_strings.h"
#include "cwmp_soap_encoder.h"
#include "proj_dcf_cfg.h"
#include "pan_common.h"
#include "pan_db.h"
#include "tr069_rpc_common.h"
#include "upc_port_mapping.h"
#include "libpan.h"
#include "dbds.h"

/*============================================================================*\
  Description:
  Returns	:
  Parameters :
\*============================================================================*/

const char* currentIpParamName = "Device.X_NDS_COM_Obj.LAN.%u.IPAddress";
num2str_t g_tr069CfgCwmpEvents[] = {
	{X_NDS_COM_RESET_EVENT, "M X_NDS_COM_Reset"},
	{X_NDS_COM_UNEXPECTED_SHUTDOWN_EVENT, "M X_NDS__COM_UNEXPECTED_SHUTDOWN"},
};
lookup_t event_codes_proj_lookup = {.table = g_tr069CfgCwmpEvents, .len = ARRAY_SIZE(g_tr069CfgCwmpEvents)};

cwmp_session_methods_t g_tr069CfgRpcHandlers[] = {
	{.method_string = "X_NDS_COM_Reset", .func = X_NDS_COM_RESET_Handler},
	{ NULL }
};



