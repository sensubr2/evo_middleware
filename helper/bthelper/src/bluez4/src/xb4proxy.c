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
#include "xb4proxy.h"


static DBusHandlerResult _xb4_spmh_proxy_created(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static DBusHandlerResult _xb4_spmh_proxy_removed(DBusConnection *conn,
                        DBusMessage *msg, void *data);

static XB4_SIGNAL_INFO  f_xb4_serial_proxy_signal[XB4_NUM_OF_SERIAL_PROXY_MANAGER_SIGNAL] =
{
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_SERIAL_PROXY_MANAGER_INTEFACE,
        .member = XB4_SERIAL_PROXY_MANAGER_SIGNAL_PROXY_CREATED,
        .arg0 = NULL,
        .signal_handler = _xb4_spmh_proxy_created
    },
    /**/
    {
        .sender = XB4_SERVICE_NAME,
        .obj_path = NULL,
        .iface = XB4_SERIAL_PROXY_MANAGER_INTEFACE,
        .member = XB4_SERIAL_PROXY_MANAGER_SIGNAL_PROXY_REMOVED,
        .arg0 = NULL,
        .signal_handler = _xb4_spmh_proxy_removed
    }
};

/**
 * handles the signal BlueZ Serial Proxy Manager Proxy Created
 *
 * ProxyCreated(string path)
 *
 * See the serial-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_spmh_proxy_created(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;

    return result;
}

/**
 * handles the signal BlueZ Serial Proxy Manager Proxy Removed
 *
 * ProxyRemoved(string path)
 *
 * See the serial-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_spmh_proxy_removed(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult result = DBUS_HANDLER_RESULT_HANDLED;



    return result;
}

/**
 * dispatches serial proxy manager related signals
 *
 *
 * See the serial-api.txt in Bluez 4.x
 *
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the signal.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_serial_signal_handler(DBusConnection *conn,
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
        for (i=0;i<XB4_NUM_OF_SERIAL_PROXY_MANAGER_SIGNAL;i++)
        {
            if ((strcmp(f_xb4_serial_proxy_signal[i].member, method) == 0) &&
                (strcmp(f_xb4_serial_proxy_signal[i].iface, iface) == 0))
            {
                result = f_xb4_serial_proxy_signal[i].signal_handler(conn, msg,data);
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

int32_t xb4_serial_proxy_create_proxy(XB4_ADAPTER *adapter, char *pattern, char *addr, char *obj_path, int32_t path_len)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message;
    int32_t ret_val = -1;
    char *object_path;

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_SERIAL_PROXY_MANAGER_INTEFACE,
                            XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY));
            break;
        }


        if (dbus_message_append_args(
                    message,
                    DBUS_TYPE_STRING,
                    &pattern,
                    DBUS_TYPE_STRING,
                    &addr,
                    DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_WARN(("%s:%s failed to set Arg", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s(%s, %s)", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY, pattern, addr));


        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);


        dbus_message_unref(message);

        if (dbus_error_is_set(&err))
        {
            if (dbus_error_has_name(&err, Xb4_MANAGER_ERROR_ALREADY_EXISTS) == FALSE)
            {
                XBT_D_WARN(("%s:%s () returns %s", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY, err.message));
                dbus_error_free(&err);
                break;
            }
        }

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY));
            break;
        }


        if (dbus_message_get_args(reply, NULL,
                        DBUS_TYPE_STRING, &object_path,
                        DBUS_TYPE_INVALID) == FALSE)
        {
            break;
        }

        if (object_path != NULL)
        {
            strncpy (obj_path, object_path, path_len);
            obj_path[path_len-1] = 0;
            ret_val = 0;
        }


    }while(0);


    if (reply !=NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}


int32_t xb4_serial_proxy_remove_proxy(XB4_ADAPTER *adapter, char *obj_path)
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
                            XB4_SERIAL_PROXY_MANAGER_INTEFACE,
                            XB4_SERIAL_PROXY_MANAGER_METHOD_CREATE_PROXY);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_REMOVE_PROXY));
            break;
        }


        if (dbus_message_append_args(
                    message,
                    DBUS_TYPE_STRING,
                    &obj_path,
                    DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_WARN(("%s:%s failed to set Arg", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_REMOVE_PROXY));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_REMOVE_PROXY));


        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_REMOVE_PROXY));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s:%s () returns %s", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_REMOVE_PROXY, err.message));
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

DBusMessage* xb4_serial_proxy_list_proxies(XB4_ADAPTER *adapter)
{
    DBusMessage *reply = NULL;
    DBusMessage *message = NULL;
    DBusError err;


    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            adapter->obj_path,
                            XB4_SERIAL_PROXY_MANAGER_INTEFACE,
                            XB4_SERIAL_PROXY_MANAGER_METHOD_LIST_PROXIES);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_LIST_PROXIES));
            break;
        }



        XBT_D_INFO(("Invoking %s:%s()", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_LIST_PROXIES));


        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);



        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s:%s () returns %s", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_LIST_PROXIES, err.message));
            dbus_error_free(&err);
            break;
        }

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_MANAGER_METHOD_LIST_PROXIES));
            break;
        }


    }while(0);

    if (message != NULL)
    {
        dbus_message_unref(message);
    }

    return reply;
}

int32_t xb4_serial_proxy_enable(char *obj_path)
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
                            obj_path,
                            XB4_SERIAL_PROXY_INTEFACE,
                            XB4_SERIAL_PROXY_METHOD_ENABLE);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_ENABLE));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_ENABLE));


        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s:%s () returns %s", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_ENABLE, err.message));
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


int32_t xb4_serial_proxy_disable(char *obj_path)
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
                            obj_path,
                            XB4_SERIAL_PROXY_INTEFACE,
                            XB4_SERIAL_PROXY_METHOD_DISABLE);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_DISABLE));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_DISABLE));


        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_DISABLE));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s:%s () returns %s", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_DISABLE, err.message));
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


int32_t xb4_serial_proxy_get_info(char *obj_path, XBT_SERIAL_PROXY_SERVER_INFO *info)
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
                            obj_path,
                            XB4_SERIAL_PROXY_INTEFACE,
                            XB4_SERIAL_PROXY_METHOD_GET_INFO);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_GET_INFO));
            break;
        }


        XBT_D_INFO(("Invoking %s:%s()", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_GET_INFO));


        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_GET_INFO));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s:%s () returns %s", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_GET_INFO, err.message));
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


int32_t xb4_serial_proxy_set_params(char *obj_path, XBT_SERIAL_PARAMETERS *param)
{
    DBusError err;
    DBusMessage *reply = NULL;
    DBusMessage *message;
    int32_t ret_val = -1;
    char bit_rate[20];

    char *pairities[]= {"none", "even", "odd", "mark"};

    do
    {
        dbus_error_init(&err);

        /* Get the default adapter */
        message = dbus_message_new_method_call(
                            XB4_SERVICE_NAME,
                            obj_path,
                            XB4_SERIAL_PROXY_INTEFACE,
                            XB4_SERIAL_PROXY_METHOD_SET_SERIAL_PARAMETERS);
        if (message == NULL)
        {
            XBT_D_WARN(("%s:%s failed", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_SET_SERIAL_PARAMETERS));
            break;
        }

        snprintf (bit_rate, 20, param->bit_rate);

        if (param->pairity > XBT_SERIAL_PAIRITY_MARK)
        {
            param->pairity = XBT_SERIAL_PAIRITY_NONE;
        }

        if (dbus_message_append_args(
                    message,
                    DBUS_TYPE_STRING,
                    &bit_rate,
                    DBUS_TYPE_BYTE,
                    &param->data_bits,
                    DBUS_TYPE_BYTE,
                    &param->stop_bits,
                    DBUS_TYPE_STRING,
                    &pairities[param->pairity],
                    DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_WARN(("%s:%s failed to set Arg", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_SET_SERIAL_PARAMETERS));
            break;
        }

        XBT_D_INFO(("Invoking %s:%s()", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_SET_SERIAL_PARAMETERS));


        reply = dbus_connection_send_with_reply_and_block(
                                xb4_dbus_connection(),
                                message,
                                XB4_DBUS_DEFAULT_WAIT_TIME,
                                &err);

        if (reply==NULL)
        {
            XBT_D_WARN(("%s:%s response null", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_SET_SERIAL_PARAMETERS));
        }

        if (dbus_error_is_set(&err))
        {
            XBT_D_WARN(("%s:%s () returns %s", XB4_SERIAL_PROXY_MANAGER_INTEFACE, XB4_SERIAL_PROXY_METHOD_SET_SERIAL_PARAMETERS, err.message));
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

