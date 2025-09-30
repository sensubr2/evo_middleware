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

#define XB4_AGENT_ID_MARKER         (0x1000)
#define XB4_AGENT_TOKEN_START       (0x11)
#define XB4_AGENT_TOKEN_END         (0x3F)

#define XB4_AGENT_OP_ID_MARKER      (0x8000)
#define XB4_AGENT_OP_TOKEN_START    (0x81)
#define XB4_AGENT_OP_TOKEN_END      (0x210)

typedef struct tag_xb4_agent_operation_handle
{
    XBT_REQUEST request;

    DBusConnection *conn;
    DBusMessage *msg;
    uint32_t    agent_id;
    uint32_t    op_id;
    XB4_DEVICE *device;
    struct tag_xb4_agent_operation_handle *next;

}XB4_AGENT_OPERATION_HANDLE;


typedef struct tag_xb4_agent_adapter
{
    char    iface[XBT_DEVICE_INTERFACE_NAME_LENGTH];
    char    obj_path[XB4_MANAGER_OBJECT_PATH_MAX_LENGTH];
    XB4_AGENT_TYPE  type;
    uint32_t    id;
    struct tag_xb4_agent_adapter *next;

}XB4_AGENT_HANDLE;

typedef struct tag_xb4_agent
{
    DBusConnection   *conn;
    DBusObjectPathVTable v_table;
    XB4_AGENT_OPERATION_HANDLE *ops_list;
    XB4_AGENT_HANDLE   *agent_list;
    uint32_t        agent_token;
    uint32_t        ops_token;
}XB4_AGENT;


static pthread_mutex_t f_xb4_agent_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t f_xb4_agent_op_mutex = PTHREAD_MUTEX_INITIALIZER;

static XB4_AGENT f_xb4_agent;

const char *g_agent_service_xml =
DBUS_INTROSPECT_1_0_XML_DOCTYPE_DECL_NODE
"<node>\n"
"\t<interface name=\"org.freedesktop.DBus.Introspectable\">\n"
"\t\t<method name=\"Introspect\">\n"
"\t\t\t<arg name=\"data\" direction=\"out\" type=\"s\"/>\n"
"\t\t</method>\n"
"\t</interface>\n"
"\t<interface name=\"org.bluez.Agent\">\n"
"\t\t<method name=\"Release\">\n"
"\t\t</method>\n"
"\t\t<method name=\"RequestPinCode\">\n"
"\t\t\t<arg type=\"s\" direction=\"out\"/>\n"
"\t\t\t<arg name=\"device\" type=\"o\" direction=\"in\"/>\n"
"\t\t</method>\n"
"\t\t<method name=\"RequestPasskey\">\n"
"\t\t\t<arg type=\"u\" direction=\"out\"/>\n"
"\t\t\t<arg name=\"device\" type=\"o\" direction=\"in\"/>\n"
"\t\t</method>\n"
"\t\t<method name=\"DisplayPasskey\">\n"
"\t\t\t<arg type=\"u\" direction=\"out\"/>\n"
"\t\t\t<arg name=\"device\" type=\"o\" direction=\"in\"/>\n"
"\t\t\t<arg name=\"passkey\" type=\"u\" direction=\"in\"/>\n"
"\t\t\t<arg name=\"entered\" type=\"y\" direction=\"in\"/>\n"
"\t\t</method>\n"
"\t\t<method name=\"DisplayPinCode\">\n"
"\t\t\t<arg type=\"s\" direction=\"out\"/>\n"
"\t\t\t<arg name=\"device\" type=\"o\" direction=\"in\"/>\n"
"\t\t\t<arg name=\"pincode\" type=\"s\" direction=\"in\"/>\n"
"\t\t</method>\n"
"\t\t<method name=\"RequestConfirmation\">\n"
"\t\t\t<arg type=\"s\" direction=\"out\"/>\n"
"\t\t\t<arg name=\"device\" type=\"o\" direction=\"in\"/>\n"
"\t\t\t<arg name=\"passkey\" type=\"u\" direction=\"in\"/>\n"
"\t\t</method>\n"
"\t\t<method name=\"Authorize\">\n"
"\t\t\t<arg name=\"device\" type=\"o\" direction=\"in\"/>\n"
"\t\t\t<arg name=\"uuid\" type=\"s\" direction=\"in\"/>\n"
"\t\t</method>\n"
"\t\t<method name=\"ConfirmModeChange\">\n"
"\t\t\t<arg name=\"mode\" type=\"s\" direction=\"in\"/>\n"
"\t\t</method>\n"
"\t\t<method name=\"Cancel\">\n"
"\t\t</method>\n"
"\t</interface>\n"
"</node>\n";

static DBusHandlerResult _xb4_agent_message_handler_cb(DBusConnection *conn,
                        DBusMessage *msg, void *data);


static void _xb4_agent_unregister_cb(DBusConnection *connection, void *user_data);

static DBusHandlerResult _xb4_agent_introspect(DBusConnection *conn, DBusMessage *msg);
static DBusHandlerResult _xb4_agent_process_request_pin_code(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_request_pass_key(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_display_pin_code(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_display_pass_key(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_confirmation_request(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_authorize_connection(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_cancel_request(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_release_agent(DBusConnection *conn, DBusMessage *msg,void *data);
static DBusHandlerResult _xb4_agent_process_mode_change(DBusConnection *conn, DBusMessage *msg,void *data);

static XB4_AGENT_HANDLE* _xb4_agent_create_agent_handle(XB4_AGENT_TYPE type, XB4_ADAPTER *adapter);
static void _xb4_agent_destroy_agent_handle(XB4_AGENT_HANDLE *h_agent);
static XB4_AGENT_OPERATION_HANDLE* _xb4_agent_create_op_handle(XBT_REQUEST req, DBusConnection *conn, DBusMessage *msg,void *data);
static void _xb4_agent_destroy_op_handle(XB4_AGENT_OPERATION_HANDLE *h_op);

static void _xb4_agent_add_agent_handle(XB4_AGENT_HANDLE *h_agent);
static void _xb4_agent_add_pending_op(XB4_AGENT_OPERATION_HANDLE *h_op);
static void _xb4_agent_remove_agent_handle(XB4_AGENT_HANDLE *h_agent);
static void _xb4_agent_remove_op(XB4_AGENT_OPERATION_HANDLE *h_op);

static XB4_AGENT_HANDLE *_xb4_agent_get_agent_handle(uint32_t agent_id);

static int32_t _xb4_agent_send_response(DBusConnection *conn, DBusMessage *msg, char * err, char *err_desc);

/**
 * generates a next token for a new agent
 *
 * @returns a valid token.
 */
static uint32_t _xb4_agent_get_free_agent_token(void)
{
    uint32_t token;

    if (f_xb4_agent.agent_token == XB4_AGENT_TOKEN_END)
    {
        f_xb4_agent.agent_token = XB4_AGENT_TOKEN_START;
    }

    token = f_xb4_agent.agent_token;
    ++f_xb4_agent.agent_token;

    XBT_D_INFO(("New Agent token %u", token));
    return token;
}

/**
 * generates a next token for a new agent operation/ user request
 *
 * @returns a valid token.
 */
static uint32_t _xb4_agent_get_free_ops_token(void)
{
    uint32_t token;

    if (f_xb4_agent.ops_token == XB4_AGENT_OP_TOKEN_END)
    {
        f_xb4_agent.ops_token = XB4_AGENT_OP_TOKEN_START;
    }

    token = f_xb4_agent.ops_token;
    ++f_xb4_agent.ops_token;

    XBT_D_INFO(("New Operation token %u", token));
    return token;
}

#if 0
static void _xb4_agent_add_agent_handle(XB4_AGENT_HANDLE *h_agent)
{
    if (h_agent)
    {
        pthread_mutex_lock(&f_xb4_agent_mutex);

        h_agent->next = f_xb4_agent.agent_list;
        f_xb4_agent.agent_list = h_agent;

        pthread_mutex_unlock(&f_xb4_agent_mutex);
        XBT_D_INFO(("new Agent Handle %p Added", h_agent));
    }
}
#endif

/**
 * Locates a agent handle by agent id.
 *
 * @returns #XB4_AGENT_HANDLE on success, #NULL otherwise.
 */
static XB4_AGENT_HANDLE *_xb4_agent_get_agent_handle(uint32_t agent_id)
{
    XB4_AGENT_HANDLE *temp;
    XB4_AGENT_HANDLE *agent = NULL;

    /* Its caller responsibility to lock the mutex.*/
    temp = f_xb4_agent.agent_list;

    while (temp != NULL)
    {
        if (temp->id == agent_id)
        {
            agent = temp;
            break;
        }
    }

    return agent;
}

/**
 * Locates a agent operation handle by agent id.
 *
 * @returns #XB4_AGENT_OPERATION_HANDLE on success, #NULL otherwise.
 */
static XB4_AGENT_OPERATION_HANDLE *_xb4_agent_get_op_handle(uint32_t agent_id)
{
    XB4_AGENT_OPERATION_HANDLE *temp;
    XB4_AGENT_OPERATION_HANDLE *op = NULL;

    /* Its caller responsibility to lock the mutex.*/
    temp = f_xb4_agent.ops_list;
    while (temp != NULL)
    {
        if (temp->agent_id == agent_id)
        {
            op = temp;
            break;
        }
    }

    return op;
}

/**
 * Addes an agent to the list of agents.
 * @param h_agent agent handle
 *
 */
static void _xb4_agent_add_agent_handle(XB4_AGENT_HANDLE *h_agent)
{
    if (h_agent)
    {
        pthread_mutex_lock(&f_xb4_agent_mutex);

        h_agent->next = f_xb4_agent.agent_list;
        f_xb4_agent.agent_list = h_agent;

        pthread_mutex_unlock(&f_xb4_agent_mutex);
        XBT_D_INFO(("New Agent Handle %p Added", h_agent));
        XBT_D_INFO(("+Agent {.id = 0x%X, .iface = %s, .path = %s, .type = %u}",
                    h_agent->id,
                    h_agent->iface,
                    h_agent->obj_path,
                    h_agent->type));
    }
}

/**
 * Addes an agent operation to the list of agent operation.
 * @param h_agent agent handle
 *
 */
static void _xb4_agent_add_pending_op(XB4_AGENT_OPERATION_HANDLE *h_op)
{
    if (h_op)
    {
        pthread_mutex_lock(&f_xb4_agent_op_mutex);

        h_op->next = f_xb4_agent.ops_list;
        f_xb4_agent.ops_list = h_op;

        pthread_mutex_unlock(&f_xb4_agent_op_mutex);
        XBT_D_INFO(("new Agent Operation %p Added", h_op));

        XBT_D_INFO(("+OP {.Agent = 0x%X, .op_id = 0x%X, .request = %u}",
                    h_op->agent_id,
                    h_op->op_id,
                    h_op->request));

    }
}

/**
 * removes an agent handle from the agent list
 * @param h_agent agent handle
 *
 */
static void _xb4_agent_remove_agent_handle(XB4_AGENT_HANDLE *h_agent)
{
    XB4_AGENT_HANDLE *curr;

    if (h_agent)
    {
        pthread_mutex_lock(&f_xb4_agent_mutex);

        if (f_xb4_agent.agent_list == h_agent)
        {
            f_xb4_agent.agent_list = f_xb4_agent.agent_list->next;
            XBT_D_INFO(("Agent Handle getting %p removed", h_agent));
            XBT_D_INFO(("-Agent {.id = 0x%X, .iface = %s, .path = %s, .type = %u}",
                        h_agent->id,
                        h_agent->iface,
                        h_agent->obj_path,
                        h_agent->type));
        }
        else
        {
            curr = f_xb4_agent.agent_list;

            while (curr->next != NULL)
            {
                if (curr->next == h_agent)
                {
                    curr->next = curr->next->next;
                    XBT_D_INFO(("Agent Handle getting %p removed", h_agent));
                    XBT_D_INFO(("-Agent {.id = 0x%X, .iface = %s, .path = %s, .type = %u}",
                                h_agent->id,
                                h_agent->iface,
                                h_agent->obj_path,
                                h_agent->type));
                }
            }
        }

        pthread_mutex_unlock(&f_xb4_agent_mutex);
    }
}

/**
 * removes an agent operation handle from the agent operations list
 * @param h_op agent operation handle
 *
 */
static void _xb4_agent_remove_op(XB4_AGENT_OPERATION_HANDLE *h_op)
{
    XB4_AGENT_OPERATION_HANDLE *curr;

    if (h_op)
    {
        pthread_mutex_lock(&f_xb4_agent_op_mutex);

        if (f_xb4_agent.ops_list == h_op)
        {
            f_xb4_agent.ops_list = f_xb4_agent.ops_list->next;
            XBT_D_INFO(("Agent Operation getting %p removed", h_op));
            XBT_D_INFO(("-OP {.Agent = 0x%X, .op_id = 0x%X, .request = %u}",
                        h_op->agent_id,
                        h_op->op_id,
                        h_op->request));
        }
        else
        {
            curr = f_xb4_agent.ops_list;

            while (curr->next != NULL)
            {
                if (curr->next == h_op)
                {
                    curr->next = curr->next->next;
                    XBT_D_INFO(("Agent Operation getting %p removed", h_op));
                    XBT_D_INFO(("-OP {.Agent = 0x%X, .op_id = 0x%X, .request = %u}",
                                h_op->agent_id,
                                h_op->op_id,
                                h_op->request));
                }
            }
        }

        pthread_mutex_unlock(&f_xb4_agent_op_mutex);
    }
}

/**
 * finds an agent operation handle by agent id.
 * @param agent_id id of the agent
 * @return #XB4_AGENT_OPERATION_HANDLE on success, #NULL on error
 */
static XB4_AGENT_OPERATION_HANDLE *_xb4_agent_find_op_by_agent(uint32_t agent_id)
{
    XB4_AGENT_OPERATION_HANDLE *curr;
    XB4_AGENT_OPERATION_HANDLE *h_op = NULL;

    pthread_mutex_lock(&f_xb4_agent_op_mutex);

    curr = f_xb4_agent.ops_list;

    while (curr != NULL)
    {
        if (curr->agent_id == agent_id)
        {
            h_op = curr;
            break;
        }
    }

    pthread_mutex_unlock(&f_xb4_agent_op_mutex);
    return h_op;
}


/**
 * finds an agent operation handle by agent id.
 * @param agent_id id of the agent
 * @return #XB4_AGENT_OPERATION_HANDLE on success, #NULL on error
 */
static XB4_AGENT_OPERATION_HANDLE *_xb4_agent_find_op_by_dev_path(char *dev_path)
{
    XB4_AGENT_OPERATION_HANDLE *curr;
    XB4_AGENT_OPERATION_HANDLE *h_op = NULL;

    pthread_mutex_lock(&f_xb4_agent_op_mutex);

    curr = f_xb4_agent.ops_list;

    while (curr != NULL)
    {
        if (strcmp(curr->device->obj_path, dev_path)==0)
        {
            h_op = curr;
            break;
        }
    }

    pthread_mutex_unlock(&f_xb4_agent_op_mutex);
    return h_op;
}


/**
 * finds an agent operation handle by agent operation id.
 * @param agent_id id of the agent
 * @return #XB4_AGENT_OPERATION_HANDLE on success, #NULL on error
 */
static XB4_AGENT_OPERATION_HANDLE *_xb4_agent_find_op_by_id(uint32_t op_id)
{
    XB4_AGENT_OPERATION_HANDLE *curr;
    XB4_AGENT_OPERATION_HANDLE *h_op = NULL;

    pthread_mutex_lock(&f_xb4_agent_op_mutex);

    curr = f_xb4_agent.ops_list;

    while (curr != NULL)
    {
        if (curr->op_id == op_id)
        {
            h_op = curr;
            break;
        }
    }

    pthread_mutex_unlock(&f_xb4_agent_op_mutex);
    return h_op;
}

/**
 * agent message handler.
 * dispatches all agent releated bluetooth daemon requests
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_message_handler_cb(DBusConnection *conn,
                        DBusMessage *msg, void *data)
{
    DBusHandlerResult   reply = DBUS_HANDLER_RESULT_NOT_YET_HANDLED;

    const char *method = dbus_message_get_member(msg);
    const char *iface = dbus_message_get_interface(msg);

    XBT_D_INFO(("Agent Processing request %s:%s() iface %s",
            (iface)?iface:"null",
            (method)?method:"null",
            (data)?data:"null"));

    if ((method != NULL) && (iface != NULL) && (data != NULL))
    {
        if ((strcmp(XB4_DBUS_METHOD_INTROSPECT, method) == 0) &&
            (strcmp(DBUS_INTERFACE_INTROSPECTABLE, iface) == 0))
        {
            reply = _xb4_agent_introspect(conn, msg);
        }
        else if (strcmp(XB4_AGENT_INTERFACE, iface) == 0)
        {
            if (strcmp(XB4_AGENT_METHOD_REQUEST_PIN_CODE, method) == 0)
            {
                reply = _xb4_agent_process_request_pin_code(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_REQUEST_PASS_KEY, method) == 0)
            {
                reply = _xb4_agent_process_request_pass_key(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_DISPLAY_PASS_KEY, method) == 0)
            {
                reply = _xb4_agent_process_display_pass_key(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_DISPLAY_PIN_CODE, method) == 0)
            {
                reply = _xb4_agent_process_display_pin_code(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_REQUEST_CONFIRMATION, method) == 0)
            {
                reply = _xb4_agent_process_confirmation_request(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_AUTHORIZE, method) == 0)
            {
                reply = _xb4_agent_process_authorize_connection(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_CONFIRM_MODE_CHANGE, method) == 0)
            {
                reply = _xb4_agent_process_mode_change(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_CANCEL, method) == 0)
            {
                reply = _xb4_agent_process_cancel_request(conn, msg, data);
            }
            else if (strcmp(XB4_AGENT_METHOD_RELEASE, method) == 0)
            {
                reply = _xb4_agent_process_release_agent(conn, msg, data);
            }
            else
            {
                XBT_D_WARN(("Unexpected"));
            }
        }
    }

    return reply;
}

/**
 * destroys the agent
 * @param connection dbus connection id
 * @param user_data user data
 * @return #XB4_AGENT_OPERATION_HANDLE on success, #NULL on error
 */
static void _xb4_agent_unregister_cb(DBusConnection *connection, void *user_data)
{
    /* user_data should never be reffered by anyone after this. */
    XBT_D_INFO(("Unregistering Agent"));

    _xb4_agent_remove_agent_handle(user_data);
    _xb4_agent_destroy_agent_handle(user_data);
}

/**
 * introspects the agent messages.
 * passes the agent interfaces in an xml format back to dbus
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_introspect(DBusConnection *conn, DBusMessage *msg)
{
    DBusMessage *reply;

    DBusHandlerResult result = DBUS_HANDLER_RESULT_NEED_MEMORY;

    XBT_D_INFO(("Agent Interface under Introspect"));

    do
    {
        reply = dbus_message_new_method_return(msg);

        if (reply == NULL)
        {
            XBT_D_FATAL(("Cant Create Message Need more Memory"));
            break;
        }

        if (dbus_message_append_args(reply,
                DBUS_TYPE_STRING, &g_agent_service_xml,
                DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_FATAL(("Adding Arguments failed"));
            break;
        }

        if (dbus_connection_send(conn, reply, NULL)==FALSE)
        {
            XBT_D_FATAL(("Replying to Introspect Failed"));
            break;
        }

        result = DBUS_HANDLER_RESULT_HANDLED;
        XBT_D_INFO(("Agent Interface Introspect Succeed"));

    }while (0);

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return result;
}

/**
 * sends the user response to bluetooth daemon.
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param err valid error on failures and #NULL on success.
 * @param err_desc description of valid error.
 * @returns 0 on success, <0 otherwise.
 */
static int32_t _xb4_agent_send_response(DBusConnection *conn, DBusMessage *msg, char *err, char *err_desc)
{
    DBusMessage *reply;

    int32_t ret_val = -1;

    XBT_D_INFO(("Agent Sending response"));

    do
    {
        if (err == NULL)
        {
            reply = dbus_message_new_method_return(msg);
        }
        else
        {
            reply = dbus_message_new_error(
                                msg,
                                err,
                                err_desc);
        }

        if (reply == NULL)
        {
            XBT_D_FATAL(("Cant Create Message Need more Memory"));
            break;
        }

        if (dbus_connection_send(conn, reply, NULL)==FALSE)
        {
            XBT_D_FATAL(("Sending reply Failed"));
            break;
        }

        ret_val = 0;
        XBT_D_INFO(("Sending Reply Succeed"));

    }while (0);

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * starts the agent service
 * @returns 0 on success, <0 otherwise.
 */
static int32_t _xb4_start_agent_service(void)
{
    int32_t ret_val = -1;

    f_xb4_agent.conn = dbus_connection_ref(xb4_dbus_connection());

    do
    {
        if (f_xb4_agent.conn == NULL)
        {
            XBT_D_FATAL(("Setting Agent Service Failed"));
            break;
        }

        XBT_D_INFO(("Agent Started"));
        ret_val = 0;

    }while(0);

    return ret_val;
}

/**
 * starts the agent service
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_agent_get_obj_path(uint32_t agent_id, char *agent_path, int32_t len)
{
    XB4_AGENT_HANDLE *h_agent;
    int32_t ret_val = -1;
    pthread_mutex_lock(&f_xb4_agent_mutex);

    h_agent = _xb4_agent_get_agent_handle(agent_id);

    if (h_agent != NULL)
    {
        strncpy(agent_path, h_agent->obj_path, len);
        agent_path[len-1] = 0;
        ret_val = 0;
    }

    pthread_mutex_unlock(&f_xb4_agent_mutex);
    return ret_val;
}

/**
 * creates a new agent handle
 * @param  type type of the agent to create
 * @param adapter adapter for which the agent is needed
 *
 * @returns #XB4_AGENT_HANDLE on success, #NULL otherwise.
 */
static XB4_AGENT_HANDLE* _xb4_agent_create_agent_handle(XB4_AGENT_TYPE type, XB4_ADAPTER *adapter)
{
    XB4_AGENT_HANDLE *h_agent = NULL;
    uint32_t    token_num;

    h_agent = (XB4_AGENT_HANDLE *)xbth_malloc (sizeof(XB4_AGENT_HANDLE));

    if (h_agent != NULL)
    {
        strncpy(&h_agent->iface[0], adapter->iface_name, XBT_DEVICE_INTERFACE_NAME_LENGTH);
        h_agent->iface[XBT_DEVICE_INTERFACE_NAME_LENGTH-1] = 0;
        h_agent->type = type;

        token_num = _xb4_agent_get_free_agent_token();
        h_agent->id = (XB4_AGENT_ID_MARKER | token_num);

        switch (type)
        {
            case XB4_AGENT_TYPE_ADAPTER:
                snprintf(h_agent->obj_path,
                        XB4_MANAGER_OBJECT_PATH_MAX_LENGTH,
                        "%s/%s/%d/%d",
                        XB4_AGENT_OBJ_PATH_PREFIX,
                        adapter->iface_name,
                        token_num,
                        getpid());
                break;

            default:
            case XB4_AGENT_TYPE_PAIRING:
                snprintf(h_agent->obj_path,
                        XB4_MANAGER_OBJECT_PATH_MAX_LENGTH,
                        "%s/%s/ops_%d/%d",
                        XB4_AGENT_OBJ_PATH_PREFIX,
                        adapter->iface_name,
                        token_num,
                        getpid());
                break;
        }
    }
    else
    {
        XBT_D_FATAL(("Malloc(%u) Failed", sizeof (XB4_AGENT_HANDLE)));
    }

    return h_agent;
}

/**
 * destroys an agent handle
 * @param  h_agent agent handle
 *
 */
static void _xb4_agent_destroy_agent_handle(XB4_AGENT_HANDLE *h_agent)
{
    xbth_free(h_agent);
}

/**
 * creates an agent operation/request handle
 * @param  req agent request
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @return #XB4_AGENT_OPERATION_HANDLE on success, #NULL otherwise
 */
static XB4_AGENT_OPERATION_HANDLE* _xb4_agent_create_op_handle(XBT_REQUEST req, DBusConnection *conn, DBusMessage *msg,void *data)
{
    XB4_AGENT_HANDLE *h_agent = data;
    XB4_AGENT_OPERATION_HANDLE *h_op;
    uint32_t    token_num;

    h_op = (XB4_AGENT_OPERATION_HANDLE *) xbth_malloc(sizeof(XB4_AGENT_OPERATION_HANDLE));

    if (h_op != NULL)
    {
        h_op->device = NULL;
        h_op->request = req;
        h_op->conn = dbus_connection_ref(conn);
        h_op->msg = dbus_message_ref(msg);

        h_op->agent_id = h_agent->id;
        token_num = _xb4_agent_get_free_ops_token();
        h_op->op_id = (XB4_AGENT_OP_ID_MARKER | token_num);
    }
    else
    {
        XBT_D_FATAL(("Malloc(%u) Failed", sizeof (XB4_AGENT_OPERATION_HANDLE)));
    }

    return h_op;
}

/**
 * detroys an agent operation/request handle
 * @param  h_op agent request/operation handle
 */
static void _xb4_agent_destroy_op_handle(XB4_AGENT_OPERATION_HANDLE *h_op)
{
    if (h_op != NULL)
    {
        if (h_op->device != NULL)
        {
            xb4_device_unref(h_op->device);
        }
        dbus_connection_unref(h_op->conn);
        dbus_message_ref(h_op->msg);
        xbth_free(h_op);
    }
}

/**
 * detroys all agent operation/request handle
 * @param  agent_id agent id
 */
static void _xb4_agent_destroy_all_ops(XB4_AGENT_HANDLE *h_agent)
{
    XB4_AGENT_OPERATION_HANDLE *curr;
    XB4_AGENT_OPERATION_HANDLE *prev;
    XB4_AGENT_OPERATION_HANDLE *temp;
    XBT_EVENT event;
    XBT_EV_PAIRING_STATUS_PAYLOAD pl;

    pthread_mutex_lock(&f_xb4_agent_op_mutex);
    curr = f_xb4_agent.ops_list;
    prev = NULL;

    while (curr != NULL)
    {
        if (curr->agent_id == h_agent->id)
        {
            if ((curr->request != XBT_REQUEST_CONNECTION_AUTHORIZATION)
                &&(curr->request != XBT_REQUEST_MODE_CHANGE_CONFIRMATION))
            {
                event.event_id = XBT_EVENT_DEVICE_PAIRING_STATUS;
                event.payload = &pl;
                event.payload_len = sizeof(XBT_EV_PAIRING_STATUS_PAYLOAD);

                strcpy(pl.if_name, h_agent->iface);
                pl.status = XBT_PAIRING_STATUS_SUCCEED;
                pl.pairing_req_id = h_agent->id;
                pl.request_id = curr->op_id;

                XBT_D_INFO(("Sending Release Event for Op %u Agent %u", curr->op_id, h_agent->id));

                if (xbth_send_event(&event) !=0)
                {
                    XBT_D_WARN(("Sending Pairing Event failed"));
                }
            }

            temp = curr;

            if (prev == NULL)
            {
                f_xb4_agent.ops_list = f_xb4_agent.ops_list->next;
                curr = f_xb4_agent.ops_list;
            }
            else
            {
                prev->next = curr->next;
                prev = curr;
                curr = curr->next;
            }

            _xb4_agent_destroy_op_handle(temp);
        }
        else
        {
            prev = curr;
            curr = curr->next;
        }
    }

    pthread_mutex_unlock(&f_xb4_agent_op_mutex);
}

/**
 * adds a new agent with bluetooth daemon
 * @param  adapter adapter instanse
 * @param type agent type
 * @param[out] agent_id id of the agent for further use
 * @return 0 on success, <0 otherwise
 */
int32_t xb4_agent_add(XB4_ADAPTER *adapter, XB4_AGENT_TYPE type, uint32_t *agent_id)
{
    int32_t ret_val = -1;
    XB4_AGENT_HANDLE *h_agent = NULL;
    char agent_path[XB4_MANAGER_OBJECT_PATH_MAX_LENGTH];

    do
    {
        h_agent = _xb4_agent_create_agent_handle(type, adapter);

        if (h_agent == NULL)
        {
            break;
        }

        if (dbus_connection_register_object_path(
                            f_xb4_agent.conn,
                            h_agent->obj_path,
                            &f_xb4_agent.v_table,
                            h_agent) == FALSE)
        {
            XBT_D_FATAL(("Registering Agent obj path %s for %s failed", adapter->obj_path, adapter->iface_name));
            break;
        }

#if 0   /* Not sure do we need this? */
        if (dbus_connection_add_filter(
                    f_xb4_agent.conn,
                    _xb4_agent_message_handler_cb,
                    h_agent,
                    NULL /* NULL is deliberate */) == FALSE)
        {
            XBT_D_FATAL(("Adding Agent Filter %s for %s failed", adapter->obj_path, adapter->iface_name));
            break;
        }
#endif
        *agent_id = h_agent->id;
        _xb4_agent_add_agent_handle(h_agent);

        XBT_D_INFO(("Agent %s for %s Registered", adapter->obj_path, adapter->iface_name));
        ret_val = 0;

    }while (0);


    if ((ret_val != 0) &&(h_agent != NULL))
    {
        _xb4_agent_destroy_agent_handle(h_agent);
    }

    return ret_val;
}

/**
 * remove the agent from bluetooth daemon
 * @param  agent_id id of the agent
 * @return 0 on success, <0 otherwise
 */
int32_t xb4_agent_remove(uint32_t agent_id)
{
    int32_t ret_val = -1;
    char agent_path[XB4_MANAGER_OBJECT_PATH_MAX_LENGTH];
    void *user_data;
    XB4_AGENT_HANDLE *h_agent = NULL;
    do
    {
        h_agent = _xb4_agent_get_agent_handle(agent_id);
        if (h_agent == NULL)
        {
        XBT_D_FATAL(("Failed to get agent handle"));
        }
#if 0
        if (dbus_connection_remove_filter(f_xb4_agent.conn,
                            _xb4_agent_message_handler_cb,
                            user_data))
        {
            break;
        }
#endif

        if (dbus_connection_unregister_object_path(
                                        f_xb4_agent.conn,
                                        h_agent->obj_path) == FALSE)
        {
            XBT_D_FATAL(("Unregistering Agent %s failed", h_agent->obj_path));
            break;
        }
        else
        {
            XBT_D_INFO(("Unregistering Agent %s Succeed", h_agent->obj_path));
        }

        ret_val = 0;

    }while(0);

    return ret_val;
}

/**
 * starts the agent
 * @return 0 on success, <0 otherwise
 */
int32_t xb4_agent_start(void)
{
    int32_t ret_val = 0;

    ret_val = _xb4_start_agent_service();

    f_xb4_agent.v_table.message_function = _xb4_agent_message_handler_cb;
    f_xb4_agent.v_table.unregister_function = _xb4_agent_unregister_cb;

    f_xb4_agent.ops_list = NULL;
    f_xb4_agent.agent_list = NULL;
    f_xb4_agent.agent_token = XB4_AGENT_TOKEN_END;
    f_xb4_agent.ops_token = XB4_AGENT_OP_TOKEN_END;

    return ret_val;
}

/**
 * stops the agent
 * @return 0 on success, <0 otherwise
 */
static int32_t _xb4_stop_agent(void)
{
    if (f_xb4_agent.conn!= NULL)
    {
        dbus_connection_unref(f_xb4_agent.conn);
        f_xb4_agent.conn = NULL;
    }

    return 0;
}

/**
 * stops the agent
 * @return 0 on success, <0 otherwise
 */
int32_t xb4_agent_stop(void)
{
    int32_t ret_val = 0;

    ret_val = _xb4_stop_agent();

    return ret_val;
}

/**
 * handles a pin code request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_request_pin_code(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_NEED_MEMORY;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;
    char *dev_obj;
    DBusError err;

    XBT_D_INFO(("Processing request pincode for %s", h_agent->obj_path));

    h_op = _xb4_agent_create_op_handle(XBT_REQUEST_PINCODE, conn, msg, data);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        dbus_error_init(&err);

        if (dbus_message_get_args(msg, &err,
                    DBUS_TYPE_OBJECT_PATH, &dev_obj,
                    DBUS_TYPE_INVALID) == TRUE)
        {
            h_op->device = xb4_device_get(ev_payload.if_name, dev_obj);

            if (h_op->device != NULL)
            {
                ev_payload.request  = XBT_REQUEST_PINCODE;

                if (h_agent->type == XB4_AGENT_TYPE_PAIRING)
                {
                    ev_payload.payload.req_pincode.pairing_req_id = h_op->agent_id;
                }
                else
                {
                    ev_payload.payload.req_pincode.pairing_req_id = XBT_REQUEST_ID_INVALID;
                }

                ev_payload.request_id   = h_op->op_id;

                event.event_id  = XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;
                event.payload   = &ev_payload;
                event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

                _xb4_agent_add_pending_op(h_op);

                if (xbth_send_event(&event) == 0)
                {
                    result = DBUS_HANDLER_RESULT_HANDLED;
                }
                else
                {
                    XBT_D_WARN(("Posting event Failed"));
                }
            }
            else
            {
                XBT_D_WARN(("Unable to Find the Remote Device for %s", dev_obj));
            }
        }
        else
        {
            XBT_D_WARN(("Reading Arguments Failed %s", err.message));
        }

        dbus_error_free(&err);
    }
    else
    {
        XBT_D_WARN(("Creating Op Handle Failed"));
    }


    if (result != DBUS_HANDLER_RESULT_HANDLED)
    {
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * handles a pass key request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_request_pass_key(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_NEED_MEMORY;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;
    char *dev_obj;
    DBusError err;

    XBT_D_INFO(("Processing request passkey for %s", h_agent->obj_path));

    h_op = _xb4_agent_create_op_handle(XBT_REQUEST_PASSKEY, conn, msg, data);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        dbus_error_init(&err);

        if (dbus_message_get_args(msg, &err,
                    DBUS_TYPE_OBJECT_PATH, &dev_obj,
                    DBUS_TYPE_INVALID) == TRUE)
        {
            h_op->device = xb4_device_get(ev_payload.if_name, dev_obj);

            if (h_op->device != NULL)
            {
                ev_payload.request = XBT_REQUEST_PASSKEY;

                if (h_agent->type == XB4_AGENT_TYPE_PAIRING)
                {
                    ev_payload.payload.req_passkey.pairing_req_id = h_op->agent_id;
                }
                else
                {
                    ev_payload.payload.req_passkey.pairing_req_id = XBT_REQUEST_ID_INVALID;
                }

                ev_payload.request_id   = h_op->op_id;

                event.event_id  = XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;
                event.payload   = &ev_payload;
                event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

                _xb4_agent_add_pending_op(h_op);

                if (xbth_send_event(&event) == 0)
                {
                    result = DBUS_HANDLER_RESULT_HANDLED;
                }
                else
                {
                    XBT_D_WARN(("Posting event Failed"));
                }
            }
            else
            {
                XBT_D_WARN(("Unable to Find the Remote Device for %s", dev_obj));
            }
        }
        else
        {
            XBT_D_WARN(("Reading Arguments Failed %s", err.message));
        }

        dbus_error_free(&err);
    }
    else
    {
        XBT_D_WARN(("Creating Op Handle Failed"));
    }

    if (result != DBUS_HANDLER_RESULT_HANDLED)
    {
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * handles a pass key confirmation request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_confirmation_request(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_NEED_MEMORY;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;
    char *dev_obj;
    uint32_t passkey;

    DBusError err;

    XBT_D_INFO(("Processing passkey confirmation for %s", h_agent->obj_path));

    h_op = _xb4_agent_create_op_handle(XBT_REQUEST_PASSKEY_CONFIRMATION, conn, msg, data);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        dbus_error_init(&err);

        if (dbus_message_get_args(msg, &err,
                                DBUS_TYPE_OBJECT_PATH, &dev_obj,
                                DBUS_TYPE_UINT32, &passkey,
                                DBUS_TYPE_INVALID) == TRUE)
        {
            h_op->device = xb4_device_get(ev_payload.if_name, dev_obj);

            if (h_op->device != NULL)
            {
                ev_payload.request  = XBT_REQUEST_PASSKEY_CONFIRMATION;

                if (h_agent->type == XB4_AGENT_TYPE_PAIRING)
                {
                    ev_payload.payload.confirm_passkey.pairing_req_id = h_op->agent_id;
                }
                else
                {
                    ev_payload.payload.confirm_passkey.pairing_req_id = XBT_REQUEST_ID_INVALID;
                }

                ev_payload.payload.confirm_passkey.passkey  = passkey;

                ev_payload.request_id   = h_op->op_id;

                event.event_id  = XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;
                event.payload   = &ev_payload;
                event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

                _xb4_agent_add_pending_op(h_op);

                if (xbth_send_event(&event) == 0)
                {
                    result = DBUS_HANDLER_RESULT_HANDLED;
                }
                else
                {
                    XBT_D_WARN(("Posting event Failed"));
                }
            }
            else
            {
                XBT_D_WARN(("Unable to Find the Remote Device for %s", dev_obj));
            }
        }
        else
        {
            XBT_D_WARN(("Reading Arguments Failed %s", err.message));
        }

        dbus_error_free(&err);
    }
    else
    {
        XBT_D_WARN(("Creating Op Handle Failed"));
    }

    if (result != DBUS_HANDLER_RESULT_HANDLED)
    {
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * handles a display pin code request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_display_pin_code(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_NEED_MEMORY;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;
    char *dev_obj;
    char *pincode;

    DBusError err;

    XBT_D_INFO(("Processing display pincode for %s", h_agent->obj_path));

    h_op = _xb4_agent_create_op_handle(XBT_REQUEST_DISPLAY_PINCODE, conn, msg, data);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        dbus_error_init(&err);

        if (dbus_message_get_args(msg, &err,
                                DBUS_TYPE_OBJECT_PATH, &dev_obj,
                                DBUS_TYPE_STRING, &pincode,
                                DBUS_TYPE_INVALID) == TRUE)
        {
            h_op->device = xb4_device_get(ev_payload.if_name, dev_obj);

            if (h_op->device != NULL)
            {
                ev_payload.request  = XBT_REQUEST_DISPLAY_PINCODE;

                if (h_agent->type == XB4_AGENT_TYPE_PAIRING)
                {
                    ev_payload.payload.display_pincode.pairing_req_id = h_op->agent_id;
                }
                else
                {
                    ev_payload.payload.display_pincode.pairing_req_id = XBT_REQUEST_ID_INVALID;
                }

                strncpy(ev_payload.payload.display_pincode.pincode, pincode, XBT_PINCODE_LENGTH);
                ev_payload.payload.display_pincode.pincode[XBT_PINCODE_LENGTH -1] = 0;

                ev_payload.request_id   = h_op->op_id;

                event.event_id  = XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;
                event.payload   = &ev_payload;
                event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

                _xb4_agent_add_pending_op(h_op);

                if (xbth_send_event(&event) == 0)
                {
                    result = DBUS_HANDLER_RESULT_HANDLED;
                }
                else
                {
                    XBT_D_WARN(("Posting event Failed"));
                }
            }
            else
            {
                XBT_D_WARN(("Unable to Find the Remote Device for %s", dev_obj));
            }
        }
        else
        {
            XBT_D_WARN(("Reading Arguments Failed %s", err.message));
        }

        dbus_error_free(&err);
    }
    else
    {
        XBT_D_WARN(("Creating Op Handle Failed"));
    }

    if (result != DBUS_HANDLER_RESULT_HANDLED)
    {
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * handles a display pass key request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_display_pass_key(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_NEED_MEMORY;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;
    char *dev_obj;
    uint32_t    passkey;
    uint8_t    keys_entered;

    DBusError err;

    XBT_D_INFO(("Processing Display passkey for %s", h_agent->obj_path));

    h_op = _xb4_agent_create_op_handle(XBT_REQUEST_DISPLAY_PASSKEY, conn, msg, data);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        dbus_error_init(&err);

        if (dbus_message_get_args(msg, &err,
                                DBUS_TYPE_OBJECT_PATH, &dev_obj,
                                DBUS_TYPE_UINT32, &passkey,
                                DBUS_TYPE_INVALID) == TRUE)
        {
            h_op->device = xb4_device_get(ev_payload.if_name, dev_obj);

            if (h_op->device != NULL)
            {
                ev_payload.request  = XBT_REQUEST_DISPLAY_PASSKEY;

                if (h_agent->type == XB4_AGENT_TYPE_PAIRING)
                {
                    ev_payload.payload.display_passkey.pairing_req_id = h_op->agent_id;
                }
                else
                {
                    ev_payload.payload.display_passkey.pairing_req_id = XBT_REQUEST_ID_INVALID;
                }

                ev_payload.payload.display_passkey.passkey  = passkey;

                ev_payload.payload.display_passkey.keys_entered = 0;    /* Bug in Bluez ??? */

                ev_payload.request_id   = h_op->op_id;

                event.event_id  = XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;
                event.payload   = &ev_payload;
                event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

                _xb4_agent_add_pending_op(h_op);

                if (xbth_send_event(&event) == 0)
                {
                    result = DBUS_HANDLER_RESULT_HANDLED;
                }
                else
                {
                    XBT_D_WARN(("Posting event Failed"));
                }
            }
            else
            {
                XBT_D_WARN(("Unable to Find the Remote Device for %s", dev_obj));
            }
        }
        else
        {
            XBT_D_WARN(("Reading Arguments Failed %s", err.message));
        }

        dbus_error_free(&err);
    }
    else
    {
        XBT_D_WARN(("Creating Op Handle Failed"));
    }

    if (result != DBUS_HANDLER_RESULT_HANDLED)
    {
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * handles a connection authorisation request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_authorize_connection(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_NEED_MEMORY;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;

    char *dev_obj;
    char *uuid;
    DBusError err;

    XBT_D_INFO(("Processing Authorization for %s", h_agent->obj_path));

    h_op = _xb4_agent_create_op_handle(XBT_REQUEST_CONNECTION_AUTHORIZATION, conn, msg, data);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        dbus_error_init(&err);

        if (dbus_message_get_args(msg, &err,
                                DBUS_TYPE_OBJECT_PATH, &dev_obj,
                                DBUS_TYPE_STRING, &uuid,
                                DBUS_TYPE_INVALID) == TRUE)
        {
            h_op->device = xb4_device_get(ev_payload.if_name, dev_obj);

            if (h_op->device != NULL)
            {
                ev_payload.request  = XBT_REQUEST_CONNECTION_AUTHORIZATION;

                strncpy(ev_payload.payload.authorize.uuid, uuid, XBT_DEVICE_SERVICE_UUIDS_LENGTH);
                ev_payload.payload.authorize.uuid[XBT_DEVICE_SERVICE_UUIDS_LENGTH-1] = 0;

                ev_payload.request_id   = h_op->op_id;


                event.event_id  = XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST;
                event.payload   = &ev_payload;
                event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

                _xb4_agent_add_pending_op(h_op);

                if (xbth_send_event(&event) == 0)
                {
                    result = DBUS_HANDLER_RESULT_HANDLED;
                }
                else
                {
                    XBT_D_WARN(("Posting event Failed"));
                }
            }
            else
            {
                XBT_D_WARN(("Unable to Find the Remote Device for %s", dev_obj));
            }
        }
        else
        {
            XBT_D_WARN(("Reading Arguments Failed %s", err.message));
        }

        dbus_error_free(&err);
    }
    else
    {
        XBT_D_WARN(("Creating Op Handle Failed"));
    }

    if (result != DBUS_HANDLER_RESULT_HANDLED)
    {
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * handles a cancel request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_cancel_request(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_HANDLED;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;
    XBT_EV_PAIRING_STATUS_PAYLOAD pl;

    char *dev_obj;
    uint32_t    passkey;

    DBusError err;

    XBT_D_INFO(("Processing Cancel Request for %s", h_agent->obj_path));

    h_op = _xb4_agent_find_op_by_agent(h_agent->id);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        ev_payload.request   = XBT_REQUEST_CANCELATION;

        ev_payload.request_id   = h_op->op_id;

        if (h_op->request == XBT_REQUEST_CONNECTION_AUTHORIZATION)
        {
            event.event_id  = XBT_EVENT_DEVICE_CONNECTION_AUTHORISATION_REQUEST;
            ev_payload.payload.cancel.pairing_req_id = XBT_REQUEST_ID_INVALID;
        }
        else
        {
            event.event_id  = XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;
            ev_payload.payload.cancel.pairing_req_id = h_op->agent_id;
        }

        event.payload   = &ev_payload;
        event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

        if (xbth_send_event(&event) != 0)
        {
            XBT_D_WARN(("Posting event Failed"));
        }

        if ((h_op->request != XBT_REQUEST_CONNECTION_AUTHORIZATION)
            && (h_op->request != XBT_REQUEST_MODE_CHANGE_CONFIRMATION))
        {
            event.event_id = XBT_EVENT_DEVICE_PAIRING_STATUS;
            event.payload = &pl;
            event.payload_len = sizeof(XBT_EV_PAIRING_STATUS_PAYLOAD);

            strcpy(pl.if_name, h_agent->iface);
            XBT_D_INFO(("Sending Cancel Event for Op %u Agent %u", h_op->op_id, h_agent->id));

            pl.status = XBT_PAIRING_STATUS_FAILED;
            pl.pairing_req_id = h_agent->id;
            pl.request_id = h_op->op_id;

            if (xbth_send_event(&event) !=0)
            {
                XBT_D_WARN(("Sending Pairing Event failed"));
            }
        }

        _xb4_agent_remove_op(h_op);
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * handles a release request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_release_agent(DBusConnection *conn, DBusMessage *msg, void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_HANDLED;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XBT_EVENT event;
    XBT_EV_PAIRING_STATUS_PAYLOAD pl;

    _xb4_agent_destroy_all_ops(h_agent);

    if (h_agent->type == XB4_AGENT_TYPE_PAIRING)
    {
        XBT_D_WARN(("Releasing Agent %s", h_agent->obj_path));
        event.event_id = XBT_EVENT_DEVICE_PAIRING_STATUS;
        event.payload = &pl;
        event.payload_len = sizeof(XBT_EV_PAIRING_STATUS_PAYLOAD);

        strcpy(pl.if_name, h_agent->iface);
        pl.status = XBT_PAIRING_STATUS_SUCCEED;
        pl.pairing_req_id = 0;
        pl.request_id = 0;

        XBT_D_INFO(("Sending Release Event for Agent %u", h_agent->id));

        if (xbth_send_event(&event) !=0)
        {
            XBT_D_WARN(("Sending Pairing Event failed"));
        }

        xb4_agent_remove(h_agent->id);
    }
    else
    {
        XBT_D_WARN(("Release Agent is called for Adapter-wide Agent"));
        /* Do Nothing Here. Expect xb4Manager to properly stop the agent. */
    }
    return result;
}

/**
 * handles a mode change request from bluetooth daemon.
 *
 * @param conn Dbus system bus connection.
 * @param msg message payload of the signal received.
 * @param data user data associated with the message.
 * @returns #DBUS_HANDLER_RESULT_HANDLED on success, #DBUS_HANDLER_RESULT_NEED_MEMORY otherwise.
 */
static DBusHandlerResult _xb4_agent_process_mode_change(DBusConnection *conn, DBusMessage *msg,void *data)
{
    DBusHandlerResult   result = DBUS_HANDLER_RESULT_NEED_MEMORY;
    XB4_AGENT_HANDLE    *h_agent = (XB4_AGENT_HANDLE *)data;

    XB4_AGENT_OPERATION_HANDLE  *h_op;
    XBT_EV_USER_REQUEST_PAYLOAD ev_payload;
    XBT_EVENT event;
    char *dev_obj;
    uint32_t    passkey;

    DBusError err;

    XBT_D_INFO(("Processing Mode Change for %s", h_agent->obj_path));

    h_op = _xb4_agent_create_op_handle(XBT_REQUEST_PASSKEY_CONFIRMATION, conn, msg, data);

    if (h_op != NULL)
    {
        strcpy (ev_payload.if_name, h_agent->iface);

        dbus_error_init(&err);

        if (dbus_message_get_args(msg, &err,
                                DBUS_TYPE_OBJECT_PATH, &dev_obj,
                                DBUS_TYPE_UINT32, &passkey,
                                DBUS_TYPE_INVALID) == TRUE)
        {
            h_op->device = xb4_device_get(ev_payload.if_name, dev_obj);

            if (h_op->device != NULL)
            {
                ev_payload.request  = XBT_REQUEST_PASSKEY_CONFIRMATION;

                if (h_agent->type == XB4_AGENT_TYPE_PAIRING)
                {
                    ev_payload.payload.confirm_passkey.pairing_req_id = h_op->agent_id;
                }
                else
                {
                    ev_payload.payload.confirm_passkey.pairing_req_id = XBT_REQUEST_ID_INVALID;
                }

                ev_payload.payload.confirm_passkey.passkey  = passkey;

                ev_payload.request_id   = h_op->op_id;

                event.event_id  = XBT_EVENT_DEVICE_PAIRING_CONFIRMATION_REQUEST;
                event.payload   = &ev_payload;
                event.payload_len = sizeof(XBT_EV_USER_REQUEST_PAYLOAD);

                _xb4_agent_add_pending_op(h_op);

                if (xbth_send_event(&event) == 0)
                {
                    result = DBUS_HANDLER_RESULT_HANDLED;
                }
                else
                {
                    XBT_D_WARN(("Posting event Failed"));
                }
            }
            else
            {
                XBT_D_WARN(("Unable to Find the Remote Device for %s", dev_obj));
            }
        }
        else
        {
            XBT_D_WARN(("Reading Arguments Failed %s", err.message));
        }

        dbus_error_free(&err);
    }
    else
    {
        XBT_D_WARN(("Creating Op Handle Failed"));
    }

    if (result != DBUS_HANDLER_RESULT_HANDLED)
    {
        _xb4_agent_destroy_op_handle(h_op);
    }

    return result;
}

/**
 * sends the application response to bluetooth daemon request
 *
 * @param request_id id of the bluetooth daemon request.
 * @param response user response.
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_agent_send_repsonse(uint32_t request_id, XBT_RESPONSE response)
{
    int32_t ret_val = -1;
    XB4_AGENT_OPERATION_HANDLE  *h_op;

    h_op = _xb4_agent_find_op_by_id(request_id);

    if (h_op != NULL)
    {
        XBT_D_INFO(("Sending Response %u to (request %u ID %u)", response, h_op->request, request_id));

        switch (response)
        {
            case XBT_RESPONSE_OK:
            {
                ret_val = _xb4_agent_send_response(
                                h_op->conn,
                                h_op->msg,
                                NULL,
                                NULL);
            }
            break;

            case XBT_RESPONSE_NOT_OK:
            {
                ret_val = _xb4_agent_send_response(
                                h_op->conn,
                                h_op->msg,
                                Xb4_MANAGER_ERROR_REJECTED,
                                Xb4_MANAGER_ERROR_REJECTED);

            }
            break;


            default:
            case XBT_RESPONSE_REQUEST_NOT_PROCESSED:
            case XBT_RESPONSE_TIMED_OUT:
            {
                ret_val = _xb4_agent_send_response(
                                h_op->conn,
                                h_op->msg,
                                Xb4_MANAGER_ERROR_CANCALED,
                                Xb4_MANAGER_ERROR_CANCALED);
            }
            break;
        }

        _xb4_agent_remove_op(h_op);
        _xb4_agent_destroy_op_handle(h_op);
    }
    else
    {
        XBT_D_WARN(("Request ID %u Not Found", request_id));
    }

    return ret_val;
}

/**
 * sends the pincode entered by user to bluetooth daemon request
 *
 * @param request_id id of the bluetooth daemon request.
 * @param pincode pincode.
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_agent_send_pincode(uint32_t request_id, char *pincode)
{
    DBusMessage *reply;
    XB4_AGENT_OPERATION_HANDLE  *h_op;
    int32_t ret_val = -1;

    h_op = _xb4_agent_find_op_by_id(request_id);

    XBT_D_INFO(("Agent Sending pincode %s", pincode));

    do
    {
        if (h_op == NULL)
        {
            XBT_D_FATAL(("Op Handle Not Found"));
            break;
        }

        reply = dbus_message_new_method_return(h_op->msg);

        if (reply == NULL)
        {
            XBT_D_FATAL(("Cant Create Message Need more Memory"));
            break;
        }

        if (dbus_message_append_args(reply, DBUS_TYPE_STRING, &pincode, DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_FATAL(("Forming Payload Failed"));
            break;
        }

        if (dbus_connection_send(h_op->conn, reply, NULL)==FALSE)
        {
            XBT_D_FATAL(("Sending reply Failed"));
            break;
        }

        ret_val = 0;
        XBT_D_INFO(("Sending Reply Succeed"));

    }while (0);

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

/**
 * sends the passkey entered by the user to bluetooth daemon request
 *
 * @param request_id id of the bluetooth daemon request.
 * @param passkey passkey.
 * @returns 0 on success, <0 otherwise.
 */
int32_t xb4_agent_send_passkey(uint32_t request_id, uint32_t passkey)
{
    DBusMessage *reply;
    XB4_AGENT_OPERATION_HANDLE  *h_op;
    int32_t ret_val = -1;

    h_op = _xb4_agent_find_op_by_id(request_id);

    XBT_D_INFO(("Agent Sending passkey %u", passkey));

    do
    {

        if (h_op == NULL)
        {
            XBT_D_FATAL(("Op Handle Not Found"));
            break;
        }

        reply = dbus_message_new_method_return(h_op->msg);

        if (reply == NULL)
        {
            XBT_D_FATAL(("Cant Create Message Need more Memory"));
            break;
        }

        if (dbus_message_append_args(reply, DBUS_TYPE_UINT32, &passkey, DBUS_TYPE_INVALID) == FALSE)
        {
            XBT_D_FATAL(("Forming Payload Failed"));
            break;
        }

        if (dbus_connection_send(h_op->conn, reply, NULL)==FALSE)
        {
            XBT_D_FATAL(("Sending reply Failed"));
            break;
        }

        ret_val = 0;
        XBT_D_INFO(("Sending Reply Succeed"));

    }while (0);

    if (reply != NULL)
    {
        dbus_message_unref(reply);
    }

    return ret_val;
}

int32_t xb4_agent_get_remote_device(uint32_t request_id, XB4_DEVICE **device)
{
    int32_t ret_val;
    XB4_AGENT_OPERATION_HANDLE *h_op;

    ret_val = -1;

    h_op = _xb4_agent_find_op_by_id(request_id);

    if (h_op != NULL)
    {
        *device = h_op->device;
        ret_val = 0;
    }

    return ret_val;
}


int32_t xb4_agent_device_paired(char *dev_path)
{
    int32_t ret_val;
    XB4_AGENT_OPERATION_HANDLE *h_op;
    XB4_AGENT_HANDLE *h_agent;
    XBT_EVENT event;
    XBT_EV_PAIRING_STATUS_PAYLOAD pl;


    ret_val = -1;

    h_op = _xb4_agent_find_op_by_dev_path(dev_path);

    if (h_op != NULL)
    {
        h_agent = _xb4_agent_get_agent_handle(h_op->agent_id);

        if (h_agent != NULL)
        {
            event.event_id = XBT_EVENT_DEVICE_PAIRING_STATUS;
            event.payload = &pl;
            event.payload_len = sizeof(XBT_EV_PAIRING_STATUS_PAYLOAD);

            strcpy(pl.if_name, h_agent->iface);
            pl.status = XBT_PAIRING_STATUS_SUCCEED;
            pl.pairing_req_id = h_agent->id;
            pl.request_id = h_op->op_id;

            XBT_D_INFO(("Sending Release Event for Agent %u", h_agent->id));

            if (xbth_send_event(&event) !=0)
            {
                XBT_D_WARN(("Sending Pairing Event failed"));
            }
        }
        else
        {
            XBT_D_WARN(("No Agent Found for Operation 0x%X, 0x%X", h_op->agent_id, h_op->op_id));
        }

        ret_val = 0;
    }
    else
    {
        XBT_D_WARN(("No Agent Found for dev %s", dev_path));
    }

    return ret_val;
}
