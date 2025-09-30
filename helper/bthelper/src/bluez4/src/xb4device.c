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
#include <stdio.h>
#include <stdint.h>
#include <string.h> /* memset() */
#include <dbus/dbus.h>

#include "xbt.h"
#include "xbtdebug.h"
#include "xbtstack.h"
#include "xbthandler.h"
#include "xb4manager.h"
#include "xb4device.h"
#include "xb4agent.h"

static DBusHandlerResult _xb4_dh_property_changed(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_dh_disconnect_requested(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_dh_node_created(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_dh_node_removed(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static XB4_SIGNAL_INFO  f_xb4_device_signal[XB4_NUM_OF_DEVICE_SIGNAL] =
{
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_DEVICE_INTEFACE,
        .member = XB4_DEVICE_SIGNAL_PROPERTY_CHANGE,
        .arg0 = NULL,
        .signal_handler = _xb4_dh_property_changed
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_DEVICE_INTEFACE,
        .member = XB4_DEVICE_SIGNAL_DISCONNECT_REQUESTED,
        .arg0 = NULL,
        .signal_handler = _xb4_dh_disconnect_requested
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_DEVICE_INTEFACE,
        .member = XB4_DEVICE_SIGNAL_NODE_CREATED,
        .arg0 = NULL,
        .signal_handler = _xb4_dh_node_created
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_DEVICE_INTEFACE,
        .member = XB4_DEVICE_SIGNAL_NODE_REMOVED,
        .arg0 = NULL,
        .signal_handler = _xb4_dh_node_removed
    }
};


/**
 * dispatches device related signals
 *
 *
 * See the device-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_device_signal_handler(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

    int i;
    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);
    const char *path = dbus_message_get_path(msg);

    path = path;

    XBT_D_INFO(("Device Processing request %s:%s() iface %s",
            (method)?method:"null",
            (iface)?iface:"null",
            (path)?path:"null"));

    if ((iface != NULL) && (method != NULL))
    {
        for (i=0;i<XB4_NUM_OF_DEVICE_SIGNAL;i++)
        {
            if ((strcmp(f_xb4_device_signal[i].member, method) == 0) &&
                (strcmp(f_xb4_device_signal[i].iface, iface) == 0))
            {
                result = f_xb4_device_signal[i].signal_handler(conn, msg,data);
                break;
            }
        }

        XBT_D_INFO(("Device Processing request %s:%s() iface %s returns %u",
                (method)?method:"null",
                (iface)?iface:"null",
                (path)?path:"null",
                result));
    }


    return result;
}

/**
 * sets the device related signal filter with dbus
 *
 * See the device-api.txt in Bluez 4.x
 *
 *
 * @returns 0 on success, <0 otherwise.
 */
static int32_t _xb4_device_set_signal_filter(void)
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



        if (dbus_connection_add_filter(
                    xb4_dbus_connection(),
                    _xb4_device_signal_handler,
                    NULL,
                    NULL) == FALSE)
        {
            break;
        }

        for (i=0;i<XB4_NUM_OF_DEVICE_SIGNAL;i++)
        {

            ret_val = xb4_manager_format_rule(
                                signal_rule,
                                XB4_MANAGER_WORKING_BUFFER_SIZE,
                                &f_xb4_device_signal[i]);

            XBT_D_INFO(("Device Rule: %s", signal_rule));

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
 * removes the device related signal filter from dbus
 *
 * See the device-api.txt in Bluez 4.x
 *
 *
 * @returns 0 on success, <0 otherwise.
 */
static int32_t _xb4_device_remove_signal_filter(void)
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

        for (i=0;i<XB4_NUM_OF_DEVICE_SIGNAL;i++)
        {
            ret_val = xb4_manager_format_rule(
                                signal_rule,
                                XB4_MANAGER_WORKING_BUFFER_SIZE,
                                &f_xb4_device_signal[i]);

            XBT_D_INFO(("Device Rule: %s", signal_rule));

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
                    _xb4_device_signal_handler,
                    NULL);

    }while (0);

    if (signal_rule != NULL)
    {
        xbth_free (signal_rule);
    }

    return ret_val;
}


/**
 * retrives the remote device properties through bleuz
 *
 * dict GetProperties()
 * See the device-api.txt in Bluez 4.x
 *
 * @param obj_path device path.
 * @returns #DBusMessage on success, #NULL otherwise.
 */
DBusMessage *xb4_device_get_properties(char *obj_path)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message;

    do
    {
        dbus_error_init(&err);

        /* create Message GetProperties */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            obj_path,
                            XB4_DEVICE_INTEFACE,
                            XB4_DEVICE_METHOD_GET_PROPERTIES);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_DEVICE_INTEFACE, XB4_DEVICE_METHOD_GET_PROPERTIES));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_DEVICE_INTEFACE, XB4_DEVICE_METHOD_GET_PROPERTIES));

        /* Send message and wait for the response */
        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);


        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s", err.message));
        }

        dbus_error_free(&err);

        dbus_message_unref(message);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_DEVICE_INTEFACE, XB4_DEVICE_METHOD_GET_PROPERTIES));
            break;
        }

    }while(0);

    return reply;
}

/**
 * changes the remote device property
 *
 * void SetProperty(string name, variant value)
 * See the device-api.txt in Bluez 4.x
 *
 * @param device remote device instance.
 * @param property remote device property.
 * @param val property value
 * @returns 0 on success, <0 otherwise.
 */
int32_t  xb4_device_set_property(XB4_DEVICE *device, XBT_REMOTE_DEV_PROPERTY property, XBT_PROPERTY_VAL val)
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
            case XBT_REMOTE_DEV_PROPERTY_FRIENDLY_NAME:
                prop_name   = "Alias";
                prop_type   = DBUS_TYPE_STRING_AS_STRING;
                break;

            case XBT_REMOTE_DEV_PROPERTY_TRUSTED:
                prop_name   = "Trusted";
                prop_type   = DBUS_TYPE_BOOLEAN_AS_STRING;
                break;

            case XBT_REMOTE_DEV_PROPERTY_BLOCKED:
                prop_name   = "Blocked";
                prop_type   = DBUS_TYPE_BOOLEAN_AS_STRING;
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
                            device->obj_path,
                            XB4_DEVICE_INTEFACE,
                            XB4_DEVICE_METHOD_SET_PROPERTY);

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

        XBT_D_INFO(("Invoking %s:%s(%s)",XB4_DEVICE_INTEFACE, XB4_DEVICE_METHOD_SET_PROPERTY, prop_name));

        reply = dbus_connection_send_with_reply_and_block(
                    xb4_dbus_connection(),
                    msg,
                    XB4_DBUS_DEFAULT_WAIT_TIME,
                    &err);

        dbus_message_unref(msg);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s(%s) got null reply",XB4_DEVICE_INTEFACE, XB4_DEVICE_METHOD_SET_PROPERTY, prop_name));
        }

        if (dbus_error_is_set(&err)== TRUE)
        {
            XBT_D_INFO(("%s:%s(%s) failed %s",XB4_DEVICE_INTEFACE, XB4_DEVICE_METHOD_SET_PROPERTY, prop_name,err.message));
        }
        else
        {
            ret_val = 0;
            XBT_D_INFO(("%s:%s(%s) Succeed",XB4_DEVICE_INTEFACE, XB4_DEVICE_METHOD_SET_PROPERTY, prop_name));
        }

        dbus_error_free(&err);

    }while (0);

    if (reply)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

int32_t xb4_start_devices(void)
{
    int32_t ret_val = -1;

    do
    {
        ret_val = _xb4_device_set_signal_filter();

    }while(0);

    return ret_val;
}

int32_t xb4_stop_devices(void)
{
    int32_t ret_val = -1;

    do
    {
        ret_val = _xb4_device_remove_signal_filter();

    }while(0);

    return ret_val;
}



static DBusHandlerResult _xb4_dh_property_changed(DBusConnection *conn,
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

            if (strcmp(property, "Paired") ==0)
            {
                xb4_agent_device_paired(path);
            }
        }
        else
        {
            XBT_D_WARN(("Property as null"));
        }
        result = DBUS_HANDLER_RESULT_HANDLED;

    }while (0);


    return result;
}


static DBusHandlerResult _xb4_dh_disconnect_requested(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;
    /* Do Nothing */
    return result;
}

static DBusHandlerResult _xb4_dh_node_created(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;
    /* Do Nothing */
    return result;
}

static DBusHandlerResult _xb4_dh_node_removed(DBusConnection *conn,
                        DBusMessage *msg,void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;
    /* Do Nothing */
    return result;
}

