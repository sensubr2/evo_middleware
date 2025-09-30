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
* File Name        : iwe_dbus_server.cpp
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#include <string>
#include "browser/include/middleware_headers.h"
#include "browser/code/dbus_interface/iwe_dbus_server.h"
#include "browser/code/log/bz_app_debug.h"

IWEDbusServer::IWEDbusServer(DBus::Connection &connection,
    const std::string& serverpath):
    DBus::IntrospectableAdaptor(),
    DBus::ObjectAdaptor(connection, serverpath),
    launcher_(NULL) {
  BZAPP_LOG() << "IWEDbusServer";
}

void IWEDbusServer::create(const std::string& id) {
    BZAPP_LOG() << "IWEDbusServer::create - " << id;
    launcher_->Create(id);
}

void IWEDbusServer::start(const std::string& id, const std::string& url) {
    BZAPP_LOG() << "IWEDbusServer::start - " << id;;
    launcher_->Show(id, url);
}

void IWEDbusServer::stop(const std::string& id) {
    BZAPP_LOG() << "IWEDbusServer::stop - " << id;
    launcher_->Hide(id);
}

void IWEDbusServer::destroy(const std::string& id) {
    BZAPP_LOG() << "IWEDbusServer::destroy - " << id;
    launcher_->Destroy(id);
}

std::string IWEDbusServer::getViews() {
    BZAPP_LOG() << "IWEDbusServer::getViews";
    return launcher_->getViews();
}

bool IWEDbusServer::isViewVisible(const std::string& id) {
    return launcher_->isVisible(id);
}

void IWEDbusServer::setBrowser(BzAppLauncher* launcher) {
    launcher_ = launcher;
}


