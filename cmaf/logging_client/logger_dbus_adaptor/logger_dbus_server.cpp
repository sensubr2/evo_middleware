/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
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
* Project Name     :
* Task/Module Name :
* File Name        : logger_dbus_server.cpp
* Author           : Ruchi
* Description      : DBUS Interface Implementation for Logger Dbus Adaptor
*
***********************************************************************/
#include <iostream>
#include <string>

#include "middleware_headers.h"
#include "logger_dbus_server.h"
#include "logger_dbus_init.h"
#include "event_logger.h"
#include "logger_debug.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CLIENT_TOKEN_LENGTH       (256)

LoggerDbusServer::LoggerDbusServer(DBus::Connection &connection,
                                     const std::string& serverpath):
                                            DBus::IntrospectableAdaptor(),
                                     DBus::ObjectAdaptor(connection, serverpath)
{
    LOGGER_DBG(("LoggerDbusServer Object Created.."));
}


void LoggerDbusServer::isServiceStarted(const bool& serviceStatus)
{
    UpdateServiceStartUpStatus((BOOLEAN)serviceStatus);
}

int LoggerDbusServer::getPlayheadTime()
{
    return GetPlayheadTime();
}

int LoggerDbusServer::getBufferLength()
{
    return GetBufferLength();
}

double LoggerDbusServer::getRenderedFramerate()
{
    return GetRenderedFramerate();
}

std::string LoggerDbusServer::getPlayStatusInfo()
{
    char* msg = new char[MEDIAPLAYER_MAX_BLOB_LENGTH];

    if (nullptr == msg) {
        LOGGER_ERROR_DBG(("Allocation Failed for msg!"));
        return "";
    }
    memset(msg, 0, MEDIAPLAYER_MAX_BLOB_LENGTH);

    GetPlayStatusInfo(msg);

    std::string s(msg);

    delete msg;
    msg = nullptr;

    return s;
}

std::string LoggerDbusServer::getClientToken(void)
{
    std::string s = "";
    char* client_token_buffer = new char[MAX_CLIENT_TOKEN_LENGTH];
    USHORT buffer_size = MAX_CLIENT_TOKEN_LENGTH;

    if (nullptr == client_token_buffer) {
        LOGGER_ERROR_DBG(("Allocation Failed for client token buffer"));
        return "";
    }
    GetClientToken(client_token_buffer, &buffer_size);

    s.assign(client_token_buffer);

    delete client_token_buffer;
    client_token_buffer = nullptr;
    return s;
}

void LoggerDbusServer::stop()
{
    DiskEventLoggerDeInit();
    MediaEventLoggerDeInit();
    SignalLockStatusLoggerDeInit();
    DepModeLoggerDeInit();
    WaitingRoomLoggerDeInit();
}

void LoggerDbusServer::sendCachedEvents()
{
    SendCachedEvents();
}

std::string LoggerDbusServer::getServiceKeyUsingServiceId(const uint64_t& serviceId)
{
    char msg[MAX_TEMP_STRING_LENGTH] = {0};
    LOGGER_DBG(("received serviceId:0x%llx", serviceId));

    GetServiceKeyUsingServiceId(msg, serviceId);
    std::string s(msg);
    return s;
}

void LoggerDbusServer::NotifyLoggingEvent(const std::string& category,
                                          const std::string& event,
                                          const int32_t& level,
                                          const std::string& msg)
{
    ((logger_adaptor*)this)->NotifyLoggingEvent(category, event, level, msg);
}

#ifdef FEATURE_LINEAR_DAI
void LoggerDbusServer::NotifyDAILoggingEvent(const std::string& category,
                                          const std::string& event,
                                          const int32_t& level,
                                          const std::string& msg)
{
    ((logger_adaptor*)this)->NotifyDAILoggingEvent(category, event, level, msg);
}
#endif

void LoggerDbusServer::setDBusServerInstance(
                                               LoggerDbusServer* dbus_server)
{
    _dbus_server = dbus_server;
}
#ifdef __cplusplus
}
#endif
