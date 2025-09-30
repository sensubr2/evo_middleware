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
#include <dbus/dbus.h>

#include "xbt.h"
#include "xbtdebug.h"
#include "xbtstack.h"
#include "xbthandler.h"
#include "xb4manager.h"
#include "xb4adapter.h"
#include "xb4agent.h"



static DBusHandlerResult _xb4_ah_property_changed(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_ah_remote_device_found(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_ah_remote_device_disappeared(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_ah_device_created(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_ah_device_removed(DBusConnection *conn,
                        DBusMessage *msg, void *data);


static int32_t _xb4_register_agent(XB4_ADAPTER *adapter);
static int32_t _xb4_unregister_agent(XB4_ADAPTER *adapter);

static char *f_io_caps[XB4_MAX_IO_CAPABILITIES]=
{
    "",
    "DisplayOnly",
    "DisplayYesNo",
    "KeyboardOnly",
    "NoInputNoOutput",
    "KeyboardDisplay"
};


static XB4_SIGNAL_INFO  f_xb4_adapter_signal[XB4_NUM_OF_ADAPTER_SIGNAL] =
{
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_ADAPTER_INTEFACE,
        .member = XB4_ADAPTER_SIGNAL_PROPERTY_CHANGE,
        .arg0 = NULL,
        .signal_handler = _xb4_ah_property_changed
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_ADAPTER_INTEFACE,
        .member = XB4_ADAPTER_SIGNAL_DEVICE_FOUND,
        .arg0 = NULL,
        .signal_handler = _xb4_ah_remote_device_found
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_ADAPTER_INTEFACE,
        .member = XB4_ADAPTER_SIGNAL_DEVICE_DISAPEARED,
        .arg0 = NULL,
        .signal_handler = _xb4_ah_remote_device_disappeared
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_ADAPTER_INTEFACE,
        .member = XB4_ADAPTER_SIGNAL_DEVICE_CREATED,
        .arg0 = NULL,
        .signal_handler = _xb4_ah_device_created
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_ADAPTER_INTEFACE,
        .member = XB4_ADAPTER_SIGNAL_DEVICE_REMOVED,
        .arg0 = NULL,
        .signal_handler = _xb4_ah_device_removed
    }
};

/**
 * handles the signal BlueZ Adapter Property Changed
 *
 * PropertyChanged(string name, variant value)
 *
 * See the adapter-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_ah_property_changed(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;


    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *path = dbus_message_get_path(msg);

    DBusMessageIter iter;
    DBusMessageIter sub;
    char *property;

    XBT_D_INFO(("In Signal:(%s:%s)",
                (iface) ?  iface : "null",
                (method) ?  method : "null"));

    XBT_D_INFO(("for Object:(%s)",
                (path) ?  path : "null"));

    do
    {
        if (dbus_message_iter_init(msg, &iter)== FALSE)
        {
            XBT_D_WARN(("Unbale to read Property Changed"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
        {
            XBT_D_WARN(("String Expected"));
            break;
        }

        dbus_message_iter_get_basic(&iter, &property);

        if (property != NULL)
        {
            XBT_D_INFO(("Adapter Property %s Changed", property));
        }
        else
        {
            XBT_D_WARN(("Property as null"));
        }
        result = DBUS_HANDLER_RESULT_HANDLED;

    }while (0);


    return result;
}

/**
 * handles the signal BlueZ Remote Device Found
 *
 * DeviceFound(string address, dict values)
 *
 * See the adapter-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_ah_remote_device_found(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;


    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *path = dbus_message_get_path(msg);

    DBusMessageIter args;
    DBusMessageIter sub;
    DBusMessageIter iter_entry;
    const char *attr;
    DBusMessageIter dict_entry;
    DBusMessageIter iter_dict_val;
    DBusMessageIter arrt_val;
    uint32_t number = 0;
    dbus_bool_t flag = 0;

    const char *remote_addr;

    XBTH_SCANNED_DEVICE *new_device;

    XBT_D_INFO(("In Signal:(%s:%s)",
                (iface) ?  iface : "null",
                (method) ?  method : "null"));

    XBT_D_INFO(("for Object:(%s)",
                (path) ?  path : "null"));

    do
    {
        if (dbus_message_iter_init(msg, &args)== FALSE)
        {
            XBT_D_WARN(("Unable to read args in Device Found signal"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&args) != DBUS_TYPE_STRING)
        {
            XBT_D_WARN(("Err in reading Device Addr"));
            break;
        }

        dbus_message_iter_get_basic(&args, &remote_addr);

        XBT_D_USER(("===Device [%s] found===", remote_addr));

        if (dbus_message_iter_next(&args) != TRUE)
        {
            XBT_D_WARN(("incomplete args in Device Found Signal"));
            break;
        }

        new_device = (XBTH_SCANNED_DEVICE *)xbth_malloc(sizeof (XBTH_SCANNED_DEVICE));

        if (new_device == NULL)
        {
            XBT_D_FATAL(("Malloc(%u) Failed", sizeof (XBTH_SCANNED_DEVICE)));
            break;
        }

        new_device->device.num_services = 0;

        strncpy(new_device->device.address,remote_addr, XBT_DEVICE_ADDRESS_LENGTH);
        new_device->device.address[XBT_DEVICE_ADDRESS_LENGTH-1] = 0;

        strncpy(new_device->device.name, remote_addr, XBT_DEVICE_NAME_LENGTH);
        new_device->device.name[XBT_DEVICE_NAME_LENGTH-1] = 0;

        strncpy(new_device->device.friendly_name, remote_addr, XBT_DEVICE_NAME_LENGTH);
        new_device->device.friendly_name[XBT_DEVICE_NAME_LENGTH-1] = 0;

        dbus_message_iter_recurse(&args, &iter_entry);

        while (dbus_message_iter_get_arg_type(&iter_entry) == DBUS_TYPE_DICT_ENTRY)
        {
            dbus_message_iter_recurse(&iter_entry, &dict_entry);

            if (dbus_message_iter_get_arg_type(&dict_entry) == DBUS_TYPE_STRING)
            {
                dbus_message_iter_get_basic(&dict_entry, &attr);

                if (attr!=NULL)
                {
                    if (strcmp(attr, "Class") == 0)
                    {
                        if (dbus_message_iter_next(&dict_entry)==TRUE)
                        {
                            dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                            if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_UINT32)
                            {
                                dbus_message_iter_get_basic(&iter_dict_val, &number);
                                XBT_D_USER(("Device Class 0x%X", number));
                                new_device->device.dev_class = number;
                            }
                            else
                            {
                                XBT_D_WARN(("Device Class DBUS_TYPE_UINT32 Expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for Device Class"));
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
                                if (attr != NULL)
                                {
                                    strncpy(new_device->device.icon, attr, XBT_DEVICE_ICON_NAME_LENGTH);
                                    new_device->device.icon[XBT_DEVICE_ICON_NAME_LENGTH-1] = 0;
                                    XBT_D_USER(("Device Type %s", attr));
                                }
                            }
                            else
                            {
                                XBT_D_WARN(("Icon DBUS_TYPE_STRING expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for Device Icon"));
                        }
                    }
                    else if (strcmp(attr, "RSSI") == 0)
                    {
                        if (dbus_message_iter_next(&dict_entry)==TRUE)
                        {
                            dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                            if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_INT16)
                            {
                                dbus_message_iter_get_basic(&iter_dict_val, &number);
                                new_device->device.rssi = (int16_t)number;
                                XBT_D_USER(("Device RSSI 0x%X", number));
                            }
                            else
                            {
                                XBT_D_WARN(("DBUS_TYPE_UINT32 Expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for RSSI"));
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

                                if (attr != NULL)
                                {
                                    strncpy(new_device->device.name, attr, XBT_DEVICE_NAME_LENGTH);
                                    new_device->device.name[XBT_DEVICE_NAME_LENGTH-1] = 0;
                                }

                                XBT_D_USER(("Device Name %s", attr));
                            }
                            else
                            {
                                XBT_D_WARN(("String Expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for dev name"));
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
                                if (attr != NULL)
                                {
                                    strncpy(new_device->device.friendly_name, attr, XBT_DEVICE_NAME_LENGTH);
                                    new_device->device.friendly_name[XBT_DEVICE_NAME_LENGTH-1] = 0;
                                }
                                XBT_D_USER(("Device FriendlyName %s", attr));
                            }
                            else
                            {
                                XBT_D_WARN(("Unexpected entry for dev alias"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for dev alias"));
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
                                new_device->device.legacy_pairing = flag;
                                XBT_D_USER(("Legacy Pairing %u", flag));;
                            }
                            else
                            {
                                XBT_D_WARN(("DBUS_TYPE_BOOLEAN Expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for LegacyPairing"));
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
                                new_device->device.paired   = flag;
                                XBT_D_USER(("Paired Device %u", flag));;
                            }
                            else
                            {
                                XBT_D_WARN(("DBUS_TYPE_BOOLEAN Expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for paired"));
                        }

                    }
                    else if (strcmp(attr, "Broadcaster") == 0)
                    {
                        if (dbus_message_iter_next(&dict_entry)==TRUE)
                        {
                            dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                            if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_BOOLEAN)
                            {
                                dbus_message_iter_get_basic(&iter_dict_val, &flag);
                                new_device->device.broadcaster  = flag;
                                XBT_D_USER(("Broadcaster %u", flag));;
                            }
                            else
                            {
                                XBT_D_WARN(("DBUS_TYPE_BOOLEAN Expected"));
                            }
                        }
                        else
                        {
                            XBT_D_WARN(("Unexpected entry for Broadcaster"));
                        }
                    }
                    else if (strcmp(attr, "UUIDs") == 0)
                    {
#if 1
                        if (dbus_message_iter_next(&dict_entry) == TRUE)
                        {
                            dbus_message_iter_recurse(&dict_entry, &iter_dict_val);
                            if (dbus_message_iter_get_arg_type(&iter_dict_val) == DBUS_TYPE_ARRAY)
                            {
                                dbus_message_iter_recurse(&iter_dict_val, &arrt_val);
                                number = 0;
                                while (number< XBT_MAX_SERVICES_PER_DEVICES)
                                {
                                    if (dbus_message_iter_get_arg_type(&arrt_val) == DBUS_TYPE_STRING)
                                    {
                                        dbus_message_iter_get_basic(&arrt_val, &attr);

                                        strncpy (new_device->device.services[number], attr, XBT_DEVICE_SERVICE_UUIDS_LENGTH);
                                        new_device->device.services[number][XBT_DEVICE_SERVICE_UUIDS_LENGTH - 1] = 0;
                                        number++;
                                    }
                                    else
                                    {
                                        XBT_D_WARN(("Unexpected result"));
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
#endif
                    }
                }
            }

            dbus_message_iter_next(&iter_entry);
        }

        xbth_update_scanned_device_info(
                            data,
                            new_device);

        result = DBUS_HANDLER_RESULT_HANDLED;

    }while (0);


    return result;
}

/**
 * handles the signal BlueZ Remote Device disappeared
 *
 * DeviceDisappeared(string address)
 *
 * See the adapter-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_ah_remote_device_disappeared(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;


    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *path = dbus_message_get_path(msg);

    DBusMessageIter iter;
    DBusMessageIter sub;
    char *property;

    XBT_D_INFO(("In Signal:(%s:%s)",
                (iface) ?  iface : "null",
                (method) ?  method : "null"));

    XBT_D_INFO(("for Object:(%s)",
                (path) ?  path : "null"));

    do
    {
        if (dbus_message_iter_init(msg, &iter)== FALSE)
        {
            XBT_D_WARN(("Unexpected Message"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
        {
            XBT_D_WARN(("String Expected"));
            break;
        }

        dbus_message_iter_get_basic(&iter, &property);

        XBT_D_USER(("Device %s disappeared", property));

        xbth_remove_scanned_device(data, property);

    }while (0);


    return result;
}

/**
 * handles the signal BlueZ Remote Device disappeared
 *
 * DeviceCreated(object device)
 *
 * See the adapter-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_ah_device_created(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;


    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *path = dbus_message_get_path(msg);

    DBusMessageIter iter;
    DBusMessageIter sub;
    char *property;

    XBT_D_INFO(("In Signal:(%s:%s)",
                (iface) ?  iface : "null",
                (method) ?  method : "null"));

    XBT_D_INFO(("for Object:(%s)",
                (path) ?  path : "null"));

    do
    {
        if (dbus_message_iter_init(msg, &iter)== FALSE)
        {
            XBT_D_WARN(("Unexpected Message"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_OBJECT_PATH)
        {
            XBT_D_WARN(("Obj path Expected"));
            break;
        }

        dbus_message_iter_get_basic(&iter, &property);

        XBT_D_INFO(("Device %s created", property));

        (void)xb4_device_add(data, property);

    }while (0);


    return result;
}

/**
 * handles the signal BlueZ Remote Device removed
 *
 * DeviceRemoved(object device)
 *
 * See the adapter-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_ah_device_removed(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;


    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *path = dbus_message_get_path(msg);

    DBusMessageIter iter;
    DBusMessageIter sub;
    char *dev_path;

    XBT_D_INFO(("In Signal:(%s:%s)",
                (iface) ?  iface : "null",
                (method) ?  method : "null"));

    XBT_D_INFO(("for Object:(%s)",
                (path) ?  path : "null"));

    do
    {
        if (dbus_message_iter_init(msg, &iter)== FALSE)
        {
            XBT_D_WARN(("Unexpected Message"));
            break;
        }

        if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_OBJECT_PATH)
        {
            XBT_D_WARN(("obj path Expected"));
            break;
        }

        dbus_message_iter_get_basic(&iter, &dev_path);
        XBT_D_INFO(("Device Removed : path (%s)",
                    (dev_path) ?  dev_path: "null"));

        xb4_device_remove(data, dev_path);
    }while (0);


    return result;
}

/**
 * dispatches adapter related signals
 *
 *
 * See the adapter-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_adapter_signal_handler(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

    int i;
    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *path = dbus_message_get_path(msg);

    path = path;

    XBT_D_INFO(("Adapter Processing request %s:%s() iface %s",
            (method)?method:"null",
            (iface)?iface:"null",
            (path)?path:"null"));

    if ((iface != NULL) && (method != NULL))
    {
        for (i=0;i<XB4_NUM_OF_ADAPTER_SIGNAL;i++)
        {
            if ((strcmp(f_xb4_adapter_signal[i].member, method) == 0) &&
                (strcmp(f_xb4_adapter_signal[i].iface, iface) == 0))
            {
                result = f_xb4_adapter_signal[i].signal_handler(conn, msg,data);
                break;
            }
        }

        XBT_D_INFO(("Adapter Processing request %s:%s() iface %s returns %u",
                (method)?method:"null",
                (iface)?iface:"null",
                (path)?path:"null",
                result));
    }


    return result;
}


/**
 * Register a adapter wide agent
 *
 * See the agent-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static int32_t _xb4_register_agent(XB4_ADAPTER *adapter)
{
    int32_t ret_val = -1;
    DBusMessage *msg;
    DBusMessage *reply;
    DBusError err;
    char agent_path[XB4_MANAGER_OBJECT_PATH_MAX_LENGTH];
    char *agent = agent_path;
    char *io_caps;
    DBusConnection  *conn;

    conn = xb4_dbus_connection();

    do

    {
        xb4_agent_get_obj_path(
                    adapter->agent_id,
                    agent,
                    XB4_MANAGER_OBJECT_PATH_MAX_LENGTH);

        XBT_D_INFO(("Agent Path %s",agent));

        msg = dbus_message_new_method_call(XB4_SERVICE_NAME,
                        adapter->obj_path,
                        XB4_ADAPTER_INTEFACE,
                        XB4_ADAPTER_METHOD_REGISTER_AGENT);

        if (msg== NULL)
        {
            XBT_D_FATAL(("Failed to Register Agent for %s",adapter->obj_path));
            break;
        }

        if (adapter->io_caps <XB4_MAX_IO_CAPABILITIES)
        {
            io_caps = f_io_caps[adapter->io_caps];
        }
        else
        {
            io_caps = f_io_caps[XBT_IO_DEFAULT];
        }

        dbus_message_append_args(msg,
                        DBUS_TYPE_OBJECT_PATH,
                        &agent,
                        DBUS_TYPE_STRING,
                        &io_caps,
                        DBUS_TYPE_INVALID);

        dbus_error_init(&err);

        XBT_D_INFO(("Invoking %s:%s(%s,%s)",
                XB4_ADAPTER_INTEFACE,
                XB4_ADAPTER_METHOD_REGISTER_AGENT,
                agent,
                io_caps));

        reply = dbus_connection_send_with_reply_and_block(
                    conn,
                    msg,
                    XB4_DBUS_DEFAULT_WAIT_TIME,
                    &err);

        dbus_message_unref(msg);

        if (reply==NULL)
        {
            XBT_D_FATAL(("Failed to Register Agent for %s",adapter->obj_path));
            break;
        }

        if (dbus_error_is_set(&err)== FALSE)
        {
            XBT_D_INFO(("Agent Registered for %s",adapter->obj_path));
        }
        else  if (dbus_error_has_name(&err,Xb4_MANAGER_ERROR_ALREADY_EXISTS))
        {
            XBT_D_WARN(("Agent Already Registered for %s",adapter->obj_path));
        }
        else
        {
            break;
        }

        ret_val = 0;

    }while(0);

    if (reply!=NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * unregister a adapter wide agent
 *
 * See the agent-api.txt in Bluez 4.x
 *
 *
 * @param adapter Adapter Instance.
 * @returns 0 on success, <0 otherwise.
 */
static int32_t _xb4_unregister_agent(XB4_ADAPTER *adapter)
{
    int32_t ret_val = -1;
    DBusMessage *msg;
    DBusMessage *reply;
    DBusError err;
    char agent_path[XB4_MANAGER_OBJECT_PATH_MAX_LENGTH];
    char *agent = agent_path;
    char *io_caps;
    DBusConnection  *conn;

    conn = xb4_dbus_connection();

    do

    {
        xb4_agent_get_obj_path(
                    adapter->agent_id,
                    agent,
                    XB4_MANAGER_OBJECT_PATH_MAX_LENGTH);

        XBT_D_INFO(("Agent Path %s",agent));

        msg = dbus_message_new_method_call(XB4_SERVICE_NAME,
                        adapter->obj_path,
                        XB4_ADAPTER_INTEFACE,
                        XB4_ADAPTER_METHOD_UNREGISTER_AGENT);

        if (msg== NULL)
        {
            XBT_D_FATAL(("Failed to Register Agent for %s",adapter->obj_path));
            break;
        }

        dbus_message_append_args(msg,
                        DBUS_TYPE_OBJECT_PATH,
                        &agent,
                        DBUS_TYPE_INVALID);

        dbus_error_init(&err);

        XBT_D_INFO(("Invoking %s:%s(%s)",
                XB4_ADAPTER_INTEFACE,
                XB4_ADAPTER_METHOD_UNREGISTER_AGENT,
                agent));

        reply = dbus_connection_send_with_reply_and_block(
                    conn,
                    msg,
                    XB4_DBUS_DEFAULT_WAIT_TIME,
                    &err);

        dbus_message_unref(msg);

        if (reply==NULL)
        {
            XBT_D_FATAL(("Failed to unregister Agent for %s",adapter->obj_path));
            break;
        }

        if (dbus_error_is_set(&err)== FALSE)
        {
            XBT_D_INFO(("Agent unregistered for %s",adapter->obj_path));
        }
        else  if (dbus_error_has_name(&err,Xb4_MANAGER_ERROR_DOESNOT_EXISTS))
        {
            XBT_D_WARN(("Agent %s in not there",adapter->obj_path));
        }
        else
        {
            break;
        }

        ret_val = 0;

    }while(0);

    if (reply!=NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}


#if 0
static int32_t _xb4_adapter_request_session(XB4_ADAPTER *adapter)
{
    int32_t ret_val = -1;
    DBusMessage *msg;
    DBusMessage *reply;
    DBusError err;

    DBusConnection  *conn;

    conn = xb4_dbus_connection();

    do

    {

        msg = dbus_message_new_method_call(XB4_SERVICE_NAME,
                        adapter->obj_path,
                        XB4_ADAPTER_INTEFACE,
                        XB4_ADAPTER_METHOD_REQUEST_SESSION);
        if (msg== NULL)
        {
            XBT_D_FATAL(("Failed to Request Session for %s",adapter->obj_path));
            break;
        }

        dbus_error_init(&err);

        XBT_D_INFO(("Invoking %s:%s",XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_REQUEST_SESSION));

        reply = dbus_connection_send_with_reply_and_block(
                    conn,
                    msg,
                    XB4_DBUS_DEFAULT_WAIT_TIME,
                    &err);

        dbus_message_unref(msg);

        if (reply==NULL)
        {
            XBT_D_FATAL(("Failed to Request Session for %s",adapter->obj_path));
            break;
        }

        if (dbus_error_is_set(&err)== FALSE)
        {
            XBT_D_INFO(("Session Created for %s",adapter->obj_path));
        }
        else if (dbus_error_has_name(&err,Xb4_MANAGER_ERROR_DOESNOT_EXISTS))
        {
            XBT_D_FATAL(("Adapter %s Doesnt Exist",adapter->obj_path));
            break;
        }

        ret_val = 0;

    }while(0);

    if (reply!=NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}
#endif

/**
 * sets the adapter related signal filter with dbus
 *
 * See the agent-api.txt in Bluez 4.x
 *
 *
 * @param adapter Adapter Instance.
 * @returns 0 on success, <0 otherwise.
 */
static int32_t _xb4_adapter_set_signal_filter(XB4_ADAPTER *adapter)
{
    int32_t ret_val = -1;
    char *signal_rule = NULL;
    char *iface;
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

        iface = (char *)xbth_malloc(XBT_DEVICE_INTERFACE_NAME_LENGTH);

        if (iface == NULL)
        {
            XBT_D_FATAL(("Malloc(%u) Failed", XBT_DEVICE_INTERFACE_NAME_LENGTH));
            break;
        }

        strncpy(iface, adapter->iface_name, XBT_DEVICE_INTERFACE_NAME_LENGTH);

        iface[XBT_DEVICE_INTERFACE_NAME_LENGTH - 1] = 0;

        adapter->user_data = iface;

        if (dbus_connection_add_filter(
                    xb4_dbus_connection(),
                    _xb4_adapter_signal_handler,
                    iface,
                    xb4_default_mem_free_cb) == FALSE)
        {
            break;
        }

        for (i=0;i<XB4_NUM_OF_ADAPTER_SIGNAL;i++)
        {
            f_xb4_adapter_signal[i].obj_path = adapter->obj_path;

            ret_val = xb4_manager_format_rule(
                                signal_rule,
                                XB4_MANAGER_WORKING_BUFFER_SIZE,
                                &f_xb4_adapter_signal[i]);

            XBT_D_INFO(("Adapter Rule: %s", signal_rule));
            f_xb4_adapter_signal[i].obj_path = NULL;
            if (ret_val == 0)
            {
                dbus_error_init(&err);

                dbus_bus_add_match(
                        xb4_dbus_connection(),
                        signal_rule,
                        &err);

                if (dbus_error_is_set(&err))
                {
                    XBT_D_FATAL(("%s", err.message));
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
 * removes the adapter related signal filter from dbus
 *
 * See the agent-api.txt in Bluez 4.x
 *
 *
 * @param adapter Adapter Instance.
 * @returns 0 on success, <0 otherwise.
 */
static int32_t _xb4_adapter_remove_signal_filter(XB4_ADAPTER *adapter)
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

        for (i=0;i<XB4_NUM_OF_ADAPTER_SIGNAL;i++)
        {
            f_xb4_adapter_signal[i].obj_path = adapter->obj_path;

            ret_val = xb4_manager_format_rule(
                                signal_rule,
                                XB4_MANAGER_WORKING_BUFFER_SIZE,
                                &f_xb4_adapter_signal[i]);

            XBT_D_INFO(("Adapter Rule: %s", signal_rule));

            f_xb4_adapter_signal[i].obj_path = NULL;

            if (ret_val == 0)
            {
                dbus_error_init(&err);

                dbus_bus_remove_match(
                        xb4_dbus_connection(),
                        signal_rule,
                        &err);

                if (dbus_error_is_set(&err))
                {
                    XBT_D_FATAL(("%s", err.message));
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

        dbus_connection_remove_filter(
                    xb4_dbus_connection(),
                    _xb4_adapter_signal_handler,
                    adapter->user_data);

        adapter->user_data = NULL;

    }while (0);

    if (signal_rule != NULL)
    {
        xbth_free (signal_rule);
    }

    return ret_val;
}

/**
 * brings up a given adapter by setting up the interfaces with dbus
 *
 * See the agent-api.txt in Bluez 4.x
 *
 *
 * @param adapter Adapter Instance.
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_start_adapter(XB4_ADAPTER *adapter)
{
    int32_t ret_val = -1;

    do
    {
        if (adapter->agent_id != XB4_INVALID_AGENT_ID)
        {
            ret_val = 0;
            break;
        }

        ret_val = xb4_agent_add(adapter, XB4_AGENT_TYPE_ADAPTER, &adapter->agent_id);

        if (ret_val != 0)
        {
            break;
        }

        ret_val = _xb4_register_agent(adapter);

        if (ret_val != 0)
        {
            break;
        }

        ret_val = _xb4_adapter_set_signal_filter(adapter);

        if (ret_val != 0)
        {
            break;
        }
#if 0
        ret_val = _xb4_adapter_request_session(adapter);

        if (ret_val != 0)
        {
            break;
        }
#endif
    }while (0);

    return ret_val;
}

/**
 * retrieves properties for a given adapter
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @returns #DBusMessage on success, #NULL otherwise.
 */
DBusMessage *xb4_adapter_get_properties(XB4_ADAPTER *adapter)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_GET_PROPERTIES);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_GET_PROPERTIES));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_GET_PROPERTIES));

        reply = dbus_connection_send_with_reply_and_block(xb4_dbus_connection(),
                                message, XB4_DBUS_DEFAULT_WAIT_TIME, &err);


        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s", err.message));
            /* No adapter */
        }

        dbus_error_free(&err);

        dbus_message_unref(message);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_GET_PROPERTIES));
            break;
        }

    }while(0);

    return reply;
}

/**
 * change a property of a given adapter
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @param property adapter property
 * @val value to be set
 * @returns #DBusMessage on success, #NULL otherwise.
 */
int32_t  xb4_adapter_set_property(XB4_ADAPTER *adapter, XBT_ADAPTOR_PROPERTY property, XBT_PROPERTY_VAL val)
{
    int32_t ret_val = 0;

    DBusMessage *msg;
    DBusMessageIter iter;
    DBusMessageIter value;

    const char *prop_name;
    const char *prop_type;

    DBusError err;
    DBusMessage *reply = NULL;

    do
    {

        switch(property)
        {
            case XBT_ADAPTOR_PROPERTY_FRIENDLY_NAME:
                prop_name   = "Name";
                prop_type   = DBUS_TYPE_STRING_AS_STRING;
                break;

            case XBT_ADAPTOR_PROPERTY_DISCOVERABLE:
                prop_name   = "Discoverable";
                prop_type   = DBUS_TYPE_BOOLEAN_AS_STRING;
                break;

            case XBT_ADAPTOR_PROPERTY_POWERED:
                prop_name   = "Powered";
                prop_type   = DBUS_TYPE_BOOLEAN_AS_STRING;
                break;

            case XBT_ADAPTOR_PROPERTY_PAIRABLE:
                prop_name   = "Pairable";
                prop_type   = DBUS_TYPE_BOOLEAN_AS_STRING;
                break;

            case XBT_ADAPTOR_PROPERTY_PAIRABLE_TIMEOUT:
                prop_name   = "PairableTimeout";
                prop_type   = DBUS_TYPE_UINT32_AS_STRING;
                break;

            case XBT_ADAPTOR_PROPERTY_DISCOVERABLE_TIMEOUT:
                prop_name   = "DiscoverableTimeout";
                prop_type   = DBUS_TYPE_UINT32_AS_STRING;
                break;

            default:
                ret_val = -1;
                break;
        }

        if (ret_val != 0)
        {
            XBT_D_WARN(("unexpected Property %u to set", property));
            break;
        }

        ret_val = -1;

        msg = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_SET_PROPERTY);

        if (msg==NULL)
        {
            XBT_D_WARN(("dbus_message_new_method_call failed"));

            break;
        }

        dbus_message_iter_init_append(msg, &iter);

        if (dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &prop_name) == FALSE)
        {
            XBT_D_WARN(("dbus_message_iter_append_basic failed"));
            break;
        }

        if (dbus_message_iter_open_container(&iter, DBUS_TYPE_VARIANT, prop_type, &value)==FALSE)
        {
            XBT_D_WARN(("dbus_message_iter_open_container failed"));
            break;
        }

        if (dbus_message_iter_append_basic(&value, *prop_type, &val) == FALSE)
        {
            XBT_D_WARN(("dbus_message_iter_append_basic failed"));
            break;
        }

        if (dbus_message_iter_close_container(&iter, &value) == FALSE)
        {
            XBT_D_WARN(("dbus_message_iter_close_container failed"));
            break;
        }

        dbus_error_init(&err);

        XBT_D_INFO(("Invoking %s:%s(%s)",XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_SET_PROPERTY, prop_name));

        reply = dbus_connection_send_with_reply_and_block(
                    xb4_dbus_connection(),
                    msg,
                    XB4_DBUS_DEFAULT_WAIT_TIME,
                    &err);

        dbus_message_unref(msg);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s(%s) got null reply",XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_SET_PROPERTY, prop_name));
        }

        if (dbus_error_is_set(&err)== TRUE)
        {
            XBT_D_INFO(("%s:%s(%s) failed %s",XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_SET_PROPERTY, prop_name,err.message));
        }
        else
        {
            ret_val = 0;
            XBT_D_INFO(("%s:%s(%s) Succeed",XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_SET_PROPERTY, prop_name));
        }

        dbus_error_free(&err);

    }while (0);

    if (reply)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * initiates a remote device discovery session
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_adapter_start_discovery(XB4_ADAPTER *adapter)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message;
    int32_t ret_val = -1;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_START_DISCOVERY);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_START_DISCOVERY));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_START_DISCOVERY));

        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_START_DISCOVERY));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s", err.message));
        }
        else
        {
            ret_val  = 0;
        }

        dbus_error_free(&err);

        dbus_message_unref(message);


    }while(0);

    if (reply !=NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * stops a remote device discovery session
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_adapter_stop_discovery(XB4_ADAPTER *adapter)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message;
    int32_t ret_val = -1;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_STOP_DISCOVERY);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_STOP_DISCOVERY));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_STOP_DISCOVERY));

        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_STOP_DISCOVERY));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s", err.message));
        }
        else
        {
            XBT_D_INFO(("%s:%s() Succeed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_STOP_DISCOVERY));
            ret_val  = 0;
        }

        dbus_error_free(&err);

        dbus_message_unref(message);


    }while(0);

    if (reply !=NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * requests bluetooth daemon to create a remote device object
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @param remote_device remote device address
 *
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_adapter_create_device(XB4_ADAPTER *adapter, char *device_addr)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message = NULL;
    int32_t ret_val = -1;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_CREATE_DEVICE);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_DEVICE));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_DEVICE));

        if (dbus_message_append_args(
                        message,
                        DBUS_TYPE_STRING,
                        &device_addr,
                        DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_WARN(("%s:%s failed to set arg", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_DEVICE));
            break;
        }

        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_DEVICE));
        }

        if (dbus_error_is_set(&err))
        {
            if (dbus_error_has_name(&err, Xb4_MANAGER_ERROR_ALREADY_EXISTS))
            {
                ret_val  = 0;
            }
            else
            {
                XBT_D_WARN(("%s:%s () returns %s", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_DEVICE, err.message));
            }
        }
        else
        {
            ret_val  = 0;
        }

        dbus_error_free(&err);

    }while(0);

    if (message != NULL)
    {
        dbus_message_unref(message);
    }

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * request bluetooth daemon to cancel remote device object creation
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @param remote_device remote device address
 *
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_adapter_cancel_device_creation(XB4_ADAPTER *adapter, char *remote_device)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message = NULL;
    int32_t ret_val = -1;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_CANCEL_DEVICE_CREATION);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CANCEL_DEVICE_CREATION));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CANCEL_DEVICE_CREATION));

        if (dbus_message_append_args(
                        message,
                        DBUS_TYPE_STRING,
                        &remote_device,
                        DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_WARN(("%s:%s failed to set arg", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CANCEL_DEVICE_CREATION));
            break;
        }

        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CANCEL_DEVICE_CREATION));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s", err.message));
        }
        else
        {
            ret_val  = 0;
        }

        dbus_error_free(&err);

    }while(0);

    if (message != NULL)
    {
        dbus_message_unref(message);
    }

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

int32_t xb4_adapter_create_pairing_session(XB4_ADAPTER *adapter, uint32_t *req_id)
{
    uint32_t    agent_id;
    int32_t ret_val = -1;

    /* Create a temp agent. No Need to remember this agent. Will be removed when pairing is completed/cancelled */
    ret_val = xb4_agent_add(adapter, XB4_AGENT_TYPE_PAIRING, &agent_id);

    if (ret_val == 0)
    {
        XBT_D_INFO(("Pairing Agent Created 0x%X", agent_id));
        *req_id = agent_id;
    }
    else
    {
        XBT_D_FATAL(("Creating Pairing Agent Failed"));
    }

    return ret_val;
}

int32_t xb4_adapter_destroy_pairing_session(uint32_t req_id)
{
    uint32_t    agent_id = req_id;
    int32_t ret_val = -1;

    /* Create a temp agent. No Need to remember this agent. Will be removed when pairing is completed/cancelled */
    ret_val = xb4_agent_remove(agent_id);

    if (ret_val != 0)
    {
        XBT_D_FATAL(("Removing Pairing Agent (0x%X) Failed", agent_id));
    }

    return ret_val;
}

/**
 * initiates a pair request with a remote device
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @param remote_device remote device address
 * @param[out] req_id id for the request for further reference
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_adapter_pair_device(XB4_ADAPTER *adapter, char *remote_device, uint32_t req_id)
{
    DBusMessage *message = NULL;
    int32_t ret_val = -1;
    char *io_caps;
    DBusError err;
    DBusMessage *reply = NULL;
    uint32_t    agent_id;

    char agent_path[XB4_MANAGER_OBJECT_PATH_MAX_LENGTH];
    char *agent = agent_path;

    do
    {
        dbus_error_init(&err);

        agent_id = req_id;
        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_CREATE_PAIRED_DEVICE);

        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_PAIRED_DEVICE));
            break;
        }

        xb4_agent_get_obj_path(
                    agent_id,
                    agent,
                    XB4_MANAGER_OBJECT_PATH_MAX_LENGTH);

        XBT_D_INFO(("Invoking %s:%s()", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_PAIRED_DEVICE));


        if (adapter->io_caps <XB4_MAX_IO_CAPABILITIES)
        {
            io_caps = f_io_caps[adapter->io_caps];
        }
        else
        {
            io_caps = f_io_caps[XBT_IO_DEFAULT];
        }


        if (dbus_message_append_args(
                        message,
                        DBUS_TYPE_STRING,
                        &remote_device,
                        DBUS_TYPE_OBJECT_PATH,
                        &agent,
                        DBUS_TYPE_STRING,
                        &io_caps,
                        DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_WARN(("%s:%s failed to set arg", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_CREATE_PAIRED_DEVICE));
            break;
        }

        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s", err.message));
        }
        else
        {
            ret_val  = 0;
        }

        dbus_error_free(&err);

    }while(0);

    if (message != NULL)
    {
        dbus_message_unref(message);
    }

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * requests bluetooth daemon to remove a remote device
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @param remote_device remote device address
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_adapter_remove_device(XB4_ADAPTER *adapter, char *dev_path)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message = NULL;
    int32_t ret_val = -1;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_ADAPTER_INTEFACE,
                            XB4_ADAPTER_METHOD_REMOVE_DEVICE);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_REMOVE_DEVICE));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_REMOVE_DEVICE));

        if (dbus_message_append_args(
                        message,
                        DBUS_TYPE_OBJECT_PATH,
                        &dev_path,
                        DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_WARN(("%s:%s failed to set arg", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_REMOVE_DEVICE));
            break;
        }

        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_ADAPTER_INTEFACE, XB4_ADAPTER_METHOD_REMOVE_DEVICE));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s", err.message));
        }
        else
        {
            ret_val  = 0;
        }

        dbus_error_free(&err);

    }while(0);

    if (message != NULL)
    {
        dbus_message_unref(message);
    }

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * brings down a adapter
 *
 * See the agent-api.txt in Bluez 4.x
 *
 * @param adapter Adapter Instance.
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_stop_adapter(XB4_ADAPTER *adapter)
{
    int32_t ret_val = -1;

    do
    {
        ret_val = _xb4_adapter_remove_signal_filter(adapter);

        if (ret_val != 0)
        {
            break;
        }

        ret_val = _xb4_unregister_agent(adapter);

        if (ret_val != 0)
        {
            break;
        }

        ret_val = xb4_agent_remove(adapter->agent_id);

        if (ret_val != 0)
        {
            break;
        }

        adapter->agent_id = XB4_INVALID_AGENT_ID;

    }while (0);

    return ret_val;
}

