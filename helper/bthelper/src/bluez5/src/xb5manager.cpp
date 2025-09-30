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
* Project Name             : Bluetooth
* Task/Module Name         : BTHelper
* File Name                : xb5Manager.cpp
* Author                   : Bala
* Description              : Interfaces between BlueZ5 and BThelper APIs.
***********************************************************************/

#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <vector>
#include "dbus-c++/dbus.h"

#include "xbt.h"
#include "xbtstack.h"
#include "xbtdebug.h"
#include "xb5manager.h"
#include "xbthandler.h"
#include "DBusPropertiesProxy.hpp"
#include "DBusObjectManagerProxy.hpp"
#include "Device1_v5_50_Proxy.hpp"
#include "Adapter1_v5_50_Proxy.hpp"
#include "AgentManager1_v5_50_Proxy.hpp"
#include "Agent1_v5_50_Adaptor.hpp"
#ifdef XBT_ENABLE_BLUEZ_GATT_API
#include "GattCharacteristic1Proxy.hpp"
#include "GattDescriptor1Proxy.hpp"
#include "GattService1Proxy.hpp"
#include "GattService.hpp"
#include "GattDescriptor.hpp"
#include "GattCharacteristic.hpp"
#endif
#include "AgentServer.hpp"
#include "AgentManager.hpp"
#include "RemoteDeviceProperty.hpp"
#include "RemoteDevice.hpp"
#include "AdapterProperty.hpp"
#include "Adapter.hpp"
#include "ObjectManager.hpp"
#include "BluezManager.hpp"

using namespace std;

/**
 * Master information of Bluetooth stack over Bluez 5.22 and above (XB5)
 */
typedef struct tag_xb5_master
{
    uint8_t  num_adapters;       /*< Number of bluetooth devices attached in the system. */
    XB5_ADAPTER *adapters;
}XB5_MASTER;

static XBT_STACK_STATE  f_xb5_state = XBT_STACK_UNINITIALISED;  /* Bluez stack state */
static XB5_SETUP    f_xb5_setup;    /* application setup */
static XB5_MASTER  f_xb5_master;    /* master record of bluez stack */

/* Bluez stack related functions */
static int32_t  xb5m_start_adapter(XBT_ADAPTER_IFACE iface);
static int32_t  xb5m_get_adapter_properties(XBT_ADAPTER_IFACE iface, XBT_ADAPTER_INFO * properties);
static int32_t  xb5m_get_paired_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t   *num_remote_devices);
static int32_t  xb5m_get_connected_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t   *num_remote_devices);
static int32_t  xb5m_get_adapter_services(XBT_ADAPTER_IFACE iface, XBT_SERVICE_UUID *services, uint16_t *num_services);
static int32_t  xb5m_set_adapter_property(XBT_ADAPTER_IFACE iface, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val);
static int32_t  xb5m_start_device_discovery(XBT_ADAPTER_IFACE iface);
static int32_t  xb5m_stop_device_discovery(XBT_ADAPTER_IFACE iface);
//static int32_t  xb5m_set_pin(XBT_ADAPTER_IFACE iface, char *remote_device, char *pin_code);
static int32_t  xb5m_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device,uint32_t *req_id);
static int32_t  xb5m_cancel_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device);
static int32_t  xb5m_remove_device(XBT_ADAPTER_IFACE iface, char *remote_device);
static int32_t  xb5m_remove_all_devices(XBT_ADAPTER_IFACE iface);
static int32_t  xb5m_stop_adapter(XBT_ADAPTER_IFACE iface);
//static int32_t  xb5m_get_remote_device_addr(XBT_ADAPTER_IFACE iface, uint32_t request_id, char *device_addr);
static int32_t  xb5m_start(XBT_SETUP *setup);
static int32_t  xb5m_stop(void);
static int32_t xb5_agent_send_repsonse(uint32_t request_id, XBT_RESPONSE response);
static int32_t xb5_get_properties(XBT_ADAPTER_IFACE iface, char *remote, XBT_REMOTE_DEVICE_INFO *device_info);
static int32_t xb5_set_device_discovery_filter(const XBT_ADAPTER_IFACE iface, XBT_SCAN_FILTER *filter);
static int32_t xb5_set_remote_device_property(const XBT_ADAPTER_IFACE ifName, char *remote_address, 
                          XBT_REMOTE_DEV_PROPERTY property, XBT_PROPERTY_VAL val);
static int32_t xb5_connect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id);
static int32_t xb5_disconnect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id);
static int32_t xb5_get_media_transport_profile_remote_device(XBT_ADAPTER_IFACE iface, char *remote_addr,char *profile_uuid,char *profile_status);
#ifdef XBT_ENABLE_BLUEZ_GATT_API
static int32_t xb5_acquire_remote_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);
static int32_t xb5_acquire_remote_write_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu);
static int32_t xb5_stop_notify_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);
static int32_t xb5_start_notify(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid);
#endif
#ifdef XBT_ENABLE_BATTERY_SERVICE
static int32_t xb5_get_device_battery_percentage(XBT_ADAPTER_IFACE iface, char *remoteAddr, uint8_t *val);
#endif

static XBT_BTSTACK_OP f_xb5_stack =
{
    .start = xb5m_start,
    .stop = xb5m_stop
};

static XBT_ADAPTER_OP f_xb5_adapter =
{
    .start_adapter = xb5m_start_adapter,
    .get_adapter_properties = xb5m_get_adapter_properties,
    .get_remote_devices = xb5m_get_paired_remote_devices,
    .get_paired_remote_devices = xb5m_get_paired_remote_devices,
    .get_connected_remote_devices = xb5m_get_connected_remote_devices,
    .get_adapter_services = xb5m_get_adapter_services,
    .set_adapter_property = xb5m_set_adapter_property,
    .start_discovery = xb5m_start_device_discovery,
    .stop_discovery = xb5m_stop_device_discovery,
    .set_pin = NULL,
    .pair_device = xb5m_pair_device,    
    .cancel_pair_device = xb5m_cancel_pair_device,
    .remove_device = xb5m_remove_device,
    .remove_all_devices = xb5m_remove_all_devices,
    .stop_adapter = xb5m_stop_adapter,
    .send_response = xb5_agent_send_repsonse,
    .send_pincode = NULL,
    .send_passkey = NULL,
    .get_remote_device_addr = NULL,
    .get_num_scan_results = xb5_get_num_scan_results,
    .retrieve_scan_results = xb5_retrieve_scan_results,
    .set_device_discovery_filter=xb5_set_device_discovery_filter,
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    .acquire_remote_fd = xb5_acquire_remote_fd,
    .acquire_remote_write_fd = xb5_acquire_remote_write_fd,
    .stop_notify_fd = xb5_stop_notify_fd,
    .start_notify = xb5_start_notify,
#endif
};

static XBT_REMOTE_DEVICE_OP f_xb5_remote_device =
{
    .get_properties = xb5_get_properties,
    .connect_remote_device = xb5_connect_remote_device,
    .disconnect_remote_device =xb5_disconnect_remote_device,
    .set_remote_device_property = xb5_set_remote_device_property,
    .get_media_transport_profile_remote_device = xb5_get_media_transport_profile_remote_device,
#ifdef XBT_ENABLE_BATTERY_SERVICE
    .read_BatteryPercentage = xb5_get_device_battery_percentage
#endif
};

static XBT_OP f_xb5_ops =
{
    .stack = &f_xb5_stack,
    .adapter = &f_xb5_adapter,
    .remote_device = &f_xb5_remote_device,
};

int32_t xbt_stack_init(const int priority, XBT_OP **op)
{
    *op = &f_xb5_ops;
    if((f_xb5_state < XBT_STACK_RUNNING)||(f_xb5_state == XBT_STACK_TERMINATED))
    {
        f_xb5_state = XBT_STACK_INITIALISED;
        f_xb5_master.num_adapters = 0;
        f_xb5_setup.io_method = XBT_IO_NO_INPUT_NO_OUTPUT;
        f_xb5_setup.dispatcher_priority = priority;
    }
    return 0;
}
int32_t xbt_stack_term(void)
{
    /* TO DO */
    return 0;
}
int32_t xbt_stack_get_capabilities(XBT_CAPABILITIES * const capabilities)
{
    int32_t ret_val = 0;
    capabilities->default_io = XBT_IO_CAPS_NO_INPUT_NO_OUTPUT;
    capabilities->io_caps    = 0;
    return ret_val;
}

int32_t xb5m_start(XBT_SETUP *setup)
{
    int32_t ret_val = -1;
    ret_val = BluezManager::createBluezManagerInstance(&f_xb5_setup);
    if(!ret_val)
    {
        BluezManager *manager = BluezManager::getbluezManagerInstance();
        if(manager)
        {
            ret_val = manager->start();
        }
    }
    return ret_val;
}

static int32_t  xb5m_stop(void)
{
    /* TODO */
    return 0;
}

static int32_t  xb5m_start_adapter(XBT_ADAPTER_IFACE iface)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        ret_val = manager->startAdapter(iface);
    }
    return ret_val;
}

int32_t  xb5m_stop_adapter(XBT_ADAPTER_IFACE iface)
{
    /* TODO */
    return 0;
}

static int32_t  xb5m_get_adapter_properties(XBT_ADAPTER_IFACE iface, XBT_ADAPTER_INFO *properties)
{
    int32_t ret_val = -1;
    if(properties != NULL)
    {
        BluezManager *manager = BluezManager::getbluezManagerInstance();        
        if(manager != NULL)
        {
            Adapter *adapter = manager->getAdapter(iface);
            if(adapter != NULL)
            {
                ret_val = adapter->getProperties(properties);
            }
        }
    } 
    return ret_val;
}

static int32_t  xb5m_set_adapter_property(XBT_ADAPTER_IFACE iface, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            ret_val = adapter->setProperties((int32_t)property,(void*)&val);
        }
    }
    return ret_val;
}

static int32_t  xb5m_get_paired_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *paired_device, uint16_t   *num_remote_devices)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
           ret_val = adapter->getPairedRemoteDevices(num_remote_devices,(void *)paired_device);
        }
    }
    return ret_val;
}

static int32_t  xb5m_get_connected_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *connected_device, uint16_t   *num_remote_devices)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
           ret_val = adapter->getConnectedRemoteDevices(num_remote_devices,(void *)connected_device);
        }
    }
    return ret_val;
}

static int32_t  xb5m_get_adapter_services(XBT_ADAPTER_IFACE iface, XBT_SERVICE_UUID *services, uint16_t *num_services)
{
    return -1;
}

static int32_t xb5_set_device_discovery_filter(const XBT_ADAPTER_IFACE iface, XBT_SCAN_FILTER *filter)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    Adapter *adapter = manager->getAdapter(iface);
    if(adapter != NULL )
    {
       ret_val = adapter->setDeviceDiscoveryFilter(filter);
    }
    return ret_val;
}

static int32_t  xb5m_start_device_discovery(XBT_ADAPTER_IFACE iface)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            ret_val = adapter->startDeviceDiscovery();
        }
    }
    return ret_val;
}

static int32_t  xb5m_stop_device_discovery(XBT_ADAPTER_IFACE iface)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            ret_val = adapter->stopDeviceDiscovery();
        }
    }
    return ret_val;
}

static int32_t  xb5m_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device, uint32_t *req_id)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        manager->createRequestID(req_id);
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            ret_val = adapter->pairDevice(remote_device,*req_id);
        }
    }
    return ret_val;
}

static int32_t  xb5m_cancel_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            ret_val = adapter->cancelPair(remote_device);
        }
    }
    return ret_val;
}

static int32_t  xb5m_remove_device(XBT_ADAPTER_IFACE iface, char *remote_dev_addr)
{
    int32_t ret_val = -1;
    uint32_t req_id;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            manager->createRequestID(&req_id);
            ret_val = adapter->removeDevice(remote_dev_addr, req_id);
        }
    }
    return ret_val;
}

static int32_t  xb5m_remove_all_devices(XBT_ADAPTER_IFACE iface)
{
    return -1;
}

static int32_t xb5_agent_send_repsonse(uint32_t request_id, XBT_RESPONSE response)
{
    return 0;
}

static int32_t xb5_get_properties(XBT_ADAPTER_IFACE iface, char *remote, XBT_REMOTE_DEVICE_INFO *device_info)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
           ret_val = adapter->getRemoteDevice(remote,(void*)device_info);
        }
    }
    return ret_val;
}

int32_t xb5_get_num_scan_results(const XBT_ADAPTER_IFACE ifName,uint16_t * const numEntries)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();    
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL)
        {
            ret_val = adapter->getNumDevices(numEntries);
        }
    }
    return ret_val;
}

int32_t xb5_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,uint16_t indx, XBT_SCAN_RESULT *scanResult)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL)
        {
            ret_val = adapter->getScanRemoteDevice(indx,(void*)scanResult);
        }
    }
    return ret_val;
}

static int32_t xb5_set_remote_device_property(const XBT_ADAPTER_IFACE ifName, char *remote_address, 
                          XBT_REMOTE_DEV_PROPERTY property, XBT_PROPERTY_VAL val)
{
    int32_t ret_val = -1;
    uint32_t req_id;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL)
        {
            manager->createRequestID(&req_id);
            ret_val = adapter->setRemoteDeviceProperties(remote_address, (int32_t)property, (void*)&val, req_id);
        }
    }
    return ret_val;
}
static int32_t xb5_connect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL)
        {
            manager->createRequestID(req_id);
            ret_val = adapter->connectDevice(remote_address,*req_id);
        }
    }
    return ret_val;
}
static int32_t xb5_disconnect_remote_device(const XBT_ADAPTER_IFACE ifName, char *remote_address, uint32_t *req_id)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL)
        {
            manager->createRequestID(req_id);
            ret_val = adapter->disconnectDevice(remote_address, *req_id);
        }
    }
    return ret_val;
}

static int32_t xb5_get_media_transport_profile_remote_device(const XBT_ADAPTER_IFACE iface, char *remote_addr,char *profile_uuid,char *profile_status)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            ret_val = adapter->getMediaTransportProfileForRemoteDevice(remote_addr,profile_uuid,profile_status);
        }
    }
    return ret_val;
}
#ifdef XBT_ENABLE_BLUEZ_GATT_API
static int32_t xb5_acquire_remote_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL && remote_address != NULL && uuid != NULL && acquired_fd != NULL && acquired_mtu != NULL)
        {
            ret_val = adapter->acquirefd(remote_address, uuid, acquired_fd, acquired_mtu);
        }
    }
    return ret_val;
}
static int32_t xb5_acquire_remote_write_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL && remote_address != NULL && uuid != NULL && acquired_fd != NULL && acquired_mtu != NULL)
        {
            ret_val = adapter->acquireWritefd(remote_address, uuid, acquired_fd, acquired_mtu);
        }
    }
    return ret_val;
}
static int32_t xb5_stop_notify_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL && remote_address != NULL && uuid != NULL)
        {
            ret_val = adapter->stopNotifyfd(remote_address, uuid);
        }
    }
    return ret_val;
}
static int32_t xb5_start_notify(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(ifName);
        if(adapter != NULL && remote_address != NULL && uuid != NULL)
        {
            ret_val = adapter->startNotify(remote_address, uuid);
        }
    }
    return ret_val;
}
#endif
#ifdef XBT_ENABLE_BATTERY_SERVICE
static int32_t xb5_get_device_battery_percentage(XBT_ADAPTER_IFACE iface, char *remoteAddr, uint8_t *val)
{
    int32_t ret_val = -1;
    BluezManager *manager = BluezManager::getbluezManagerInstance();
    if(manager != NULL)
    {
        Adapter *adapter = manager->getAdapter(iface);
        if(adapter != NULL)
        {
            ret_val = adapter->getBatteryPercentage(remoteAddr, val);
        }
    }
    return ret_val;
}
#endif
