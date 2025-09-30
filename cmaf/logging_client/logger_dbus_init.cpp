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
* Project Name             : LOGGER Dbus Adaptor
* Task/Module Name         : LOGGER DBus Initlization
* File Name                : logger_dbus_init.cpp
* Author                   : Ruchi Gupta
* Description              : Create DBus thread for LOGGER Adaptor.
***********************************************************************/
#include <string.h>

#include "middleware_headers.h"
#include "event_logger.h"
#include "logger_dbus_server.h"
#include "logger_dbus_init.h"

#include "logger_debug.h"

#define MAX_NO_OF_CACHED_LOGS 10

static const char *DBUS_SERVER_PATH = "/cisco/logger";
static const char *DBUS_SERVER_NAME = "cisco.logger";
static DBus::BusDispatcher dispatcher;
static LoggerDbusServer* f_loggerServer = NULL;
static bool f_serviceStatus = false;

typedef void (LoggerDbusServer::*LoggingEventCallback)(const std::string&,
                                          const std::string&,
                                          const int32_t&,
                                          const std::string&);

struct EventStore{
    std::string category;
    std::string event;
    int level;
    std::string msg;
    LoggingEventCallback loggingCallback;
    EventStore(std::string _category, std::string _event, int _level,
                   std::string _msg, LoggingEventCallback _loggingCallback)
    {
         category.assign(_category);
         event.assign(_event);
         level = _level;
         msg.assign(_msg);
         loggingCallback = _loggingCallback;
    }
};

static void HandleLoggingEvent(EventStore event, int maxCacheSize, std::vector<EventStore> & log);

static void* LoggerDBusThread(void* param)
{
    LOGGER_ENTRY_DBG();

    DBus::default_dispatcher = &dispatcher;
    DBus::Connection bus = DBus::Connection::SessionBus();
    bus.request_name(DBUS_SERVER_NAME);
    LoggerDbusServer loggerServer(bus, DBUS_SERVER_PATH);
    loggerServer.setDBusServerInstance(&loggerServer);
    f_loggerServer = &loggerServer;
    LOGGER_DBG(("LoggerDBusThread Entering in Loop for LOGGER DBus Msgs "));
    // Wait for DBUS messages
    dispatcher.enter();

    LOGGER_EXIT_DBG();
    return NULL;
}

STATUS LoggerDBusInit(void)
{
    pthread_t pid;
    int       retValue;
    STATUS    status  = OK;

    LOGGER_ENTRY_DBG();
    status = DiskEventLoggerInit();
    status |= MediaEventLoggerInit();
#ifndef FEATURE_ANALYTICS_LOGGER_CLARISSA
    status |= PPMEventLoggerInit();
#endif
    status |= SignalLockStatusLoggerInit();
#ifdef FEATURE_LINEAR_DAI
    status |= ARSEventLoggerInit();
#endif
    status |= PowerOnStatusLoggerInit();
    status |= DepModeLoggerInit();
    status |= WaitingRoomLoggerInit();
    status |= ConnectionStatusLoggerInit();
    status |= ComponentStatusLoggerInit();

    if (status == OK)
    {
        retValue = pthread_create(&pid, NULL, LoggerDBusThread,
                                              reinterpret_cast<void*>(NULL));
        if (retValue != 0)
        {
            LOGGER_ERROR_DBG(("Failed to create LoggerDBusThread"));
            status = ERROR;
            LOGGER_EXIT_DBG();
            exit(1);
        }
        else
        {
            LOGGER_DBG(("LoggerDBusThread Thread created"));
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("DiskEventLoggerInit failed"));
    }

    LOGGER_EXIT_DBG();
    return status ;
}

/*Signal notification for IVP-A and Conviva events */
void NotifyLoggingEvent(const char* category, const char* event,
                        LogLevel level, const char *msg)
{
    static std::vector<EventStore> log;

    LOGGER_ENTRY_DBG();

    EventStore e = EventStore(category, event, level, msg, (&LoggerDbusServer::NotifyLoggingEvent));

    HandleLoggingEvent(e, MAX_NO_OF_CACHED_LOGS, log);

    LOGGER_EXIT_DBG();
}

#ifdef FEATURE_LINEAR_DAI
/*Signal notification for DAI Reporting events */
void NotifyDAILoggingEvent(const char* category, const char* event,
                        LogLevel level, const char *msg)
{
    static std::vector<EventStore> daiLog;

    LOGGER_ENTRY_DBG();

    EventStore e = EventStore(category, event, level, msg, (&LoggerDbusServer::NotifyDAILoggingEvent));

    HandleLoggingEvent(e, MAX_NO_OF_CACHED_LOGS, daiLog);

    LOGGER_EXIT_DBG();
}
#endif

static void HandleLoggingEvent(EventStore event, int maxCacheSize, std::vector<EventStore> & log)
{
    LOGGER_ENTRY_DBG();

    if (f_loggerServer != NULL)
    {
        LOGGER_RELEASE_DBG(("category[%s] event [%s] level[%d] msg[%s]",
                             event.category.c_str(), event.event.c_str(), event.level, event.msg.c_str()));
        /*If logging service is not yet started cache the events*/
        if(!f_serviceStatus)
        {
            //Keeping a limit to MAX_NO_OF_CACHED_LOGS of cached messages
            if(log.size() == maxCacheSize)
            {
                LOGGER_DBG(("MAX size reached for the cached vector so" \
                    " deleting the first one"));
                log.erase(log.begin());
            }

            log.push_back(event);
        }
        else
        {
            LOGGER_DBG(("cached vector size::[%d]",log.size()));
            if(log.size())
            {
                std::vector<EventStore>::const_iterator it;
                for (it = log.begin(); it!= log.end(); ++it)
                {
                    (f_loggerServer->*(it->loggingCallback))(it->category,it->event, it->level, it->msg);
                }
                // Removes all the elements from the vector.
                log.clear();
            }
            LOGGER_DBG(("NotifyLoggingEvent event to adaptor: "));

            (f_loggerServer->*(event.loggingCallback))(event.category, event.event,(int32_t)event.level, event.msg);
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("f_loggerServer is null"));
    }
    LOGGER_EXIT_DBG();
}

void UpdateServiceStartUpStatus(BOOLEAN serviceStatus)
{
    LOGGER_ENTRY_DBG();

    LOGGER_DBG(("serviceStatus[%d] ", serviceStatus));

    if(true == serviceStatus)
        f_serviceStatus = true;

    LOGGER_EXIT_DBG();
}

void SendCachedEvents(void)
{
    char msg = 0;
    /* Trigger a dummy event which will be not used by any of the logging service end points
      IVPA, conviva, clarisa, sensara, etc.
      This event helps in releasing all cached events which occured before logging service
      comes up, mainly in case of bootup in standby with ETH, network connection events
      also gets cached & since box in standby no more triggers to release the cached events.
    */
    NotifyLoggingEvent("BOOT", "LOGGER_SRV_STARTED", INFO, &msg);
}
