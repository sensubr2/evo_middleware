/*****************************************************************************
*  Copyright (c) 2018  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RF4CE SWUpgrade
*  Task/Module Name    :  SWUpgrade
*  File Name           :  SWUpgrade_Proxy.hpp
*  Author              :  apradiph
*  Originated          :
*
*  Description         :  Defines the SWUpgradeServiceProxy class
*
*                      :
*
******************************************************************************/
#ifndef __SWUPGRADE_SERVICE_PROXY__
#define __SWUPGRADE_SERVICE_PROXY__

#include <dbus-c++/dbus.h>
#include "swupgrade_proxy.h"
#include <unistd.h>

class SWUpgradeServiceProxy : public cisco::RF4CE::SWUpgrade_proxy,
                                public DBus::IntrospectableProxy,
                                public DBus::ObjectProxy
{

private:
    static SWUpgradeServiceProxy *_proxy_instance;

public:
    static SWUpgradeServiceProxy* getSWUpgradeProxyInstance();

    SWUpgradeServiceProxy(DBus::Connection &connection, const char *path, const char *name);

    void setSWUpgradeProxyInstance(SWUpgradeServiceProxy* proxy_instance);

    void getDeviceSWVersion(const std::vector< uint8_t >& deviceId, const uint32_t& versionStringLenMax, std::string& versionString, uint32_t& status);

    void checkDeviceSWUpgradeRequired(const std::vector< uint8_t >& deviceId, const uint32_t& upgradeSrcType, const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode, ::DBus::Struct< uint32_t, uint32_t, std::string >& statusInfo, uint32_t& status);

    uint32_t setSWUpgradeParams(const std::vector< uint8_t >& deviceId, const uint32_t& upgradeSrcType, const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode);

    uint32_t upgradeDeviceSW(const std::vector< uint8_t >& deviceId);

    void getDeviceSWUpgradeStatus(const std::vector< uint8_t >& deviceId, ::DBus::Struct< uint32_t, uint32_t, uint32_t, std::string, ::DBus::Struct< uint32_t, uint32_t, std::string > >& upgradestatus, uint32_t& status);

    uint32_t setSWupgradeCancel(const std::vector< uint8_t >& deviceId);
};

#endif /*__SWUPGRADE_SERVICE_PROXY__*/
