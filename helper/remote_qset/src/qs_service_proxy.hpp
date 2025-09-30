/*****************************************************************************
*  Copyright (c) 2015  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : remote_qset
*  Task/Module Name    : remote_qset
*  File Name           : qs_service_proxy.hpp
*  Author              : Vasundhara Kamat
*
*  Description         : Defines the QSServiceProxy class
*
/******************************************************************************/
#ifndef _QS_SERVICE_PROXY_H_
#define _QS_SERVICE_PROXY_H_

#include <dbus-c++/dbus.h>
#include "quickset_proxy.h"

class QSServiceProxy : public cisco::RF4CE::Quickset_proxy,
                       public DBus::IntrospectableProxy,
                       public DBus::ObjectProxy
{
private:
    static QSServiceProxy *instance;
    QSServiceProxy(DBus::Connection &connection, const char *path, const char *name);

public:
    static QSServiceProxy* getInstance(DBus::Connection &connection, const char *path, const char *name);
    virtual void notifySelectDevice(const uint32_t& sessionHandle, const uint32_t& deviceType, const uint32_t& availableCount);
    virtual void notifySelectBrand(const uint32_t& sessionHandle, const uint32_t& deviceType, const std::vector< uint32_t >& availbleBrandTypes);
    virtual void notifyWakeupDevice(const uint32_t& sessionHandle, const uint32_t& wakeupReason, const std::string& param, const std::vector< ::DBus::Struct< uint32_t, std::string > >& wakeupKey);
    virtual void notifyValidateKey(const uint32_t& sessionHandle, const std::string& codeset, const uint32_t& totalCodeSet, const uint32_t& currentCodeset, const ::DBus::Struct< uint32_t, std::string >& keyInfo);
    virtual void notifyStatus(const uint32_t& sessionHandle, const uint32_t& session_status, const uint32_t& errorID, const uint32_t& restoreStatus);
};

#endif /*_QS_SERVICE_PROXY_H_*/
