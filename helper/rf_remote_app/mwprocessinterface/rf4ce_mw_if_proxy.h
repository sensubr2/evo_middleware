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
*  Project Name        :  RF4CE DBUS Proxy
*  Task/Module Name    :
*  File Name           :  rf4ce_mw_if_proxy.h
*  Author              :  Uvaraja Pandian
*  Originated          :
*
*  Description         : Bridge between the App process and DBus Proxy for RF4CE notifications
*
*                      :
*
******************************************************************************/
#ifndef __RF4CE_GENERIC_SERVICE_PROXY__
#define __RF4CE_GENERIC_SERVICE_PROXY__

#include <dbus-c++/dbus.h>
#include "rf4ce_mw_proxy.h"
#include <unistd.h>

class RF4CEGenericServiceProxy : public cisco::evo::RF4CE::MWService_proxy,
                                public DBus::IntrospectableProxy,
                                public DBus::ObjectProxy
{

private:
    static RF4CEGenericServiceProxy *_dbus_server;

public:
    static RF4CEGenericServiceProxy* getDBusServerInstance();

    RF4CEGenericServiceProxy(DBus::Connection &connection, const char *path, const char *name);
    virtual void NotifyDataReceived(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo);
    virtual void NotifySendConfirm(const std::vector< uint8_t >& deviceID);
    void setDBusServerInstance(RF4CEGenericServiceProxy* dbus_server);
    void RF4CEReceive(const std::vector< uint8_t >& deviceID, const uint32_t& seqNo,
                                        const uint32_t& maxMsg,
                                        std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToReceive,
                                        uint32_t& status);
    uint32_t RF4CESend(const std::vector< uint8_t >& deviceID, const std::vector< ::DBus::Struct< std::vector< uint8_t >, uint32_t, std::vector< uint8_t > > >& dataToWrite);
};

#endif /*__RF4CE_GENERIC_SERVICE_PROXY__*/
