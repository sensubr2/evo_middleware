/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   cmaf_ref_plugin.h
 * Author: adumaine
 *
 * Created on 25 octobre 2016, 16:42
 */

#ifndef CMAF_REF_PLUGIN_H
#define CMAF_REF_PLUGIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"
#include "xtv1_037.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "device.h"
#include "apisvm.h"
#include "apidev.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "systemutil_json.h"
#include "vws_json.h"
#include "vwss_sp.h"
#include "vws_common.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_devices.h"

SYSTEM_STATUS cmaf_ref_plugin_init();

SYSTEM_STATUS cmaf_ref_plugin_term();

SYSTEM_STATUS cmaf_ref_plugin_ExecuteRequest(VWSS_SP_REQUEST_PARAMS *req_params);


void create_dbus_iface();
SYSTEM_STATUS create_dbus_thread();
void start_polling();

#ifdef __cplusplus
}
#endif

#endif /* CMAF_REF_PLUGIN_H */

