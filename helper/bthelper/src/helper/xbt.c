/*
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
 */

#include <pthread.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */

#include "xbt.h"
#include "xbtdebug.h"
#include "xbtstack.h"
#include "xbthandler.h"

static XBT_OP *f_xbt_op = NULL;

static XBT_RCU_OTA_OP* gpst_rcu_ota_op = NULL;

/*!
* \brief  This interface is to initialise the bluetooth helper component.
*
* As part of this the bluetooth helper shall initialise it's internal data structures.\n
* It shall create all the threads needed to operate.
* Once the interface returns, Middleware can make any other helper interface
*
* \param[in] priority - thread priority assigned to bluetooth helper component
*
* \return  0 on sucess.\n -1 on failure.
* \sa xbt_start, xbt_terminate
*/

int32_t xbt_initialise(const int priority)
{
    int32_t ret_val = 0;

#ifdef XBT_DEBUG
    xbt_debug_init();
#endif /*XBT_DEBUG*/

    XBT_D_INFO(("BT Helper init... with priority %u", priority));

    ret_val = xbt_stack_init(priority,&f_xbt_op);
#ifdef XBT_ENABLE_RCU_SDK
    ret_val = xbt_rcu_ota_stack_init(&gpst_rcu_ota_op);
#endif
    return ret_val;
}

/*!
 * \brief  This interface is to start the bluetooth helper component.
 *
 * Middleware should make sure all the underlying drivers are ready before calling this.\n
 * Bluetooth helper shall start accessing the bluetooth devices and it can start sending events to middleware.\n
 * For instance, Bluetooth helper shall start reporting the adapters found in the system to middleware.
 * Bluettoh helper can start accepting connection requests from remote devices, and so on.
 *
 * \param[in] setup - information required for bluetooth helper as part of start up.
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_stop
 */

int32_t xbt_start(XBT_SETUP *setup)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (setup != NULL))
    {
        ret_val = (f_xbt_op->stack->start)(setup);
    }

    return ret_val;
}

/*!
 * \brief  This interface is to stop the bluetooth helper component.
 *
 * As part of this the bluetooth helper shall close all the drivers.
 * Blutooth helper shall go back to the state before of start
 *
 *
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_terminate
 */
int32_t xbt_stop(void)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->stack->stop)();
    }

    return ret_val;
}

/*!
* \brief  This interface is to terminate the bluetooth helper.
*
* As part of this the bluetooth helper shall freeup all the resources.\n
* Bluetooth helper shall kill all the threads it has created.
*
* \return  0 on sucess.\n -1 on failure.
* \sa xbt_initialise
*/

void xbt_terminate(void)
{
    f_xbt_op = NULL;
    xbt_stack_term();
}

/*! @}*/

/*! \addtogroup Helper_Capabilites
*
*  @{
*/
 /*!
 * \brief  This interface is to get bluetooth helper capabilities
 *
 * Bluetooth helper shall return the bluetooth helper capabilities.\n
 * Middleware shall call this interface and decide how to use of bluetooth helper interfaces further.
 *
 * \param[out] capabilities - helper capabilities.
 * \return  0 on sucess.\n -1 on failure.
 * \sa XBT_CAPABILITIES
 */

int32_t xbt_get_capabilities(XBT_CAPABILITIES * const capabilities)
{
    int32_t ret_val = -1;

    if (capabilities)
    {
        ret_val = xbt_stack_get_capabilities(capabilities);
    }

    return ret_val;
}

/*! @}*/

/*! \addtogroup Bluetooth_Adapter
*
*  @{
*/

 /*!
 * \brief  This interface is to make the bluetooth adapter ready to use.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_stop_adapter
 */

int32_t xbt_start_adapter(const XBT_ADAPTER_IFACE ifName)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->adapter->start_adapter)(ifName);
    }

    return ret_val;
}

/*!
* \brief  This interface is to stop the adapter from usage.
*
* \attention This function
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \return  0 on sucess.\n -1 on failure.
* \sa xbt_start_adapter
*/

int32_t xbt_stop_adapter(const XBT_ADAPTER_IFACE ifName)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->adapter->stop_adapter)(ifName);
    }

    return ret_val;
}

/*!
* \brief  This interface is to get a given bluetooth adapter properties.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[out] adapter_info - Bluetooth Adapter information.
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_get_adapter_info(const XBT_ADAPTER_IFACE ifName,
                               XBT_ADAPTER_INFO *adapter_info)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (adapter_info != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->get_adapter_properties)(ifName, adapter_info);
    }

    return ret_val;
}

/*!
* \brief  This interface is to change a given adapter property.
*
* \param[in] ifName - Bluetooth Adapter Interface Name.
* \param[in] property - property needs to be changed.
* \param[in] val - property value to be set.
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_set_adapter_property(const XBT_ADAPTER_IFACE ifName,
                               XBT_ADAPTOR_PROPERTY property,
                               XBT_PROPERTY_VAL val)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->set_adapter_property)(ifName, property, val);
    }

    return ret_val;
}

/*!
* \brief  This interface is to get the number of services supported by the given adapter.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[out] service_uuids - service UUIDs
* \param[in,out] num_services - number of services.
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_get_adapter_services(const XBT_ADAPTER_IFACE ifName,
                               XBT_SERVICE_UUID *service_uuids,
                               uint16_t *num_services)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (service_uuids != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->get_adapter_services)(ifName, service_uuids, num_services);
    }

    return ret_val;
}

/*!
* \brief  This interface is to get list of paired remote bluetooth devices with a given adapter.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[out] remote_devices - list of remote bluetooth device address
* \param[in,out] num_remote_devices - number of remote bluetooth device.
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_get_paired_devices(const XBT_ADAPTER_IFACE ifName,
                               XBT_REMOTE_DEVICE *remote_devices,
                               uint16_t   *num_remote_devices)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (remote_devices != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->get_paired_remote_devices)(ifName, remote_devices, num_remote_devices);
    }

    return ret_val;
}

/*!
* \brief  This interface is to get list of paired and connected remote bluetooth devices with a given adapter.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[out] remote_devices - list of remote bluetooth device address
* \param[in,out] num_remote_devices - number of remote bluetooth device.
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_get_connected_devices(const XBT_ADAPTER_IFACE ifName,
                               XBT_REMOTE_DEVICE *remote_devices,
                               uint16_t   *num_remote_devices)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (remote_devices != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->get_connected_remote_devices)(ifName, remote_devices, num_remote_devices);
    }

    return ret_val;
}

/*!
* \brief  This interface is to remove a paired remote bluetooth device.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] remote_address - Address of remote bluetooth device.
* \param[out] device_info - Remote Bluetooth device information.
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_get_remote_device_info(const XBT_ADAPTER_IFACE ifName,
                               char *remote_address,
                               XBT_REMOTE_DEVICE_INFO   *device_info)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (remote_address != NULL) && (ifName != NULL) &&(device_info != NULL))
    {
        ret_val = (f_xbt_op->remote_device->get_properties)(ifName, remote_address, device_info);
    }

    return ret_val;

}

/*!
* \brief  This interface is to get the list of services of a remote bluetooth device.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] remote_address - Address of remote bluetooth device.
* \param[out] service_uuids - service UUIDs
* \param[in,out] num_services - number of services.
* \return  0 on sucess.\n -1 on failure.
*/

int32_t xbt_get_remote_services(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                                XBT_SERVICE_UUID *service_uuids,
                                uint16_t *num_services)
{
    int32_t ret_val = -1;

    return ret_val;
}

/*!
* \brief  This interface is to set a remote bluetooth device property.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] remote_address - Address of remote bluetooth device.
* \param[in] property - property needs to be changed
* \param[in] val - property value to be set.
*
* \return  0 on sucess.\n -1 on failure.
*/

int32_t xbt_set_remote_device_property(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                               XBT_REMOTE_DEV_PROPERTY property,
                               XBT_PROPERTY_VAL val)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL))
    {
        ret_val = (f_xbt_op->remote_device->set_remote_device_property)(ifName, remote_address,property,val);
    }

    return ret_val;
}

/*!
* \brief  This interface is to set a device discovery filter.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] filter - filter parameter to set a device discovery filter.
*
* \return  0 on sucess.\n -1 on failure.
* 
*/

int32_t xbt_set_device_discovery_filter(const XBT_ADAPTER_IFACE ifName, XBT_SCAN_FILTER *filter)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL)&&(filter!=NULL))
    {
        ret_val = (f_xbt_op->adapter->set_device_discovery_filter)(ifName,filter);
    }

    return ret_val;
}

/*!
 * \brief  This interface is to start remote bluetooth devices discovery.
 *
 * Middleware shall call this function to initiate a remote devices discovery.\n
 * Bluetooth helper shall start scanning for the remote devices and
 * it shall immediately return this callto middleware.\n
 * Bluetooth helper shall start caching the scan results.
 * Bluetooth helper shall manage the scan results as and when
 * a new device is found or already found device disappears.\n
 * Bluetooth helper shall notify middleware (incase middleware subscribed for)
 * whenever scan results gets changed.
 *
 * \attention Bluetooth helper should clear the previous scan results before start discovering. \n
 *
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 *
 */

int32_t xbt_start_remote_device_discovery(const XBT_ADAPTER_IFACE ifName)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->start_discovery)(ifName);
    }

    return ret_val;
}

/*!
 * \brief  This interface is to stop an on going remote device discovery.
 *
 * Middleware shall stop the on going remote device discovery.
 * Bluetooth helper shall stop the discovery process immediately.
 * Bluetooth helper shall keep the scan results.
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \return  0 on sucess.\n -1 on failure.
 *
 */

int32_t xbt_stop_remote_device_discovery(const XBT_ADAPTER_IFACE ifName)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->stop_discovery)(ifName);
    }

    return ret_val;
}

/*!
* \brief  This interface is to cancel an remote device discovery.
*
* Bluetooth helper shall stop the discovery process if it is not stopped before.
* Bluetooth helper shall clear the scan resutls.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_cancel_remote_device_discovery(const XBT_ADAPTER_IFACE ifName)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL))
    {
        ret_val = (f_xbt_op->adapter->stop_discovery)(ifName);

        if (ret_val == 0)
        {
            ret_val = xbth_free_scan_list(ifName);
        }
    }

    return ret_val;
}

/*! @}*/

/*! \addtogroup Remote_Device
*
*  @{
*/

 /*!
 * \brief  This interface is to pair a remote bluetooth devices with a given adapter.
 *
 * Middleware shall request to pair a device with an adapter.
 * Bluetooth helper shall initiate the pair request and return the call immediately.\n
 * Bluetooth helper shall use appropriate pair mechanism to pair the deivces.\n
 * Bluetooth shall request middleware to display/ confirm the pin codes or
 * passkeys with the user.\n
 * Bluetooth helper shall take care of generating the pin codes or pass keys by itself.
 *
 * \param[in] ifName - Bluetooth Adapter Interface Name
 * \param[in] remote_address - Address of remote bluetooth device.
 * \param[out] req_id - unique id of the pairing request for future reference.
 * \return  0 on sucess.\n -1 on failure.
 *
 */

int32_t xbt_pair_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                                uint32_t *req_id)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL) && (req_id !=NULL))
    {
        ret_val = (f_xbt_op->adapter->pair_device)(ifName, remote_address,req_id);
    }

    return ret_val;
}

int32_t xbt_cancel_pair_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL) )
    {
        ret_val = (f_xbt_op->adapter->cancel_pair_device)(ifName, remote_address);
    }

    return ret_val;
}

/*!
* \brief  This interface is to remove a paired remote bluetooth device.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] remote_address - Address of remote bluetooth device.
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_remove_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL))
    {
        ret_val = (f_xbt_op->adapter->remove_device)(ifName, remote_address);
    }

    return ret_val;
}

int32_t xbt_acquire_remote_fd(const XBT_ADAPTER_IFACE ifName,
                                 char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t ret_val = -1;
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL))
    {
        ret_val = (f_xbt_op->adapter->acquire_remote_fd)(ifName, remote_address, uuid, acquired_fd, acquired_mtu);
    }
#endif
    return ret_val;
}

int32_t xbt_acquire_remote_write_fd(const XBT_ADAPTER_IFACE ifName,
                                 char *remote_address, const char* uuid, int32_t* acquired_fd, uint16_t* acquired_mtu)
{
    int32_t ret_val = -1;
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL))
    {
        ret_val = (f_xbt_op->adapter->acquire_remote_write_fd)(ifName, remote_address, uuid, acquired_fd, acquired_mtu);
    }
#endif
    return ret_val;
}
int32_t xbt_stop_notify_fd(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid)
{
    int32_t ret_val = -1;
#ifdef XBT_ENABLE_BLUEZ_GATT_API
    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL))
    {
        ret_val = (f_xbt_op->adapter->stop_notify_fd)(ifName, remote_address, uuid);
    }
#endif
    return ret_val;
}

int32_t xbt_start_notify(const XBT_ADAPTER_IFACE ifName, char *remote_address, const char* uuid)
{
        int32_t ret_val = -1;
#ifdef XBT_ENABLE_BLUEZ_GATT_API
        if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL))
        {
            ret_val = (f_xbt_op->adapter->start_notify)(ifName, remote_address, uuid);
        }
#endif
        return ret_val;

}

/*!
* \brief  This interface is to get the number of devices discovered.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[out] numEntries - number of devices discovered
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_get_num_scan_result_entries(const XBT_ADAPTER_IFACE ifName,
                                        uint16_t * const numEntries)
{
    int32_t ret_val = -1;

    if ((ifName != NULL)&&(numEntries != NULL))
    {
        ret_val = xbth_get_num_scan_results(ifName, numEntries);
    }

    return ret_val;
}

/*!
* \brief  This interface is to get an device information from the scan result.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] indx - device index
* \param[out] scanResult - scan result
* \return  0 on sucess.\n -1 on failure.
*
*/

int32_t xbt_retrieve_scan_results(const XBT_ADAPTER_IFACE ifName,
                                uint16_t indx,
                                XBT_SCAN_RESULT *scanResult)
{
    int32_t ret_val = -1;

    if ((ifName != NULL)&&(scanResult != NULL))
    {
        ret_val = xbth_retrieve_scan_results(ifName, indx, scanResult);
    }

    return ret_val;
}

/*! @}*/

/*! \addtogroup Helper_Events
*
*  @{
*/

 /*!
 * \brief  This interface is to open the event queue.
 *
 * Middleware shall call this interface to get access to the bluetooth helper events.\n
 * Bluetooth helper shall start sending the events to middleware through this.
 *
 * \param[out] fd - file descriptor of the event queue.
 * \return  0 on sucess.\n -1 on failure.
 * \sa xbt_subscribe_events, xbt_close_event_queue
 */

int32_t xbt_open_event_queue(int * const fd)
{
    int32_t ret_val = -1;

    if (fd != NULL)
    {
        ret_val = xbth_create_event_queue(fd);
    }

    return ret_val;
}

/*!
* \brief  This interface is close the event queue.
*
* Middleware shall call this interface to inform helper to stop sending events.\n
* Bluetooth helper shall stop queuing any events to middleware once this is called.
* Bluetooth helper shall drop all the pending events.
*
* \param[in] fd - file descriptor of the event queue.
* \return  0 on sucess.\n -1 on failure.
* \sa xbt_open_event_queue
*/

void xbt_close_event_queue(const int fd)
{
    (void)xbth_destroy_event_queue(fd);
}

/*!
* \brief  This interface is to subscribe for set of events.
*
* Middleware shall call this interface to subscribe for the events.\n
* Middleware shall decide on the events it is interested in handling and
* subscribe to only those events.
* Bluetooth helper shall drop all the events which are not subscribed.
*
* \param[in] fd - file descriptor of the event queue.
* \param[in] events - mask of the events to be subscribed.
* \return  0 on sucess.\n -1 on failure.
* \sa xbt_get_event
*/

int32_t xbt_subscribe_events(const int fd,
                               const uint32_t events)
{
    return xbth_subscribe_events(fd,events);
}

/*!
* \brief  This interface is to get the first event in the queue.
*
* Bluetooth helper shall dispatch one event from the message queue.
* Bluetooth helper shall return error in case there is no more events in the queue.
*
* \param[in] fd - file descriptor of the event queue.
* \param[out] event - event.
* \return  0 on sucess.\n -1 on failure.
* \sa xbt_subscribe_events
*/

int32_t xbt_get_event(const int fd,
                    XBT_EVENT *event)
{
    int32_t ret_val = -1;

    if (event)
    {
        ret_val = xbth_get_event(event);
    }

    return ret_val;
}

/*!
 * \brief  This interface is to send response to any remote device request.
 *
 * \param[in] request_id - Remote Device Request ID
 * \param[in] response - User response to the request.
 *
 * \return  0 on sucess.\n -1 on failure.
 */

int32_t xbt_send_response(uint32_t request_id, XBT_RESPONSE response)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->adapter->send_response)(request_id, response);
    }

    return ret_val;
}

/*!
* \brief  This interface is to send pin code for a pairing request.
*
* \param[in] request_id - Remote Device Request ID
* \param[in] pincode - pincode (example 001234).
*
* \return  0 on sucess.\n -1 on failure.
*/


int32_t xbt_send_pincode(uint32_t request_id, char *pincode)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (pincode != NULL))
    {
        ret_val = (f_xbt_op->adapter->send_pincode)(request_id, pincode);
    }

    return ret_val;
}

/*!
* \brief  This interface is to send passkey  for a pairing request.
*
* \param[in] request_id - Remote Device Request ID
* \param[in] passkey - pass key (1234).
*
* \return  0 on sucess.\n -1 on failure.
*/

int32_t xbt_send_passkey(uint32_t request_id, uint32_t passkey)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->adapter->send_passkey)(request_id, passkey);
    }

    return ret_val;
}

/*!
* \brief  This interface is to set pin code for a pairing request.
*
* \param[in] ifName - Bluetooth Adapter Interface Name
* \param[in] remote_address - Address of remote bluetooth device.
* \param[in] pincode - pincode (example 001234).
*
* \return  0 on sucess.\n -1 on failure.
*/

int32_t xbt_set_pincode(const XBT_ADAPTER_IFACE ifName,
                    char *remote_address,
                    char *pincode)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->adapter->set_pin)(ifName, remote_address, pincode);
    }

    return ret_val;
}

int32_t xbt_get_remote_device_addr(const XBT_ADAPTER_IFACE ifName,
                               uint32_t request_id,
                               char   *device_addr)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->adapter->get_remote_device_addr)(ifName, request_id, device_addr);
    }

    return ret_val;
}

int32_t xbt_connect_remote_device(const XBT_ADAPTER_IFACE ifName,
                                 char *remote_address,
                                 uint32_t *req_id)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL) && (req_id != NULL))
    {
        ret_val = (f_xbt_op->remote_device->connect_remote_device)(ifName, remote_address,req_id);
    }

    return ret_val;
}

int32_t xbt_disconnect_remote_device(const XBT_ADAPTER_IFACE ifName,
                                 char *remote_address,
                                 uint32_t *req_id)
{
    int32_t ret_val = -1;

    if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL) && (req_id != NULL))
    {
        ret_val = (f_xbt_op->remote_device->disconnect_remote_device)(ifName, remote_address,req_id);
    }

    return ret_val;

}
int32_t xbt_get_media_transport_profile_remote_device(const XBT_ADAPTER_IFACE ifName,
                                char *remote_address,
                                char *profile_uuid,
                                char *profile_status)
{
    int32_t ret_val = -1;
    
        if ((f_xbt_op != NULL) && (ifName != NULL) && (remote_address != NULL) && (profile_uuid != NULL)&& (profile_status != NULL))
        {
            ret_val = (f_xbt_op->remote_device->get_media_transport_profile_remote_device)(ifName, remote_address,profile_uuid,profile_status);
        }

        return ret_val;

}

int32_t xbt_get_remote_device_BatteryPercentage(const XBT_ADAPTER_IFACE ifName,
                               char *remote_address,uint8_t *val )
{
    int32_t ret_val = -1;
#ifdef XBT_ENABLE_BATTERY_SERVICE
    if ((f_xbt_op != NULL) && (remote_address != NULL) && (val != NULL))
    {
        ret_val = (f_xbt_op->remote_device->read_BatteryPercentage)(ifName, remote_address,val);
    }
#endif
    XBT_D_INFO(("END xbt_get_remote_device_BatteryPercentage ret_val=%d val=%d ",ret_val,*val));

    return ret_val;
}

#ifdef XBT_ENABLE_SPP
int32_t xbt_spp_start(const XBT_ADAPTER_IFACE ifName)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->spp->start)(ifName);
    }

    return ret_val;
}

int32_t xbt_spp_create_proxy(const XBT_ADAPTER_IFACE ifName,
                                        char *addr, XBT_SERIAL_HANDLE *hSerial)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->spp->create_server)(ifName, addr, hSerial);
    }

    return ret_val;
}

int32_t xbt_spp_remove_proxy(const XBT_ADAPTER_IFACE ifName,char *addr, XBT_SERIAL_HANDLE hSerial)
{
    int32_t ret_val = -1;

    if (f_xbt_op != NULL)
    {
        ret_val = (f_xbt_op->spp->create_server)(ifName,addr, hSerial);
    }

    return ret_val;
}
#endif /* XBT_ENABLE_SPP */

/*!
 * \brief  This interface is to initiate the RCU OTA Service.
 *          This will initiate the RCU upgrade process
 *
 * \param[in] addr - Remote Device address
 * \param[in] name - Remote OTA File Name.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_ota_service_init( char* addr, char* name )
{
   if( gpst_rcu_ota_op )
   {
       return ( gpst_rcu_ota_op->init(addr, name) );
   }
   return ( -1 );
}

/*!
 * \brief  This interface is to terminate the RCU SDK.
 *
 * \param[in] addr - Remote Device address
 * \param[in] name - Remote Device Name.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_ota_service_terminate( void )
{
   if( gpst_rcu_ota_op )
   {
      return ( gpst_rcu_ota_op->terminate() );
   }
   return ( -1 );
}

/*!
 * \brief  This interface is to register the gatt UUID of the device
 *          to RCU SDK.
 *
 * \param[in] addr - Remote Device address
 * \param[in] pst_acquire_uuid - Gatt UUID info.
 *
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_ota_register_device( char *addr, XBT_GATT_UUID *pst_acquire_uuid )
{
   if( gpst_rcu_ota_op && addr && pst_acquire_uuid )
   {
      return ( gpst_rcu_ota_op->register_device( addr, pst_acquire_uuid ) );
   }
   return ( -1 );
}

/*!
 * \brief  This interface is to get the current version of the rcu device
 * 
 *
 * \param[in] addr - Remote Device address
 * \param[out] pu32_sw_version - s/w version number.
 * \param[out] pu32_sw_id - s/w id .
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_ota_get_current_sw_version( char* addr, uint32_t* pu32_sw_version, uint32_t* pu32_sw_id)
{
   if( gpst_rcu_ota_op && addr && pu32_sw_id && pu32_sw_version)
   {
       return ( gpst_rcu_ota_op->get_sw_version( addr, pu32_sw_version, pu32_sw_id) );
   }
   return ( -1 );
}

/*!
 * \brief  This interface is to get the ota version of the rcu image
 * 
 *
 * \param[in] addr - Remote Device address
 * \param[in] pc_file_name - OTA image name
 * \param[out] pu32_sw_version - s/w version number.
 * \param[out] pu32_sw_id - s/w id .
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_ota_get_image_sw_version( char* addr, char* pc_file_name ,uint32_t* pu32_sw_version, uint32_t* pu32_sw_id)
{
   if( gpst_rcu_ota_op && addr && pc_file_name && pu32_sw_version && pu32_sw_id)
   {
       return ( gpst_rcu_ota_op->get_image_sw_version( addr, pc_file_name, pu32_sw_version, pu32_sw_id) );
   }
   return ( -1 );
}

/*!
 * \brief  This interface is to stop the RCU Upgrade process
 * 
 *
 * \param[in] addr - Remote Device address
 *
 * \param[out] None.
 * \param[out] None .
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_ota_stop( char *addr )
{
   if( gpst_rcu_ota_op && addr )
   {
      return ( gpst_rcu_ota_op->stop( addr ) );
   }
   return ( -1 );
}

/*!
 * \brief  This interface is to unregister RCU with RCU SDK
 *         This interface will release the resources
 *
 * \param[in] addr - Remote Device address
 *
 * \param[out] None.
 * \param[out] None .
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_ota_close_session( char *addr )
{
   if( gpst_rcu_ota_op && addr )
   {
      return ( gpst_rcu_ota_op->close_session( addr ) );
   }
   return ( -1 );
}

/*!
 * \brief  This interface is to get the RCU version in String fromat
 * 
 *
 * \param[in] pc_bt_addr - Remote Device address
 *
 * \param[out] pc_ver_string - RCU Version in string.
 * \param[out] None .
 * \return  0 on sucess.\n -1 on failure.
 */
int32_t xbt_rcu_get_device_swversion(char* pc_bt_addr, char* pc_ver_string)
{
    if(pc_bt_addr
       && pc_ver_string
       && gpst_rcu_ota_op
       && gpst_rcu_ota_op->get_device_sw_version_as_str)
    {
        return gpst_rcu_ota_op->get_device_sw_version_as_str(pc_bt_addr, pc_ver_string);
    }
    return -1;
}


