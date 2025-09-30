/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#include <pthread.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <dbus/dbus.h>

#include "xbt.h"
#include "xbtdebug.h"
#include "xbtstack.h"
#include "xbthandler.h"
#include "xb4dispatcher.h"
#include "xb4manager.h"
#include "xb4adapter.h"
#include "xb4agent.h"
#include "xb4device.h"


/* Defines */
#define XB4_MAX_REMOTE_DEVICES_PER_ADAPTER  (XBT_MAX_PAIRED_DEVICES_PER_ADAPTER * 2)
#define XB4_STACK_IO_CAPABILITY     (XBT_IO_CAPS_DISPLAY_ONLY \
                                    | XBT_IO_CAPS_DISPLAY_YES_NO \
                                    | XBT_IO_CAPS_KEYBOARD_DISPLAY \
                                    | XBT_IO_CAPS_KEYBOARD_ONLY)

/**
 * Master information of Bluetooth stack over Bluez 4.98 and above (XB4)
 */
typedef struct tag_xb4_master
{
    DBusConnection  *conn;          /*< Dbus system bus Connection */
    XB4_ADAPTER     *adapters;      /*< List of bluetooth devices attached in the system. */
    XB4_ADAPTER     *to_be_removed; /*< List of bluetooth devices detacted from the system. */
    uint8_t     num_adapters;       /*< Number of bluetooth devices attached in the system. */

}XB4_MASTER;


/**
 * Bluetooth Adapter Information
 */
typedef struct tag_xb4_adapter_info
{
    XBT_ADAPTER_INFO    *props;                 /*< Bluetooth Adapter Properties */
    uint16_t            num_remote_devices;     /*< Number of remote devices paired with the Bluetooth Adapater  */
    char                **remote_dev_path;         /*< Remote Bluetooth Device obj path */
    uint16_t            num_services;           /*< Number of Services supported by the Bluetooth Adapter */
    XBT_SERVICE_UUID    *services;              /* Service UUIDS */

}XB4_ADAPTER_INFO;

/**
 * Bluetooth Remote Device Information
 */
typedef struct tag_xb4_device_info
{
    XBT_REMOTE_DEVICE_INFO  *props;               /*< Bluetooth remote device Properties */
    uint16_t            num_services;           /*< Number of Services supported by the Bluetooth Adapter */
    XBT_SERVICE_UUID    *services;              /* Service UUIDS */
    char *addr;
}XB4_DEVICE_INFO;


/**
 * XB4 setup
 */
typedef struct tag_xb4_setup
{
    XBT_IO  io_method;          /*< System's IO capability. This is used to decide the pairing method. */
    int dispatcher_priority;    /*< Dbus Message Dispatcher thread's Priority */

}XB4_SETUP;

/* file variables */
static XBT_STACK_STATE  f_xb4_state = XBT_STACK_UNINITIALISED;  /* Bluez stack state */

static XB4_SETUP    f_xb4_setup;    /* application setup */
static XB4_MASTER  f_xb4_master;    /* master record of bluez stack */

static pthread_mutex_t f_adapter_list_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Bluez stack related functions */
static int32_t  xb4m_start_adapter(XBT_ADAPTER_IFACE iface);
static int32_t  xb4m_get_adapter_properties(XBT_ADAPTER_IFACE iface, XBT_ADAPTER_INFO * properties);
static int32_t  xb4m_get_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t   *num_remote_devices);
static int32_t  xb4m_get_adapter_services(XBT_ADAPTER_IFACE iface, XBT_SERVICE_UUID *services, uint16_t *num_services);
static int32_t  xb4m_set_adapter_property(XBT_ADAPTER_IFACE iface, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val);
static int32_t  xb4m_start_device_discovery(XBT_ADAPTER_IFACE iface);
static int32_t  xb4m_stop_device_discovery(XBT_ADAPTER_IFACE iface);
static int32_t  xb4m_set_pin(XBT_ADAPTER_IFACE iface, char *remote_device, char *pin_code);
static int32_t  xb4m_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device,uint32_t *req_id);
static int32_t  xb4m_remove_device(XBT_ADAPTER_IFACE iface, char *remote_device);
static int32_t  xb4m_stop_adapter(XBT_ADAPTER_IFACE iface);
static int32_t  xb4m_get_remote_device_addr(XBT_ADAPTER_IFACE iface, uint32_t request_id, char *device_addr);
static int32_t  xb4m_start(XBT_SETUP *setup);
static int32_t  xb4m_stop(void);
static int32_t  xb4m_get_device_properties(XBT_ADAPTER_IFACE iface, char *remote, XBT_REMOTE_DEVICE_INFO *device_info);

/* dbus signal handlers */
static DBusHandlerResult _xb4_manager_signal_handler(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_service_signal_handler(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_mh_property_changed(DBusConnection *conn,
                        DBusMessage *msg,void *data);

static DBusHandlerResult _xb4_mh_adapter_added(DBusConnection *conn,
                        DBusMessage *msg,void *data);

static DBusHandlerResult _xb4_mh_adapter_removed(DBusConnection *conn,
                        DBusMessage *msg,void *data);

static DBusHandlerResult _xb4_mh_default_adapter_changed(DBusConnection *conn,
                        DBusMessage *msg,void *data);

static DBusHandlerResult _xb4_sh_name_changed(DBusConnection *conn,
                        DBusMessage *msg,void *data);


/* Manager Internal funtions */
static void _xb4_get_adapter_list(void);
static int32_t _xb4_add_adapter(char *obj_path);
static void _xb4_move_adapter_for_safe_removal(char *obj_path);
static XB4_ADAPTER *_xb4_find_adapter_by_obj(char *obj_path);
static void _xb4_get_iface_name(char *obj_path, char *iface_name);
static int32_t _xb4_parse_adapter_properties(DBusMessage *properties, XB4_ADAPTER_INFO *adapter_info);
static void _xb4_free_adapter(XB4_ADAPTER *adapter);
static int32_t _xb4_init_connection(void);
static int32_t _xb4_manager_set_signal_filter(void);
static int32_t _xb4_start_manager(void);
static int32_t _xb4_start_adapters(void);
static XBT_IO _xb4_convert_to_xbt_io(XBT_IO_CAPS io_method);
static void _xb4_load_devices(void);
static int32_t _xb4_parse_device_properties(DBusMessage *properties, XB4_DEVICE_INFO *device_info);
static int32_t _xb4_remove_remote_device(XB4_ADAPTER *adapter, char *obj_path);
static XB4_DEVICE* _xb4_find_remote_device(XB4_ADAPTER *adapter, char *obj_path);
static void _xb4_free_device(XB4_DEVICE *remote_device);
static int32_t _xb4_add_remote_device(XB4_ADAPTER *adapter, char *obj_path);
static XB4_DEVICE* _xb4_find_remote_device_by_addr(XB4_ADAPTER *adapter, char *remote_addr);
static void _xb4_get_remote_device_list(XB4_ADAPTER *adapter);

#ifdef XBT_ENABLE_SPP
static int32_t xb4m_serial_start(XBT_ADAPTER_IFACE *iface);
static int32_t xb4m_serial_get_server_list(XBT_ADAPTER_IFACE iface, XBT_SERIAL_HANDLE *hSerial, uint32_t *num_servers);
static int32_t xb4m_serial_create_server(XBT_ADAPTER_IFACE iface, char *addr, XBT_SERIAL_HANDLE *hSerial);
static int32_t xb4m_serial_remove_server(XBT_SERIAL_HANDLE *hSerial);
static int32_t xb4m_serial_get_server_info(XBT_SERIAL_HANDLE *hSerial, XBT_SERIAL_PROXY_SERVER_INFO *info);
static int32_t xb4m_serial_stop(XBT_ADAPTER_IFACE iface);
#endif /*XBT_ENABLE_SPP*/

static XBT_BTSTACK_OP f_xb4_stack =
{
    .start = xb4m_start,
    .stop = xb4m_stop
};

static XBT_ADAPTER_OP f_xb4_adapter =
{
    .start_adapter = xb4m_start_adapter,
    .get_adapter_properties = xb4m_get_adapter_properties,
    .get_remote_devices = xb4m_get_remote_devices,
    .get_adapter_services = xb4m_get_adapter_services,
    .set_adapter_property = xb4m_set_adapter_property,
    .start_discovery = xb4m_start_device_discovery,
    .stop_discovery = xb4m_stop_device_discovery,
    .set_pin = xb4m_set_pin,
    .pair_device = xb4m_pair_device,
    .remove_device = xb4m_remove_device,
    .stop_adapter = xb4m_stop_adapter,
    .send_response = xb4_agent_send_repsonse,
    .send_pincode = xb4_agent_send_pincode,
    .send_passkey = xb4_agent_send_passkey,
    .get_remote_device_addr = xb4m_get_remote_device_addr
};

static XBT_REMOTE_DEVICE_OP f_xb4_remote_device =
{
    .get_properties = xb4m_get_device_properties
};


#ifdef XBT_ENABLE_SPP
static XBT_SPP_OP f_xb4_spp =
{
    .start = xb4m_serial_start,
    .get_server_list = xb4m_serial_get_server_list,
    .create_server = xb4m_serial_create_server,
    .remove_server = xb4m_serial_remove_server,
    .get_server_info = xb4m_serial_get_server_info,
    .stop = xb4m_serial_stop
};
#endif /*XBT_ENABLE_SPP*/

static XBT_OP f_xb4_ops =
{
    .stack = &f_xb4_stack,
    .adapter = &f_xb4_adapter,
    .remote_device = &f_xb4_remote_device,
#ifdef XBT_ENABLE_SPP
    .spp = &f_xb4_spp
#endif /*XBT_ENABLE_SPP*/
};

/* Signals from DBUS to be handled */
static XB4_SIGNAL_INFO  f_xb4_service_signal[XB4_NUM_OF_SERVICE_SIGNAL] =
{
    {
        .sender = DBUS_SERVICE_DBUS,
        .obj_path = DBUS_PATH_DBUS,
        .iface = DBUS_INTERFACE_DBUS,
        .member = XB4_SERVICE_SIGNAL_NAME_CHANGED,
        .arg0 = XB4_SERVICE_NAME,
        .signal_handler = _xb4_sh_name_changed
    }
};

/* Signals from Bluez Manager APIs  */
static XB4_SIGNAL_INFO  f_xb4_manager_signal[XB4_NUM_OF_MANAGER_SIGNAL] =
{
    /* PropertyChanged(string name, variant value) */
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = XB4_MANAGER_OBJECT_PATH,
        .iface = XB4_MANAGER_INTEFACE,
        .member = XB4_MANAGER_SIGNAL_PROPERTY_CHANGED,
        .arg0 = NULL,
        .signal_handler = _xb4_mh_property_changed
    },
    /*AdapterAdded(object adapter)*/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = XB4_MANAGER_OBJECT_PATH,
        .iface = XB4_MANAGER_INTEFACE,
        .member = XB4_MANAGER_SIGNAL_ADAPTER_ADDED,
        .arg0 = NULL,
        .signal_handler = _xb4_mh_adapter_added
    },
    /*AdapterRemoved(object adapter)*/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = XB4_MANAGER_OBJECT_PATH,
        .iface = XB4_MANAGER_INTEFACE,
        .member = XB4_MANAGER_SIGNAL_ADAPTER_REMOVED,
        .arg0 = NULL,
        .signal_handler = _xb4_mh_adapter_removed
    },
    /*DefaultAdapterChanged(object adapter)*/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = XB4_MANAGER_OBJECT_PATH,
        .iface = XB4_MANAGER_INTEFACE,
        .member = XB4_MANAGER_SIGNAL_DEFAULT_ADAPTER_CHANGED,
        .arg0 = NULL,
        .signal_handler = _xb4_mh_default_adapter_changed
    }
};



/**
 * handles the signal BlueZ Manager Property Changed
 *
 * PropertyChanged(string name, variant value)
 *
 * See the manager-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_mh_property_changed(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;
    /* Do Nothing */
    return result;
}

/**
 * handles the signal BlueZ Manager Adapter Added
 *
 * AdapterAdded(object adapter)
 *
 * See the manager-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_mh_adapter_added(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;
    char *object_path;

    /* Get the Adapter Object */
    if (dbus_message_get_args(msg, NULL,
                    DBUS_TYPE_OBJECT_PATH, &object_path,
                    DBUS_TYPE_INVALID) == TRUE)
    {
        XBT_D_INFO(("Processing Adapter Added signal (Adapter %s)", object_path));

        /* Try to add the adapter in the active list. */
        if (_xb4_add_adapter(object_path) != 0)
        {
            /* Failed to add the adapter. Check the reason for the failure. */
            XBT_D_INFO(("Failed to add (Adapter %s)", object_path));
        }
    }
    else
    {
        /* Unexpected Signal Payload. Could be bug in the system. */
        XBT_D_FATAL(("Reading adapter path failed"));
    }

    return result;
}

/**
 * handles the signal BlueZ Manager Adapter Removed
 *
 * AdapterRemoved(object adapter)
 *
 * See the manager-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_mh_adapter_removed(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
    char *object_path;

    /* Get the Adapter Object */
    if (dbus_message_get_args(msg, NULL,
                    DBUS_TYPE_OBJECT_PATH, &object_path,
                    DBUS_TYPE_INVALID) == TRUE)
    {
        XBT_D_INFO(("Processing Adapter removed signal %s", object_path));
        /* Try Reading */
        _xb4_move_adapter_for_safe_removal(object_path);
    }
    else
    {
        /* Unexpected Signal Payload. Could be bug in the system. */
        XBT_D_FATAL(("Reading adapter path failed"));
    }

    return result;
}

/**
 * handles the signal BlueZ Manager Default Adapter Changed
 *
 * DefaultAdapterChanged(object adapter)
 *
 * See the manager-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_mh_default_adapter_changed(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;
    /* Do Nothing */
    return result;
}

/**
 * handles the signal BlueZ Manager Default Adapter Changed
 *
 * DefaultAdapterChanged(object adapter)
 *
 * See the manager-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_sh_name_changed(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;
    const char *name, *old, *new;

    if (dbus_message_get_args(msg, NULL,
                    DBUS_TYPE_STRING, &name,
                    DBUS_TYPE_STRING, &old,
                    DBUS_TYPE_STRING, &new,
                    DBUS_TYPE_INVALID))
    {
        if ((strcmp(name, XB4_SERVICE_NAME)==0) && *new == '\0')
        {
            /* Bluetooth Daemon went down. */
            XBT_D_FATAL(("bluetoothd terminated!"));
            /* TO DO. Request the application to terminate the Bluetooth stack */
        }
    }

    return result;
}

/**
 * invokes the appropriate signal handler based on the signal received.
 *
 * Checks the signal with the list of Manager API signals.
 * If a matching signal found, invokes the signal handler.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NOT_YET_HANDLED when signal not handled, #DBUS_HANDLER_RESULT_NEED_MEMORY on mem failure.
 */
static DBusHandlerResult _xb4_manager_signal_handler(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

    int i;
    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);

    XBT_D_INFO(("Processing signal %s:%s()",
            (iface)?iface:"null",
            (method)?method:"null"));

    if ((iface != NULL) && (method != NULL))
    {
        for (i=0;i<XB4_NUM_OF_MANAGER_SIGNAL;i++)
        {
            if ((strcmp(f_xb4_manager_signal[i].member, method) == 0) &&
                (strcmp(f_xb4_manager_signal[i].iface, iface) == 0))
            {
                result = f_xb4_manager_signal[i].signal_handler(conn, msg,data);
                break;
            }
        }
    }
    else
    {
        result = DBUS_HANDLER_RESULT_HANDLED;
    }

    return result;
}

/**
 * invokes the appropriate signal handler based on the DBUS service
 * signal received.
 *
 * Checks the signal with the list of DBUS Service signals.
 * If a matching signal found, invokes the signal handler.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NOT_YET_HANDLED when signal not handled, #DBUS_HANDLER_RESULT_NEED_MEMORY on mem failure.
 */
static DBusHandlerResult _xb4_service_signal_handler(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

    int i;
    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);

    XBT_D_INFO(("Processing signal %s:%s()",
            (iface)?iface:"null",
            (method)?method:"null"));

    if ((iface != NULL) && (method != NULL))
    {
        for (i=0;i<XB4_NUM_OF_SERVICE_SIGNAL;i++)
        {
            if ((strcmp(f_xb4_service_signal[i].member, method) == 0) &&
                (strcmp(f_xb4_service_signal[i].iface, iface) == 0))
            {
                result = f_xb4_service_signal[i].signal_handler(conn, msg,data);
                break;
            }

        }
    }

    return result;
}

/**
 * returns the Adapter instance which matches the given object path.
 *
 * \attention acquire f_adapter_list_mutex before calling this.
 * @param obj_path object path.
 * @returns #XB4_ADAPTER * on success, #NULL on failure.
 */
static XB4_ADAPTER *_xb4_find_adapter_by_obj(char *obj_path)
{
    XB4_ADAPTER *adpater = NULL;

    adpater = f_xb4_master.adapters;

    while (adpater != NULL)
    {
        if (strcmp(adpater->obj_path, obj_path) ==0)
        {
            break;
        }

        adpater = adpater->next;
    }

    return adpater;
}

/**
 * returns the Adapter instance which matches the given interface name.
 *
 * \attention This increase the adapter reference count.
 * \sa xb4_adapter_unref
 *
 * @param iface Bluetooth adapter interface name.
 * @returns #XB4_ADAPTER * on success, #NULL on failure.
 */
XB4_ADAPTER *xb4_get_adapter(XBT_ADAPTER_IFACE iface)
{
    XB4_ADAPTER *adapter = NULL;

    /* Try to Get the Global Lock. */
    pthread_mutex_lock(&f_adapter_list_mutex);

    adapter = f_xb4_master.adapters;

    while (adapter != NULL)
    {
        if (strcmp(adapter->iface_name, iface) ==0)
        {
            /* Increment the reference count. */
            adapter->ref_count++;
            break;
        }

        adapter = adapter->next;
    }

    pthread_mutex_unlock(&f_adapter_list_mutex);
    return adapter;
}

/**
 * Increases the Adapter Reference count.
 * As long as the adapter reference count is non zero, the adapter instance will not be destroyed.
 *
 * \sa xb4_adapter_unref
 *
 * @param adapter adapter instance.
 */
void xb4_adapter_ref(XB4_ADAPTER *adapter)
{
    pthread_mutex_lock(&f_adapter_list_mutex);
    if (adapter->ref_count == 0)
    {
        XBT_D_FATAL(("Invalid Ref count!!!."));
    }
    adapter->ref_count++;
    pthread_mutex_unlock(&f_adapter_list_mutex);
}

/**
 * decrements the Adapter Reference count.
 *
 * \attention when the reference count become zero. the adapter instance will be destroyed.\n After that adapter instance should not be refered.
 *
 * \sa xb4_adapter_ref
 *
 * @param adapter adapter instance.
 */
void xb4_adapter_unref(XB4_ADAPTER *adapter)
{
    pthread_mutex_lock(&f_adapter_list_mutex);

    if (adapter->ref_count == 0)
    {
        XBT_D_FATAL(("Invalid Ref count!!!."));
    }
    else
    {
        --adapter->ref_count;

        if (adapter->ref_count == 0)
        {
            _xb4_free_adapter(adapter);
        }
    }

    pthread_mutex_unlock(&f_adapter_list_mutex);
}

/**
 * Finds the interface name from the object path.
 *
 * @param obj_path Adapter object path.
 * @param[out] iface_name Adapter interface name.
 */
static void _xb4_get_iface_name(char *obj_path, char *iface_name)
{
    char *needle;
    char *haystack;

    haystack = obj_path;
    needle = NULL;

    /* Try to locate the interface name in the object path. */
    while (haystack != NULL)
    {
        haystack = strstr(haystack, "/hci");

        if (haystack != NULL)
        {
            needle = haystack;
            ++haystack;
        }
    }

    if (needle != NULL)
    {
        /* Interface name found */
        strncpy(iface_name, needle+1, XBT_DEVICE_INTERFACE_NAME_LENGTH);
        iface_name[XBT_DEVICE_INTERFACE_NAME_LENGTH-1] = 0;
    }
    else
    {
        /**
         * Interface name not found in the object path.
         * Currently not handled. Need to check this.
         */
        strncpy(iface_name, "hci0", XBT_DEVICE_INTERFACE_NAME_LENGTH);
        iface_name[XBT_DEVICE_INTERFACE_NAME_LENGTH-1] = 0;
    }
}

/**
 * Finds the interface name from the object path.
 *
 * @param obj_path Adapter object path.
 * @param[out] iface_name Adapter interface name.
 */
static void _xb4_free_adapter(XB4_ADAPTER *adapter)
{
    XB4_DEVICE  *device;
    XB4_DEVICE  *temp;

    XBT_D_USER(("Destroying Adapter(%s)", adapter->iface_name));

    /* Destroy all the remote device information */
    device = adapter->rd_list;

    while (device)
    {
        if (device->ref_count != 0 )
        {
            XBT_D_FATAL(("Adapter is destroyed while remote device is still accessed"));
        }

        temp = device;
        device = temp->next;
        /* Free the device */
        _xb4_free_device(temp);
    }

    /* Free the object path */
    if (adapter->obj_path != NULL)
    {
        xbth_free(adapter->obj_path);
        adapter->obj_path = NULL;
    }
    else
    {
        XBT_D_FATAL(("Adapter without Obj Path !!!"));
    }

    if (adapter->user_data != NULL)
    {
        XBT_D_FATAL(("Adapter User Data is still active. Possible Memory Leak!!!"));
    }

    xbth_free(adapter);
}

/**
 * Moves a adapter from active list to safe removal list.
 * sends the removal event to application.
 * @param obj_path Dbus system bus connection.
 */
static void _xb4_move_adapter_for_safe_removal(char *obj_path)
{
    XB4_ADAPTER *adapter = NULL;
    XB4_ADAPTER *prev = NULL;
    XBT_EV_ADAPTER_STATUS_PAYLOAD   ev_adapter_pl;
    XBT_EVENT   event;

    pthread_mutex_lock(&f_adapter_list_mutex);

    prev = NULL;

    adapter = f_xb4_master.adapters;

    /* try Locate the active adapter */
    while (adapter != NULL)
    {
        if (strcmp(adapter->obj_path, obj_path) ==0)
        {
            break;
        }

        prev    = adapter;
        adapter = adapter->next;
    }

    if (adapter != NULL)
    {
        /**
         * Matching Adapter found
         * Remove it from the active list
         */

        if (adapter == f_xb4_master.adapters)
        {
            f_xb4_master.adapters = f_xb4_master.adapters->next;
        }
        else
        {
            prev->next = adapter->next;
        }

        XBT_D_USER(("Adapter %s removed\n", adapter->iface_name));

        --f_xb4_master.num_adapters;

        /* Send XBT_ADAPTER_DISAPPEARED event */
        strcpy (ev_adapter_pl.if_name, adapter->iface_name);

        ev_adapter_pl.status = XBT_ADAPTER_DISAPPEARED;
        event.event_id  = XBT_EVENT_ADAPTER_CONNECTION_STATUS;
        event.payload   =  &ev_adapter_pl;
        event.payload_len = sizeof (XBT_EV_ADAPTER_STATUS_PAYLOAD);

        if (xbth_send_event(&event) != 0)
        {
            /* Sending message failed */
            XBT_D_FATAL(("Sending Event Adapter Connection status Failed"));
        }

        /* Reduce the ref count and check application is using it. */
        --adapter->ref_count;
        if (adapter->ref_count == 0)
        {
            /* No one is referring the adapter. Destroy the adapter */
            xbth_free (adapter);
            adapter = NULL;
        }
        else
        {
            /* Add the adapter to safe removal list. */
            adapter->next = f_xb4_master.to_be_removed;
            f_xb4_master.to_be_removed = adapter;
        }
    }

    pthread_mutex_unlock(&f_adapter_list_mutex);
}

/**
 * Adds a adapter to active list.
 * sends the added event to application.
 * @param obj_path Adapter object path.
 * @returns 0 on sucesss <0 otherwise
 */
static int32_t _xb4_add_adapter(char *obj_path)
{
    uint16_t    len;
    XB4_ADAPTER *new_adapter;
    XB4_ADAPTER *old_adapter;
    int32_t ret_val = XB4_ERR_ALREADY_EXIST;
    XBT_EV_ADAPTER_STATUS_PAYLOAD   ev_adapter_pl;
    XBT_EVENT   event;

    /* Check the new adapter can be added */
    if (f_xb4_master.num_adapters < XBT_MAX_ADAPTERS_SUPPORTED)
    {
        pthread_mutex_lock(&f_adapter_list_mutex);

        /* Check whether the adapter is already added. */
        old_adapter = _xb4_find_adapter_by_obj(obj_path);

        pthread_mutex_unlock(&f_adapter_list_mutex);

        if (old_adapter == NULL)
        {
            len = strlen(obj_path);

            if (len != 0)
            {
                /* Allocate Adapter object. */
                new_adapter = (XB4_ADAPTER *) xbth_malloc(sizeof(XB4_ADAPTER));

                if (new_adapter!=NULL)
                {
                    new_adapter->obj_path = (char *)xbth_malloc(len+1);

                    if (new_adapter->obj_path != NULL)
                    {
                        strncpy(new_adapter->obj_path, obj_path, len);

                        new_adapter->obj_path[len] = 0;
                        /* Fill the adapter information. */
                        new_adapter->io_caps    = f_xb4_setup.io_method;
                        new_adapter->agent_id   = XB4_INVALID_AGENT_ID;
                        new_adapter->ref_count  = 1;
                        new_adapter->rd_list    = NULL;
                        new_adapter->num_remote_devices = 0;

                        pthread_mutex_lock(&f_adapter_list_mutex);

                        new_adapter->next = f_xb4_master.adapters;
                        f_xb4_master.adapters = new_adapter;
                        f_xb4_master.num_adapters++;
                        _xb4_get_iface_name(new_adapter->obj_path, new_adapter->iface_name);

                        pthread_mutex_unlock(&f_adapter_list_mutex);

                        XBT_D_USER(("Adapter %s found\n", new_adapter->iface_name));

                        /* Send Adapter connected notification to application */
                        strcpy (ev_adapter_pl.if_name, new_adapter->iface_name);

                        ev_adapter_pl.status = XBT_ADAPTER_CONNECTED;
                        event.event_id  = XBT_EVENT_ADAPTER_CONNECTION_STATUS;
                        event.payload   =  &ev_adapter_pl;
                        event.payload_len = sizeof (XBT_EV_ADAPTER_STATUS_PAYLOAD);

                        if (xbth_send_event(&event) != 0)
                        {
                            /* Sending message failed */
                            XBT_D_FATAL(("Sending Event Adapter Connection status Failed"));
                        }

                        ret_val = 0;
                    }
                    else
                    {
                        XBT_D_FATAL(("Malloc(%u) failed", len));
                        xbth_free(new_adapter);
                        ret_val = XB4_ERR_NO_MEM;
                    }
                }
                else
                {
                    XBT_D_FATAL(("Malloc(%u) failed", sizeof(XB4_ADAPTER)));
                    ret_val = XB4_ERR_NO_MEM;
                }
            }
            else
            {
                XBT_D_WARN(("Unexpected obj path"));
                ret_val = XB4_ERR_ILLEGAL_PARAM;
            }
        }
    }
    else
    {
        /* Not an issue. This is still possible if the same adapter have multiple object paths. */
        XBT_D_WARN(("Max Adapters Reached. Cant Add", obj_path));
        ret_val = XB4_ERR_LIMIT_REACHED;
    }

    return ret_val;
}


/**
 * forms the dbus sigaml match rule.
 *
 * type='signal',sender='sender name',path='obj path',....
 *
 * follows common approach across the sub components.
 *  there is further scope to enhance the rules.
 * if this funtion fails increase the buffer size.
 *
 * @param rule buffer to write the rule.
 * @param len buffer length
 * @param signal_info signal information
 * @returns 0 on success, <0 on failure.
 */
int32_t xb4_manager_format_rule(char *rule, uint16_t len, XB4_SIGNAL_INFO *signal_info)
{
    int bytes_written;
    int remaining_bytes;

    int32_t ret_val = -1;

    remaining_bytes = len;
    bytes_written = 0;

    do
    {
        bytes_written += snprintf(rule+bytes_written, remaining_bytes, "type='signal'");

        remaining_bytes = len - bytes_written;

        if (remaining_bytes <= 0)
        {
            break;
        }

        if (signal_info->sender)
        {
            bytes_written += snprintf(rule+bytes_written, remaining_bytes, ",sender='%s'", signal_info->sender);

            remaining_bytes = len - bytes_written;

            if (remaining_bytes <= 0)
            {
                break;
            }
        }

        if (signal_info->obj_path)
        {
            bytes_written += snprintf(rule+bytes_written, remaining_bytes, ",path='%s'", signal_info->obj_path);

            remaining_bytes = len - bytes_written;

            if (remaining_bytes <= 0)
            {
                break;
            }
        }

        if (signal_info->iface)
        {
            bytes_written += snprintf(rule+bytes_written, remaining_bytes, ",interface='%s'", signal_info->iface);

            remaining_bytes = len - bytes_written;

            if (remaining_bytes <= 0)
            {
                break;
            }
        }

        if (signal_info->member)
        {
            bytes_written += snprintf(rule+bytes_written, remaining_bytes, ",member='%s'", signal_info->member);

            remaining_bytes = len - bytes_written;

            if (remaining_bytes <= 0)
            {
                break;
            }
        }

        if (signal_info->arg0)
        {
            bytes_written += snprintf(rule+bytes_written, remaining_bytes, ",arg0='%s'", signal_info->arg0);

            remaining_bytes = len - bytes_written;

            if (remaining_bytes <= 0)
            {
                break;
            }
        }

        ret_val = 0;
    }while (0);

    return ret_val;
}

/**
 * gets the list of adapters from bluez.
 *
 * @param obj_path Adapter object path.
 * @returns 0 on sucesss <0 otherwise
 */
static void _xb4_get_adapter_list(void)
{
    const char *attr;

    DBusError err;
    DBusMessage *reply;
    DBusMessage *message;
    DBusMessageIter args;
    DBusMessageIter iter_entry;
    DBusMessageIter dict_entry;
    DBusMessageIter iter_dict_val;
    DBusMessageIter arrt_val;

    do
    {
        dbus_error_init(&err);

        /* Get the adapter list */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            XB4_MANAGER_OBJECT_PATH,
                            XB4_MANAGER_INTEFACE,
                            XB4_MANAGER_METHOD_GET_PROPERTIES);
        if (message == NULL)
        {
            XBT_D_WARN(("Forming %s:%s msg failed", XB4_MANAGER_INTEFACE, XB4_MANAGER_METHOD_GET_PROPERTIES));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_MANAGER_INTEFACE, XB4_MANAGER_METHOD_GET_PROPERTIES));

        reply = dbus_connection_send_with_reply_and_block(f_xb4_master.conn,
                                message, XB4_DBUS_DEFAULT_WAIT_TIME, &err);


        if (dbus_error_is_set(&err))
        {
            /* Failed to get the adapter list */
            XBT_D_WARN(("%s:%s() returns %s",XB4_MANAGER_INTEFACE, XB4_MANAGER_METHOD_GET_PROPERTIES, err.message));
        }

        dbus_error_free(&err);

        dbus_message_unref(message);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s() response null", XB4_MANAGER_INTEFACE, XB4_MANAGER_METHOD_GET_PROPERTIES));
            break;
        }

        if (dbus_message_iter_init(reply, &args)==FALSE)
        {
            XBT_D_WARN(("dbus_message_iter_init failed"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&args) != DBUS_TYPE_ARRAY)
        {
            /* Unexpected result */
            XBT_D_WARN(("Array is expected"));
            break;
        }

        dbus_message_iter_recurse(&args, &iter_entry);

        while (dbus_message_iter_get_arg_type(&iter_entry) == DBUS_TYPE_DICT_ENTRY)
        {
            dbus_message_iter_recurse(&iter_entry, &dict_entry);

            if (dbus_message_iter_get_arg_type(&dict_entry) == DBUS_TYPE_STRING)
            {
                dbus_message_iter_get_basic(&dict_entry, &attr);

                if ((attr!=NULL)&&(strcmp(attr, "Adapters") == 0))
                {
                    if (dbus_message_iter_next(&dict_entry) == TRUE)
                    {
                        dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                        if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_ARRAY)
                        {
                            dbus_message_iter_recurse(&iter_dict_val, &arrt_val);
                            while (1)
                            {
                                if (dbus_message_iter_get_arg_type(&arrt_val) == DBUS_TYPE_OBJECT_PATH)
                                {
                                    dbus_message_iter_get_basic(&arrt_val, &attr);
                                    XBT_D_INFO(("Adapter %s",attr));
                                    _xb4_add_adapter(attr);
                                }
                                else
                                {
                                    XBT_D_WARN(("Unexpected result"));
                                    break;
                                }

                                if (dbus_message_iter_next(&arrt_val) == FALSE)
                                {
                                    break;
                                }
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected result"));
                        }
                    }
                    else
                    {
                        XBT_D_WARN(("Incomplete Result"));
                    }
                }
                else
                {
                    XBT_D_WARN(("Unexpected result %s",(attr)?attr:"null"));
                }
            }
            else
            {
                XBT_D_WARN(("Unexpected result"));
            }

            if (dbus_message_iter_next(&iter_entry)== FALSE)
            {
                break;
            }
        }

        dbus_message_unref(reply);
    }while(0);

}

/**
*   Initialises the bluez stack related data structures
*   @param[in] priority - bluetooth helper posix thread priority.
*   @param[out] op - complete interface set of bluez stack.
*   @return 0 on success and -1 on failure.
*/
int32_t xbt_stack_init(const int priority, XBT_OP **op)
{
    *op = &f_xb4_ops;

    if((f_xb4_state < XBT_STACK_RUNNING)||(f_xb4_state == XBT_STACK_TERMINATED))
    {
        f_xb4_state = XBT_STACK_INITIALISED;
        f_xb4_master.conn       = NULL;
        f_xb4_master.adapters   = NULL;
        f_xb4_master.num_adapters = 0;
        f_xb4_setup.dispatcher_priority = priority;
        xbth_init();
    }

    return 0;
}

/**
*   Creates the DBUS connection to communicate with bluetooth daemon
*
*   @param[in] priority - bluetooth helper posix thread priority.
*   @param[out] op - complete interface set of bluez stack.
*   @return 0 on success and -1 on failure.
*/
static int32_t _xb4_init_connection(void)
{
    DBusError err;
    int32_t ret_val = 0;
    dbus_bool_t exist;
    char *signal_rule = NULL;
    int i;

    do
    {
        dbus_error_init(&err);

        /* Create a private dbus */
        f_xb4_master.conn = dbus_bus_get_private(DBUS_BUS_SYSTEM,&err);

        if (dbus_error_is_set(&err))
        {
            /* Failed. */
            XBT_D_FATAL(("dbus_bus_get_private returns %s", err.message));
            ret_val = -1;
        }

        if (f_xb4_master.conn == NULL)
        {
            /*Unable to get a bus */
            XBT_D_FATAL(("unable to get dbus"));
            ret_val = -1;
        }

        dbus_error_free(&err);

        if (ret_val != 0)
        {
            break;
        }

        /* Set DBUS not to exit on disconnect */
        dbus_connection_set_exit_on_disconnect(f_xb4_master.conn, FALSE);

        dbus_error_init(&err);

        /* Check whether Bluetooth Daemon(Bluez) is running. */
        exist = dbus_bus_name_has_owner(
                    f_xb4_master.conn,
                    XB4_SERVICE_NAME,
                    &err);

        if (dbus_error_is_set(&err))
        {
            /* Failure in querying in bluez service */
            XBT_D_FATAL(("Failed to find Bluez daemon %s", err.message));
            ret_val = -1;
        }

        dbus_error_free(&err);

        if (exist == FALSE)
        {
            /* Bluez is not running. bt helper can't run without bluez */
            XBT_D_FATAL(("Bluez daemon Not Found"));
            ret_val = -1;
        }
        else
        {
            /* Bluez Daemon is running */
            XBT_D_INFO(("Bluez daemon found"));
        }

        if (ret_val < 0)
        {
            break;
        }

        /* Add DBUS service related signal Handlers */
        if (dbus_connection_add_filter(
                    xb4_dbus_connection(),
                    _xb4_service_signal_handler,
                    &f_xb4_master,
                    NULL) == FALSE)
        {
            ret_val = -1;
            break;
        }

        signal_rule = (char *)xbth_malloc(XB4_MANAGER_WORKING_BUFFER_SIZE);

        if (signal_rule == NULL)
        {
            XBT_D_FATAL(("Malloc(%u) Failed", XB4_MANAGER_WORKING_BUFFER_SIZE));
            ret_val = -1;
            break;
        }

        /* Add rules with DBUS so that it can send the signals to bt helper */
        for (i=0;i<XB4_NUM_OF_SERVICE_SIGNAL;i++)
        {
            ret_val = xb4_manager_format_rule(
                                signal_rule,
                                XB4_MANAGER_WORKING_BUFFER_SIZE,
                                &f_xb4_service_signal[i]);
            if (ret_val == 0)
            {
                dbus_error_init(&err);

                dbus_bus_add_match(
                        xb4_dbus_connection(),
                        signal_rule,
                        &err);

                if (dbus_error_is_set(&err))
                {
                    XBT_D_FATAL(("dbus_bus_add_match returns %s", err.message));
                    ret_val = -1;
                }

                dbus_error_free(&err);

                if (ret_val < 0)
                {
                    break;
                }

            }
        }

        if (ret_val < 0)
        {
            break;
        }

    }while(0);

    if (signal_rule != NULL)
    {
        xbth_free(signal_rule);
    }

    return ret_val;
}

/**
*   registers Manager-API signal handlers with dbus
*
*   @return 0 on success and -1 on failure.
*/

static int32_t _xb4_manager_set_signal_filter(void)
{
    int32_t ret_val = -1;
    char *signal_rule = NULL;
    DBusError err;
    int i;

    do
    {
        signal_rule = (char *)xbth_malloc(XB4_MANAGER_WORKING_BUFFER_SIZE);

        if (signal_rule == NULL)
        {
            XBT_D_FATAL(("Malloc(%u) Failed", XB4_MANAGER_WORKING_BUFFER_SIZE));
            break;
        }

        /* Add the signal handler */
        if (dbus_connection_add_filter(
                    xb4_dbus_connection(),
                    _xb4_manager_signal_handler,
                    &f_xb4_master,
                    NULL) == FALSE)
        {
            break;
        }

        /* Add the signal rules with dbus */
        for (i=0;i<XB4_NUM_OF_MANAGER_SIGNAL;i++)
        {
            ret_val = xb4_manager_format_rule(
                                signal_rule,
                                XB4_MANAGER_WORKING_BUFFER_SIZE,
                                &f_xb4_manager_signal[i]);
            if (ret_val == 0)
            {
                dbus_error_init(&err);

                dbus_bus_add_match(
                        xb4_dbus_connection(),
                        signal_rule,
                        &err);

                if (dbus_error_is_set(&err))
                {
                    XBT_D_FATAL(("dbus_bus_add_match returns %s", err.message));
                    ret_val = -1;
                }

                dbus_error_free(&err);

                if (ret_val < 0)
                {
                    break;
                }

            }
        }

        if (ret_val < 0)
        {
            break;
        }

    }while (0);

    if (signal_rule != NULL)
    {
        xbth_free (signal_rule);
    }

    return ret_val;
}

/**
*   tries to find the default adapter
*
*   @return 0 on success and -1 on failure.
*/

static int32_t _xb4_start_manager(void)
{
    DBusError err;
    int32_t ret_val = 0;
    DBusMessage *reply;
    DBusMessage *message;

    char *object_path;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            XB4_MANAGER_OBJECT_PATH,
                            XB4_MANAGER_INTEFACE,
                            XB4_MANAGER_METHOD_DEFAULT_ADAPTOR);
        if (message == NULL)
        {
            XBT_D_FATAL(("dbus_message_new_method_call failed"));
            break;
        }

        XBT_D_WARN(("Invoking %s:%s", XB4_MANAGER_INTEFACE, XB4_MANAGER_METHOD_DEFAULT_ADAPTOR));

        reply = dbus_connection_send_with_reply_and_block(f_xb4_master.conn,
                                message, XB4_DBUS_DEFAULT_WAIT_TIME, &err);


        if (dbus_error_is_set(&err))
        {
            /* No adapters found */
            XBT_D_WARN(("%s:%s() returns %s",XB4_MANAGER_INTEFACE, XB4_MANAGER_METHOD_DEFAULT_ADAPTOR, err.message));
        }

        dbus_error_free(&err);

        dbus_message_unref(message);

        if (reply==NULL)
        {
            /* No adapters found */
            XBT_D_WARN(("Default Adapter response is null"));
            break;
        }

        if (dbus_message_get_args(reply, NULL,
                        DBUS_TYPE_OBJECT_PATH, &object_path,
                        DBUS_TYPE_INVALID) == TRUE)
        {
            XBT_D_INFO(("Default Adapter Found obj path %s", object_path));
            _xb4_add_adapter(object_path);
        }
        else
        {
            /* Reading Adapter information failed*/
            XBT_D_FATAL(("Reading Default adapter path reading failed"));
        }

        dbus_message_unref(reply);

    }while(0);


    return ret_val;
}

/**
*   tries to bring up all the adapters
*
*   @return 0 always.
*/
static int32_t _xb4_start_adapters(void)
{
    XB4_ADAPTER *adapter;
    DBusMessage *properties;
    XB4_ADAPTER_INFO    info;
    XBT_ADAPTER_INFO    adapter_info;

    pthread_mutex_lock(&f_adapter_list_mutex);

    adapter = f_xb4_master.adapters;

    while (adapter!= NULL)
    {
        strcpy(adapter->address, XBT_DEVICE_ADDRESS_INVALID);

        properties = xb4_adapter_get_properties(adapter);

        if (properties != NULL)
        {
            info.props = &adapter_info;
            info.remote_dev_path  = NULL;
            info.services = NULL;
            if (_xb4_parse_adapter_properties(properties, &info) == 0)
            {
                memcpy(adapter->address, adapter_info.address, XBT_DEVICE_ADDRESS_LENGTH);
            }
        }

        (void)xb4_start_adapter(adapter);
        adapter = adapter->next;
    }

    pthread_mutex_unlock(&f_adapter_list_mutex);

    return 0;
}

/**
*   Converts Application IO Methods to bt IO methods
*
*   @return XBT_IO.
*/
static XBT_IO _xb4_convert_to_xbt_io(XBT_IO_CAPS io_method)
{
    XBT_IO ret_val;
    switch (io_method)
    {
        case XBT_IO_CAPS_DISPLAY_ONLY:
            ret_val = XBT_IO_DISPLAY_ONLY;
            break;

        case XBT_IO_CAPS_DISPLAY_YES_NO:
            ret_val = XBT_IO_DISPLAY_YES_NO;
            break;

        case XBT_IO_CAPS_NO_INPUT_NO_OUTPUT:
            ret_val = XBT_IO_NO_INPUT_NO_OUTPUT;
            break;

        case XBT_IO_CAPS_KEYBOARD_ONLY:
            ret_val = XBT_IO_KEYBOARD_ONLY;
            break;

        case XBT_IO_CAPS_KEYBOARD_DISPLAY:
            ret_val = XBT_IO_KEYBOARD_DISPLAY;
            break;

        default:
            ret_val = XBT_IO_DEFAULT;
            break;

    }

    return ret_val;
}

/**
*   @brief start the bluetooth stack
*
*   @param setup bt helper runtime configuration
*   @return 0 on success and -1 on failure.
*/
int32_t xb4m_start(XBT_SETUP *setup)
{
    int32_t ret_val = 0;

    do
    {
        /* If Bt helper is running. Do nothing */
        if (f_xb4_state == XBT_STACK_RUNNING)
        {
            XBT_D_INFO(("Bluez4 stack is Already running"));
            break;
        }

        /* If Bt helper is running. Do nothing */
        f_xb4_setup.io_method = _xb4_convert_to_xbt_io(setup->io_method);

        /* Initialise Dbus related */
        ret_val =_xb4_init_connection();

        if (ret_val != 0)
        {
            XBT_D_FATAL(("Init Connection Failed"));
            break;
        }

        /* Create DBUS Message Dispatcher */
        ret_val = xb4_dispatcher_create(f_xb4_master.conn, f_xb4_setup.dispatcher_priority);

        if (ret_val != 0)
        {
            XBT_D_FATAL(("Init Connection Failed"));
            break;
        }

        /* Bthelper stack is runnig */
        f_xb4_state = XBT_STACK_RUNNING;

        /* Set the manager related signal handler */
        ret_val = _xb4_manager_set_signal_filter();

        if (ret_val != 0)
        {
            XBT_D_FATAL(("Setting Signal Filters Failed"));
            break;
        }

        /* Start the manager */
        ret_val = _xb4_start_manager();

        if (ret_val != 0)
        {
            XBT_D_FATAL(("Starting Bluez4 Failed"));
            break;
        }

        /* Start the Agent */
        ret_val = xb4_agent_start();

        if (ret_val != 0)
        {
            XBT_D_FATAL(("Starting Bluez4 Agent Failed"));
            break;
        }

        /* get the list bluetooth adapters */
        _xb4_get_adapter_list();

        /* Bring up all the bluetooth adapters */
        ret_val = _xb4_start_adapters();

        if (ret_val != 0)
        {
            break;
        }
        _xb4_load_devices();

    }while (0);

    if (f_xb4_state == XBT_STACK_RUNNING)
    {
        XBT_D_INFO(("Bluez4 stack is running"));
    }

    if (ret_val !=0)
    {
        /* Failed in starting bthelper. */
        xb4m_stop();
    }

    return ret_val;
}

#if 1
/**
*   @brief parses the adapter information
*
*   @param properties dbug message carring adapter properties
*   @param adapter_info buffer to store adapter information.
*   @return 0 on success and -1 on failure.
*/
static int32_t _xb4_parse_adapter_properties(DBusMessage *properties, XB4_ADAPTER_INFO *adapter_info)
{
    int32_t ret_val = -1;
    DBusMessageIter args;
    DBusMessageIter iter_entry;
    const char *attr;
    DBusMessageIter dict_entry;
    DBusMessageIter iter_dict_val;
    DBusMessageIter arrt_val;
    uint32_t number = 0;
    dbus_bool_t flag = 0;
    int i;

    do
    {
        if (dbus_message_iter_init(properties, &args)==FALSE)
        {
            XBT_D_WARN(("dbus_message_iter_init failed"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&args) != DBUS_TYPE_ARRAY)
        {

            XBT_D_WARN(("DBUS_TYPE_ARRAY expected"));
            break;
        }

        dbus_message_iter_recurse(&args, &iter_entry);

        while (dbus_message_iter_get_arg_type(&iter_entry) == DBUS_TYPE_DICT_ENTRY)
        {
            dbus_message_iter_recurse(&iter_entry, &dict_entry);
            if (dbus_message_iter_get_arg_type(&dict_entry) == DBUS_TYPE_STRING)
            {
                dbus_message_iter_get_basic(&dict_entry, &attr);

                if (attr!=NULL)
                {
                    if (strcmp(attr, "Devices") == 0)
                    {
                        /*Check this*/
                        if (adapter_info->remote_dev_path != NULL)
                        {
                            i=0;
                            if (dbus_message_iter_next(&dict_entry) == TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_ARRAY)
                                {
                                    dbus_message_iter_recurse(&iter_dict_val, &arrt_val);

                                    while (i < adapter_info->num_remote_devices)
                                    {
                                        if (dbus_message_iter_get_arg_type(&arrt_val) == DBUS_TYPE_OBJECT_PATH)
                                        {
                                            dbus_message_iter_get_basic(&arrt_val, &attr);
                                            adapter_info->remote_dev_path[i] = attr;

                                            i++;

                                            XBT_D_INFO(("Remote Device OBJ PATH %s",attr));
                                        }
                                        else
                                        {
                                            XBT_D_WARN(("Unexpected result"));
                                            break;
                                        }

                                        if (dbus_message_iter_next(&arrt_val) == FALSE)
                                        {
                                            break;
                                        }
                                    }
                                }
                                else
                                {
                                    XBT_D_WARN(("Unexpected result"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Incomplete Result"));
                            }

                            adapter_info->num_remote_devices = i;
                        }
                    }
                    else if (strcmp(attr, "UUIDs") == 0)
                    {
                        if (adapter_info->services != NULL)
                        {
                            i=0;
                            if (dbus_message_iter_next(&dict_entry) == TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_ARRAY)
                                {
                                    dbus_message_iter_recurse(&iter_dict_val, &arrt_val);

                                    while (i < adapter_info->num_services)
                                    {
                                        if (dbus_message_iter_get_arg_type(&arrt_val) == DBUS_TYPE_STRING)
                                        {
                                            dbus_message_iter_get_basic(&arrt_val, &attr);
                                            strncpy(adapter_info->services[i],attr, XBT_DEVICE_SERVICE_UUIDS_LENGTH);
                                            adapter_info->services[i][XBT_DEVICE_SERVICE_UUIDS_LENGTH-1] = 0;
                                            i++;
                                            XBT_D_INFO(("Remote Device OBJ PATH %s",attr));
                                        }
                                        else
                                        {
                                            XBT_D_WARN(("Unexpected result"));
                                            break;
                                        }

                                        if (dbus_message_iter_next(&arrt_val) == FALSE)
                                        {
                                            break;
                                        }
                                    }
                                }
                                else
                                {
                                    XBT_D_WARN(("Unexpected result"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Incomplete Result"));
                            }

                            adapter_info->num_services = i;
                        }
                    }
                    else if (adapter_info->props != NULL)
                    {
                        if (strcmp(attr, "Address") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_STRING)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &attr);
                                    strncpy (adapter_info->props->address,attr,XBT_DEVICE_ADDRESS_LENGTH);
                                    adapter_info->props->address[XBT_DEVICE_ADDRESS_LENGTH-1] = 0;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Name") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_STRING)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &attr);
                                    strncpy (adapter_info->props->friendly_name ,attr,XBT_DEVICE_NAME_LENGTH);
                                    adapter_info->props->address[XBT_DEVICE_NAME_LENGTH-1] = 0;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }

                        }
                        else if (strcmp(attr, "Class") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT32)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    adapter_info->props->dev_class = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("DBUS_TYPE_UINT32 Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }

                        }
                        else if (strcmp(attr, "Powered") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    adapter_info->props->powered = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("DBUS_TYPE_BOOLEAN Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }

                        }
                        else if (strcmp(attr, "Discoverable") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    adapter_info->props->discoverable = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("DBUS_TYPE_BOOLEAN Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }

                        }
                        else if (strcmp(attr, "Pairable") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    adapter_info->props->pairable = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("DBUS_TYPE_BOOLEAN Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "DiscoverableTimeout") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT32)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    adapter_info->props->discoverable_timeout = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("DBUS_TYPE_UINT32 Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "PairableTimeout") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT32)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    adapter_info->props->pairable_timeout = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("DBUS_TYPE_UINT32 Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Discovering") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    adapter_info->props->discovering = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("DBUS_TYPE_BOOLEAN Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                    }
                }
            }

            dbus_message_iter_next(&iter_entry);
        }

        ret_val  = 0;

    }while (0);

    return ret_val;
}
#endif

/**
*   @brief gets the adapter information for a given adapter
*
*   @param iface Bluetooth adapter interface name
*   @param adapter_info adapter interface.
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_get_adapter_properties(XBT_ADAPTER_IFACE iface, XBT_ADAPTER_INFO *adapter_info)
{
    XB4_ADAPTER *adapter;
    DBusMessage *properties;
    int32_t ret_val = -1;
    XB4_ADAPTER_INFO    xb4_adapter_info;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        properties = xb4_adapter_get_properties(adapter);

        if (properties!= NULL)
        {
            xb4_adapter_info.props = adapter_info;
            xb4_adapter_info.remote_dev_path = NULL;
            xb4_adapter_info.services = NULL;

            ret_val = _xb4_parse_adapter_properties(properties, &xb4_adapter_info);

            dbus_message_unref(properties);
        }

        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

/**
*   @brief gets the list of remote devices associated with the adapters
*
*   @param iface Bluetooth adapter interface name
*   @param[out] remote remote device list
*   @param[in,out] num_remote_devices number of remote devices
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_get_remote_devices(XBT_ADAPTER_IFACE iface, XBT_REMOTE_DEVICE *remote, uint16_t *num_remote_devices)
{
    XB4_ADAPTER *adapter;
    XB4_ADAPTER_INFO    xb4_adapter_info;
    XB4_DEVICE *remote_device;
    char   *devices[XBT_MAX_PAIRED_DEVICES_PER_ADAPTER];
    int32_t ret_val = -1;
    DBusMessage *properties;
    int i,j;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        properties = xb4_adapter_get_properties(adapter);

        if (properties!= NULL)
        {
            xb4_adapter_info.props = NULL;
            xb4_adapter_info.remote_dev_path = devices;
            xb4_adapter_info.num_remote_devices = XBT_MAX_PAIRED_DEVICES_PER_ADAPTER;
            xb4_adapter_info.services = NULL;

            ret_val = _xb4_parse_adapter_properties(properties, &xb4_adapter_info);

            for (i=0,j=0;(i<xb4_adapter_info.num_remote_devices) &&(j<*num_remote_devices);i++)
            {
                remote_device = _xb4_find_remote_device(adapter, xb4_adapter_info.remote_dev_path[i]);

                if ((remote_device != NULL) && (remote_device->device_addr[0] != 0))
                {
                    strcpy(remote[j].address, remote_device->device_addr);
                    j++;
                }
            }
            dbus_message_unref(properties);
            *num_remote_devices = j;
        }

        xb4_adapter_unref(adapter);

    }
    return ret_val;
}

/**
*   @brief gets the list of adapter services
*
*   @param iface Bluetooth adapter interface name
*   @param[out] services adapter services UUIDs list
*   @param[in,out] num_services number of services
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_get_adapter_services(XBT_ADAPTER_IFACE iface, XBT_SERVICE_UUID *services, uint16_t *num_services)
{
    XB4_ADAPTER *adapter;
    DBusMessage *properties;
    int32_t ret_val = -1;
    XB4_ADAPTER_INFO    xb4_adapter_info;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        properties = xb4_adapter_get_properties(adapter);

        if (properties!= NULL)
        {
            xb4_adapter_info.props = NULL;
            xb4_adapter_info.remote_dev_path = NULL;
            xb4_adapter_info.services = services;
            xb4_adapter_info.num_services = *num_services;

            ret_val = _xb4_parse_adapter_properties(properties, &xb4_adapter_info);

            *num_services = xb4_adapter_info.num_services;
            dbus_message_unref(properties);
        }
        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

/**
*   @brief changes adapater property
*
*   @param iface Bluetooth adapter interface name
*   @param property adapter property
*   @param val adapter property values
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_set_adapter_property(XBT_ADAPTER_IFACE iface, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val)
{
    XB4_ADAPTER *adapter;

    int32_t ret_val = -1;
    XB4_ADAPTER_INFO    xb4_adapter_info;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        ret_val = xb4_adapter_set_property(adapter, property, val);

        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

/**
*   @brief initiates remote device discovery session
*   sends discovery started notification
*   @param iface Bluetooth adapter interface name
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_start_device_discovery(XBT_ADAPTER_IFACE iface)
{
    XB4_ADAPTER *adapter;
    int32_t ret_val = -1;
    XBT_EVENT event;
    XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD  ev_pl;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        /* Start the device discovery */
        ret_val = xb4_adapter_start_discovery(adapter);

        if (ret_val == 0)
        {
            event.event_id = XBT_EVENT_DEVICE_DISCOVERY_STATUS;
            event.payload = &ev_pl;
            event.payload_len = sizeof(XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD);

            strcpy (ev_pl.if_name, adapter->iface_name);
            ev_pl.status = XBT_DEVICE_DISCOVERY_STARTED;
            /* send the event */
            if (xbth_send_event(&event) != 0)
            {
                XBT_D_FATAL(("Sending Event XBT_EVENT_DEVICE_DISCOVERY_STATUS Failed"));
            }
        }

        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

/**
*   @brief stops remote device discovery session
*   sends discovery stop notification
*   @param iface Bluetooth adapter interface name
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_stop_device_discovery(XBT_ADAPTER_IFACE iface)
{
    XB4_ADAPTER *adapter;
    int32_t ret_val = -1;
    XBT_EVENT event;
    XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD  ev_pl;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        /* stop the device discovery */
        ret_val = xb4_adapter_stop_discovery(adapter);

        if (ret_val == 0)
        {
            event.event_id = XBT_EVENT_DEVICE_DISCOVERY_STATUS;
            event.payload = &ev_pl;
            event.payload_len = sizeof(XBT_EV_DEVICE_DISCOVERY_STATUS_PAYLOAD);

            strcpy (ev_pl.if_name, adapter->iface_name);
            ev_pl.status = XBT_DEVICE_DISCOVERY_STOPPED;

            if (xbth_send_event(&event) != 0)
            {
                XBT_D_FATAL(("Sending Event XBT_EVENT_DEVICE_DISCOVERY_STATUS Failed"));
            }
        }

        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

/**
*   @brief initiates remote device pairing
*   @param iface Bluetooth adapter interface name
*   @param remote_device  remote device to pair with
*   @param[out] req_id pairing request if for futher reference
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_pair_device(XBT_ADAPTER_IFACE iface, char *remote_device, uint32_t *req_id)
{
    XB4_ADAPTER *adapter;
    int32_t ret_val = -1;
    XBT_EVENT event;
    XBT_EV_PAIRING_STATUS_PAYLOAD pl;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        ret_val = xb4_adapter_create_pairing_session(adapter, req_id);

        if (ret_val == 0)
        {
            event.event_id = XBT_EVENT_DEVICE_PAIRING_STATUS;
            event.payload = &pl;
            event.payload_len = sizeof(XBT_EV_PAIRING_STATUS_PAYLOAD);

            strcpy(pl.if_name, iface);
            pl.status = XBT_PAIRING_STATUS_INIT;
            pl.request_id = *req_id;
            pl.pairing_req_id = XBT_REQUEST_ID_INVALID;

            if (xbth_send_event(&event) !=0)
            {
                XBT_D_WARN(("Sending Pairing Event failed"));
            }

            ret_val = xb4_adapter_create_device(adapter, remote_device);

            if (ret_val == 0)
            {
                ret_val = xb4_adapter_pair_device(adapter, remote_device, *req_id);
            }

            if (ret_val != 0)
            {
                event.event_id = XBT_EVENT_DEVICE_PAIRING_STATUS;
                event.payload = &pl;
                event.payload_len = sizeof(XBT_EV_PAIRING_STATUS_PAYLOAD);

                strcpy(pl.if_name, iface);
                pl.status = XBT_PAIRING_STATUS_FAILED;
                pl.pairing_req_id = *req_id;

                if (xbth_send_event(&event) !=0)
                {
                    XBT_D_WARN(("Sending Pairing Event failed"));
                }

                xb4_adapter_destroy_pairing_session(*req_id);
            }
        }

        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

static int32_t  xb4m_set_pin(XBT_ADAPTER_IFACE iface, char *remote_device, char *pin_code)
{
    XB4_ADAPTER *adapter;
    int32_t ret_val = -1;
    int fd;
    char path[XB4_MANAGER_MAX_FILE_PATH];
    char *key_info;
    uint32_t key_len;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        key_info = (char *) xbth_malloc(XB4_MANAGER_WORKING_BUFFER_SIZE);

        if (key_info != NULL)
        {
            if (adapter->address[0] != 0)
            {
                snprintf (path, XB4_MANAGER_MAX_FILE_PATH, "%s/%s/pincodes", XB4_MANAGER_STORAGE_PATH, adapter->address);

                XBT_D_INFO(("File> %s", path));

                fd = open(path, O_WRONLY | O_CREAT);

                if (fd>= 0)
                {
                    key_len = snprintf (key_info, XB4_MANAGER_WORKING_BUFFER_SIZE,"%s %s\n", remote_device, pin_code);
                    XBT_D_INFO(("Key Info> %s", key_info));
                    write (fd, key_info, key_len);
                    close (fd);
                    ret_val = 0;
                }
                else
                {
                    XBT_D_FATAL(("Cant open %s", path));
                }
            }
            else
            {
                XBT_D_FATAL(("Adapter Physical Address unknown"));
            }

            xbth_free(key_info);
        }
        else
        {
            XBT_D_FATAL(("Malloc(%u) failed", XB4_MANAGER_WORKING_BUFFER_SIZE));
        }

        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

/**
*   @brief removes already paired remote device
*   @param iface Bluetooth adapter interface name
*   @param remote_device remote device to be removed
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_remove_device(XBT_ADAPTER_IFACE iface, char *remote_dev_addr)
{
    XB4_ADAPTER *adapter;
    XB4_DEVICE *remote_dev;
    int32_t ret_val = -1;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        remote_dev = _xb4_find_remote_device_by_addr(adapter, remote_dev_addr);

        if (remote_dev != NULL)
        {
#if 0
            xb4_adapter_cancel_device_creation(adapter, remote_dev->device_addr);
#endif
            ret_val = xb4_adapter_remove_device(adapter, remote_dev->obj_path);
        }
        else
        {
            XBT_D_WARN(("Remote Device (%s/%s) not found", iface, remote_dev_addr));
        }
        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("No Such Adapter %s", iface));
    }

    return ret_val;
}

static int32_t  xb4m_get_remote_device_addr(XBT_ADAPTER_IFACE iface, uint32_t request_id, char *device_addr)
{
    XB4_ADAPTER *adapter;
    XB4_DEVICE *remote_dev;
    int32_t ret_val = -1;
    XB4_DEVICE *device;
    XB4_DEVICE_INFO device_info;
    DBusMessage *properties;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        if (xb4_agent_get_remote_device(request_id, &device) == 0)
        {
            xb4_device_ref(device);

            properties = xb4_device_get_properties(device->obj_path);

            if (properties != NULL)
            {
                device_info.addr = device_addr;
                device_info.props = NULL;
                device_info.services = NULL;
                ret_val = _xb4_parse_device_properties(properties, &device_info);

                if (ret_val == 0)
                {
                    strcpy (device->device_addr, device_addr);
                }
                dbus_message_unref(properties);
            }
            xb4_device_unref(device);
        }

        xb4_adapter_unref(adapter);
    }

    return ret_val;
}

/**
*   @brief brings up a bluetooth adapter
*   @param iface Bluetooth adapter interface name
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_start_adapter(XBT_ADAPTER_IFACE iface)
{
    int32_t ret_val = -1;
    XB4_ADAPTER *adapter;
    DBusMessage *properties;
    XB4_ADAPTER_INFO    info;
    XBT_ADAPTER_INFO    adapter_info;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        pthread_mutex_lock(&f_adapter_list_mutex);

        strcpy(adapter->address, XBT_DEVICE_ADDRESS_INVALID);

        properties = xb4_adapter_get_properties(adapter);

        if (properties != NULL)
        {
            info.props = &adapter_info;
            info.remote_dev_path  = NULL;
            info.services = NULL;
            if (_xb4_parse_adapter_properties(properties, &info) == 0)
            {
                memcpy(adapter->address, adapter_info.address, XBT_DEVICE_ADDRESS_LENGTH);
            }
        }

        ret_val = xb4_start_adapter(adapter);
        _xb4_get_remote_device_list(adapter);
        pthread_mutex_unlock(&f_adapter_list_mutex);
    }

    return ret_val;
}

/**
*   @brief brings down a bluetooth adapter
*   @param iface Bluetooth adapter interface name
*   @return 0 on success and -1 on failure.
*/
static int32_t  xb4m_stop_adapter(XBT_ADAPTER_IFACE iface)
{
    int32_t     ret_val = -1;

    XB4_ADAPTER *adapter = NULL;
    XB4_ADAPTER *prev = NULL;

    pthread_mutex_lock(&f_adapter_list_mutex);

    prev = NULL;

    /* Check whether the adapter is physically removed already. */
    adapter = f_xb4_master.to_be_removed;

    while (adapter != NULL)
    {
        if (strcmp(adapter->iface_name, iface) ==0)
        {
            /* Adapter is in the safe removal list. */
            break;
        }

        prev    = adapter;
        adapter = adapter->next;
    }

    if (adapter != NULL)
    {
        /* Reduce the reference count. */
        --adapter->ref_count;

        if (adapter->ref_count == 0)
        {
            /* Stop the adapter */
            xb4_stop_adapter(adapter);

            /* Destroy the adapter */
            if (adapter == f_xb4_master.to_be_removed)
            {
                f_xb4_master.to_be_removed = f_xb4_master.to_be_removed->next;
            }
            else
            {
                prev->next = adapter->next;
            }

            _xb4_free_adapter(adapter);
            adapter = NULL;
        }

        ret_val = 0;
    }
    else
    {
        /* Check whether the adapter is active list. */
        adapter = f_xb4_master.adapters;

        while (adapter != NULL)
        {

            if (strcmp(adapter->iface_name, iface) ==0)
            {
                /* Adapter in active list. */
                break;
            }

            adapter = adapter->next;
        }

        if (adapter != NULL)
        {
            /* stop the adapter and reduce the reference count. */
            xb4_stop_adapter(adapter);
            xb4_adapter_unref(adapter);
            ret_val = 0;
        }
    }

    pthread_mutex_unlock(&f_adapter_list_mutex);

    return ret_val;
}


/**
*   @brief adds a new remote device to the adapter
*   @param iface Bluetooth adapter interface name
*   @param obj_path device object path
*   @return 0 on success and -1 on failure.
*/
int32_t xb4_device_add(char *iface, char *obj_path)
{
    int32_t ret_val = -1;
    XB4_ADAPTER *adapter;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        ret_val = _xb4_add_remote_device(adapter, obj_path);
        xb4_adapter_unref(adapter);
    }

    return ret_val;
}

/**
*   @brief removes the remote device from the adapter
*   @param iface Bluetooth adapter interface name
*   @param obj_path device object path
*   @return 0 on success and -1 on failure.
*/
int32_t xb4_device_remove(char *iface, char *obj_path)
{
    int32_t ret_val = -1;
    XB4_ADAPTER *adapter;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        (void)_xb4_remove_remote_device(adapter, obj_path);
        xb4_adapter_unref(adapter);
    }
    else
    {
        XBT_D_WARN(("Adapter %s Not Found", iface));
    }

    return ret_val;
}

/**
*   @brief get the remote device info from the adapter
*   @param iface Bluetooth adapter interface name
*   @param obj_path device object path
*   @return #XB4_DEVICE on success, #NULL otherwise.
*/
XB4_DEVICE *xb4_device_get(char *iface, char *obj_path)
{
    int32_t ret_val = -1;
    XB4_ADAPTER *adapter;
    XB4_DEVICE *device = NULL;
    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        device = _xb4_find_remote_device(adapter, obj_path);

        if (device != NULL)
        {
            device->ref_count++;
        }
        xb4_adapter_unref(adapter);
    }

    return device;
}

/**
*   @brief increases device reference
*   @param device remote device instance
*/
void xb4_device_ref(XB4_DEVICE *device)
{
    /* Try to Get the Global Lock. */
    pthread_mutex_lock(&f_adapter_list_mutex);

    device->ref_count++;

    pthread_mutex_unlock(&f_adapter_list_mutex);
}

/**
*   @brief decreases device reference
*   @param device remote device instance
*/
void xb4_device_unref(XB4_DEVICE *device)
{
    /* Try to Get the Global Lock. */
    pthread_mutex_lock(&f_adapter_list_mutex);

    if (device->ref_count > 0)
    {
        device->ref_count--;
    }

    pthread_mutex_unlock(&f_adapter_list_mutex);
}

/**
*   @brief removes the remote device from the adapter
*
*   @param adapter adapter instance
*   @param obj_path device object path
*   @return 0 on success and -1 on failure.
*/
static int32_t _xb4_remove_remote_device(XB4_ADAPTER *adapter, char *obj_path)
{
    XB4_DEVICE  *curr;
    XB4_DEVICE  *prev;

    int32_t ret_val = -1;

    prev = NULL;
    curr = adapter->rd_list;

    while (curr != NULL)
    {
        /* locate remote device */
        if (strcmp(obj_path, curr->obj_path)==0)
        {
            ret_val = 0;
            /* Check the reference count. */
            if (curr->ref_count == 0)
            {
                if (curr == adapter->rd_list)
                {
                    adapter->rd_list = adapter->rd_list->next;
                }
                else
                {
                    prev->next = curr->next;
                }
                /* destroy the remote device. */
                adapter->num_remote_devices--;
                _xb4_free_device(curr);
            }
            else
            {
                XBT_D_WARN(("ref count %u for dev %s", curr->ref_count, obj_path));
            }
            break;
        }

        prev = curr;
        curr = curr->next;
    }

    return ret_val;
}

/**
*   @brief locates a remote device in the adapter
*
*   @param adapter adapter instance
*   @param obj_path device object path
*   @return #XB4_DEVICE on success, #NULL otherwise.
*/
static XB4_DEVICE* _xb4_find_remote_device(XB4_ADAPTER *adapter, char *obj_path)
{
    XB4_DEVICE  *device;

    device = adapter->rd_list;

    while (device!= NULL)
    {
        if (strcmp(obj_path, device->obj_path)==0)
        {
            /* Remote device found*/
            break;
        }

        device = device->next;
    }

    return device;
}

/**
*   @brief locates a remote device by addr in the adapter
*
*   @param adapter adapter instance
*   @param obj_path device object path
*   @return #XB4_DEVICE on success, #NULL otherwise.
*/
static XB4_DEVICE* _xb4_find_remote_device_by_addr(XB4_ADAPTER *adapter, char *remote_addr)
{
    XB4_DEVICE  *device;

    device = adapter->rd_list;

    while (device!= NULL)
    {
        if (strcmp(remote_addr, device->device_addr)==0)
        {
            /* Remote device found*/
            break;
        }

        device = device->next;
    }

    return device;
}
/**
*   @brief frees up a remote device memory
*
*   @param remote_device remote device instance
*
*/
static void _xb4_free_device(XB4_DEVICE *remote_device)
{
    if (remote_device->obj_path)
    {
        xbth_free(remote_device->obj_path);
    }

    xbth_free(remote_device);
}

/**
*   @brief add a remote device to the adapter
*
*   @param adapter adapter instance
*   @param obj_path device object path
*   @return 0 on success, <0 otherwise
*/
static int32_t _xb4_add_remote_device(XB4_ADAPTER *adapter, char *obj_path)
{
    int32_t ret_val = 0;
    int len;
    XB4_DEVICE *remote_device = NULL;
    XB4_DEVICE_INFO device_info;
    DBusMessage *properties;

    /* find the remote device */
    remote_device = _xb4_find_remote_device(adapter, obj_path);

    if ((remote_device == NULL) && (adapter->num_remote_devices <= XB4_MAX_REMOTE_DEVICES_PER_ADAPTER))
    {
        /* Device can be added */

        remote_device = (XB4_DEVICE *)xbth_malloc(sizeof (XB4_DEVICE));

        if (remote_device != NULL)
        {
            remote_device->ref_count = 0;
            strcpy(remote_device->device_addr, XBT_DEVICE_ADDRESS_INVALID);
            remote_device->next = adapter->rd_list;
            adapter->rd_list = remote_device;
            adapter->num_remote_devices++;
            len = strlen(obj_path);

            if (len > 0)
            {
                remote_device->obj_path = xbth_malloc(len+1);
                strncpy (remote_device->obj_path, obj_path, len);
                remote_device->obj_path[len] = 0;
                ret_val = 0;

                XBT_D_USER(("Adding Remote Device(%s)", remote_device->device_addr));
            }

        }

        if ((ret_val !=0) && (remote_device != NULL))
        {
            /* Any failure destroy the device */
            _xb4_free_device(remote_device);
        }
    }


    return ret_val;
}

static void _xb4_get_remote_device_list(XB4_ADAPTER *adapter)
{
    XB4_ADAPTER_INFO    xb4_adapter_info;
    XB4_DEVICE * device;
    XB4_DEVICE_INFO device_info;
    char   *devices[XBT_MAX_PAIRED_DEVICES_PER_ADAPTER];
    int32_t ret_val = 0;
    DBusMessage *properties;
    int i;

    properties = xb4_adapter_get_properties(adapter);

    if (properties!= NULL)
    {
        xb4_adapter_info.props = NULL;
        xb4_adapter_info.remote_dev_path = devices;
        xb4_adapter_info.num_remote_devices = XBT_MAX_PAIRED_DEVICES_PER_ADAPTER;
        xb4_adapter_info.services = NULL;

        ret_val = _xb4_parse_adapter_properties(properties, &xb4_adapter_info);

        for (i=0;i<xb4_adapter_info.num_remote_devices;i++)
        {
            _xb4_add_remote_device(adapter, xb4_adapter_info.remote_dev_path[i]);
        }

        dbus_message_unref(properties);

        device = adapter->rd_list;
        device_info.props = NULL;
        device_info.services = NULL;

        while (device != NULL)
        {
            device_info.addr = device->device_addr;

            properties = xb4_device_get_properties(device->obj_path);

            if (properties != NULL)
            {
                _xb4_parse_device_properties(properties, &device_info);
                dbus_message_unref(properties);
            }

            device = device->next;
        }
    }
}

/**
*   @brief gets the remote device list for all the active adapters
*
*/
static void _xb4_load_devices(void)
{
    XB4_ADAPTER *adapter;

    pthread_mutex_lock(&f_adapter_list_mutex);

    adapter = f_xb4_master.adapters;

    while (adapter!= NULL)
    {
        _xb4_get_remote_device_list(adapter);
        adapter = adapter->next;
    }

    pthread_mutex_unlock(&f_adapter_list_mutex);
    xb4_start_devices();
}


/**
*   @brief returns the bthelper capabilites
*
*   @param[out] capabilities bthelper capabilities
*   @return 0 always.
*/
int32_t xbt_stack_get_capabilities(XBT_CAPABILITIES * const capabilities)
{
    int32_t ret_val = 0;

    capabilities->default_io = XBT_IO_CAPS_DISPLAY_YES_NO;
    capabilities->io_caps    = XB4_STACK_IO_CAPABILITY;

    return ret_val;
}

/**
*   @brief stops the bthelper
*
*   @param[out] capabilities bthelper capabilities
*   @return 0 always.
*/
int32_t xb4m_stop(void)
{
    do
    {
        (void) xb4_stop_devices();
    }while (0);

    return 0;
}

/**
*   @brief terminates the bthelper helper
*
*   @return 0 always.
*/
int32_t xbt_stack_term(void)
{
    /* TO DO */
    return 0;
}

/**
*   @brief to get the dbus connection
*
*   @return #DBusConnection.
*/
DBusConnection* xb4_dbus_connection(void)
{
    return f_xb4_master.conn;
}

/**
*   @brief default callback to free the memory
*
*   @param mem memory to free
*/
void xb4_default_mem_free_cb(void *mem)
{
    xbth_free(mem);
}


/**
*   @brief parses the device properties
*   @param properties dbug message carring device properties
*   @param device_info buffer to store device information.
*   @return 0 on success and -1 on failure.
*/
static int32_t _xb4_parse_device_properties(DBusMessage *properties, XB4_DEVICE_INFO *device_info)
{
    int32_t ret_val = -1;
    DBusMessageIter args;
    DBusMessageIter iter_entry;
    const char *attr;
    DBusMessageIter dict_entry;
    DBusMessageIter iter_dict_val;
    DBusMessageIter arrt_val;
    uint32_t number = 0;
    dbus_bool_t flag = 0;
    int i;

    do
    {
        if (dbus_message_iter_init(properties, &args)==FALSE)
        {
            XBT_D_WARN(("dbus_message_iter_init failed"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&args) != DBUS_TYPE_ARRAY)
        {

            XBT_D_WARN(("DBUS_TYPE_ARRAY expected"));
            break;
        }

        dbus_message_iter_recurse(&args, &iter_entry);

        while (dbus_message_iter_get_arg_type(&iter_entry) == DBUS_TYPE_DICT_ENTRY)
        {
            dbus_message_iter_recurse(&iter_entry, &dict_entry);
            if (dbus_message_iter_get_arg_type(&dict_entry) == DBUS_TYPE_STRING)
            {
                dbus_message_iter_get_basic(&dict_entry, &attr);

                if (attr!=NULL)
                {
                    if (strcmp(attr, "Address") == 0)
                    {
                        if (dbus_message_iter_next(&dict_entry)==TRUE)
                        {
                            dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                            if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_STRING)
                            {
                                dbus_message_iter_get_basic(&iter_dict_val, &attr);

                                if (device_info->addr != NULL)
                                {
                                    strncpy (device_info->addr,attr,XBT_DEVICE_ADDRESS_LENGTH);
                                    device_info->addr[XBT_DEVICE_ADDRESS_LENGTH-1] = 0;
                                }

                                if (device_info->props != NULL)
                                {
                                    strncpy (device_info->props->address,attr,XBT_DEVICE_ADDRESS_LENGTH);
                                    device_info->props->address[XBT_DEVICE_ADDRESS_LENGTH-1] = 0;
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("String Expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Empty Dict"));
                        }
                    }
                    else if (device_info->props != NULL)
                    {
                        if (strcmp(attr, "Name") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_STRING)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &attr);
                                    strncpy (device_info->props->name, attr, XBT_DEVICE_NAME_LENGTH);
                                    device_info->props->name[XBT_DEVICE_NAME_LENGTH-1] = 0;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
#if 0
                        else if (strcmp(attr, "Vendor") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT16)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    device_info->props->vendor = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "VendorSource") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT16)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    device_info->props->vendor_source = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Product") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT16)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    device_info->props->product = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Version") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT16)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    device_info->props->version = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Icon") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_STRING)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &attr);
                                    strncpy(device_info->props->icon, attr, XBT_DEVICE_ICON_NAME_LENGTH);
                                    device_info->props->icon[XBT_DEVICE_ICON_NAME_LENGTH-1] = 0;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Class") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT32)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &number);
                                    device_info->props->dev_class = number;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Paired") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    device_info->props->paired = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("Bool Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Connected") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    device_info->props->connected = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Trusted") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    device_info->props->trusted = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Blocked") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    device_info->props->blocked = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "Alias") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_STRING)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &attr);
                                    strncpy(device_info->props->friendly_name, attr, XBT_DEVICE_NAME_LENGTH);
                                    device_info->props->friendly_name[XBT_DEVICE_NAME_LENGTH-1] = 0;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
                        else if (strcmp(attr, "LegacyPairing") == 0)
                        {
                            if (dbus_message_iter_next(&dict_entry)==TRUE)
                            {
                                dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                                {
                                    dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                    device_info->props->legacy_pairing = flag;
                                }
                                else
                                {
                                    XBT_D_WARN(("String Expected"));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Empty Dict"));
                            }
                        }
#endif
                    }
                    else if (device_info->services != NULL)
                    {
                        if (strcmp(attr, "UUIDs") == 0)
                        {
                            if (device_info->services != NULL)
                            {
                                i=0;
                                if (dbus_message_iter_next(&dict_entry) == TRUE)
                                {
                                    dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                                    if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_ARRAY)
                                    {
                                        dbus_message_iter_recurse(&iter_dict_val, &arrt_val);

                                        while (i < device_info->num_services)
                                        {
                                            if (dbus_message_iter_get_arg_type(&arrt_val) == DBUS_TYPE_STRING)
                                            {
                                                dbus_message_iter_get_basic(&arrt_val, &attr);
                                                strncpy(device_info->services[i],attr, XBT_DEVICE_SERVICE_UUIDS_LENGTH);
                                                device_info->services[i][XBT_DEVICE_SERVICE_UUIDS_LENGTH-1] = 0;
                                                i++;
                                                XBT_D_INFO(("Remote Device Service UUID %s",attr));
                                            }
                                            else
                                            {
                                                XBT_D_WARN(("Unexpected result"));
                                                break;
                                            }

                                            if (dbus_message_iter_next(&arrt_val) == FALSE)
                                            {
                                                break;
                                            }
                                        }
                                    }
                                    else
                                    {
                                        XBT_D_WARN(("Unexpected result"));
                                    }
                                }
                                else
                                {
                                    XBT_D_WARN(("Incomplete Result"));
                                }

                                device_info->num_services = i;
                            }
                        }
                    }
                }
            }

            dbus_message_iter_next(&iter_entry);
        }

        ret_val  = 0;

    }while (0);

    return ret_val;
}

static int32_t  xb4m_get_device_properties(XBT_ADAPTER_IFACE iface, char *remote, XBT_REMOTE_DEVICE_INFO *device_info)
{
    XB4_ADAPTER *adapter;
    DBusMessage *properties;
    XB4_DEVICE_INFO dev_info;
    XB4_DEVICE *device;
    int32_t ret_val = -1;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        device = _xb4_find_remote_device_by_addr(adapter, remote);

        if (device!= NULL)
        {
            properties = xb4_device_get_properties(device->obj_path);

            if (properties != NULL)
            {
                dev_info.addr = NULL;
                dev_info.props = device_info;
                dev_info.services = NULL;
                ret_val = _xb4_parse_device_properties(properties, &dev_info);
                dbus_message_unref(properties);
            }
        }

        xb4_adapter_unref(adapter);
    }

    return ret_val;
}

#ifdef XBT_ENABLE_SPP

static XBT_SERIAL_HANDLE _xb4_new_proxy_handle(void)
{
    static int handle = 1000;
    XBT_SERIAL_HANDLE ret_val;

    ret_val = (XBT_SERIAL_HANDLE) handle;

    handle<<=2;

    if (handle > 2048)
    {
        handle = 1000;
    }

    return ret_val;
}

static int32_t xb4m_serial_start(XBT_ADAPTER_IFACE *iface)
{
    XB4_ADAPTER *adapter;
    DBusMessage*list;

    DBusMessageIter args;
    DBusMessageIter iter_entry;
    const char *attr;
    DBusMessageIter dict_entry;
    DBusMessageIter iter_dict_val;
    DBusMessageIter arrt_val;

    XB4_SERIAL_PROXY    *new_proxy;
    XBT_SERIAL_PROXY_SERVER_INFO info;
    int i;
    int fd;
    struct sockaddr_un addr;

    char sock_path[XBT_DEVICE_URI_LENGTH];

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        adapter->proxy_list = NULL;

        list = xb4_serial_proxy_list_proxies(adapter);

        XBT_D_INFO(("xb4m_serial_start got list of proxies"));

        if (list != NULL)
        {
            XBT_D_INFO(("Proxy list available"));
            do
            {
                if (dbus_message_iter_init(list, &args)==FALSE)
                {
                    XBT_D_WARN(("dbus_message_iter_init failed"));
                    break;
                }

                if (dbus_message_iter_get_arg_type(&args) != DBUS_TYPE_ARRAY)
                {
                    XBT_D_WARN(("DBUS_TYPE_ARRAY expected"));
                    break;
                }

                dbus_message_iter_recurse(&args, &iter_entry);

                while (dbus_message_iter_get_arg_type(&iter_entry) == DBUS_TYPE_STRING)
                {
                    dbus_message_iter_get_basic(&iter_entry, &attr);
                    if (attr !=NULL)
                    {
                        new_proxy = malloc (sizeof (XB4_SERIAL_PROXY));
                        if (new_proxy != NULL)
                        {
                            new_proxy->obj_path = malloc (XB4_MANAGER_WORKING_BUFFER_SIZE);

                            if (new_proxy->obj_path != NULL)
                            {
                                strncpy (new_proxy->obj_path, attr, XB4_MANAGER_WORKING_BUFFER_SIZE);
                                new_proxy->obj_path[XB4_MANAGER_WORKING_BUFFER_SIZE -1] = 0;
                                new_proxy->hserial = _xb4_new_proxy_handle();
                                new_proxy->next = adapter->proxy_list;
                                adapter->proxy_list = new_proxy;
                            }
                        }
                    }
                    dbus_message_iter_next(&iter_entry);
                }

            }while (0);

            dbus_message_unref(list);
        }

        xb4_adapter_unref(adapter);
    }

    return 0;
}

static int32_t xb4m_serial_get_server_list(XBT_ADAPTER_IFACE iface, XBT_SERIAL_HANDLE *hSerial, uint32_t *num_servers)
{
}

static int32_t xb4m_serial_create_server(XBT_ADAPTER_IFACE iface, char *addr, XBT_SERIAL_HANDLE *hSerial)
{
    XB4_SERIAL_PROXY    *new_proxy;
    XB4_ADAPTER *adapter;

    int32_t ret_val = -1;

    adapter = xb4_get_adapter(iface);

    if (adapter != NULL)
    {
        new_proxy = malloc (sizeof (XB4_SERIAL_PROXY));

        if (new_proxy != NULL)
        {
            new_proxy->obj_path = malloc (XB4_MANAGER_WORKING_BUFFER_SIZE);

            if (new_proxy->obj_path != NULL)
            {
                if (xb4_serial_proxy_create_proxy(
                            adapter,
                            "spp",
                            addr,
                            new_proxy->obj_path,
                            XB4_MANAGER_WORKING_BUFFER_SIZE) == 0)
                {
                    new_proxy->hserial = _xb4_new_proxy_handle();
                    xb4_serial_proxy_enable(new_proxy->obj_path);
                    new_proxy->next = adapter->proxy_list;
                    adapter->proxy_list = new_proxy;
                    *hSerial =  new_proxy->hserial;
                    ret_val = 0;
                }
                else
                {
                    free(new_proxy->obj_path);
                    free(new_proxy);
                }
            }
            else
            {
                free(new_proxy);
            }
        }
        xb4_adapter_unref(adapter);
    }

    return ret_val;
}

static int32_t xb4m_serial_remove_server(XBT_SERIAL_HANDLE *hSerial)
{
    XB4_SERIAL_PROXY    *new_proxy;

}

static int32_t xb4m_serial_get_server_info(XBT_SERIAL_HANDLE *hSerial, XBT_SERIAL_PROXY_SERVER_INFO *info)
{

}

static int32_t xb4m_serial_stop(XBT_ADAPTER_IFACE iface)
{

}

#endif /*XBT_ENABLE_SPP*/


