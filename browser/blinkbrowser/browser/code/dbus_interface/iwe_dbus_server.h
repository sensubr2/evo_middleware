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
* File Name        :iwedbusservercpp.h
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#ifndef BROWSER_CODE_DBUS_INTERFACE_IWE_DBUS_SERVER_H_
#define BROWSER_CODE_DBUS_INTERFACE_IWE_DBUS_SERVER_H_

#include <iostream>
#include <string>
#include "dbus-c++/dbus.h"

#include "browser/code/dbus_interface/dbusserverstub.h"
#include "browser/code/launcher/bz_app_launcher.h"

class IWEDbusServer : public cisco::iwe::WebView_adaptor,
                                 cisco::iwe::Admin_adaptor,
                                 DBus::IntrospectableAdaptor,
                                 DBus::ObjectAdaptor{
 public:
  IWEDbusServer(DBus::Connection &connection, const std::string& serverpath);

  virtual void create(const std::string& id);

  virtual void start(const std::string& id, const std::string& url);

  virtual void stop(const std::string& id);

  virtual void destroy(const std::string& id);

  virtual std::string getViews();

  virtual bool isViewVisible(const std::string& id);

  void setBrowser(BzAppLauncher* launcher);

 private:
  BzAppLauncher* launcher_;
};

#endif  //  BROWSER_CODE_DBUS_INTERFACE_IWE_DBUS_SERVER_H_
