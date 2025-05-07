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
*  Project Name            : Core
*  Task/Module Name        : MWService
*  File Name               : RF4CEGenericServiceAdaptor.hpp
*  Author                  : Uvaraja Pandian
*  Originated              : 15-01-2018
*  Description             : MW Service adaptor provided for DBUS.
*
******************************************************************************/

#ifndef __RF4CE_GENERIC_SERVICE_ADAPTOR__
#define __RF4CE_GENERIC_SERVICE_ADAPTOR__

#include <dbus-c++/dbus.h>
#include "rf4ce_mw_adaptor.h"
#include <unistd.h>

class RF4CEGenericServiceAdaptor  : public cisco::evo::RF4CE::MWService_adaptor,
                              public DBus::IntrospectableAdaptor,
                              public DBus::ObjectAdaptor
{
    private:
        static RF4CEGenericServiceAdaptor *_dbus_server;

    public:
        static RF4CEGenericServiceAdaptor* getDBusServerInstance(void);
        RF4CEGenericServiceAdaptor(DBus::Connection &connection, const std::string & serverpath);
        void RF4CEReceive(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo, const uint32_t& maxMsg,
                            std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToReceive,
                            uint32_t& status);
        uint32_t RF4CESend(const std::vector< uint8_t >& deviceID, const std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToWrite);
        void setDBusServerInstance(RF4CEGenericServiceAdaptor* dbus_server);
        uint32_t printDeviceID(const std::vector< uint8_t >& deviceID);
};

#endif /*__RF4CE_GENERIC_SERVICE_ADAPTOR__*/

