/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/*
 * File:   dbus_interface.h
 * Author: adumaine
 *
 * Created on 10 novembre 2016, 12:02
 */

#ifndef DBUS_INTERFACE_H
#define DBUS_INTERFACE_H

extern "C" {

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
#include "vws_platform.h"
#include "vwss_sp_ref_devices.h"
}

#include <map>
#include <string>
#include "dbus-c++/dbus.h"
#include "dbus_proxy.h"

static const char* REF_API_IFACE_NAME = "com.cisco.vss.RefApiService";
static const char* REF_API_OBJECT_PATH = "/com/cisco/vss/RefApiService";

class DbusInterface
: public com::cisco::vss::RefApiService_proxy,
  public DBus::IntrospectableProxy,
  public DBus::ObjectProxy
{
public:
    DbusInterface(DBus::Connection& connection, const char* path, const char* name)
    : DBus::ObjectProxy(connection, path, name) {
    }

    ~DbusInterface();

    void ref_api_call(VWSS_SP_REQUEST_PARAMS* request);
    void answer(const std::string& context, const int32_t& httpReturnCode, const std::string& payload);

private:
    std::map <int,VWSS_SP_REQUEST_PARAMS *>req_map;
};


#endif //DBUS_INTERFACE_H
