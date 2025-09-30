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
#ifndef _X_B4_MANAGER_H_
#define _X_B4_MANAGER_H_


#define XB4_SERVICE_NAME         "org.bluez"


#define XB4_MANAGER_INTEFACE     "org.bluez.Manager"
#define XB4_MANAGER_OBJECT_PATH  "/"


#define XB4_MANAGER_METHOD_DEFAULT_ADAPTOR       "DefaultAdapter"
#define XB4_MANAGER_METHOD_GET_PROPERTIES        "GetProperties"

#define Xb4_MANAGER_ERROR_ALREADY_EXISTS        "org.bluez.Error.AlreadyExists"
#define Xb4_MANAGER_ERROR_DOESNOT_EXISTS        "org.bluez.Error.DoesNotExist"
#define Xb4_MANAGER_ERROR_NOT_READY             "org.bluez.Error.NotReady"
#define Xb4_MANAGER_ERROR_FAILED                "org.bluez.Error.Failed"
#define Xb4_MANAGER_ERROR_INVALID_ARG           "org.bluez.Error.InvalidArguments"
#define Xb4_MANAGER_ERROR_NOT_AUTHORISED        "org.bluez.Error.NotAuthorized"
#define Xb4_MANAGER_ERROR_REJECTED              "org.bluez.Error.Rejected"
#define Xb4_MANAGER_ERROR_OUT_OF_MEMORY         "org.bluez.Error.OutOfMemory"
#define Xb4_MANAGER_ERROR_NOT_IN_PROGRESS       "org.bluez.Error.NotInProgress"
#define Xb4_MANAGER_ERROR_NO_SUCH_ADAPTER       "org.bluez.Error.NoSuchAdapter"
#define Xb4_MANAGER_ERROR_CANCALED              "org.bluez.Error.Canceled"

#define XB4_DBUS_METHOD_INTROSPECT      "Introspect"

#define XB4_NUM_OF_SERVICE_SIGNAL           (1)
#define XB4_SERVICE_SIGNAL_NAME_CHANGED         "NameOwnerChanged"


#define XB4_NUM_OF_MANAGER_SIGNAL           (4)
#define XB4_MANAGER_SIGNAL_PROPERTY_CHANGED     "PropertyChanged"
#define XB4_MANAGER_SIGNAL_ADAPTER_ADDED        "AdapterAdded"
#define XB4_MANAGER_SIGNAL_ADAPTER_REMOVED      "AdapterRemoved"
#define XB4_MANAGER_SIGNAL_DEFAULT_ADAPTER_CHANGED      "DefaultAdapterChanged"


#define XB4_MANAGER_OBJECT_PATH_MAX_LENGTH      (128)
#define XB4_MANAGER_WORKING_BUFFER_SIZE         (2048)
#define XB4_MANAGER_MAX_FILE_PATH               (256)   /* Caution: Currently used in stack variables as well.*/

#ifndef BLUEZ_STORAGE_PATH
#define XB4_MANAGER_STORAGE_PATH                "/var/lib/bluetooth"
#else
#define XB4_MANAGER_STORAGE_PATH                BLUEZ_STORAGE_PATH
#endif /*!BLUEZ_STORAGE_PATH*/
#define XB4_DBUS_DEFAULT_WAIT_TIME              (-1) /*in milliseconds */

typedef struct tag_xb4_device
{
    char device_addr[XBT_DEVICE_ADDRESS_LENGTH];
    char *obj_path;
    uint32_t ref_count;

    struct tag_xb4_device *next;       /* link to the next device */

}XB4_DEVICE;

#ifdef XBT_ENABLE_SPP
typedef struct tag_xb4_serial_proxy
{
    XBT_SERIAL_HANDLE   hserial;
    char *obj_path;

    struct tag_xb4_serial_proxy *next;

}XB4_SERIAL_PROXY;
#endif

typedef struct tag_xb4_adapter
{
    char iface_name[XBT_DEVICE_INTERFACE_NAME_LENGTH];  /* Iface Name exposed to application */
    char address[XBT_DEVICE_ADDRESS_LENGTH];  /* Adapter Physical Address */
    char *obj_path;         /* Bluez4 Adapter obj path */
    uint32_t    ref_count;  /* Adapter reference count. */
    XBT_IO      io_caps;    /* Current IO Caps */
    uint32_t    agent_id;   /* Adapter wide Agent ID */
    void    *user_data;     /* DBUS user Data to uniquely Identify the Adapter. */
    XB4_DEVICE  *rd_list;   /* List of known Remote devices. Includes Paired/ unpaired */
    uint32_t    num_remote_devices; /* Number of Remote Devices. This is to limit the bt helper */

#ifdef XBT_ENABLE_SPP
    XB4_SERIAL_PROXY  *proxy_list;   /* List of serial proxy */
#endif /*XBT_ENABLE_SPP*/

    struct tag_xb4_adapter *next;       /* link to the next adapter */

}XB4_ADAPTER;

typedef struct tag_xb4_signal_info
{
    char *sender;
    char *obj_path;
    char *iface;
    char *member;
    char *arg0;
    DBusHandlerResult (*signal_handler)(DBusConnection *conn,
                        DBusMessage *msg,void *data);
}XB4_SIGNAL_INFO;

#define XB4_ERR_ALREADY_EXIST       (-100)
#define XB4_ERR_NO_MEM              (-101)
#define XB4_ERR_LIMIT_REACHED       (-102)
#define XB4_ERR_ILLEGAL_PARAM       (-103)

int32_t xb4_manager_format_rule(char *rule, uint16_t len, XB4_SIGNAL_INFO *signal_info);
DBusConnection*  xb4_dbus_connection(void);
void  xb4_default_mem_free_cb(void*mem);

XB4_ADAPTER *xb4_get_adapter(XBT_ADAPTER_IFACE iface);
void xb4_adapter_ref(XB4_ADAPTER *adapter);
void xb4_adapter_unref(XB4_ADAPTER *adapter);

int32_t xb4_device_add(char *iface, char *obj_path);
int32_t xb4_device_remove(char *iface, char *obj_path);
XB4_DEVICE *xb4_device_get(char *iface, char *obj_path);
void xb4_device_ref(XB4_DEVICE *device);
void xb4_device_unref(XB4_DEVICE *device);
#endif /*!_X_B4_MANAGER_H_*/

