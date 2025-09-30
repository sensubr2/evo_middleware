/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the prototypes for the SSM UPNP client.
 */

#ifndef SSM_UPNP_CLIENT_PRIVATE_H
#define SSM_UPNP_CLIENT_PRIVATE_H

#include "ssm_upnp_private.h"
#include "ssm_upnp_device.h"
#include "ssm_upnp_client.h"
#include "ssm_upnp.h"

#include "systemutil_xml.h"

#define SSM_UPNP_CLIENT_EVENT_ALIVE                 (0x0001U)
#define SSM_UPNP_CLIENT_EVENT_BYEBYE                (0x0002U)
#define SSM_UPNP_CLIENT_EVENT_SEARCH_RESULT         (0x0003U)
#define SSM_UPNP_CLIENT_EVENT_ACTION_COMPLETE       (0x0005U)
#define SSM_UPNP_CLIENT_EVENT_DEVICE_TIMEOUT        (0x0006U)
#define SSM_UPNP_CLIENT_EVENT_STOP                  (0x0004U)
#define SSM_UPNP_CLIENT_EVENT_SUBSCRIBE_EVENT       (0x0007U)
#define SSM_UPNP_CLIENT_EVENT_ACTION_TIMEOUT        (0x0008U)
#define SSM_UPNP_CLIENT_EVENT_DESC_DOWNLOAD_EVENT   (0x0009U)

#define SSM_UPNP_CLIENT_EVENT_CREATE                (0x000AU)
#define SSM_UPNP_CLIENT_EVENT_DESTROY               (0x000BU)
#define SSM_UPNP_CLIENT_EVENT_ENABLE                (0x000CU)
#define SSM_UPNP_CLIENT_EVENT_DISABLE               (0x000DU)
#define SSM_UPNP_CLIENT_EVENT_RESCAN_SERVICES       (0x000EU)
#define SSM_UPNP_CLIENT_EVENT_MONITOR_SERVICES      (0x000FU)
#define SSM_UPNP_CLIENT_EVENT_DISCOVER_DEVICES      (0x0010U)
#define SSM_UPNP_CLIENT_EVENT_DISCARD_SERVICE       (0x0011U)
#define SSM_UPNP_CLIENT_EVENT_INVOKE_ACTION         (0x0012U)
#define SSM_UPNP_CLIENT_EVENT_SUBSCRIBE             (0x0013U)
#define SSM_UPNP_CLIENT_EVENT_UNSUBSCRIBE           (0x0014U)
#define SSM_UPNP_CLIENT_EVENT_GET_SERVICE_IP        (0x0015U)
#define SSM_UPNP_CLIENT_EVENT_GET_DESC_DOC          (0x0016U)

#define SSM_UPNP_CLIENT_EVENT_UPNP_START            (0x0017U)
#define SSM_UPNP_CLIENT_EVENT_UPNP_STOP             (0x0018U)
#define SSM_UPNP_CLIENT_EVENT_UPNP_ENABLE           (0x0019U)
#define SSM_UPNP_CLIENT_EVENT_UPNP_DISABLE          (0x001AU)
#define SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_ADD     (0x001BU)
#define SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_DEL     (0x001CU)
#define SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_UPDATE  (0x001DU)
#define SSM_UPNP_CLIENT_EVENT_GET_MAC_ADDRESS       (0X001EU)
#define SSM_UPNP_CLIENT_EVENT_RELEASE_XML           (0x001FU)

#define SSM_UPNP_CLIENT_EVENT_SET_ACTION_TIMEOUT    (0x0020U)

#define SSM_UPNP_CLIENT_EVENT_DISCOVERY_DESC_DOWNLOAD_RESPONSE (0x0021U)
#define SSM_UPNP_CLIENT_EVENT_AUTORENEWAL_FAILED    (0x0022U)
#define SSM_UPNP_CLIENT_EVENT_GET_LAST_UPNP_EXCEPTION    (0x0023U)
#define SSM_UPNP_CLIENT_EVENT_SET_CLIENT_STRING_PROPERTY (0x0024U)
#define SSM_UPNP_CLIENT_EVENT_SET_CLIENT_LANG_PROPERTY   (0x0025U)

#define SSM_UPNP_CLIENT_EVENT_UPNP_ADVERTISE           (0x0026U)


/** @brief Handle value which means all valid handles should be processed */
#define SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL (0xFFFFFFFEU)
/** @brief length of service type, no version information included*/
#define SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE 65U
/** @brief length of device type, no version information included*/
#define SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN 65U

#define SSM_UPNP_ACTION_URL_SIZE                 (200U)

/** @brief Callback to notify clients about the service list. The XML nodes supplied will be owned by the client.
 *  Service status tells if the service is active or not active anymore.
 */
typedef void (*SSM_UPNP_Client_MonitorServiceList_cb)( SSM_UPNP_ClientHdl client_handle,
                                                         size_t num_services,
                                                         SSM_UPNP_ClientServiceStruct** service_struct,
                                                         SSM_UPNP_SERVICE_STATUS service_status,
                                                         SSM_UPNP_UserTag user_tag);


/** @brief Details required for client side InvokeAction */
typedef struct SSM_UPNP_INVOKE_ACTION_TAG
{
    char *controlURL;
    void *cookie;
} SSM_UPNP_INVOKE_ACTION;


/** @brief Service data structure. This will be used by both device and client
  * interfaces, and both these interfaces fill up the details they need.
  */

typedef struct SSM_UPNP_ServiceKey_Tag /* used for a DList search */
{
    char* ServiceType;
    char* ServiceId;
} SSM_UPNP_ServiceKey;

typedef struct SSM_UPNP_ServiceMonitor_Tag
{
    uint32_t numService;
    char ServiceType[SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE];
    char DeviceType[SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN];
    uint8_t device_version;
    char match_x_nds_device_type[SSM_UPNP_DEVICE_TYPE_SIZE];
    bool persistent_query;
    SSM_UPNP_Client_SubscribeServiceList_cb callback;
    SSM_UPNP_Client_SubscribeServiceListEx_cb callback_ex;
    SSM_UPNP_Client_MonitorServiceList_cb callback_int;
    SSM_UPNP_UserTag user_tag;
    bool monitor_ex;    
    uint32_t filter_count; /*Device property filter count*/
    SSM_UPNP_Client_MonitorServicesFilter *filters; /*Device property filter*/
} SSM_UPNP_ServiceMonitor;

/** @brief Service Monitor List to be used when monitoring service */
typedef struct SSM_UPNP_ServiceMonitorList_Tag
{
    SSM_UPNP_ServiceMonitor service_monitor;
    struct SSM_UPNP_ServiceMonitorList_Tag *next_node;
} SSM_UPNP_ServiceMonitorList;

/** @brief Virtual service data structure been held in client. This will be used by client
  * interfaces, these interfaces fill up the details if required.
  */
typedef struct SSM_UPNP_Client_Service_Tag
{
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_Client_Event_cb callback;
    SSM_UPNP_Client_Error_cb error_callback;
    SSM_UPNP_UserTag subs_user_tag;
    SSM_UPNP_Service_ActionInvokeList *invoked_action_list;
} SSM_UPNP_Client_Service;

/** @brief Virtual client list.
  */
typedef struct SSM_UPNP_VirtualClient_Tag
{
    SSM_UPNP_ClientHdl virtual_client_handle;
    SSM_UPNP_ServiceMonitorList *service_monitor_list;
    SSM_UPNP_Client_Service *service_list;
    SSM_UPNP_Client_VendorDevices_cb vendor_device_cb;
    bool virtual_client_enable;
    SYSTEMALARM_ALARM_HANDLE msearch_alarm_handle;
    uint8_t num_cached_services;
    uint32_t action_invoke_timeout;
    int last_upnp_error;
} SSM_UPNP_VirtualClient;

/* Structure to store discovery event information */
typedef struct SSM_UPNP_Client_Discovery_Tag
{
    /** The expiration time of the advertisement. */
    int  Expires;
    /** The unique device identifier. */
    char DeviceId[LINE_SIZE];
    /** The device type. */
    char DeviceType[LINE_SIZE];
    /** The URL to the UPnP description document for the device. */
    char Location[LINE_SIZE];
    SSM_UPNP_ClientHdl client_handle;
    bool MSearch;
} SSM_UPNP_Client_Discovery;

/** @brief Structure to hold the service information
 */
typedef struct SSM_UPNP_ClientServiceInfo_Tag
{
    SSM_UPNP_ClientServiceStructEx service_struct;
    SYSTEMUTIL_XML_Document_t      service_description;  /*!< @brief Service description XML */
} SSM_UPNP_ClientServiceInfo;

/** @brief Callback to notify clients about the service list. The XML nodes supplied will be owned by the client.
 *  Service status tells if the service is active or not active anymore.
 */
typedef void (*SSM_UPNP_Client_DownloadProcessFn)(SSM_UPNP_ClientHdl client_handle,
                                                         SSM_UPNP_Client_Discovery *discovery_msg,
                                                         SYSTEMUTIL_XML_Document_t device_desc,
                                                         SSM_UPNP_Service *service_node);

typedef struct SSM_UPNP_Client_DownloadProcessing_Tag
{
  SSM_UPNP_ClientHdl handle;               /* Identifies the client that is processing the message */
  SSM_UPNP_Client_DownloadProcessFn p_fn;  /* Function that will actually do the processing */
} SSM_UPNP_Client_DownloadProcessing;


/** @brief UPnP client discovery description downloading information.*/
typedef struct SSM_UPNP_Client_Download_Tag
{
  SSM_UPNP_Client_Discovery discovery_msg;         /* Message block that initiated the download, in case we need to re-queue it. All feilds are set to NULL or 0 for service description downloads.*/
  char url[LINE_SIZE];  /* The URL of the download */
  SSM_UPNP_Client_DownloadProcessing *p_processing; /* Array of structures for the clients that need to process the downloaded document */
} SSM_UPNP_Client_Download;


/* Structure to store the client information */
typedef struct SSM_UPNP_Client_Tag
{
    int upnp_client_handle;
    uint32_t device_count;
    SYSTEMUTIL_DLIST_List_t device_list;
    bool ssm_upnp_client_enable;   /* Indicates if generic client is really enabled or not */
    uint32_t virtual_client_count;  /* Virtual client counter */
    bool rescan_flag;  /* Flag indicates if any rescan is active, only accept one rescan request at a time */
    SSM_UPNP_ClientHdl current_rescan_client_handle;  /* Current active client handle performing a re-scan */
    SYSTEMALARM_ALARM_HANDLE msearch_alarm_handle; /* MSearch alarm handle */
    SSM_UPNP_VirtualClient *virtual_client_list;  /* Virtual client list, array size is read from config file */
    SSM_UPNP_Client_Download *download_list;               /*SSM UPnP client description downloading list*/
    SSM_UPNP_Client_Discovery *pending_download_list;     /*SSM UPnP client pending downloads array.*/
} SSM_UPNP_Client;

/* Structure to store timeout event information, i.e.action/device timeout event */
typedef struct SSM_UPNP_TimeoutEvent_Tag
{
    uint32_t handle;/*User data transferred along with system alarm timeout callback */
    SYSTEMALARM_ALARM_HANDLE alarm_handle;
} SSM_UPNP_Client_TimeoutEvent;

/* Structure to store action complete event data */
typedef struct SSM_UPNP_Client_ActionComplete_Tag
{
    /** The result of the operation. */
    int ErrCode;

    /** The DOM document describing the action. */
    SYSTEMUTIL_XML_Document_t ActionRequest;

    /** The DOM document describing the result of the action. */
    SYSTEMUTIL_XML_Document_t ActionResult;

    /* invoke action node */
    SSM_UPNP_Service_ActionInvokeList * action_event;

} SSM_UPNP_Client_ActionComplete;

/* Structure to store state variable event data */
typedef struct SSM_UPNP_Client_StateVarEvent_Tag
{
    /* The subscription ID for this subscription. */
    Upnp_SID subs_id;

    /* The changes generating the event. */
    DOMString changed_variables;
} SSM_UPNP_Client_StateVarEvent;

/* Structure to store description retrieval information */
typedef struct SSM_UPNP_DescDownloadAsync_Tag
{
    SSM_UPNP_ClientHdl client_handle;
    SSM_UPNP_ServiceHdl service_handle;
    SYSTEMUTIL_CTX_Context ctx;
    SSM_UPNP_UserTag user_tag;
    SSM_UPNP_DescType desc_type;
    char device_baseURL[SSM_UPNP_DEVICE_DESC_URL_MAXLEN];
    union
    {
        SSM_UPNP_Client_DeviceDesc_cb deviceDesc_cb;
        SSM_UPNP_Client_ServiceDesc_cb serviceDesc_cb;
    }callback_tag;
} SSM_UPNP_DescDownloadAsync;

/* Structure to store upnp download description response event information */
typedef struct SSM_UPNP_Client_DownloadResponse_Tag
{
    SSM_UPNP_DescDownloadAsync *description_msg;
    uint8_t *buffer;
    SYSTEM_STATUS status;
} SSM_UPNP_Client_DownloadResponse;

typedef struct SSM_UPNP_ClientMonitorServices_Tag
{
    SSM_UPNP_Client_SubscribeServiceList_cb callback;
    SSM_UPNP_Client_SubscribeServiceListEx_cb callback_ex;
    SSM_UPNP_Client_MonitorServiceList_cb callback_int;
    SSM_UPNP_UserTag user_tag;
    char device_type[SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN];
    uint8_t device_version;
    char service_type[SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE];
    bool persistent_query;
    bool monitor_ex;
    uint32_t filter_count;/*Device property filter count*/
    SSM_UPNP_Client_MonitorServicesFilter *filters; /*Device property filters*/
} SSM_UPNP_ClientMonitorServices;

typedef struct SSM_UPNP_ClientDiscoverVendorDevices_Tag
{
    SSM_UPNP_Client_VendorDevices_cb callback;
    char search_string[SSM_UPNP_SEARCH_STR_SIZE];
} SSM_UPNP_ClientDiscoverVendorDevices;

typedef struct SSM_UPNP_Client_UpnpStringProperty_Tag
{
    SSM_UPNP_ClientPropertyType property;
    uint16_t num_params;
    SYSTEMSTRING_Handle *param;
} SSM_UPNP_Client_UpnpStringProperty;

typedef struct SSM_UPNP_Client_UpnpLanguageProperty_Tag
{
    SSM_UPNP_ClientPropertyType property;
    uint16_t num_params;
    SYSTEMLANG_ISO639 *param;
} SSM_UPNP_Client_UpnpLanguageProperty;

typedef struct SSM_UPNP_ClientInvokeAction_Tag
{
    char ActionName[SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN];
    SSM_UPNP_Client_Action_cb callback;
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_UserTag user_tag;
    void *cookie;
    SYSTEMUTIL_XML_Document_t action_request;
    SSM_UPNP_INVOKE_ACTION *out;
} SSM_UPNP_ClientInvokeAction;

typedef struct SSM_UPNP_ClientSubscribeServiceEvent_Tag
{
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_UserTag user_tag;
    SSM_UPNP_Client_Event_cb callback;
    SSM_UPNP_Client_Error_cb error_callback;
} SSM_UPNP_ClientSubscribeServiceEvent;

typedef struct SSM_UPNP_ClientGetDescDoc_Tag
{
    SSM_UPNP_ServiceHdl service_handle;
    SYSTEMUTIL_CTX_Context ctx;
    SSM_UPNP_UserTag user_tag;
    SSM_UPNP_DescType desc_type;
    union
    {
        SSM_UPNP_Client_DeviceDesc_cb deviceDesc_cb;
        SSM_UPNP_Client_ServiceDesc_cb serviceDesc_cb;
    }callback_tag;
} SSM_UPNP_ClientGetDescDoc;

typedef struct SSM_UPNP_ListenerAdd_Tag
{
    SSM_UPNP_ListenerHdl *listener_handle;
    union
    {
        SSM_UPNP_StartStopCallback_t callback;
        SSM_UPNP_StatusCallback_t callback_ex;
    } callback_tag;
    SSM_UPNP_STATUS upnp_status;
    bool listener_ex;
    SSM_UPNP_UserTag user_tag;
} SSM_UPNP_ListenerAdd;

typedef struct SSM_UPNP_ListenerUpdate_Tag
{
    SSM_UPNP_ListenerHdl listener_handle;
    SSM_UPNP_STATUS upnp_status;
} SSM_UPNP_ListenerUpdate;

typedef struct SSM_UPNP_GetServiceIPAddress_Tag
{
    SSM_UPNP_ServiceHdl service_handle;
    char *ip_address;
} SSM_UPNP_GetServiceIPAddress;

/* Structure to store discovery downloading event information */
typedef struct SSM_UPNP_Client_Discovery_Download_Tag
{
    uint8_t *buffer; /*Downloaded description response*/
    SSM_UPNP_Client_Download *download_data;
} SSM_UPNP_Client_Discovery_Download;

/* Structure to store auto renewal fail information
   This structure is allocates as part of sem controlled mem */
typedef struct SSM_UPNP_Client_AutoRenewal_Fail_Tag
{
    int  ErrCode;                             /* controls whether service or containing device is removed */
    char subs_id[SSM_UPNP_CLIENT_SID_MAXLEN]; /* may already be removed depending on failure mode         */
} SSM_UPNP_Client_AutoRenewal_Fail;

typedef struct SSM_UPNP_ClientEvent_Payload_Tag
{
    SSM_UPNP_ClientHdl virtual_client_handle;
    bool post_on_completion;
    SYSTEM_STATUS * result;
    sem_t * p_completion_sem;
    union
    {
        SSM_UPNP_Client_UpnpStringProperty upnp_string_property;
        SSM_UPNP_Client_UpnpLanguageProperty upnp_language_property;
        SSM_UPNP_Service_ActionInvokeList * action_event;
        SSM_UPNP_Client_TimeoutEvent timeout_event;
        SSM_UPNP_Client_Discovery *discovery_msg;
        SSM_UPNP_Client_ActionComplete action_complete;
        SSM_UPNP_Client_StateVarEvent  *state_var_event;
        SSM_UPNP_Client_DownloadResponse downloadAsync_response;
        SSM_UPNP_ClientHdl * p_client_handle;
        SSM_UPNP_ClientMonitorServices monitor_services;
        SSM_UPNP_ClientDiscoverVendorDevices discover_vendor_devices;
        SSM_UPNP_ServiceHdl service_handle;
        SSM_UPNP_ClientInvokeAction invoke_action;
        SSM_UPNP_ClientSubscribeServiceEvent subscribe_event;
        SSM_UPNP_ClientGetDescDoc get_desc;
        SSM_UPNP_ListenerAdd listener_add;
        SSM_UPNP_ListenerUpdate listener_update;
        SSM_UPNP_ListenerHdl listener_handle;
        SSM_UPNP_GetServiceIPAddress get_service_ip_address;
        SSM_UPNP_Client_Discovery_Download discovery_download_msg;
        SSM_UPNP_Client_AutoRenewal_Fail* autorenewal_fail;
        SYSTEMUTIL_XML_Document_t xml;
        bool do_msearch;
        void* get_mac_address;
        uint32_t action_invoke_timeout;
        SYSTEM_EXCEPTION_Type *upnp_exception;
    }event_data;
} SSM_UPNP_ClientEvent_Payload;

/* The union is needed to calculate the block size needed for allocator */
typedef union SSM_UPNP_ClientEventData_Tag
{
    SSM_UPNP_Client_Discovery discovery_msg;
    SSM_UPNP_Client_ActionComplete action_complete;
    SSM_UPNP_Client_StateVarEvent  state_var_event;
    SSM_UPNP_Client_AutoRenewal_Fail autorenewal_fail;
} SSM_UPNP_ClientEventData;

/**@brief Monitor the service list from the network given device type and service type. A client is expected to
   unsubscribe any active monitor before creating another one targeting the same set of services
   (for ex: sub-set or super-set of the service list already being monitored).
   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] device_type Device type interested in. Shouldn't contain version information. NULL refers all devices.
   @param[in] device_version Device version interested in. If device_type is NULL, SSM will ignore the version but monitor all devices.
   @param[in] service_type Service type interested in. Shouldn't contain version information. NULL refers all services.
   To be of the format "serviceType", taken from the UPnP format: "urn:schemas-upnp-org:service:serviceType:ver".
   @param[in] persistent_query Boolean value to say if this query need to be persistent.
   @param[in] user_tag to pass back when callback is called
   @param[in] monitor_ex Boolean value to say if client register with MonitorServiceEx method.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_AddMonitorServices( SSM_UPNP_ClientHdl client_handle,
                                                  SSM_UPNP_Client_MonitorServiceList_cb callback,
                                                  const char* device_type,
                                                  uint8_t device_version,
                                                  const char* service_type,
                                                  bool persistent_query,
                                                  SSM_UPNP_UserTag user_tag,
                                                  bool monitor_ex);

/** @brief UPNP Client interface initialisation
*/
SYSTEM_STATUS SSM_UPNP_ClientInit(void);

/** @brief UPNP Client interface termination
*/
SYSTEM_STATUS SSM_UPNP_ClientTerm(void);

/** @brief Calculate memory requirements for client side operation.
 *
 *  @retval Size in bytes of required memory.
*/
#ifdef ENABLE_LP64_SUPPORT
size_t SSM_UPNP_Client_GetMemoryRequirements(void);
#else
uint32_t SSM_UPNP_Client_GetMemoryRequirements(void);
#endif

/**@brief Register UPnP client
   @param[out] upnp_client_handle UPnP client handle
*/
SYSTEM_STATUS SSM_UPNP_ClientRegister(int *upnp_client_handle);


/**@brief UPnP client search for the devices in the network
   @param[in] upnp_client_handle UPnP client handle
   @param[in] client_handle Virtual client handle.
   @param[in] virtual_client_index Virtual client index.
   @param[in] expiry_time Max time to wait for the search reply (MX).
   @param[in] vendor_device_urn Target specific device type.
*/
SYSTEM_STATUS SSM_UPNP_ClientMSearch(int upnp_client_handle,
                                            SSM_UPNP_ClientHdl client_handle,
                                            uint32_t virtual_client_index,
                                            uint32_t expiry_time,
                                            const char *vendor_device_urn);

/**@brief Disable any activities on all devices
*/
SYSTEM_STATUS SSM_UPNP_ClientDisable(void);


/**@brief UnRegister UPnP client
   @param[in] upnp_client_handle UPnP client handle
*/
SYSTEM_STATUS SSM_UPNP_ClientUnRegister(int upnp_client_handle);

/**@brief Disable activities on service for an specific virtual client
   @param[in] virtual_client_index Virtual client index in the list
   @param[in] virtual_service_index Virtual service handle
*/
SYSTEM_STATUS SSM_UPNP_ClientVirService_Disable(uint32_t virtual_client_index, uint32_t virtual_service_index);

/**@brief Internal function to destroy UPnP client.
   @param[in] client_handle client handle
*/
SYSTEM_STATUS SSM_UPNP_ClientRemove( SSM_UPNP_ClientHdl client_handle );

/** @brief UPNP client callback event handler
*/
int SSM_UPNP_ClientCallbackEventHandler(Upnp_EventType EventType, void *Event, void *Cookie);


/**@brief Remove device node from device list mentained by client
   @param[in] device_uuid Removed device uuid
   @param[in/out] device_desc_doc Pointer to the device description document. Will be set to NULL upon successful deletion.
*/
SYSTEM_STATUS SSM_UPNP_ClientRemoveDevice(char *device_uuid, SYSTEMUTIL_XML_Document_t *device_desc_doc);

/**@brief Process action result from client
   @param[in] action_handle Action related data
   @param[in] error_code UPnP error code for action
   @param[in] action_result Action result string
   @param[in] ipc_flag Boolean flag to indicate if this is a call on IPC. True for ipc request and false if not.
*/
void SSM_UPNP_ClientActionResult_Process(uint32_t action_handle,
                                                int32_t error_code,
                                                SYSTEMUTIL_XML_Document_t action_result);

/** @brief Post a message to SSM's client message queue so that this activity gets actioned in the
 *  context of the SSM client thread.
 *  If the API is synchronous we will pend on a semaphore post to let us know that the activity
 *  has completed.
 *
 *  @param[in] p_payload Pointer to the message payload that will be sent.
 *
 *  @retval MPM_STATUS_OK in case of success.
 *  @retval MPM_STATUS_NOT_OK in case of error.
 */
SYSTEM_STATUS SSM_UPNP_PostMsgToClientQueue(SSM_UPNP_ClientEvent_Payload * p_payload, uint32_t event);


/**@brief Call APP process to release the XML document in case error occurred during service discovery
   The XML document will be freed if no client is using it.
   @param[in] nIPCConnHandle IPC connection handle
   @param[in] num_services Number of services
   @param[in] service_handles Service handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR if client/service handle is invalid or service is not known to client.
*/
SYSTEM_STATUS SSM_UPNP_Client_CallReleaseXML(
                                                    uint32_t num_services,
                                                    uint32_t *service_handles);

/** @brief function to check if the UPnP stack is running
    This is handled in the ssm_upnp_client.c
    It is also tracked in ssm_upnp_client.c but by means of a static variable
    So this function can be used inside any other SSM_UPNP file to get status if the UPnP stack is running.
    Note this function should only be used inside a client mutex situation.
    @return true == running
  */
bool SSM_UPNP_CLIENT_IsUPnPRunning(void);


/**@brief Get baseURL parameter from device description
   IPV4:
   example: http://192.168.0.1:8080/blah/device.xml   ==> http://192.168.0.1:8080/blah/
   example: http://192.168.0.1:8080/device.xml   ==> http://192.168.0.1:8080/
   example: http://192.168.0.1:8080   ==> http://192.168.0.1:8080/
   IPV6:
   example: http://[FEDC:BA98:7654:3210:FEDC:BA98:7654:3210]:80/index.html ==> http://[FEDC:BA98:7654:3210:FEDC:BA98:7654:3210]:80/
   example: http://[1080:0:0:0:8:800:200C:417A]/index.html ==> http://[1080:0:0:0:8:800:200C:417A]/
   Note: always ends with "/".
   @param[in] descURL URL to the device description document
   @param[out] baseURL The base URL (maybe a empty string if not found) (allocated buffer of size of descURL)
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
SYSTEM_STATUS SSM_UPNP_PRIV_ClientBaseURLGet(const char *descURL,
                                        char *baseURL);

/**@brief Build up absolute URL
   @param[in] spec_version Description spec version
   @param[in] URL URL to be built
   @param[in] baseURL base URL
   @param[out] absolute_URL absolute URL been built
   @param[in] url_maxlen absolute URL string max length
*/
SYSTEM_STATUS SSM_UPNP_PRIV_ClientURLBuilt(uint32_t spec_version,
                                           const char *URL,
                                           const char *baseURL,
                                           char *absolute_URL,
                                           size_t url_maxlen);

#endif /* SSM_UPNP_CLIENT_PRIVATE_H */

