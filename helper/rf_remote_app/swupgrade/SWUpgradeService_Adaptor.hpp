/*****************************************************************************
*  Copyright (c) 2018 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            : DBS
*  Task/Module Name        : RF4CE/SWUpgrade
*  File Name               : SWUpgradeServiceAdaptor.hpp
*  Author                  : apradiph
*  Originated              :
*  Description             : Header file for SW Upgrade service adaptor
*
******************************************************************************/

#ifndef __SWUPGRADE_SERVICE_ADAPTOR__
#define __SWUPGRADE_SERVICE_ADAPTOR__

#include "swupgrade_adaptor.h"
#include "rf4ceapp_types.h"
#include "uapi_types.h"
#include "uapi.h"
#include <unistd.h>
#include "rf4ce_device_instance.hpp"

class SWUpgradeServiceAdaptor  : public cisco::RF4CE::SWUpgrade_adaptor,
                              public DBus::IntrospectableAdaptor,
                              public DBus::ObjectAdaptor
{
    private:
        static SWUpgradeServiceAdaptor *_adaptor_instance;
        BOOL checkSWUpdateRequired(Rf4ce_DeviceInstance* device, UAPI_OTAUpdateParams_t *params);

    public:
        static SWUpgradeServiceAdaptor* getSWUpgradeServiceAdaptorInstance(void);
        SWUpgradeServiceAdaptor(DBus::Connection &connection, const std::string & serverpath);
        void getDeviceSWVersion(const std::vector< uint8_t >& deviceId, const uint32_t& VersionStringLenMax, std::string& VersionString, uint32_t& Status);
        uint32_t setSWUpgradeParams(const std::vector< uint8_t >& deviceId, const uint32_t& upgradeSrcType, const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode);
        uint32_t upgradeDeviceSW(const std::vector< uint8_t >& deviceId);
        void getDeviceSWUpgradeStatus(const std::vector< uint8_t >& deviceId, ::DBus::Struct< uint32_t, uint32_t, uint32_t, std::string, ::DBus::Struct< uint32_t, uint32_t, std::string > >& upgradestatus, uint32_t& status);
        void setSWUpgradeServiceAdaptorInstance(SWUpgradeServiceAdaptor* dbus_server);
        RF4CE_STATUS GetUAPIUpgradeParams(char * upgradeFilePath, UAPI_OTAUpdateParams_t & uapiParams);
        void checkDeviceSWUpgradeRequired(const std::vector< uint8_t >& deviceId,const uint32_t& upgradeSrcType,const std::vector< uint8_t >& upgradeSrc, const uint32_t& upgradeMode, ::DBus::Struct< uint32_t, uint32_t, std::string >& statusInfo, uint32_t& status);
        uint32_t setSWupgradeCancel(const std::vector< uint8_t >& deviceId);
};

#endif /*__SWUPGRADE_SERVICE_ADAPTOR__*/

