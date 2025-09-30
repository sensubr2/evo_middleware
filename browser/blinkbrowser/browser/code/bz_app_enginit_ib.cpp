/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_app_enginit_ib.cpp
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#include "browser/include/middleware_headers.h"
#include "blaze/public/api/callback.h"
#include "browser/code/bz_app_selenium_helper.h"
#include "browser/code/launcher/event/bz_app_event.h"
#include "browser/code/log/bz_app_debug.h"
#include "browser/code/launcher/bz_app_launcher.h"
#include "browser/code/graphics/bz_app_gfx_client.h"
#include "browser/code/dbus_interface/iwe_dbus_server.h"
#include "browser/code/bz_app_enginit_ib.h"



static const char *DBUS_SERVER_PATH = "/cisco/iwe";
static const char *DBUS_SERVER_NAME = "cisco.iwe";

// TODO(ruchi) as of now  these values are hardcoded, get the data from
// platform instead

#define BROWSER_WIDTH  1280
#define BROWSER_HEIGHT 720

DBus::BusDispatcher dispatcher;

static void* DBusThread(void* param) {
  BZAPP_LOG()  << "DBusThread";

  DBus::default_dispatcher = &dispatcher;
  DBus::Connection bus = DBus::Connection::SessionBus();
  bus.request_name(DBUS_SERVER_NAME);

  IWEDbusServer iweDbusServer(bus, DBUS_SERVER_PATH);
  iweDbusServer.setBrowser(&BzAppLauncher::Get());

  // Wait for DBUS messages
  dispatcher.enter();

  BZAPP_ERR() << "Exiting";
  return NULL;
}


void IWEInit(void) {
  pthread_t pid;
  int retValue;
  BZAPP_LOG()  << "starting";

  BzAppGfxClient::Get().Initialize();
  BzAppLauncher::Get().Init(BROWSER_WIDTH, BROWSER_HEIGHT);

  retValue = pthread_create(&pid, NULL, DBusThread,
                                        reinterpret_cast<void*>(NULL));
  if (retValue != 0) {
    std::cerr << "Failed to create DBusThread" << std::endl;
    exit(1);
  }
}

