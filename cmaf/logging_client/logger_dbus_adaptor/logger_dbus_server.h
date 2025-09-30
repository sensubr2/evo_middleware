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
* Project Name           :
* Task/Module Name  :
* File Name                : logger_dbu_server.h
* Author                   : Ruchi
* Description              : DBus Interface prototype for Logger Adaptor
*
***********************************************************************/
#ifndef LOGGER_DBUS_SERVER_H_
#define LOGGER_DBUS_SERVER_H_

#include <iostream>
#include <string>
#include "dbus-c++/dbus.h"

#include "dbusserverstub.h" /*Auto genrated header file*/

class LoggerDbusServer : public cisco::ib::logger_adaptor,
                              DBus::IntrospectableAdaptor,
                              DBus::ObjectAdaptor
{
    public:
        LoggerDbusServer(DBus::Connection &connection,
                                const std::string& serverpath);
        void isServiceStarted(const bool& serviceStatus);
        int getPlayheadTime(void);
        int getBufferLength(void);
        double getRenderedFramerate(void);
        std::string getPlayStatusInfo(void);
        std::string getClientToken(void);
        void stop();
        void sendCachedEvents();
        std::string getServiceKeyUsingServiceId(const uint64_t& serviceId);
        void NotifyLoggingEvent(const std::string& category,
                                const std::string& event,
                                const int32_t& level,
                                const std::string& msg);
#ifdef FEATURE_LINEAR_DAI
        void NotifyDAILoggingEvent(const std::string& category,
                                const std::string& event,
                                const int32_t& level,
                                const std::string& msg);
#endif
        void setDBusServerInstance(LoggerDbusServer* dbus_server);
    private:
        LoggerDbusServer* _dbus_server;
};

#endif  /*LOGGER_DBUS_SERVER_H_ */
