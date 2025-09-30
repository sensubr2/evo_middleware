/*****************************************************************************
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*
* Project Name             : Bluetooth
* Task/Module Name         : BTHelper
* File Name                : BluezManager.cpp
* Author                   : Bala
* Description              : Managing BThelper stack.
***********************************************************************/

#include "dbus-c++/dbus.h"
#include <string.h>
#include <pthread.h>
#include "xbt.h"
#include "xbtstack.h"
#include "xb5manager.h"
#include "xbtdebug.h"
#include "xbthandler.h"
#include "DBusPropertiesProxy.hpp"
#include "DBusObjectManagerProxy.hpp"
#include "Device1_v5_50_Proxy.hpp"
#include "Adapter1_v5_50_Proxy.hpp"
#include "AgentManager1_v5_50_Proxy.hpp"
#include "Agent1_v5_50_Adaptor.hpp"
#include "AgentServer.hpp"
#ifdef XBT_ENABLE_BLUEZ_GATT_API
#include "GattCharacteristic1Proxy.hpp"
#include "GattDescriptor1Proxy.hpp"
#include "GattService1Proxy.hpp"
#include "GattService.hpp"
#include "GattDescriptor.hpp"
#include "GattCharacteristic.hpp"
#endif
#include "AgentManager.hpp"
#include "RemoteDeviceProperty.hpp"
#include "RemoteDevice.hpp"
#include "AdapterProperty.hpp"
#include "Adapter.hpp"
#include "ObjectManager.hpp"
#include "BluezManager.hpp"

using namespace std;

static pthread_t pth_xb5_dispatcher;
static DBus::BusDispatcher dispatcher;
BluezManager *bluezInstance = NULL;

BluezManager::BluezManager(int priority, XBT_IO  io_method)
{
    int res = 0;
    DBus::_init_threading();
    DBus::default_dispatcher = &dispatcher;
    static DBus::Connection conn = DBus::Connection::SystemBus();
    connection = &conn;
    runningStatus = false;
    runningAdapter = NULL;
    agentManager = NULL;
    agentServer = NULL;
    iocapability = io_method;
    req_id = 0;
    res = createThread(priority);
    if(res==-1)
    {
        XBT_D_FATAL(("BluezManager::BluezManager: dispatcher thread creation failed"));
    }
}

int BluezManager::createThread(int priority)
{
    int res = -1;
    pthread_attr_t thread_attrib;
    struct sched_param    thread_sched_param;
    XBT_D_INFO(("BluezManager::createThread:  dispatcher thread creation started"));
    do
    {
        /* initialize new pthred attrib */
        res = pthread_attr_init(&thread_attrib);
        if (res != 0)
        {
            XBT_D_ERROR(("BluezManager::createThread: pthread_attr_init failed"));
            break;
        }
        /* set sched policy */
        res = pthread_attr_setschedpolicy(&thread_attrib,SCHED_RR);
        if (res != 0)
        {
            XBT_D_ERROR(("BluezManager::createThread: pthread_attr_setschedpolicy failed"));
            break;
        }
        /* set pthread priority */
        res = pthread_attr_getschedparam(&thread_attrib, &thread_sched_param);
        if (res != 0)
        {
            XBT_D_ERROR(("BluezManager::createThread: pthread_attr_getschedparam failed"));
            break;
        }
        thread_sched_param.sched_priority = priority;
        res = pthread_attr_setschedparam(&thread_attrib, &thread_sched_param);
        if(res != 0)
        {
            XBT_D_ERROR(("BluezManager::createThread: pthread_attr_setschedparam failed"));
            break;
        }
        /* set inherit sched*/
        res = pthread_attr_setinheritsched(&thread_attrib,PTHREAD_EXPLICIT_SCHED);
        if(res != 0)
        {
            XBT_D_ERROR(("BluezManager::createThread: pthread_attr_setinheritsched failed"));
            break;
        }
        /* create listener thread */
        res = pthread_create(&pth_xb5_dispatcher, &thread_attrib, this->run, 0);
        if (res != 0)
        {
            XBT_D_ERROR(("BluezManager::createThread: pthread_create failed"));
            break;
        }
        XBT_D_INFO(("BluezManager::createThread: dispatcher inited successfully.."));
        runningStatus = true;
    }while(0);
    return res;
}

void* BluezManager::run(void* pData)
{
    dispatcher.enter();
    return 0;
}

int BluezManager::start()
{
    int res = 0;
    XBT_D_INFO(("BluezManager::start"));
    try {
        objectManager = new ObjectManager(*(this->connection), XB5_BLUETOOTH_STACK_ROOT_OBJECT_PATH,XB5_BLUETOOTH_STACK_SERVICE_NAME);
        if(!objectManager)
        {
             XBT_D_FATAL(("BluezManager::start: objectmanager creation failed(memory allocation failed}"));
             res = -1;
        }
        else
        {
            XBT_D_INFO(("BluezManager::start: objectmanager created"));
            try {
                std::map< ::DBus::Path, std::map< std::string, std::map< std::string, ::DBus::Variant > > > objects = objectManager->GetManagedObjects();
                XBT_D_INFO(("BluezManager::start: objectmanager available objects: size {%d}", objects.size()));
                for(auto iterator = objects.begin(); iterator != objects.end(); ++iterator)
                {
                    ::DBus::Path objectPath = (*iterator).first;
                    std::map< std::string, std::map< std::string, ::DBus::Variant > > interface = (*iterator).second;
                    objectManager->InterfacesAdded(objectPath,interface);
                }
            } catch(DBus::Error e) {
                XBT_D_ERROR(("BluezManager::start: getManagedObjects failed{error: {%s} msg: {%s}}",e.name(),e.message()));
                res = -1;
            }             
        }
    }catch(DBus::Error e)  {
       XBT_D_ERROR(("BluezManager::start: failed{error: {%s} msg: {%s}}",e.name(),e.message()));
       res = -1;
    }
    return res;
}

bool BluezManager::isRunning()
{
    return runningStatus;
}

int BluezManager::registerAgent( )
{
    int res = 0;
    try {
        if( agentManager == NULL ) 
        {
            AgentManager* agentmgr= new AgentManager(*(this->connection), XB5_BLUETOOTH_STACK_OBJECT_PATH,XB5_BLUETOOTH_STACK_SERVICE_NAME);
            if( agentmgr == NULL  )
            {
                XBT_D_FATAL(("BluezManager::registerAgent: agentManager object creation failed{memory allocation failed}"));
                res = -1;
            }
            else
            {
                agentManager = agentmgr;
                if( !agentServer )
                {
                    const char* capability = NULL;
                    switch(iocapability)
                    {
                        case XBT_IO_DISPLAY_ONLY:
                            capability = XBT_AGENT_IO_METHOD_DISPLAY_ONLY;
                            break;
                        case XBT_IO_DISPLAY_YES_NO:
                            capability = XBT_AGENT_IO_METHOD_DISPLAY_YES_NO;
                            break;
                        case XBT_IO_KEYBOARD_ONLY:
                            capability = XBT_AGENT_IO_METHOD_KEYBOARD_ONLY;
                            break;
                        case XBT_IO_NO_INPUT_NO_OUTPUT:
                            capability = XBT_AGENT_IO_METHOD_NO_INPUT_NO_OUPUT;
                            break;
                        default:
                            capability = XBT_AGENT_IO_METHOD_KEYBOARD_DISPLAY;
                    }
                    AgentServer* agentserv= new AgentServer(*(this->connection), XBT_AGENT_OBJ_PATH_PREFIX,capability);
                    if( agentserv == NULL  )
                    {
                        XBT_D_FATAL(("BluezManager::registerAgent: agentServer object creation failed{memory allocation failed}"));
                        res = -1;
                    } else
                    {
                        agentServer = agentserv;
                        // Registering the agent here...
                        agentManager->Register(agentServer);
                    }
                }
            }
        }
    }catch(DBus::Error e) 
    {
        XBT_D_ERROR(("BluezManager::registerAgent: registerAgent failed {error: {%s} msg: {%s}}",e.name(),e.message()));
        res = -1;
    }
    return res;
}

int BluezManager::startAdapter(const char* iface)
{
    int res = 0;
    XBT_D_INFO(("BluezManager::startAdapter"));
    try {
        if(!runningAdapter)
        {
            char adapterpath[XBT_ADAPTER_PATH_LENGTH] = {0};
            sprintf(adapterpath, "/org/bluez/%s", iface);
            Adapter* hciAdapter = new Adapter(*(this->connection), adapterpath,XB5_BLUETOOTH_STACK_SERVICE_NAME,iface);
            if(!hciAdapter)
            {
                XBT_D_FATAL(("BluezManager::startAdapter: adapter object creation failed{memory allocation failed}"));
                res = -1;
            }
            runningAdapter = hciAdapter;
            _xbth_send_adapter_added_event(iface);
            adapter.push_back(hciAdapter);
            registerAgent( );
            XBT_PROPERTY_VAL propertyvalue;
            propertyvalue.val_bool = true;
            // we powered on defaultly...
            hciAdapter->setProperties(XBT_ADAPTOR_PROPERTY_POWERED,&propertyvalue);
            XBT_D_INFO(("BluezManager::startAdapter: adapter created and started")); 
        } else
        {
            /* As of now USB donlge is not supported. We may need to revisit for USB dongle here*/
            XBT_D_INFO(("BluezManager::startAdapter:  adapter already started... "));   
        }
    } catch(DBus::Error e) {
        XBT_D_ERROR(("BluezManager::startAdapter:  startadapter failed {error: {%s} msg: {%s}}",e.name(),e.message()));
        res = -1;
    }
    return res;
}

Adapter* BluezManager::getAdapter(char *interface)
{
    if(runningAdapter)
    {
        std::string iface = runningAdapter->getIface();
        if(iface == interface)
        {
            return runningAdapter;
        }
    }
    return NULL;
}

Adapter* BluezManager::getAdapter( )
{
    return runningAdapter;
}

DBus::Connection* BluezManager::getConnection()
{
    return this->connection;
}

void BluezManager::addAdapter(const ::DBus::Path& object,std::map< std::string, ::DBus::Variant >& deviceProp)
{
    string objectPath = object;
    const char* result = NULL;
    char iface[XBT_DEVICE_INTERFACE_NAME_LENGTH] = {0};
    Adapter* newadapter = NULL;
    result = strstr(objectPath.c_str(), "/hci");
    if(result)
    {
        strncpy(iface, result + 1, XBT_DEVICE_INTERFACE_NAME_LENGTH);
        iface[XBT_DEVICE_INTERFACE_NAME_LENGTH-1] = 0;
    }
    try {
        newadapter = new Adapter(*(this->connection), objectPath.c_str(),XB5_BLUETOOTH_STACK_SERVICE_NAME,iface);
    } catch(DBus::Error e) {
        XBT_D_ERROR(("addAdapter failed {error: {%s} msg: {%s}}",e.name(),e.message()));
    }
    if( newadapter == NULL )
    {
        XBT_D_FATAL(("BluezManager::addAdapter: adapter creation failed{memory allocation failed}"));
    }
    else
    {
        _xbth_send_adapter_added_event(iface);
        adapter.push_back(newadapter);
        runningAdapter = newadapter;
        registerAgent(); // Registering event here..
        XBT_PROPERTY_VAL propertyvalue;
        propertyvalue.val_bool = true;
        // we powered on defaultly...
        newadapter->setProperties(XBT_ADAPTOR_PROPERTY_POWERED,&propertyvalue);
        XBT_D_INFO(("BluezManager::addAdapter: adapter created successfully{iface=%s}", iface));
    }
}

int BluezManager::createBluezManagerInstance(XB5_SETUP *setup)
{
    int res = 0;
    bluezInstance = new BluezManager(setup->dispatcher_priority, setup->io_method);
    if(!bluezInstance)
    {
        XBT_D_FATAL(("BluezManager::createBluezManagerInstance: bluezManager creation failed{memory allocation failed}"));
        res = -1;
    }
    else
    {    
        XBT_D_INFO(("BluezManager::createBluezManagerInstance: created bluezmanager instance"));
    }
    return res;
}

BluezManager* BluezManager::getbluezManagerInstance()
{
    return bluezInstance;
}

void BluezManager::createRequestID(uint32_t *request_id)
{
    if(this->req_id == 0xFFFFFFFF)
    {
        this->req_id = 0;
    }
    this->req_id ++;
    *request_id = this->req_id;
}

