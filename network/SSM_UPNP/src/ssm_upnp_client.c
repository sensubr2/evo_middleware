/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the client functionality necessary to support
                    the SSM UPNP client interface.

 */

#include "ssm_upnp_debug_private.h"
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "upnp.h"
#include "system_common.h"
#include "memman_api.h"
#include "systemutil_ctx.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "ssm_upnp_common.h"
#include "ssm_upnp_private.h"
#include "ssm_upnp_pthread_private.h"
#include "ssm_upnp_dlist_private.h"
#include "ssm_upnp_device_private.h"
#include "ssm_upnp_client_private.h"
#include <unistd.h>
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif
#ifdef SSM_MEMWATCH
#include "memwatch.h"
#include "memwatch_memman_fake.h"
#endif

/* ######################### GLOBAL DECLARATION ############################################### */

#define SSM_UPNP_LISTENER_MAX                (10U)
#define SSM_UPNP_PAYLOAD_WORD_ALIGNED               (4U)
#define SSM_UPNP_HDL_INVALID                        (0x7FFFFFFF)
#define SSM_UPNP_CLIENT_DEVICE_HDL_INVALID          (0xFFFFFFFFU)

#ifdef SSM_COMPONENT_TEST
#define SSM_UPNP_MSEARCH_TIMEOUT_MARGIN 1U
#define SSM_UPNP_DEVICE_ADVERT_TIMEOUT_MARGIN 2U
#define SSM_UPNP_DEVICE_ALIVE_TIMEOUT_MARGIN 2U
#define SSM_UPNP_ACTION_RESPONSE_TIMEOUT 6U
#else
#define SSM_UPNP_MSEARCH_TIMEOUT_MARGIN 5U
#define SSM_UPNP_DEVICE_ADVERT_TIMEOUT_MARGIN 10U
#define SSM_UPNP_DEVICE_ALIVE_TIMEOUT_MARGIN 10U
#define SSM_UPNP_ACTION_RESPONSE_TIMEOUT 30U
#endif


/** @brief error string when parsing of action_result failed*/
#define SSM_UPNP_PARSING_FAILED_TEXT          "Failed to parse action_result"
/** @brief error string when no error occurred)*/
#define SSM_UPNP_PARSING_NO_ERROR_TEXT        ""

#define SSM_ACTION_RESULT_INCREMENT 0x1000U

/** @brief SSM UPNP client information*/
static SSM_UPNP_Client *f_SSM_UPNP_client = NULL;

/** @brief SSM UPNP XML document information list*/
SYSTEMUTIL_DLIST_List_t g_SSM_UPNP_xml_info = NULL;

uint32_t g_max_client_count = 1U;

/** @brief SSM UPNP status listener max count*/
static uint32_t f_max_upnp_listeners = 0U;

/** @brief Mutex to be used for API */
#ifdef SSM_COMPONENT_TEST
/* Avoid invalid klocwork warning by initialising in test harness */
extern SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_Client_mutex;
#else
SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_Client_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
#endif

/** @brief The state of the Client (init / start / enable) protected by g_SSM_UPNP_Client_mutex */
static uint32_t f_SSM_UPNP_Client_state = 0U;

extern SSM_UPNP_STATUS g_SSM_UPNP_Status;
extern SSM_UPNP_MacAddress g_mac_address;
extern char g_SSM_UPNP_X_NDS_Device_Type[];
extern char g_SSM_UPNP_X_NDS_Device_stbCapability[];
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_ctx;
#ifdef SSM_COMPONENT_TEST
extern sem_t g_SSM_UPNP_test_event_alive_bye_bye_sem;
#endif



/* @brief SSM UPNP DOWNLOAD context */
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_download_ctx;
/* @brief SSM UPNP XML context */
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_xml_ctx;

/* @brief Client event semaphore - used for actions and state variable events */
sem_t g_SSM_UPNP_event_sem;

SSM_UPNP_Listener *SSM_UPNP_listener = NULL;

/* rolling value used to identify an invoke action on return from upnp */
static uint16_t f_invoke_action_handle;

extern SSM_UPNP_Device *g_SSM_UPNP_device_list;

/* ############################### LOCAL VARIABLE DECLARATIONS ################################ */
typedef enum SSM_UPNP_Class_tag
{
    SSM_UPNP_CLASS_UNDEF=0,
    SSM_UPNP_CLASS_SERVICE_TYPE,
    SSM_UPNP_CLASS_DEVICE_TYPE,
    SSM_UPNP_CLASS_LASTVALUE
} SSM_UPNP_Class;

/* @brief Service which matches monitored service type and pass the handle to SSM client */
static SSM_UPNP_ServiceHdl f_SSM_UPNP_service_handle = 1U;

/** @brief Thread object for thread generation and management*/
#ifdef SSM_COMPONENT_TEST
/* Avoid invalid klocwork warning by initialising in test harness */
extern SYSTEMUTIL_THR_Thread_t f_SSM_UPNP_ClientThread;
#else
static SYSTEMUTIL_THR_Thread_t f_SSM_UPNP_ClientThread = SYSTEMUTIL_THR_INITIALIZER;
#endif

/* @brief SSM_UPNP pointer to the Server ITC Queue */
static SYSTEMITC_API_QUEUE *fpSSM_UPNPClient_Queue = NULL;

/* @brief Internal variable holding the state of the SSM UPnP thread */
static bool f_SSM_UPNPClientThread_Running = false;

/* @brief Virtual client list */
static SSM_UPNP_VirtualClient *fp_virtual_client_list = NULL;

static SSM_UPNP_DeviceHdl f_SSM_Client_DeviceHandle = 1U;

/* @brief subscription duration */
static uint32_t f_subscription_duration = 0U;

/* @brief Maximum services supported by a client */
static uint32_t f_max_services_per_client = 1U;

/* @brief Maximum xml document count */
static uint32_t f_max_xml_doc_count = 1U;

/* @brief M-Search search target */
static const char f_ssdp_global[] = "ssdp:all";
/* @brief M-Search MX value */
static uint32_t f_ssdp_mx = SSM_UPNP_CLIENT_MSEARCH_EXPIRY;

/* @brief Virtual client handle generator */
static uint32_t f_client_handle_gen = 0U;

/* @brief upnp ports */
static uint32_t f_ssdp_port = 1900U;
static uint32_t f_http_port = 0U;

typedef struct
{
    char device_type[SSM_UPNP_DEVICE_TYPE_SIZE];
    uint32_t device_version;
} SSM_UPNP_CLIENT_PRODUCT_DEVICE_INFO;


static SSM_UPNP_SemControlledMem f_SSM_UPNP_ClientMessages;


uint32_t f_max_concurrent_client_msg = 0U;

uint32_t f_max_concurrent_downloads = 0U;

uint32_t f_max_pending_downloads = 0U;

#ifdef STBS
static size_t strnlen(const char *s, size_t maxlen);
static size_t strnlen(const char *s, size_t maxlen)
{
    size_t i;
    for (i = 0; (i < maxlen) && (s[i] != '\0'); i++)
    {
        /* Do Nothing */
    }
   return i;
}
#endif

/* ######################### LOCAL FUNCTIONS ################################################## */

/**@brief Update SSM client with monitored service status.
   @param[in] client_handle Client handle. Ignore this argument is all_virtual_clients set to true.
   @param[in] device_node Device monitored services applied on. NULL refers all devices in the list.
   @param[in] service_node NULL means all services on (each) device.
   @param[in] service_status Service status (e.g. active or inactive)
   @param[in] MSearch Flag indicates if MSearch response event received.
   @param[in] device_desc_doc Device description XML document. Ignore this argument if service status is inactive.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientUpdateService(SSM_UPNP_ClientHdl   client_handle,
                                                  const SSM_UPNP_Device *device_node,
                                                  SSM_UPNP_Service *service_node,
                                                  SSM_UPNP_SERVICE_STATUS service_status,
                                                  bool MSearch,
                                                  SYSTEMUTIL_XML_Document_t device_desc_doc);


/**@brief removes the outstanding actions from a virtual client
   @param[in] virtual_client_index The virtual client index.
   @param[in] virtual_service_index The service index to be removed.
*/
static int SSM_UPNP_RemoveActionsFromServiceForVirtualClient(uint32_t virtual_client_index, uint32_t virtual_service_index);

/**@brief removes the outstanding actions for a specific device
   @param[in] current_device_node The device node where to remove the outstanding actions for
*/
static void SSM_UPNP_RemoveActionsForDevice(const SSM_UPNP_Device *current_device_node);

/**@brief removes the outstanding action, since it has been processed
   @param[in] action The action to be removed
   @param[in] prev   The previous action of the list of actions
   @param[in] virtual_client_index  The virtual client where the action should be removed from
   @param[in] service_disable  Indicator if the service is enabled (e.g. actions are allowed at this moment)
   @param[in] error_code The error code of the action result
   @param[in] action_result The action result document, aka the response of the action request.
*/
static void SSM_UPNP_ClientActionRemove( SSM_UPNP_Service_ActionInvokeList* action,
                                         SSM_UPNP_Service_ActionInvokeList* prev,
                                         uint32_t virtual_client_index,
                                         uint32_t service_list_index,
                                         bool service_disable,
                                         int32_t error_code,
                                         SYSTEMUTIL_XML_Document_t action_result);

/**@brief Monitor the service list from the network given device type and service type.
   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] callback_ex to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] callback_int to be called to update client across IPC.
   @param[in] device_type The device type to monitor
   @param[in] service_type  The service type to be monitored
   @param[in] persistent_query Boolean value to say if this query need to be persistent.
   @param[in] user_tag Cookie for calls coming trough IPC
   @param[in] monitor_ex Cookie for calls coming trough IPC
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_Client_MonitorServicesInternal(SSM_UPNP_ClientHdl client_handle,
                                                             SSM_UPNP_Client_SubscribeServiceList_cb callback,
                                                             SSM_UPNP_Client_SubscribeServiceListEx_cb callback_ex,
                                                             SSM_UPNP_Client_MonitorServiceList_cb callback_int,
                                                             const char *device_type,
                                                             uint8_t device_version,
                                                             const char *service_type,
                                                             bool persistent_query,
                                                             SSM_UPNP_UserTag user_tag,
                                                             bool monitor_ex);

/**@brief Monitor the service list from the network given device type and service type.
   @param[in] client_handle Client handle
   @param[in] callback_ex to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] callback_int to be called to update client across IPC.
   @param[in] filter_count Filter count client registers
   @param[in] filters Monitor filters client want to register
   @param[in] persistent_query Boolean value to say if this query need to be persistent.
   @param[in] user_tag Cookie for calls coming trough IPC
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_Client_MonitorServicesInternalEx(SSM_UPNP_ClientHdl client_handle,
                                                               SSM_UPNP_Client_SubscribeServiceListEx_cb callback_ex,
                                                               SSM_UPNP_Client_MonitorServiceList_cb callback_int,
                                                               uint32_t filter_count,
                                                               SSM_UPNP_Client_MonitorServicesFilter *filters,
                                                               bool persistent_query,
                                                               SSM_UPNP_UserTag user_tag);

/**@brief Device alarm timeout handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
void SSM_UPNP_ClientDeviceTimeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/**@brief Subscribe alarm timeout handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
void SSM_UPNP_ClientSubscribeTimeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/**@brief MSearch alarm timeout handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
void SSM_UPNP_ClientMSearchTimeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data);

/**@brief Get virtual client index in virtual client list by client handle
          This should be called until it returns an error
          If the handle is set to SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL all valid handles are returned.
   @param[in] client_handle Client handle
   @param[in/out] virtual_client_index start pos of search and found pos or g_max_client_count if not found
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_GetNext(SSM_UPNP_ClientHdl client_handle,
                                                             uint32_t *virtual_client_index);
/**@brief Get virtual client index in virtual client list by client handle
   @param[in] client_handle Client handle
   @param[out] virtual_client_index Virtual client index
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_Get(SSM_UPNP_ClientHdl client_handle,
                                                         uint32_t *virtual_client_index);
/**@brief Disable any activities on virtual clients
*/
SYSTEM_STATUS SSM_UPNP_ClientVirClient_Disable(uint32_t virtual_client_index);

/**@brief Remove service in virtual service list
   @param[in] virtual_client_index Virtual client index in the list
   @param[in] service_handle Virtual service handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_ServiceDel(uint32_t virtual_client_index,
                                                                SSM_UPNP_ServiceHdl service_handle);
/**@brief Get service usage in virtual client list
   @param[in] service_handle Virtual service handle
   @param[out] service_usage Service usage
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_ServiceGetUse(SSM_UPNP_ServiceHdl service_handle,
                                                                   uint32_t *service_usage);

/**@brief Get device IP address from device description URL
   @param[in] device_desc_url Device description document URL
   @param[out] ip_address Device IP address
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientGetDeviceIP(char *device_desc_url,
                                                       char *ip_address);


/**@brief Get service/device type from upnp formatted type
   @param[in] type_in_upnp Device/service type in upnp format
   @param[in] l_upnp_class Service/device type indicator
   @param[out] token_type Device/service type, do not contain version information
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientGetType(const char *type_in_upnp,
                                                   SSM_UPNP_Class l_upnp_class,
                                                   char *token_type);

/**@brief Check if device type and version match monitored filters. Return true if so, otherwise, return false.
   @param[in] device_type Device type
   @param[in] device_version Device version
   @param[in] monitored_device_type Monitored device type
   @param[in] monitored_device_version Monitored device version
*/
static bool SSM_UPNP_Client_MonitorDeviceType_Check(char *device_type,
                                                           char *device_version,
                                                           char *monitored_device_type,
                                                           uint32_t monitored_device_version);

/**@brief Internal function to extract device related information from device description XML
   @param[in] device_desc Device description XML
   @param[in] target_name Target name
   @param[out] node_value Node value
   @param[in] value_maxlen Node value string max length
   @param[in] allow_empty  No error if target exists (empty string)
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientDeviceInfo_Extract_Str(SYSTEMUTIL_XML_Document_t device_desc,
                                                                  const uint8_t *target_name,
                                                                  char *node_value,
                                                                  size_t value_maxlen,
                                                                  bool   allow_empty);
/* normal functionality */
#define SSM_UPNP_ClientDeviceInfo_Extract(a,b,c,d)   SSM_UPNP_ClientDeviceInfo_Extract_Str((a),(b),(c),(d),false)

/**@brief Internal function to get device version from device type
   @param[in] upnp_deviceType DeviceType in upnp format
   @param[in] device_type extracted from UPnP device type (see #SSM_UPNP_ClientGetType)
   @param[out] device_version Monitored device version
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientGetDeviceVerFromType( const char *upnp_deviceType,
                                                          const char *device_type,
                                                          char *device_version);

/**@brief Internal function to check if the device is being monitored
   @param[in] deviceType DeviceType
   @param[in] MSearch Flat to indicate if MSearch event is received
   @param[in] client_handle Virtual client handle which triggered MSearch request
   @param[out] num_DeviceTypeMatch Number of devices that SSM client interested
   @param[out] monitored_device_type Monitored device type, does not include version information
   @param[out] monitored_device_version Monitored device version
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_ClientDeviceTypeCheck( const char *upnp_deviceType,
                                                     bool MSearch,
                                                     SSM_UPNP_ClientHdl client_handle,
                                                     int *num_DeviceTypeMatch,
                                                     char *device_type,
                                                     char *device_version);

/**@brief Internal function to find the subscription SID
   @param[in] SID The SID to search for
   @param[in] service_node list of service nodes to search
   @param[in] device_node list of device nodes to search
*/
static SSM_UPNP_Service_Subscription *SSM_UPNP_ClientSID_Find(const Upnp_SID SID,
                                                              SSM_UPNP_Service **service_node,
                                                              SSM_UPNP_Device **device_node);


static SYSTEM_STATUS SSM_UPNP_ClientEventing_Process(DOMString changed_variables,
                                                            uint32_t *num_variables);



static SYSTEM_STATUS SSM_UPNP_ClientSubscription_Remove(SSM_UPNP_ServiceHdl service_handle,
                                                               Upnp_SID SID);

/**@brief Remove MSearch related data
   @param[in] client_handle Virtual client handle
   @param[in] alarm_timeout Flag indicates if systemalarm timeout handler being called
*/
static SYSTEM_STATUS SSM_UPNP_ClientMSearch_Remove(SSM_UPNP_ClientHdl client_handle,
                                                          bool alarm_timeout);

static SYSTEM_STATUS SSM_UPNP_ClientRemoveService(SSM_UPNP_ServiceHdl service_handle,
                                                         bool *device_deleted);

static SYSTEM_STATUS SSM_UPNP_ClientDestroyService(SSM_UPNP_ServiceHdl service_handle);

/**@brief Find out the service information by service handle
   @param[in] service_handle Service handle
   @param[out] service Service information
   @param[out] device Device information
*/
static SYSTEM_STATUS SSM_UPNP_ClientService_Find(SSM_UPNP_ServiceHdl service_handle,
                                                        SSM_UPNP_Service **service,
                                                        SSM_UPNP_Device **device);


static void SSM_UPNP_Client_CallCallback( const SSM_UPNP_ServiceMonitor *service_monitor,
                                          SSM_UPNP_ClientHdl client_handle,
                                          size_t num_services,
                                          SSM_UPNP_ClientServiceInfo **service_struct,
                                          SSM_UPNP_SERVICE_STATUS service_status);

/**@brief UPnP async download callback*/
static void SSM_UPNP_Client_UpnpDownloadAsync_cb(int return_status,
                                                        uint8_t *buffer,
                                                        uint8_t *contentType,
                                                        void *cookie);

static SYSTEM_STATUS SSM_UPNP_Client_DownloadAsyncResponse(SSM_UPNP_Client_DownloadResponse response);

static void *SSM_UPNP_ClientThread(void *handle);


/** @brief Calls the UPNP listener callback directly or via IPC
  * @param[in] listener Callback to be called with parameters
  * @param[in] new_status New UPnP status
  * @param[in] update_listener Set to true if it is called during listener register, false in any other cases.
  * @return SSM_UPNP_STATUS_OK or SSM_UPNP_STATUS_ERROR
  *
  */
static void SSM_UPNP_CallListenerCallback(const SSM_UPNP_Listener *listener, SSM_UPNP_STATUS new_status, bool update_listener);

/**@brief Add user to the XML doc
   @param[in] xml_doc_list XML doc information list
   @param[in] xml_doc XML document
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
*/
static SYSTEM_STATUS SSM_UPNP_Client_PassXML(SYSTEMUTIL_DLIST_List_t xml_doc_list,
                                             SYSTEMUTIL_XML_Document_t xml_doc);

/*  */
static void UpdateCallListeners(void);

static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpStart(const char * host_ip);
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpStop(void);
static void SSM_UPNP_Client_DoSetClientStringProperty(const SSM_UPNP_ClientEvent_Payload *p_event);
static void SSM_UPNP_Client_DoSetClientLangProperty(const SSM_UPNP_ClientEvent_Payload *p_event);
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpEnable(void);
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpDisable(void);
/**@brief Check if X_NDS_Device_Type exists and matched the X_NDS_Device_type we asked for. Return false if this cannot be confirmed.
 *  @param[in] match_nds_device_type Monitored device type
 *  @param[in] x_nds_device_type the device_type (already read from the document)
 *
 */
static bool SSM_UPNP_X_NDS_Device_Matches(const char * match_nds_device_type,
                                          const char * x_nds_device_type);

static void SSM_UPNP_Client_DiscoveryDownloadAsync_cb(int return_status,
                                                      uint8_t *buffer,
                                                      uint8_t *contentType,
                                                      void * cookie);

static void SSM_UPNP_ClientDownloadProcessFn(bool MSearch,
                                                    SSM_UPNP_ClientHdl client_handle,
                                                    SSM_UPNP_Client_Discovery *discovery_msg,
                                                    SYSTEMUTIL_XML_Document_t device_desc,
                                                    SSM_UPNP_Service *service_node);

static SYSTEM_STATUS SSM_UPNP_ClientAddService(bool MSearch,
                                               SSM_UPNP_ClientHdl client_handle,
                                               uint32_t service_index,
                                               SSM_UPNP_Device *device_node,
                                               SSM_UPNP_Client_Discovery *discovery_msg,
                                               bool monitor_ex);

/**@brief Internal function to process device discovery message(i.e. UPnP ALIVE/MSearch event)
   @param[in] discovery_msg Discovery message, e.g.UPnP ALIVE event or MSearch response event
   @param[in] pending_download Flag indicates if the discovery event is pulled out from pending download list
    Ignore this argument if MSearch flag set to false.
*/
static SYSTEM_STATUS SSM_UPNP_ClientDiscoveryMsgProcess(SSM_UPNP_Client_Discovery *discovery_msg,
                                                               bool pending_download);

/**@brief Remove download listener
   @param[in] client_handle Virtual client the download listener to be removed.
*/
static void SSM_UPNP_ClientRemoveDownloadListener(SSM_UPNP_ClientHdl client_handle);

static void SSM_UPNP_ClientFreeDownloadInstance(char *url);


/**@brief Add client as download listener
   @param[in] download_index Download index
   @param[in] MSearch MSearch flag
   @param[in] client_handle Client handle to ba added as download listener
*/
static void SSM_UPNP_ClientAddDownloadListener(uint32_t download_index,
                                                      bool MSearch,
                                                      SSM_UPNP_ClientHdl client_handle);

static SYSTEM_STATUS SSM_UPNP_Client_DownloadDescDoc( char *desc_URL ,
                                         SSM_UPNP_Client_Discovery *discovery_msg);

static SYSTEM_STATUS SSM_UPNP_CLIENT_EventAutorenewalFailed_Internal(SSM_UPNP_Service * service_node, SSM_UPNP_Device * device_node, int32_t error_code, Upnp_SID sid);

static SYSTEM_STATUS SSM_UPNP_Client_CountStoredServices(uint32_t * count);

bool SSM_UPNP_GetFirstElementItemReferenced( SYSTEMUTIL_XML_Document_t element,
                                             const char *item, const char **value );

static void SSM_UPNP_ClientDiscoveryDeviceDescFree(SSM_UPNP_Device *device_node);
static void SSM_UPNP_ResetDiscoveryMsg ( SSM_UPNP_Client_Discovery *discovery_data );
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpAdvertise(void);


/* ######################### SSM UPNP CLIENT API FUNCTIONS ##################################### */

/** @brief SSM initialises UPNP client interface.
*/
SYSTEM_STATUS SSM_UPNP_ClientInit(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_UPNP_INIT_ERROR;
    uint32_t cookie = 0U;
    SYSTEMCONFIG_HANDLE fileHandle;
    uint32_t len_product_ms_type = SSM_UPNP_DEVICE_TYPE_SIZE;
    uint32_t len_product_mr_type = SSM_UPNP_DEVICE_TYPE_SIZE;
    uint32_t len_product_rui_type = SSM_UPNP_DEVICE_TYPE_SIZE;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientInit");

    /* This function is called from SSM_UPNP_Init where g_SSM_UPNP_mutex is already locked */
    /* We should not receive more than one Init */
    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /* Check if we are already initialised */
        if (!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_INIT))
        {
            /* Create the systemitc queue */
            if(NULL == (fpSSM_UPNPClient_Queue = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SYSTEMITC_API_QUEUE))))
            {
                SSM_UPNP_DBG_FATAL(("Failed to alloc memory for queue"));
            }
            else if(SYSTEMITC_API_CreateEventQueue(fpSSM_UPNPClient_Queue) != SYSTEMITC_OK)
            {
                SSM_UPNP_DBG_FATAL(("Failed to init ITC fifo"));
            }
            else
            {
                SSM_UPNP_DBG_INFO(("fpSSM_UPNPClient_Queue created, 0x%x", fpSSM_UPNPClient_Queue));

                /*Read out subscription duration from config file*/
                if(SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to open config file."));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "SUBSCRIPTION_DURATION",
                        &f_subscription_duration)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the subscription duration from the config file."));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "MX_SEARCH_VALUE",
                        &f_ssdp_mx)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the MX search value from the config file."));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "SSDP_PORT_NUMBER",
                        &f_ssdp_port)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the ssdp port number from the config file."));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "HTTP_PORT_NUMBER",
                        &f_http_port)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                     SSM_UPNP_DBG_INFO(("unable to read the http port %d number from the config file."));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "MAX_CLIENT_COUNT",
                        &g_max_client_count)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the client count."));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "MAX_SERVICES_PER_CLIENT",
                        &f_max_services_per_client)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the max services per client count."));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                     "FUSION_HOME_NETWORK",
                                                     "MAX_CONCURRENT_CLIENT_MSG",
                                                     &f_max_concurrent_client_msg)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_FATAL(("unable to read MAX_CONCURRENT_CLIENT_MSG"));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                     "FUSION_HOME_NETWORK",
                                                     "MAX_CONCURRENT_DOWNLOADS",
                                                     &f_max_concurrent_downloads)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_FATAL(("unable to read MAX_CONCURRENT_DOWNLOADS"));
                }
                else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                     "FUSION_HOME_NETWORK",
                                                     "MAX_PENDING_DOWNLOADS",
                                                     &f_max_pending_downloads)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_FATAL(("unable to read MAX_PENDING_DOWNLOADS"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "X_NDS_PRODUCT_MEDIA_SERVER",
                        &len_product_ms_type,
                        g_SSM_UPNP_DeviceType_xNDS_Product_Media_Server)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the UPnP ms product device type"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "X_NDS_PRODUCT_MEDIA_RENDERER",
                        &len_product_mr_type,
                        g_SSM_UPNP_DeviceType_xNDS_Product_Media_Renderer)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the UPnP mr product device type"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "X_NDS_PRODUCT_REMOTE_UI_SERVER",
                        &len_product_rui_type ,
                        g_SSM_UPNP_DeviceType_xNDS_Product_Remote_UI_Server)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the UPnP remote UI server product device type"));
                }
                else if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_CreateSemControlledMemory(gpSSM_UPNP_MemoryPoolHandle,
                                                                                sizeof(SSM_UPNP_ClientEventData),
                                                                                f_max_concurrent_client_msg,
                                                                                &f_SSM_UPNP_ClientMessages)))
                {
                    SSM_UPNP_DBG_FATAL(("unable to create allocator for client messages"));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Got subscription duration %us", f_subscription_duration));
                    SSM_UPNP_DBG_INFO(("Got MX value %us", f_ssdp_mx));


                    if(SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("unable to close config file"));
                    }
                    else if(-1 == sem_init(&g_SSM_UPNP_event_sem, 0, 1U))
                    {
                        SSM_UPNP_DBG_FATAL(("Semaphore creation failed"));
                    }
                    else
                    {
                        if(SSM_UPNP_STATUS_OK != SSM_UPNP_PTHREAD_Spawn(&f_SSM_UPNP_ClientThread,
                                                              SYSTEMUTIL_THR_STATE_DEFAULT,
                                                              "ssm_upnp.cfg",
                                                              "SSM_UPNP_CLIENT",
                                                              SSM_UPNP_ClientThread,
                                                              (void *)SSM_UPNP_INT_TO_PTR(cookie)))
                        {
                            SSM_UPNP_DBG_FATAL(("Failed to create SSM UPNP thread"));
                        }
                        else
                        {
                            status = SSM_UPNP_STATUS_OK;
                            SSM_UPNP_STATE_set_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_INIT);
                        }
                    }
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_INFO(("SSM UPNP interface already initialised"));
            status = SSM_UPNP_STATUS_OK;
        }

        if(status != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Error occurred in initialising SSM UPNP client interface"));

            /*Delete event queue*/
            if(fpSSM_UPNPClient_Queue != NULL)
            {
                if(SYSTEMITC_API_DeleteEventQueue(fpSSM_UPNPClient_Queue) != SYSTEMITC_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Fail to delete fpSSM_UPNPClient_Queue"));
                }

                if(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, fpSSM_UPNPClient_Queue))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to dealloc fpSSM_UPNPClient_Queue"));
                }

                fpSSM_UPNPClient_Queue = NULL;
            }

            /* Delete the virtual client list */
            if(fp_virtual_client_list != NULL)
            {
                if(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, fp_virtual_client_list))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to delete virtual client list"));
                }

                fp_virtual_client_list = NULL;
            }
        }

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief SSM terminates UPNP client interface.
*/
SYSTEM_STATUS SSM_UPNP_ClientTerm(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientTerm");

    /* This function is called from SSM_UPNP_Init/Term where g_SSM_UPNP_mutex is already locked */
    /* if we are running Term will have run a STOP first */

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_INIT))
    {
        if(gpSSM_UPNP_MemoryPoolHandle !=NULL)
        {
            payload.post_on_completion = false;

            /* Send the termination message to the ITC queue */
#ifdef ENABLE_LP64_SUPPORT
	     if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                       (uintptr_t)SSM_UPNP_CLIENT_EVENT_STOP,
                                       (void *)&payload,
                                       sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else                                       
            if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                       SSM_UPNP_CLIENT_EVENT_STOP,
                                       (void *)&payload,
                                       sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif                                       
            {
                SSM_UPNP_DBG_WARN(("Failed to send message to ITC queue"));
            }
            else
            {
                SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_STOP message to ITC queue"));

                if(SSM_UPNP_PTHREAD_join(&f_SSM_UPNP_ClientThread) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_WARN(("Error when joining thread"));
                }

                SSM_UPNP_DBG_INFO(("Joined f_SSM_UPNP_ClientThread"));


                if(sem_destroy(&g_SSM_UPNP_event_sem)!=0)
                {
                    SSM_UPNP_DBG_WARN(("Failed to destroy g_SSM_UPNP_event_sem semaphore"));
                }

                if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_DestroySemControlledMemory(gpSSM_UPNP_MemoryPoolHandle, &f_SSM_UPNP_ClientMessages)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to destroy client message memory"));
                }

                /* Free the memory allocated for queue */
                if(fpSSM_UPNPClient_Queue != NULL)
                {
                    SSM_UPNP_DBG_INFO(("About to delete fpSSM_UPNPClient_Queue 0x%x", fpSSM_UPNPClient_Queue));

                    if(SYSTEMITC_API_DeleteEventQueue(fpSSM_UPNPClient_Queue) != SYSTEMITC_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to delete ITC queue"));
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("fpSSM_UPNPClient_Queue deleted"));
                    }

                    if(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, fpSSM_UPNPClient_Queue) != MEMMAN_API_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to dealloc ITC queue"));
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_OK;
                    }

                    fpSSM_UPNPClient_Queue = NULL;
                    f_SSM_UPNP_service_handle = 1U;
                    f_SSM_Client_DeviceHandle = 0U;
                    g_max_client_count = 1U;
                    f_max_services_per_client = 1U;
                }
                SSM_UPNP_STATE_clear_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_INIT);
            }
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("SSM UPnP client interface is already terminated"));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_LP64_SUPPORT
size_t SSM_UPNP_Client_GetMemoryRequirements(void)
#else
uint32_t SSM_UPNP_Client_GetMemoryRequirements(void)
#endif
{
#ifdef ENABLE_LP64_SUPPORT
    size_t memory_size = 0U;
#else
    uint32_t memory_size = 0U;
#endif
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t max_actions_per_service = 0U;
    uint32_t max_service_dlna = 0U;
    uint32_t stack_size = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_GetMemoryRequirements");

    /* UPnP Server queue */
    memory_size += sizeof(SYSTEMITC_API_QUEUE);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    memory_size += SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    /* Listener callbacks for notifications about UPNP status */
    memory_size += (sizeof(SSM_UPNP_StartStopCallback_t) +
     sizeof(SSM_UPNP_ListenerHdl) + sizeof(bool)) * g_max_client_count;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(g_max_client_count);

    /* UPnP Client queue */
    memory_size += sizeof(SYSTEMITC_API_QUEUE);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    /* Client thread allocations */
    memory_size += SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    memory_size += sizeof(SSM_UPNP_Client);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    memory_size += g_max_client_count * sizeof(SSM_UPNP_VirtualClient);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);


    /* Open the config file and read some options from there. */
    /* try to open the config file */
    if(SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("unable to open config file '%s'.",SSM_UPNP_CONFIG_FILENAME));
    }
    else
    {
        if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        "SYSTEMUTIL_THREAD",
                                        "SSM_UPNP_CLIENT_STACKSIZE",
                                        &stack_size)
           != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read SSM_UPNP_CLIENT_STACKSIZE."));
        }
        else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "MAX_CLIENT_COUNT",
                                             &g_max_client_count)
           != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read MAX_CLIENT_COUNT."));
        }
        else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "MAX_SERVICES_PER_CLIENT",
                                             &f_max_services_per_client)
                != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read MAX_SERVICES_PER_CLIENT."));
        }
        /* How many actions do we expect to be able to tell devices to perform
        at once? */
        else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "MAX_CONCURRENT_ACTIONS_PER_SERVICE",
                                             &max_actions_per_service)
                != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read MAX_CONCURRENT_ACTIONS_PER_SERVICE."));
        }
        /* How many messages from devices on the network do we expect to be able to handle
        concurrently? */
        else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "MAX_CONCURRENT_CLIENT_MSG",
                                             &f_max_concurrent_client_msg)
                != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read MAX_CONCURRENT_CLIENT_MSG."));
        }
        /* How many DLNA device classes do we expect each device we discover to have?
        Currently there are only about 12 device types defined... */
        else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "MAX_DEVICE_DLNA_CLASSES",
                                             &max_service_dlna)
                != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read MAX_CONCURRENT_CLIENT_MSG."));
        }
        else if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "MAX_UPNP_LISTENERS",
                                             &f_max_upnp_listeners)
                != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read MAX_UPNP_LISTENERS."));
        }
        else
        {
            /* Empty */
        }

        if(SYSTEMCONFIG_CloseFile(fileHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to close config file"));
        }
    }

#ifdef SSM_UPNP_COMPONENT_ADD_STACK_TO_MEMPOOL
        /* in Fusion,    stacks are in SYSTEMUTIL */
        /* in Evolution, stacks are in these mem pools */
        /*Add stack size*/
        memory_size += SSM_UPNP_MAX_STACK_SIZE(stack_size, sysconf(_SC_THREAD_STACK_MIN));
        memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);
#endif

    /* Client's service lists - one per client */
    memory_size += (f_max_services_per_client * sizeof(SSM_UPNP_Client_Service)) * g_max_client_count;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(g_max_client_count);
    /* Client's service monitor list - one per client of however many services we let them monitor... */
    memory_size += sizeof(SSM_UPNP_ServiceMonitorList) * f_max_services_per_client * g_max_client_count;
    memory_size += MEMMAN_API_BYTE_OVERHEAD((f_max_services_per_client * g_max_client_count));
    /* Client's action lists - one per service per client of however many concurrent actions we want to allow. */
    memory_size += sizeof(SSM_UPNP_Service_ActionInvokeList) * f_max_services_per_client * g_max_client_count * max_actions_per_service;
    memory_size += MEMMAN_API_BYTE_OVERHEAD((f_max_services_per_client * g_max_client_count * max_actions_per_service));
    /* Client's service subscriptions - one for each clients service subscriptions on all devices we know about */
    memory_size += sizeof(SSM_UPNP_Service_Subscription) * f_max_services_per_client * g_max_client_count;
    memory_size += MEMMAN_API_BYTE_OVERHEAD((f_max_services_per_client * g_max_client_count));
    /* Messages received from external devices */
    memory_size += sizeof(SSM_UPNP_ClientEventData) * f_max_concurrent_client_msg;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(f_max_concurrent_client_msg);
    /* External device service lists - we only care about services that clients are monitoring. */
    memory_size += sizeof(SSM_UPNP_Service) * f_max_services_per_client * g_max_client_count;
    memory_size += MEMMAN_API_BYTE_OVERHEAD((f_max_services_per_client * g_max_client_count));

    /* Updates to client on service status - we will only ever be sending the update for one client at a time. */
    /* Array of service structures */
    memory_size += sizeof(SSM_UPNP_ClientServiceStruct *) * f_max_services_per_client;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);
    /* The structures themselves */
    memory_size += sizeof(SSM_UPNP_ClientServiceStruct) * f_max_services_per_client;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(f_max_services_per_client);
    /* UDN within the structures */
    memory_size += sizeof(char) * SSM_UPNP_DEVICE_UDN_SIZE * f_max_services_per_client;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(f_max_services_per_client);
    /* Service type within the structures */
    memory_size += sizeof(char) * SSM_UPNP_SERVICE_TYPE_SIZE * f_max_services_per_client;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(f_max_services_per_client);
    /* DLNA structures within the structures */
    memory_size += sizeof(SSM_UPNP_ClientDlnaStruct) * max_service_dlna * f_max_services_per_client;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(f_max_services_per_client);
    /* DLNA class strings within the DLNA structures within the structures */
    memory_size += sizeof(char) * SSM_UPNP_CLIENT_DEVICE_DLNA_CLASS_MAXLEN * max_service_dlna * f_max_services_per_client;
    memory_size += MEMMAN_API_BYTE_OVERHEAD((f_max_services_per_client * max_service_dlna));

    /* External devices that clients are interested in */
    memory_size += sizeof(SSM_UPNP_Device) * f_max_services_per_client * g_max_client_count;
    memory_size += MEMMAN_API_BYTE_OVERHEAD((f_max_services_per_client * g_max_client_count));

    /* Vendor device information callback */
    memory_size += sizeof(SSM_UPNP_ClientHdl) + sizeof(SSM_UPNP_Client_VendorDevices_cb) + (sizeof(char) * SSM_UPNP_IP_ADDR_LEN) + sizeof(uint32_t);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    /* UPnP listerners*/
    memory_size += f_max_upnp_listeners * sizeof(SSM_UPNP_Listener);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    /* Description download message */
    memory_size += sizeof(SSM_UPNP_Client_Download) * f_max_concurrent_client_msg;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(f_max_concurrent_client_msg);

    /* Description pending download message */
    memory_size += sizeof(void *) * f_max_concurrent_client_msg;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(f_max_concurrent_client_msg);

    /* Description download processing message */
    memory_size += sizeof(SSM_UPNP_Client_DownloadProcessing) * (g_max_client_count + 1U);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(g_max_client_count);

    SSM_UPNP_DBG_INFO(("Calculated CLIENT memory requirement as %u bytes",memory_size));
    SSM_UPNP_DBG_FN_EXIT(memory_size);
    return memory_size;
}

/**@brief Internal function to get the download index by url.
   @param[url] url URL to download.
   @param[out] download_index f_client_download_max_count will be passed out no free slot can be found.
*/
static bool SSM_UPNP_ClientGetDownloadIndex(char *url, char *device_uuid, uint32_t *download_index)
{
    uint32_t i = 0U, j = 0U, free_index = f_max_concurrent_downloads;
    bool embedded_device = false;
    SSM_UPNP_Client_Download *download_details = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientGetDownloadIndex");

    *download_index = f_max_concurrent_downloads;

    while( i < f_max_concurrent_downloads)
    {
        download_details = &f_SSM_UPNP_client->download_list[i];

        /*Found the first free download instance*/
        if ((download_details->url[0U] == '\0') &&
            (free_index == f_max_concurrent_downloads))
        {
            free_index = i;
        }
        if (strncmp(download_details->url, url, LINE_SIZE) == 0)
        {
            if (strncmp(download_details->discovery_msg.DeviceId, device_uuid, LINE_SIZE) == 0)
            {
                SSM_UPNP_DBG_INFO(("Attempted download URL(%s) matches an existing download index %u, free index %u",
                                          url,
                                          i,
                                          free_index));
                *download_index = i;
                break;
            }
            else
            {
                embedded_device = true;
            }
        }
        i++;
    }

    if (*download_index == f_max_concurrent_downloads) /* existing download not found so use free_index */
    {
        *download_index = free_index;
        if (*download_index != f_max_concurrent_downloads)
        {
            download_details = &f_SSM_UPNP_client->download_list[free_index];
            SSM_UPNP_ResetDiscoveryMsg ( &download_details->discovery_msg );
            
            for(j = 0U; j <= g_max_client_count; j++)
            {
                f_SSM_UPNP_client->download_list[free_index].p_processing[j].handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
                f_SSM_UPNP_client->download_list[free_index].p_processing[j].p_fn = NULL;
            }

            SSM_UPNP_DBG_INFO(("Found a free download index %u for URL '%s'",
                                      free_index,
                                      url));
        }
    }

    url = url;
    device_uuid = device_uuid;
    SSM_UPNP_DBG_FN_EXIT(*download_index);
    return embedded_device;
}


/**@brief Internal function to add download to pending download list
   @param[in] event_data MSearch/ALIVE event message block which includes the download information
*/
static uint32_t SSM_UPNP_ClientAddToPendingDownload(const SSM_UPNP_Client_Discovery *event_data)
{
    uint32_t i = 0U;
    uint32_t free_index = f_max_pending_downloads; /* free index or existing index with same data */
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientAddToPendingDownload");

    while( i < f_max_pending_downloads )
    {
        SSM_UPNP_Client_Discovery *data = &f_SSM_UPNP_client->pending_download_list[i];
        /* To find if the given event data is already within the pending list compare all the string fields */
        if( strncmp(data->Location, event_data->Location, LINE_SIZE) == 0)
        {
            if(strncmp( data->DeviceId, event_data->DeviceId, LINE_SIZE) == 0)
            {
                if(strncmp( data->DeviceType, event_data->DeviceType, LINE_SIZE) == 0)
                {
                    free_index = i;
                    break;           /* break means the add below changes nothing
                                        but we get the info message */
                }
            }
        }

        /* To find the unused slot device id field is checked for empty string */
        if ( (free_index == f_max_pending_downloads) && (data->DeviceId[0] == '\0'))
        {
            free_index = i;
        }
        i++;
    }

    /*Add to pending download list*/
    if (free_index < f_max_pending_downloads)
    {
        /* Copy the discovery message data to the download list */
        SSM_UPNP_StringCopy(f_SSM_UPNP_client->pending_download_list[free_index].DeviceId, event_data->DeviceId, (size_t)LINE_SIZE - 1U);
        SSM_UPNP_StringCopy(f_SSM_UPNP_client->pending_download_list[free_index].DeviceType, event_data->DeviceType, (size_t)LINE_SIZE - 1U);
        SSM_UPNP_StringCopy(f_SSM_UPNP_client->pending_download_list[free_index].Location, event_data->Location, (size_t)LINE_SIZE - 1U);
        f_SSM_UPNP_client->pending_download_list[free_index].client_handle = event_data->client_handle;
        f_SSM_UPNP_client->pending_download_list[free_index].MSearch = event_data->MSearch;
        f_SSM_UPNP_client->pending_download_list[free_index].Expires = event_data->Expires;         
        SSM_UPNP_DBG_INFO(("Add event 0x%x to pending list", event_data));
    }
    SSM_UPNP_DBG_FN_EXIT(free_index);
    return free_index;
}

/**@brief Internal function to process pending downloads
*/
static void SSM_UPNP_ClientProcessPendingDownload(void)
{
    uint32_t i = 0U;
    SSM_UPNP_Client_Discovery *event_data = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientProcessPendingDownload");

    while( i < f_max_concurrent_downloads)
    {
        SSM_UPNP_Client_Download *download_details = &f_SSM_UPNP_client->download_list[i];

        /*Found the first free download instance*/
        if( download_details->url[0U] == '\0' )
        {
            i = 0U;
            break;  /* found a free entry so its worth doing the second loop */
        }
        i++;
    }

    while( i < f_max_pending_downloads)
    {
        /* To find pending free slot check if device id is empty string */
        if (f_SSM_UPNP_client->pending_download_list[i].DeviceId[0] != '\0' )
        {
            /*Get pending download informations*/    
            event_data = &f_SSM_UPNP_client->pending_download_list[i];

            SSM_UPNP_DBG_INFO(("Processing pending event 0x%x", event_data));

            /*Re-process discovery message*/
            if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_ClientDiscoveryMsgProcess(event_data,
                                                                               true)))
            {
                SSM_UPNP_DBG_WARN(("Failed to process pending download"));
            }
            /*
                 Clear pending instance, the actual event data will be cleaned up by the downloader (whether it was successfull or failed).
                 note that this means the first entry is now null
                 so the next to be added to this list will get processed first
                 ie FIFO then LIFO except it may (usually) happen that the next to be added
                 is a service of a device part way through,
                 so in reality, each service response will fill the first entry and then empty it
                 we may be speeding up the completion of some at the expense of others
                 but no-one will notice
            */
            SSM_UPNP_ResetDiscoveryMsg ( &f_SSM_UPNP_client->pending_download_list[i] );            
            break;
        }
        i++;
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}

static void SSM_UPNP_Client_DiscoveryDownloadAsync_cb(int return_status,
                                                        uint8_t *buffer,
                                                        uint8_t *contentType,
                                                        void * cookie)
{
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DiscoveryDownloadAsync_cb");

    SSM_UPNP_DBG_INFO(("UPnP async download response status %d", return_status));

    if (cookie != NULL)
    {
        /*Ignore contentType*/
        if (contentType != NULL)
        {
            (void)(g_SSM_UPNP_download_ctx->freeFn(contentType));
            contentType = NULL;
        }

        /*Free buffer in case of UPnP error return status*/
        if ((return_status != UPNP_E_SUCCESS) && (buffer != NULL))
        {
            (void)(g_SSM_UPNP_download_ctx->freeFn(buffer));
            buffer = NULL;
        }

        /*Post event to thread to process this response*/
        payload.event_data.discovery_download_msg.buffer = buffer;
        payload.event_data.discovery_download_msg.download_data = (SSM_UPNP_Client_Download *)cookie;

#ifdef ENABLE_LP64_SUPPORT
        if (SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                    (uintptr_t)SSM_UPNP_CLIENT_EVENT_DISCOVERY_DESC_DOWNLOAD_RESPONSE,
                                    (void *)&payload,
                                    sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
        if (SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                    SSM_UPNP_CLIENT_EVENT_DISCOVERY_DESC_DOWNLOAD_RESPONSE,
                                    (void *)&payload,
                                    sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif                                    
        {
            SSM_UPNP_DBG_WARN(("Failed to send message:SSM_UPNP_CLIENT_EVENT_DISCOVERY_DESC_DOWNLOAD_RESPONSE to ITC queue"));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_DISCOVERY_DESC_DOWNLOAD_RESPONSE event..."));
        }
    }
    else if (buffer != NULL)
    {
        (void)(g_SSM_UPNP_download_ctx->freeFn(buffer));
    }
    else
    {/* no else */
    }
    contentType = contentType;
    SSM_UPNP_DBG_FN_EXIT(0);
}



/** @brief Start the UPNP library
 *
 * Called within the Client thread
 *
 *  @param[in] host_ip IP address of the host
 *
 *  @retval SSM_UPNP_STATUS_OK in case of success
 *  @retval SSM_UPNP_STATUS_ERROR in case of failure
 */
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpStart(const char * host_ip)
{
    int l_upnp_status = UPNP_E_SUCCESS;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DeviceEvent_Payload payload;
    char preferrred_Interface_name[16]={'\0'};


    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoUpnpStart");

    if(!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED))
    {

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
		(void)SSM_GetPreferredInterfaceName(preferrred_Interface_name);
#endif
        if (f_http_port == 0U)
        {
            /*Initialise UPNP library on the specific ip address (e.g. the adapter)*/
            if((l_upnp_status = UpnpInit(host_ip)) != UPNP_E_SUCCESS)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("UpnpInit() failed with status %d", l_upnp_status));
            }
        }

        /*Initialise UPNP library on the specific ip address (e.g. the adapter) and port number and also
        the interface name and size is passed for projects where multiple interfaces can co exist*/
        
        else if((l_upnp_status = UpnpInitEx(host_ip, (unsigned short)f_http_port, (unsigned short)f_ssdp_port, preferrred_Interface_name, sizeof(preferrred_Interface_name))) != UPNP_E_SUCCESS)
        {

            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("UpnpInitEx() failed with status %d", l_upnp_status));
        }
        else
        {
            status =  SSM_UPNP_STATUS_OK;
        }

        if (status != SSM_UPNP_STATUS_ERROR)
        {
            /*Set the flag to true to indicate UPNP is running at the moment*/
            SSM_UPNP_STATE_set_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED);

            SSM_UPNP_DBG_MIL(("Upnp library initialised on '%s' port %d (0 == port initialisation left to UPnP)", host_ip, f_http_port));
            if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&g_SSM_UPNP_xml_info,
                                                           g_SSM_UPNP_ctx,
                                                           (SYSTEMUTIL_DLIST_Count_t)f_max_xml_doc_count)))
            {
                SSM_UPNP_DBG_INFO(("initialised g_SSM_UPNP_xml_info"));
            }
        }

    }
    else
    {
        SSM_UPNP_DBG_INFO(("Incorrect state to start UPNP 0x%x", f_SSM_UPNP_Client_state));
    }

    l_upnp_status = l_upnp_status;

    if (status != SSM_UPNP_STATUS_ERROR)
    {
        /* Start the device second */
        payload.post_on_completion = true;
        (void)SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_INTERFACE_START);
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Stop the UPNP library
 *
 * Called within the client thread
 *
 *  @retval SSM_UPNP_STATUS_OK in case of success
 *  @retval SSM_UPNP_STATUS_ERROR in case of failure
 */
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpStop(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    int l_upnp_status = UPNP_E_SUCCESS;
    SSM_UPNP_DeviceEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoUpnpStop");

    /* Ensure that we are disabled */
    (void)SSM_UPNP_Client_DoUpnpDisable();

    /* Stop the Device first */
     payload.post_on_completion = true;
    (void)SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_INTERFACE_STOP);

    /* XML is stored in the XML Lib.
     * Ensure that this has been destroyed before the library is closed
     */
    SSM_UPNP_DBG_INFO(("About to free g_SSM_UPNP_xml_info"));
    status = SSM_UPNP_DestroyList(g_SSM_UPNP_xml_info);
    g_SSM_UPNP_xml_info = NULL;

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED))
    {
        /* Stop the UPNP library */
        SSM_UPNP_DBG_INFO(("Stop UPnP lib"));
        l_upnp_status = UpnpFinish();

        /* make sure that on the device side the web directory is set again */
        SSM_UPNP_PRIV_ResetWebDirectory();

        if(l_upnp_status != UPNP_E_SUCCESS)
        {
            SSM_UPNP_DBG_ERROR(("UpnpFinish() failed: status %d", l_upnp_status));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {
            SSM_UPNP_STATE_clear_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED);
            SSM_UPNP_DBG_MIL(("UPnP Library stopped successfully"));
        }
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Incorrect state to stop UPNP 0x%x", f_SSM_UPNP_Client_state));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

/** @brief Enable the client side UPNP operations.
 *
 * Called in Client thread
 *
 *  @retval SSM_UPNP_STATUS_OK in case of success
 *  @retval SSM_UPNP_STATUS_ERROR in case of failure
 */
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpEnable(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    bool try_search = false;
    SSM_UPNP_DeviceEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoUpnpEnable");

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED))
    {
        if(!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED))
        {
            /*Register client as UPnP client*/
            SSM_UPNP_DBG_INFO(("SSM UPnP client is not enabled, enable it now"));

            if(SSM_UPNP_ClientRegister(&f_SSM_UPNP_client->upnp_client_handle) != SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to register UPnP client"));
            }
            else
            {
                try_search = true;
                status = SSM_UPNP_STATUS_OK;
            }

        }
        else
        {
            SSM_UPNP_DBG_INFO(("Incorrect state to enable UPNP 0x%x", f_SSM_UPNP_Client_state));
        }
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Incorrect state to enable UPNP 0x%x", f_SSM_UPNP_Client_state));
    }

    if(status == SSM_UPNP_STATUS_OK)
    {
        /* Enable the device second */
        payload.post_on_completion = true;
        status = SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_INTERFACE_ENABLE);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            SSM_UPNP_DBG_WARN(("Failed to enable UPnP device interface"));
        }
        else
        {
            SSM_UPNP_STATE_set_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED);
        }
    }

    if(status == SSM_UPNP_STATUS_OK)
    {
        /* If the client was already enabled we may still want to trigger an M-Search */
        if (false == try_search)
        {
            bool empty = true;

            SSM_UPNP_DBG_INFO(("SSM UPnP client is already enabled"));

            /*Update SSM Client with monitored service */
            SSM_UPNP_DBG_INFO(("Update SSM Clients with monitored service"));

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(f_SSM_UPNP_client->device_list, &empty)))
            {
                SSM_UPNP_DBG_ERROR(("Failed to get state of device list"));
            }

            if (empty)
            {
                /* No devices yet, we'll want to do an Msearch if we have clients monitoring services already */
                try_search = true;
            }
            else
            {
                if (SSM_UPNP_ClientUpdateService(SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL,NULL,NULL,
                                                        SSM_UPNP_SERVICE_STATUS_ACTIVE,false,NULL) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_WARN(("Failed to update SSM Client with monitored service"));
                }
            }
        }

        if (try_search == true)
        {
            uint32_t i = 0U;

            /* M-Search for all device type if some virtual clients have registered to monitor services already */
            if (f_SSM_UPNP_client->virtual_client_list != NULL)
            {
                for (i = 0U; i < g_max_client_count; i++)
                {
                    if ((f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID) &&
                            (f_SSM_UPNP_client->virtual_client_list[i].virtual_client_enable == true) &&
                            (f_SSM_UPNP_client->virtual_client_list[i].service_monitor_list != NULL))
                    {
                        break;
                    }
                }

                /* Did we break early, if so we found a client with monitored services */
                if (i < g_max_client_count)
                {
                    SSM_UPNP_DBG_INFO(("MSearch..."));
                    if (SSM_UPNP_ClientMSearch(f_SSM_UPNP_client->upnp_client_handle,
                            SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL,
                            0U,
                            f_ssdp_mx,
                            NULL) != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(( "Client %d failed to search target ssdp:all on the network", f_SSM_UPNP_client->upnp_client_handle));
                    }
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("No virtual client list"));
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

/** @brief Enable the client side UPNP operations.
 *
 *  Called in Client thread
 *
 *  @retval SSM_UPNP_STATUS_OK in case of success
 *  @retval SSM_UPNP_STATUS_ERROR in case of failure
 */
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpDisable(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DeviceEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoUpnpDisable");

    /* Disable the device first */
    payload.post_on_completion = true;
    (void)SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_INTERFACE_DISABLE);

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED))
    {
        status = SSM_UPNP_STATUS_OK;

        /* Remove MSearch alarm if any*/
        if (f_SSM_UPNP_client->msearch_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
        {
            SSM_UPNP_DBG_INFO(("Still have un-responsed MSearch request, cancel the alarm now"));

            /* Cancel systemalarm*/
            if (SYSTEMALARM_Cancel(f_SSM_UPNP_client->msearch_alarm_handle) == SYSTEMALARM_STATUS_FAILED)
            {
                SSM_UPNP_DBG_ERROR(("Failed to cancel MSearch alarm"));
            }
            /* always reset the alarm handle*/
            f_SSM_UPNP_client->msearch_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        }

        /* Unregister the client lib) */
        if (SSM_UPNP_ClientUnRegister(f_SSM_UPNP_client->upnp_client_handle) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unregister UPnP client"));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Unregistered UPnP client"));
            f_SSM_UPNP_client->upnp_client_handle = SSM_UPNP_HDL_INVALID;

            SSM_UPNP_STATE_clear_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED);
        }

    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Create a UPnP Client
   @param[out] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP interface initialised
   @post SSM UPNP Client created.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Create(SSM_UPNP_ClientHdl *client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_Create");

    if(client_handle == NULL)
    {
        SSM_UPNP_DBG_WARN(("client_handle == NULL passed"));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {

        payload.post_on_completion = true;
        payload.event_data.p_client_handle = client_handle;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_CREATE);
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoCreate(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_VirtualClient *virtual_client = NULL;
    uint32_t i = 0U, j = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoCreate");

    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        *p_event->result = SSM_UPNP_STATUS_ERROR;

        if(f_SSM_UPNP_client->virtual_client_count == g_max_client_count)
        {
            SSM_UPNP_DBG_ERROR(("Max client count %u reached!", g_max_client_count));
        }
        /* Initialise the next virtual client */
        else
        {
            i = 0U;

            while((i < g_max_client_count) &&
                  (f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID))
            {
                i++;
            }

            if(i < g_max_client_count)
            {
                virtual_client = &(f_SSM_UPNP_client->virtual_client_list[i]);

                if(NULL == (virtual_client->service_list = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, f_max_services_per_client, sizeof(SSM_UPNP_Client_Service))))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to allocate memory for client's services list"));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Initialise service list"));

                    /*Initialise service data*/
                    for(j = 0U; j < f_max_services_per_client; j++)
                    {
                        virtual_client->service_list[j].service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
                        virtual_client->service_list[j].callback = NULL;
                        virtual_client->service_list[j].error_callback = NULL;
                        virtual_client->service_list[j].subs_user_tag = 0U;
                        virtual_client->service_list[j].invoked_action_list = NULL;
                    }

                    virtual_client->virtual_client_handle = ++f_client_handle_gen;
                    SSM_UPNP_DBG_INFO(("Memory allocated for virtual client's service list successfully"));
                    virtual_client->service_monitor_list = NULL;
                    virtual_client->virtual_client_enable = false;
                    *p_event->event_data.p_client_handle = virtual_client->virtual_client_handle;
                    *p_event->result = SSM_UPNP_STATUS_OK;
                    f_SSM_UPNP_client->virtual_client_count++;
                    SSM_UPNP_DBG_INFO(("SSM UPnP virtual client creation successful, client handle %d",
                                              *p_event->event_data.p_client_handle));
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to find free client slot"));
            }
        }

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    POST_MSG_COMPLETE(p_event, SSM_UPNP_STATUS_OK)

    SSM_UPNP_DBG_FN_EXIT(0U);

}

/**@brief Destroy a UPnP Client
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance has been created
   @post Client instance destroyed

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Destroy(SSM_UPNP_ClientHdl client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_Destroy");

    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_DESTROY);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoDestroy(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoDestroy");

    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        virtual_client_handle = p_event->virtual_client_handle;

        if(SSM_UPNP_ClientRemove(virtual_client_handle) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to remove device"));
        }
        else
        {
            status = SSM_UPNP_STATUS_OK;
            SSM_UPNP_DBG_INFO(("SSM UPnP client %d destroyed", virtual_client_handle));
        }

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    POST_MSG_COMPLETE(p_event, status)

    SSM_UPNP_DBG_FN_EXIT(0U);

}

/**@brief Enable a UPnP client instance
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP Client instance created
   @post UPNP Client instance enabled

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Enable(SSM_UPNP_ClientHdl client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_Enable");

    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_ENABLE);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/** @brief Set Client upnp string property.
 *
 * Called in Client thread
 */
static void SSM_UPNP_Client_DoSetClientStringProperty(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_ClientPropertyType property = p_event->event_data.upnp_string_property.property;
    uint16_t num_params = p_event->event_data.upnp_string_property.num_params;
    SYSTEMSTRING_Handle *param = p_event->event_data.upnp_string_property.param;
    UPNP_ClientPropertyType upnp_property = UPNP_ClientPropertyType_None;
    uint32_t i;
    uint32_t buffer_size = 0U;
    char** buffer;
    uint32_t actualLength = 0U;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoSetClientStringProperty");

    if((num_params == 0U) || (param == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter passed num_params=%u",num_params));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        /* convert SSM property type to upnp property type */
        switch(property)
        {
        case SSM_UPNP_ClientPropertyType_DeviceFilter:
            upnp_property = UPNP_ClientPropertyType_Device_filter;
            break;
        case SSM_UPNP_ClientPropertyType_UserAgent:
            upnp_property = UPNP_ClientPropertyType_User_agent;
            break;
        default:
            SSM_UPNP_DBG_WARN(("Invalid property type %d passed", property));
            status = SSM_UPNP_STATUS_BAD_PARAMETER_WARNING;
            break;
        }
    }

    if(SYSTEM_STATUS_IS_OK(status) && (param != NULL))
    {
        /* allocate array of strings for properties */
        buffer_size = (uint32_t)num_params*sizeof(char*);
        buffer = (char**)MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer_size);
        if(buffer == NULL)
        {
            SSM_UPNP_DBG_ERROR(("Error allocating parameter array"));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {
            for(i = 0U; i < num_params; i++)
            {
                buffer[i] = (char*)MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle, SSM_UPNP_CLIENT_PROPERTY_MAXLEN*sizeof(char));
                if(buffer[i] == NULL)
                {
                    SSM_UPNP_DBG_ERROR(("Error allocating parameter string, size=%u",SSM_UPNP_CLIENT_PROPERTY_MAXLEN*sizeof(char)));
                    status = SSM_UPNP_STATUS_ERROR;
                    /* Free property strings allocated so far */
                    while(i > 0U)
                    {
                        i--;
                        if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer[i])))
                        {
                            SSM_UPNP_DBG_ERROR(("Error freeing parameter string"));
                        }
                    }
                    break;
                }
            }
            if(SYSTEM_STATUS_IS_OK(status))
            {
                /* populate property string array */
                for(i = 0U; i < num_params; i++)
                {
                    if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetBytes(param[i],
                                              SYSTEMSTRING_ENCODING_UNCHANGED,
                                              SSM_UPNP_CLIENT_PROPERTY_MAXLEN,
                                              &actualLength,
                                              (uint8_t*)buffer[i])))
                    {
                        SSM_UPNP_DBG_ERROR(("SYSTEMSTRING_GetBytes failed, num_param=%u",i));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                    else
                    {
                        if (*(buffer[i] + actualLength) != '\0')
                        {
                            *(buffer[i] + actualLength) = '\0';
                        }
                        SSM_UPNP_DBG_INFO(("Property type %d, Value[%u] %s", property, i, buffer[i]));
                        status = SSM_UPNP_STATUS_OK;
                    }
                }
                if(SYSTEM_STATUS_IS_OK(status))
                {
                    /* Set the property value */
                    if(UPnPSetClientProperty (upnp_property, (int)num_params, buffer) != UPNP_E_SUCCESS)
                    {
                        SSM_UPNP_DBG_ERROR(("Error setting client parameter in UPNP library"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
                /* Free property strings */
                for(i = 0U; i < num_params; i++)
                {
                    if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer[i])))
                    {
                        SSM_UPNP_DBG_ERROR(("Error freeing parameter string"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
            }

            /* Free property string array */
            if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer)))
            {
                SSM_UPNP_DBG_ERROR(("Error freeing parameter array"));
                status = SSM_UPNP_STATUS_ERROR;
            }
        }
    }

    for (i = 0U; i < num_params; i++)
    {
        if (param[i] != NULL)
        {
            (void)SYSTEMSTRING_Destroy(param[i]);
        }
    }

    POST_MSG_COMPLETE(p_event, status)
}

/** @brief Set Client upnp language property.
 *
 * Called in Client thread
 *
 */
static void SSM_UPNP_Client_DoSetClientLangProperty(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_ClientPropertyType property = p_event->event_data.upnp_language_property.property;
    uint16_t num_params = p_event->event_data.upnp_language_property.num_params;
    SYSTEMLANG_ISO639 *param = p_event->event_data.upnp_language_property.param;
    UPNP_ClientPropertyType upnp_property = UPNP_ClientPropertyType_None;
    uint32_t i;
    uint32_t buffer_size = 0U;
    char** buffer;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEMLANG_ISO639_CODE iso639;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoSetClientLangProperty");

    if((num_params == 0U) || (param == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter passed, num_params=%u",num_params));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        /* convert SSM property type to upnp property type */
        switch(property)
        {
        case SSM_UPNP_ClientPropertyType_AcceptLanguage:
            upnp_property = UPNP_ClientPropertyType_Accept_language;
            break;
        default:
            SSM_UPNP_DBG_WARN(("Invalid property type %d passed", property));
            status = SSM_UPNP_STATUS_BAD_PARAMETER_WARNING;
            break;
        }
    }

    if(SYSTEM_STATUS_IS_OK(status) && (param != NULL))
    {
        /* allocate array of strings for properties */
        buffer_size = (uint32_t)num_params*sizeof(char*);
        buffer = (char**)MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer_size);
        if(buffer == NULL)
        {
            SSM_UPNP_DBG_ERROR(("Error allocating parameter array"));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {
            for(i = 0U; i < num_params; i++)
            {
                buffer[i] = (char*)MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle, 4U*sizeof(char));
                if(buffer[i] == NULL)
                {
                    SSM_UPNP_DBG_ERROR(("Error allocating parameter string, size=%u",4U*sizeof(char)));
                    status = SSM_UPNP_STATUS_ERROR;
                    /* Free property strings allocated so far */
                    while(i > 0U)
                    {
                        i--;
                        if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer[i])))
                        {
                            SSM_UPNP_DBG_ERROR(("Error freeing parameter string"));
                        }
                    }
                    break;
                }
            }
            if(SYSTEM_STATUS_IS_OK(status))
            {
                /* populate property string array */
                for(i = 0U; i < num_params; i++)
                {
                    if (!SYSTEM_STATUS_IS_OK(SYSTEMLANG_GetIso639Code(param[i], &iso639)))
                    {
                        SSM_UPNP_DBG_ERROR(("SYSTEMLANG_GetIso639Code failed, param_num=%u",i));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                    else
                    {
                        buffer[i][0] = (char)iso639.code[0];
                        buffer[i][1] = (char)iso639.code[1];
                        buffer[i][2] = (char)iso639.code[2];
                        buffer[i][3] = '\0';
                        SSM_UPNP_DBG_INFO(("Property type %d, Value[%u] %s", property, i, buffer[i]));
                        status = SSM_UPNP_STATUS_OK;
                    }
                }
                if(SYSTEM_STATUS_IS_OK(status))
                {
                    /* Set the property value */
                    if(UPnPSetClientProperty (upnp_property, (int)num_params, buffer) != UPNP_E_SUCCESS)
                    {
                        SSM_UPNP_DBG_ERROR(("Error setting client parameter in UPNP library"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
                /* Free property strings */
                for(i = 0U; i < num_params; i++)
                {
                    if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer[i])))
                    {
                        SSM_UPNP_DBG_ERROR(("Error freeing parameter string"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
            }

            /* Free property string array */
            if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, buffer)))
            {
                SSM_UPNP_DBG_ERROR(("Error freeing parameter array"));
                status = SSM_UPNP_STATUS_ERROR;
            }
        }
    }

    POST_MSG_COMPLETE(p_event, status)
}

static void SSM_UPNP_Client_DoEnable(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index = 0U;
    bool do_msearch = false;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoEnable");

    virtual_client_handle = p_event->virtual_client_handle;

    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_OK;

            if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true)
            {
                SSM_UPNP_DBG_INFO(("Client %d already enabled", virtual_client_handle));
            }
            else
            {
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable = true;
                SSM_UPNP_DBG_INFO(("SSM UPnP client %d is enabled", virtual_client_handle));

                /* If client has already called 'monitor services' before enabling the
                   client and upnp is up and running - do msearch now */
                if ((SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true) &&
                    (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list != NULL))
                {
                    do_msearch = true;
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", virtual_client_handle));
        }

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    POST_MSG_COMPLETE(p_event, status)

    if(do_msearch == true)
    {
        /*MSearch - ssdp:all*/
        if(SSM_UPNP_ClientMSearch(f_SSM_UPNP_client->upnp_client_handle,
                                         virtual_client_handle,
                                         virtual_client_index,
                                         f_ssdp_mx,
                                         NULL) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Client %d failed to search for ssdp:all on network", virtual_client_handle));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0U);

}
/**@brief Disable a UPnP Client instance
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_Disable(SSM_UPNP_ClientHdl client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_Disable");

    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_DISABLE);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoDisable(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoDisable");

    virtual_client_handle = p_event->virtual_client_handle;

    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /*Get virtual client index*/
        if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle, &virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            /*Disable any activities on this client*/
            if(SSM_UPNP_ClientVirClient_Disable(virtual_client_index) == SSM_UPNP_STATUS_OK)
            {
                /*Reset client enable flag*/
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable = false;
                status = SSM_UPNP_STATUS_OK;
                /*Remove download listener*/
                SSM_UPNP_ClientRemoveDownloadListener(virtual_client_handle);
                SSM_UPNP_DBG_INFO(("Client %d is successfully disabled", virtual_client_handle));
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to disable client %d", virtual_client_handle));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", virtual_client_handle));
        }

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    POST_MSG_COMPLETE(p_event, status)


    SSM_UPNP_DBG_FN_EXIT(0U);

}

/** @brief Retrieve the last UPNP exception. A client can call this when SSMs client API returns an error status to determine if a UPNP exception has occured.
               Exception is cleared on return.
    @param[in]  client_handle Client handle
    @param[out] upnp_exception The exception which has occurred since last call
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post
    Reasons for failure:
     -#
     -#
    This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetLastUpnpException (
    SSM_UPNP_ClientHdl client_handle,
    SYSTEM_EXCEPTION_Type *upnp_exception)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_GetLastUpnpException");

    if(upnp_exception == NULL)
    {
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.upnp_exception = upnp_exception;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_GET_LAST_UPNP_EXCEPTION);

        SSM_UPNP_DBG_INFO(("UPNP exception = %d", *upnp_exception));
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/** @brief Retrieve the last UPNP exception from event for a specific client handle
    client handle retrieved from p_event.
    upnp_execption placed in p_event
    @param[in,out]  p_event the event data
*/
static void SSM_UPNP_Client_DoGetLastUpnpException (SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoGetLastUpnpException");

    virtual_client_handle = p_event->virtual_client_handle;

    *p_event->event_data.upnp_exception = SYSTEM_EXCEPTION_TYPE_UNDEF;

    /*Get virtual client index*/
    if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
    {
        *p_event->event_data.upnp_exception = SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(
            f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error);
        SSM_UPNP_DBG_INFO(("UPNP error = %d exception = %d", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error,
                                                             *p_event->event_data.upnp_exception));

        f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = UPNP_E_SUCCESS;
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Invalid client handle %d", virtual_client_handle));
    }

    POST_MSG_COMPLETE(p_event, status)

    p_event = p_event;

    SSM_UPNP_DBG_FN_EXIT(0U);

}

/**@brief Request to rescan the services on the network. Shall refresh the list
   for the requested client, but updates only changes to the rest of the clients.
   @param[in] client_handle Client handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_ClientRescanServices(SSM_UPNP_ClientHdl client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientRescanServices");

    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_RESCAN_SERVICES);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoRescanServices(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    uint32_t i = 0U, service_usage = 0U;
    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    bool device_deleted = false;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoRescanServices");

    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        virtual_client_handle = p_event->virtual_client_handle;

        /*Get virtual client index*/
        if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            /*Check if a rescan request is already in progress*/
            if(f_SSM_UPNP_client->rescan_flag == true)
            {
                SSM_UPNP_DBG_INFO(("A rescan request is already in progress, try it later"));
            }
            else if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_WARN(("MSearch is in process, try later"));
            }
            else if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list != NULL)
            {
                /*Remove virtual service list on the virtual client if any*/
                for(i = 0U; i < f_max_services_per_client; i++)
                {
                    service_handle = f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle;

                    if(service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
                    {
                        /*Get service usage on all virtual clients*/
                        if(SSM_UPNP_ClientVirClient_ServiceGetUse(service_handle,
                                                                         &service_usage) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to get service usage"));
                        }
                        /*Remove this service information in the list if service usage is 1*/
                        else if(service_usage == 1U)
                        {
                            SSM_UPNP_DBG_INFO(("Remove service %d information from the list", service_handle));

                            if(SSM_UPNP_ClientRemoveService(service_handle, &device_deleted) != SSM_UPNP_STATUS_OK)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to remove service %d information", service_handle));
                            }
                            else
                            {
                                SSM_UPNP_DBG_INFO(("Successfully removed service %d information", service_handle));
                            }
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Removing service %d on client %d", service_handle, virtual_client_handle));
                        }

                        if( status == SSM_UPNP_STATUS_ERROR ) {/* break */}
                        else if(SSM_UPNP_ClientVirClient_ServiceDel(virtual_client_index, service_handle) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to remove service %d of virtual_client_index=%u",service_handle,virtual_client_index));
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Service %d is discarded on client %u", service_handle, virtual_client_handle));
                        }
                        if( status == SSM_UPNP_STATUS_ERROR )
                        {
                            break;
                        }
                    }
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("virtual service list is null"));
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", virtual_client_handle));
        }

        POST_MSG_COMPLETE(p_event, status)

        /*Rescan network*/
        if((status == SSM_UPNP_STATUS_OK) && (f_SSM_UPNP_client->rescan_flag == false))
        {
            if ((SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true) &&
                (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true))
            {
                /*Set Rescan flag and maintain a copy of rescanned client handle */
                f_SSM_UPNP_client->rescan_flag = true;
                f_SSM_UPNP_client->current_rescan_client_handle = virtual_client_handle;

                /*Search for all available device on the network*/
                if(SSM_UPNP_ClientMSearch(f_SSM_UPNP_client->upnp_client_handle,
                                                 virtual_client_handle,
                                                 virtual_client_index,
                                                 f_ssdp_mx,
                                                 NULL) != SSM_UPNP_STATUS_OK)
                {
                    f_SSM_UPNP_client->rescan_flag = false;
                    f_SSM_UPNP_client->current_rescan_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
                    SSM_UPNP_DBG_ERROR(("Client %d failed to search for ssdp:all on the network", virtual_client_handle));
                }
                else if(f_SSM_UPNP_client->current_rescan_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID)
                {
                    SSM_UPNP_DBG_INFO(("Client %d is enabled and searching for ssdp:all from the network", virtual_client_handle));
                }
                else
                {
                    f_SSM_UPNP_client->rescan_flag = false;
                    SSM_UPNP_DBG_INFO(("Client %d is enabled and searching for ssdp:all from the network is complete", virtual_client_handle));
                }
            }
            else
            {
                SSM_UPNP_DBG_WARN(("UPnP is not initialised or client is not enabled yet"));
            }
        }

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0U);

}

/**@brief Monitor the service list from the network given device type and service type. A client is expected to
   unsubscribe any active monitor before creating another one targetting the same set of services
   (for ex: sub-set or super-set of the service list already being monitored).
   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] device_type Device type intersted in. Shouldn't contain version information. NULL refers all devices.
   @param[in] device_version Device version intersted in. If device_type is NULL, SSM will ignore the version but monitor all devices.
   @param[in] service_type Service type intersted in. Shouldn't contain version information. NULL refers all sevices.
   @param[in] persistent_query Boolean value to say if this query need to be persistent.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_MonitorServices(SSM_UPNP_ClientHdl client_handle,
                                                     SSM_UPNP_Client_SubscribeServiceList_cb callback,
                                                     const char *device_type,
                                                     uint8_t device_version,
                                                     const char *service_type,
                                                     bool persistent_query)
{
    return SSM_UPNP_Client_MonitorServicesInternal(client_handle,
                                                   callback,
                                                   NULL,
                                                   NULL,
                                                   device_type,
                                                   device_version,
                                                   service_type,
                                                   persistent_query,
                                                   0U,
                                                   false);
}

/**@brief Monitor the service list from the network given device type and service type. A client is expected to
  unsubscribe any active monitor before creating another one targetting the same set of services
  (for ex: sub-set or super-set of the service list already being monitored).
  Client registers with SSM through this API will not receive service description document when calling back.
  @param[in] client_handle Client handle
  @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
  @param[in] filter_count Filter count client registers
  @param[in] filters Monitor filters client want to register
  @param[in] persistent_query Boolean value to say if this query need to be persistent.
  @retval #SSM_STATUS_OK
  @retval #SSM_STATUS_ERROR
  @pre  Client instance created.
  @post Client registered interested services.
  This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_MonitorServicesEx( SSM_UPNP_ClientHdl client_handle,
                                                 SSM_UPNP_Client_SubscribeServiceListEx_cb callback,
                                                 uint32_t filter_count,
                                                 SSM_UPNP_Client_MonitorServicesFilter *filters,
                                                 bool persistent_query )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_MonitorServicesEx");

    if ((filters == NULL) || (filter_count == 0U))
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Invalid filter, filter_count=%u",filter_count));
    }
    else
    {
        status = SSM_UPNP_Client_MonitorServicesInternalEx(client_handle,
                                                           callback,
                                                           NULL,
                                                           filter_count,
                                                           filters,
                                                           persistent_query,
                                                           0U);
    }

    filters = filters;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Monitor the service list from the network given device type and service type. A client is expected to
   unsubscribe any active monitor before creating another one targetting the same set of services
   (for ex: sub-set or super-set of the service list already being monitored).
   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has an update. Pass NULL to unsubscribe.
   @param[in] device_type Device type intersted in. Shouldn't contain version information. NULL refers all devices.
   @param[in] device_version Device version intersted in. If device_type is NULL, SSM will ignore the version but monitor all devices.
   @param[in] service_type Service type intersted in. Shouldn't contain version information. NULL refers all sevices.
   @param[in] persistent_query Boolean value to say if this query need to be persistent.
   @param[in] monitor_ex Boolean value to say if client register with MonitorServiceEx method.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance created.
   @post Client instance disabled.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_AddMonitorServices(SSM_UPNP_ClientHdl client_handle,
                                                 SSM_UPNP_Client_MonitorServiceList_cb callback,
                                                 const char *device_type,
                                                 uint8_t device_version,
                                                 const char *service_type,
                                                 bool persistent_query,
                                                 SSM_UPNP_UserTag user_tag,
                                                 bool monitor_ex)
{
    return SSM_UPNP_Client_MonitorServicesInternal(client_handle,
                                                   NULL,
                                                   NULL,
                                                   callback,
                                                   device_type,
                                                   device_version,
                                                   service_type,
                                                   persistent_query,
                                                   user_tag,
                                                   monitor_ex);
}

static SYSTEM_STATUS SSM_UPNP_Client_MonitorServicesInternal(SSM_UPNP_ClientHdl client_handle,
                                                             SSM_UPNP_Client_SubscribeServiceList_cb callback,
                                                             SSM_UPNP_Client_SubscribeServiceListEx_cb callback_ex,
                                                             SSM_UPNP_Client_MonitorServiceList_cb callback_int,
                                                             const char *device_type,
                                                             uint8_t device_version,
                                                             const char *service_type,
                                                             bool persistent_query,
                                                             SSM_UPNP_UserTag user_tag,
                                                             bool monitor_ex)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_MonitorServices");
    
    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;
    payload.event_data.monitor_services.callback = callback;
    payload.event_data.monitor_services.callback_ex = callback_ex;
    payload.event_data.monitor_services.callback_int = callback_int;
    payload.event_data.monitor_services.user_tag = user_tag;
    payload.event_data.monitor_services.device_version = device_version;
    payload.event_data.monitor_services.persistent_query = persistent_query;
    payload.event_data.monitor_services.monitor_ex = monitor_ex;
    payload.event_data.monitor_services.filter_count = 0U;
    payload.event_data.monitor_services.filters = NULL;

    if(NULL == device_type)
    {
        SSM_UPNP_StringCopy(payload.event_data.monitor_services.device_type, "*", (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
    }
    else
    {
        SSM_UPNP_StringCopy(payload.event_data.monitor_services.device_type, device_type, (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
    }

    if(NULL == service_type)
    {
        SSM_UPNP_StringCopy(payload.event_data.monitor_services.service_type, "*", (size_t)SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE - 1U);
    }
    else
    {
        SSM_UPNP_StringCopy(payload.event_data.monitor_services.service_type, service_type, (size_t)SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE - 1U);
    }

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_MONITOR_SERVICES);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS SSM_UPNP_Client_MonitorServicesInternalEx(SSM_UPNP_ClientHdl client_handle,
                                                               SSM_UPNP_Client_SubscribeServiceListEx_cb callback_ex,
                                                               SSM_UPNP_Client_MonitorServiceList_cb callback_int,
                                                               uint32_t filter_count,
                                                               SSM_UPNP_Client_MonitorServicesFilter *filters,
                                                               bool persistent_query,
                                                               SSM_UPNP_UserTag user_tag)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_Client_MonitorServicesFilter *l_filters = NULL;
    uint32_t i = 0U;
    bool property_filter_count = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_MonitorServicesInternalEx");

    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;
    payload.event_data.monitor_services.callback = NULL;
    payload.event_data.monitor_services.callback_ex = callback_ex;
    payload.event_data.monitor_services.callback_int = callback_int;
    payload.event_data.monitor_services.user_tag = user_tag;
    payload.event_data.monitor_services.persistent_query = persistent_query;
    payload.event_data.monitor_services.monitor_ex = true;
    payload.event_data.monitor_services.filter_count = filter_count;

    /*Copy filters*/
    if ((l_filters = (SSM_UPNP_Client_MonitorServicesFilter *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, filter_count, sizeof(SSM_UPNP_Client_MonitorServicesFilter))) != NULL)
    {
        SSM_UPNP_DBG_INFO(("Monitor service filter count %d", filter_count));

        for (i = 0U; i < filter_count; i++)
        {
            SSM_UPNP_DBG_INFO(("Monitor service filter type 0x%x", filters[i].type));

            l_filters[i].type = filters[i].type;
            l_filters[i].filter.device_property.string_handle = SYSTEMSTRING_NULL_HANDLE;

            switch (filters[i].type)
            {
                case SSM_UPNP_Client_MonitorServicesFilterType_DeviceType:

                    if(NULL == filters[i].filter.device_type.type)
                    {
                        SSM_UPNP_StringCopy(payload.event_data.monitor_services.device_type, "*", (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
                    }
                    else
                    {
                        SSM_UPNP_StringCopy(payload.event_data.monitor_services.device_type, filters[i].filter.device_type.type, (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
                    }
                    payload.event_data.monitor_services.device_version = filters[i].filter.device_type.version;
                    payload.event_data.monitor_services.filter_count--;

                    break;

                case SSM_UPNP_Client_MonitorServicesFilterType_ServiceType:

                    if(NULL == filters[i].filter.service_type.type)
                    {
                        SSM_UPNP_StringCopy(payload.event_data.monitor_services.service_type, "*", (size_t)SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE - 1U);
                    }
                    else
                    {
                        SSM_UPNP_StringCopy(payload.event_data.monitor_services.service_type, filters[i].filter.service_type.type, (size_t)SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE - 1U);
                    }

                    payload.event_data.monitor_services.filter_count--;

                    break;

                case SSM_UPNP_Client_MonitorServicesFilterType_DeviceProperty:
                    {
                        SSM_UPNP_DBG_INFO(("Adding device property filter type 0x%x", filters[i].filter.device_property.type));
                        l_filters[property_filter_count].filter.device_property.type = filters[i].filter.device_property.type;

                        if (filters[property_filter_count].filter.device_property.string_handle == SYSTEMSTRING_NULL_HANDLE)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_WARN(("Invalid string handle"));
                        }
                        else if (SYSTEMSTRING_Clone(filters[i].filter.device_property.string_handle,
                                                    &l_filters[property_filter_count].filter.device_property.string_handle) != SYSTEMSTRING_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("SYSTEMSTRING_Clone failed string handle 0x%x", filters[i].filter.device_property.string_handle));
                        }
                        else
                        {
                            /*Nothing to do*/
                            SSM_UPNP_DBG_INFO(("Cloned property handle 0x%x", l_filters[property_filter_count].filter.device_property.string_handle));
                            property_filter_count++;
                        }
                    }

                    break;

                default:
                    SSM_UPNP_DBG_WARN(("Monitor service filter type(0x%x) not supported", filters[i].type));
                    status = SSM_UPNP_STATUS_ERROR;
                    break;

            }
        }

        /*Free l_filters in case of error*/
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            for (i = 0U; i < filter_count; i++)
            {
                if (l_filters[i].filter.device_property.string_handle != SYSTEMSTRING_NULL_HANDLE)
                {
                    if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Destroy(l_filters[i].filter.device_property.string_handle)))
                    {
                        SSM_UPNP_DBG_ERROR(("SYSTEMSTRING_Destroy failed: handle 0x%x", l_filters[i].filter.device_property.string_handle));
                    }
                }
            }
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, l_filters);
        }
        else
        {
            if (payload.event_data.monitor_services.filter_count == 0U)
            {
                /*Free memory been allocated before if no device property filter added*/
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, l_filters);
                l_filters = NULL;
            }
            payload.event_data.monitor_services.filters = l_filters;
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
    }

    if (status != SSM_UPNP_STATUS_ERROR)
    {
        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_MONITOR_SERVICES);
    }

    filters = filters;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoMonitorServices(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ServiceMonitorList *current_serviceMonitor_node = NULL;
    SSM_UPNP_ServiceMonitorList *previous_serviceMonitor_node = NULL;
    bool serviceMonitor_node_found = false;
    bool new_monitor_node = false;
    uint32_t virtual_client_index = 0U;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    char l_device_type[SSM_UPNP_DEVICE_TYPE_SIZE] = "";
    char l_match_x_nds_device_type[SSM_UPNP_DEVICE_TYPE_SIZE] = "";

    SSM_UPNP_Client_SubscribeServiceList_cb callback = p_event->event_data.monitor_services.callback;
    SSM_UPNP_Client_SubscribeServiceListEx_cb callback_ex = p_event->event_data.monitor_services.callback_ex;
    SSM_UPNP_Client_MonitorServiceList_cb callback_int = p_event->event_data.monitor_services.callback_int;
    SSM_UPNP_UserTag user_tag = p_event->event_data.monitor_services.user_tag;
    const char *device_type = p_event->event_data.monitor_services.device_type;
    uint8_t device_version = p_event->event_data.monitor_services.device_version;
    const char *service_type = p_event->event_data.monitor_services.service_type;
    bool persistent_query = p_event->event_data.monitor_services.persistent_query;
    bool monitor_ex = p_event->event_data.monitor_services.monitor_ex;
    SSM_UPNP_Client_MonitorServicesFilter *property_filters = p_event->event_data.monitor_services.filters;
    uint32_t filter_count = p_event->event_data.monitor_services.filter_count;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoMonitorServices");


    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        virtual_client_handle = p_event->virtual_client_handle;

        /*Get virtual client index*/
        if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list == NULL)
            {
                /*Allocate memory for first monitored service list*/
                SSM_UPNP_DBG_INFO(("Monitored service list is null, allocate memory for the first node"));
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_ServiceMonitorList));

                if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list == NULL)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to allocate memory for service_monitor_list"));
                }
                else
                {
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list->next_node = NULL;
                    serviceMonitor_node_found = true;
                    new_monitor_node = true;
                }
            }

            current_serviceMonitor_node = f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list;
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to get virtual client index, client handle %d", virtual_client_handle));
        }

        if(status == SSM_UPNP_STATUS_OK)
        {
            /* If we asked to moniter for an X_NDS_Device_type what we map this to a device_type*/
            uint32_t i = 0U;
            for (i = 0U; i < g_SSM_UPNP_max_rootdevice_count; i++)
            {
                SSM_UPNP_DBG_INFO(("comparing %s and %s", device_type, g_SSM_UPNP_device_list[i].x_nds_device_type));
                if (strncmp(device_type, g_SSM_UPNP_device_list[i].x_nds_device_type, SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN) == 0)
                {
                    SSM_UPNP_StringCopy(l_device_type, g_SSM_UPNP_device_list[i].device_type, (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
                    device_type = l_device_type;

                    /* match the nds_device_type */
                    SSM_UPNP_StringCopy(l_match_x_nds_device_type, g_SSM_UPNP_device_list[i].x_nds_device_type, (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
                    SSM_UPNP_DBG_INFO(("Search for Device_Type %s X_NDS_Device_Type %s", device_type, l_match_x_nds_device_type));
                }
            }

            /*check if the service is already registered*/
            while((current_serviceMonitor_node != NULL) && (status == SSM_UPNP_STATUS_OK) && (serviceMonitor_node_found == false))
            {
                /*New filter: monitor service on a specific device*/
                if(strcmp(device_type, "*") != 0)
                {
                    /*This device type is already monitored*/
                    if(strcmp(current_serviceMonitor_node->service_monitor.DeviceType, device_type) == 0)
                    {
                        /*Check if device version is already monitored*/
                        if(device_version == current_serviceMonitor_node->service_monitor.device_version)
                        {
                            /* check if this is an NDS only query */
                            if (strncmp(l_match_x_nds_device_type, current_serviceMonitor_node->service_monitor.match_x_nds_device_type, SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN) == 0)
                            {
                                /*The device type and version is already monitored, then check the service type */
                                /*New filter: monitor all service types*/
                                if (strcmp(service_type, "*") == 0)
                                {
                                    SSM_UPNP_DBG_INFO(("Monitor all service type on device %s", device_type));
                                    /*All service types are already monitored, update the callback then*/
                                    if ((strcmp(current_serviceMonitor_node->service_monitor.ServiceType, "*") == 0))
                                    {
                                        SSM_UPNP_DBG_INFO(("All service type on device %s is already monitored", device_type));
                                    }
                                    /*Error: sub-set of service list is already monitored*/
                                    else
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_INFO(("Sub-set of service list is already monitored, service type NULL, device type %s", device_type));
                                    }
                                    serviceMonitor_node_found = true;
                                }
                                /*New filter: monitor specific service type*/
                                /*Error: super-set of service list is already monitored*/
                                else if (strcmp(current_serviceMonitor_node->service_monitor.ServiceType,"*") == 0)
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_INFO(("Super-set of service list is already monitored, service type NULL, device type %s", device_type));
                                }
                                /*New filter: monitor specific service type*/
                                /*Service type is already monitored, so update the callback*/
                                else if (strcmp(current_serviceMonitor_node->service_monitor.ServiceType, service_type) == 0)
                                {
                                    serviceMonitor_node_found = true;
                                    SSM_UPNP_DBG_INFO(("Service %s on device %s(version %d) is already monitored",
                                                              service_type,
                                                              device_type,
                                                              device_version));
                                }
                                else
                                {
                                    /**MISRA */
                                }
                            }
                        }
                    }
                    /*All device types are already monitored*/
                    else if(strcmp(current_serviceMonitor_node->service_monitor.DeviceType, "*") == 0)
                    {
                        if(strcmp(service_type, "*") != 0)
                        {
                            /*If existing monitored service type does not match the new service type filter, then append new monitor service node*/
                            if(strcmp(current_serviceMonitor_node->service_monitor.ServiceType, "*") != 0)
                            {
                                if(strcmp(current_serviceMonitor_node->service_monitor.ServiceType, service_type) != 0)
                                {
                                    SSM_UPNP_DBG_INFO(("Add new monitor service filter, device type NULL, service type %s", service_type));
                                    previous_serviceMonitor_node = current_serviceMonitor_node;
                                    break;
                                }
                            }
                        }

                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_INFO(("Sub-set of service list is already monitored, service type NULL, device type %s", device_type));
                    }
                    else{/*no else*/}
                }
                /*New filter: monitor service on all devices*/
                else
                {
                    /*All device types are already monitored*/
                    if(strcmp(current_serviceMonitor_node->service_monitor.DeviceType, "*") == 0)
                    {
                        /*New filter: monitor a specific service type*/
                        if(strcmp(service_type, "*") != 0)
                        {
                            /*Append new monotor service node if existing monitored service type does not matches the new service type filter*/
                            if(strcmp(current_serviceMonitor_node->service_monitor.ServiceType, service_type) == 0)
                            {
                                serviceMonitor_node_found = true;
                                SSM_UPNP_DBG_INFO(("Service %s on all devices is being monitored", service_type));
                            }
                            /*Super-set of service list is already monitored*/
                            else if(strcmp(current_serviceMonitor_node->service_monitor.ServiceType, "*") == 0)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_INFO(("Super-set of service list is already monitored, service type %s, device type NULL", service_type));
                            }
                            else {/*no else*/}
                        }
                        /*New filter: monitor all service types*/
                        /*All service types are already monitored, so update the callback*/
                        else if(strcmp(current_serviceMonitor_node->service_monitor.ServiceType, "*") == 0)
                        {
                            serviceMonitor_node_found = true;
                            SSM_UPNP_DBG_INFO(("All service types on all devices are already monitored"));
                        }
                        /*New filter: monitor all service types*/
                        /*Error: Sub-set of service list is already monitored*/
                        else
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_INFO(("Sub-set of service list is already monitored, service type %s, device type NULL", service_type));
                        }
                    }
                    /*Not all device types are already monitored*/
                    else
                    {
                        /*New filter: monitor a specific service type*/
                        if(strcmp(service_type, "*") != 0)
                        {
                            /*Error: Sub-set of service list is already monitored*/
                            if(strcmp(current_serviceMonitor_node->service_monitor.ServiceType, service_type) == 0)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_INFO(("Sub-set of service list is already monitored, service type %s, device type NULL", service_type));
                            }
                            /*Sub-set of service list is already monitored*/
                            else if(strcmp(current_serviceMonitor_node->service_monitor.ServiceType, "*") == 0)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_INFO(("Sub-set of service list is already monitored, service type %s, device type NULL", service_type));
                            }
                            else{/*no else*/}
                        }
                        /*Sub-set of service list is already monitored*/
                        else
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_INFO(("Sub-set of service list is already monitored, service type %s, device type NULL", service_type));
                        }
                    }
                }

                if((serviceMonitor_node_found == false) && (status == SSM_UPNP_STATUS_OK) )
                {
                    previous_serviceMonitor_node = current_serviceMonitor_node;
                    current_serviceMonitor_node = (SSM_UPNP_ServiceMonitorList *)current_serviceMonitor_node->next_node;
                }
            }

            if((serviceMonitor_node_found == false) && (status == SSM_UPNP_STATUS_OK) && (previous_serviceMonitor_node != NULL))
            {
                /*Append a new service monitor node in the list*/
                SSM_UPNP_DBG_INFO(("Can not found this service type in monitored service list, create a new node"));
                previous_serviceMonitor_node->next_node = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_ServiceMonitorList));

                if(previous_serviceMonitor_node->next_node == NULL)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to allocate memory for serviceMonitor_node"));
                }
                else
                {
                    serviceMonitor_node_found = true;
                    current_serviceMonitor_node = previous_serviceMonitor_node->next_node;
                    current_serviceMonitor_node->next_node = NULL;
                    new_monitor_node = true;
                }
            }

            POST_MSG_COMPLETE(p_event, status)

            /*Mentain the callback in client data structure, will be called when service list is updated*/
            if((serviceMonitor_node_found == true) && (status == SSM_UPNP_STATUS_OK) && (current_serviceMonitor_node != NULL))
            {
                SSM_UPNP_DBG_INFO(("Fill in monitored service information"));
                current_serviceMonitor_node->service_monitor.callback = callback;
                current_serviceMonitor_node->service_monitor.callback_ex = callback_ex;
                current_serviceMonitor_node->service_monitor.callback_int = callback_int;
                current_serviceMonitor_node->service_monitor.user_tag = user_tag;
                current_serviceMonitor_node->service_monitor.monitor_ex = monitor_ex;
                current_serviceMonitor_node->service_monitor.filters = property_filters;
                current_serviceMonitor_node->service_monitor.filter_count = filter_count;

                if((callback == NULL) && (callback_ex == NULL) && (callback_int == NULL))
                {
                    SSM_UPNP_DBG_INFO(("SSM client is no longer interested in receiving service updates"));
                }

                /*Make a copy of service monitor information*/
                current_serviceMonitor_node->service_monitor.persistent_query = persistent_query;
                current_serviceMonitor_node->service_monitor.device_version = device_version;
                /*Monitor service on a specific device*/
                SSM_UPNP_StringCopy(current_serviceMonitor_node->service_monitor.DeviceType, device_type, (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
                SSM_UPNP_StringCopy(current_serviceMonitor_node->service_monitor.ServiceType, service_type, (size_t)SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE - 1U);
                SSM_UPNP_StringCopy(current_serviceMonitor_node->service_monitor.match_x_nds_device_type, l_match_x_nds_device_type, (size_t)SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN - 1U);
                SSM_UPNP_DBG_INFO(("Monitoring service type %s,device type %s, device version %d, persistent query %d",
                                          current_serviceMonitor_node->service_monitor.ServiceType,
                                          device_type,
                                          device_version,
                                          persistent_query));

                /*Search for new target if upnp client is enabled and new monitor service node is appended*/
                if ((SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true) &&
                    (new_monitor_node == true) &&
                    (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true))
                {
                    SSM_UPNP_DBG_INFO(("Searching for device type %s on the network", current_serviceMonitor_node->service_monitor.DeviceType));

                    if(SSM_UPNP_ClientMSearch(f_SSM_UPNP_client->upnp_client_handle,
                                                     virtual_client_handle,
                                                     virtual_client_index,
                                                     f_ssdp_mx,
                                                     NULL) != SSM_UPNP_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to send MSearch request"));
                    }
                }
            }
        }
        else
        {
            POST_MSG_COMPLETE(p_event, status)
        }

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

}

/**@brief Perform a search for vendor specific devices on the network given.
   This is a 'one shot' request and SSM will not monitor the device.

   The resulting search request is constructed as follows:

   "urn:<vendor_name>:device:<device_type>:<device_version>"

   It is the clients responsibility to re-request the device discovery if it
   wishes to know if the device is still available.
   The search expiry time is notified in the callback.

   @param[in] client_handle Client handle
   @param[in] callback to be called by SSM when it has a response
   @param[in] vendor_name Vendor name to be used to construct the device search request.
   @param[in] device_type Device type of interest. Shouldn't contain version information.
   @param[in] device_version Device version of interest.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_DiscoverVendorDevices(SSM_UPNP_ClientHdl client_handle,
                                                           SSM_UPNP_Client_VendorDevices_cb callback,
                                                           const char *vendor_name,
                                                           const char *device_type,
                                                           uint8_t device_version)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DiscoverVendorDevices");

    SSM_UPNP_DBG_PARAM(("client_handle 0x%x callback 0x%x vendor_name %s device_type %s device_version %i",
                               client_handle,
                               callback,
                               (vendor_name != NULL)? vendor_name:"NULL",
                               (device_type != NULL)? device_type:"NULL",
                               device_version));


    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;
    payload.event_data.discover_vendor_devices.callback = callback;
    (void)snprintf(payload.event_data.discover_vendor_devices.search_string, SSM_UPNP_SEARCH_STR_SIZE, "urn:%s:device:%s:%d", vendor_name, device_type, device_version);

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_DISCOVER_DEVICES);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoDiscoverVendorDevices(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    bool do_msearch = false;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoDiscoverVendorDevices");

    virtual_client_handle = p_event->virtual_client_handle;

    /*Get virtual client index*/
    if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle, &virtual_client_index) == SSM_UPNP_STATUS_OK)
    {
        /* This is a one shot request - client and UPNP must be enabled first */
        if ((SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true) &&
            (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true))
        {
            f_SSM_UPNP_client->virtual_client_list[virtual_client_index].vendor_device_cb = p_event->event_data.discover_vendor_devices.callback;

            status = SSM_UPNP_STATUS_OK;

            if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                SSM_UPNP_DBG_WARN(("Vendor device search is already in progress, try later"));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                do_msearch = true;
            }
        }
        else
        {
            SSM_UPNP_DBG_WARN(("Client not enabled or UPNP not enabled yet"));
        }
    }

    POST_MSG_COMPLETE(p_event, status)

    if(do_msearch == true)
    {
        if(SSM_UPNP_ClientMSearch(f_SSM_UPNP_client->upnp_client_handle,
                                         virtual_client_handle,
                                         virtual_client_index,
                                         f_ssdp_mx,
                                         p_event->event_data.discover_vendor_devices.search_string) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to send MSearch request"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0U);

}

/**@brief Discard service from the service list.
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service been added in client.
   @post Service instance disabled.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_DiscardService(SSM_UPNP_ClientHdl client_handle,
                                                    SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DiscardService");

    payload.post_on_completion = true;
    payload.virtual_client_handle = client_handle;
    payload.event_data.service_handle = service_handle;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_DISCARD_SERVICE);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoDiscardService(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index = 0U;
    uint32_t service_usage = 0U;
    bool device_discarded = false;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DiscardService");

    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        virtual_client_handle = p_event->virtual_client_handle;

        /*Get virtual client index*/
        if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable != true)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_INFO(("Can not discard service %d as client %d is enabled", p_event->event_data.service_handle, virtual_client_handle));
            }
            else if(p_event->event_data.service_handle == SSM_UPNP_SERVICE_HDL_INVALID)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Invalid service handle"));
            }
            else
            {
                bool empty = true;

                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(f_SSM_UPNP_client->device_list, &empty)))
                {
                    SSM_UPNP_DBG_ERROR(("Unable to determine device list status"));
                }

                if(empty)
                {
                    SSM_UPNP_DBG_INFO(("No device in the list"));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Discard service %d",p_event->event_data.service_handle));

                    /*Check service usage*/
                    if(SSM_UPNP_ClientVirClient_ServiceGetUse(p_event->event_data.service_handle, &service_usage) != SSM_UPNP_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to get service usage"));
                    }
                    else if(service_usage == 1U)
                    {
                        /*Destroy service information if service usage is 1*/
                        SSM_UPNP_DBG_INFO(("Service usage is 1, so removing service information"));

                        if(SSM_UPNP_ClientRemoveService(p_event->event_data.service_handle, &device_discarded) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Error in removing service"));
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Successfully discard service %d", p_event->event_data.service_handle));
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Discarding service %d on client %d", p_event->event_data.service_handle, virtual_client_handle));
                    }

                    if(SSM_UPNP_ClientVirClient_ServiceDel(virtual_client_index, p_event->event_data.service_handle) != SSM_UPNP_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to remove service from virtual client list"));
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Successfully discard service %d", p_event->event_data.service_handle));
                    }
                }
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to get virtual client index, client handle %d", virtual_client_handle));
        }

        POST_MSG_COMPLETE(p_event, status)



        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

}

/**@brief Invoke an action on a device
   @param[in] client_handle Client handle
   @param[in] service_handle Sevice handle
   @param[in] user_tag User data to be returned back with callback. This was created by SSM
              to represent a service.
   @param[in] action_name Action name
   @param[in] action_request Action body in a xml document. Client
              creates it and passes the ownership to SSM. The first element
              (e.g. <u:actionName xmlns:u="urn:schemas-upnp-org:service:serviceType:version">)
              in this IXML needs to have the namespace set in the DOMtree.
   @param[in] callback Function to be called upon an action request is processed.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Set state variables operations successful.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_InvokeAction( SSM_UPNP_ClientHdl client_handle,
                                            SSM_UPNP_ServiceHdl service_handle,
                                            SSM_UPNP_UserTag user_tag,
                                            const char* action_name,
                                            SYSTEMUTIL_XML_Document_t action_request,
                                            SSM_UPNP_Client_Action_cb callback )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_InvokeAction");

    if(action_name == NULL)
    {
        SSM_UPNP_DBG_WARN(("Invalid (null) action name"));
    }
    else if(service_handle == SSM_UPNP_SERVICE_HDL_INVALID)
    {
        SSM_UPNP_DBG_WARN(("Invalid service handle"));
    }
    else if(client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID)
    {
        SSM_UPNP_DBG_WARN(("Invalid client handle"));
    }
    else if((action_request == NULL) || (callback == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.invoke_action.callback = callback;
        payload.event_data.invoke_action.service_handle = service_handle;
        payload.event_data.invoke_action.user_tag = user_tag;
        SSM_UPNP_StringCopy(payload.event_data.invoke_action.ActionName, action_name, (size_t)SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN - 1U);
        payload.event_data.invoke_action.action_request = action_request;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_INVOKE_ACTION);
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoInvokeAction(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index = 0U;
    uint32_t service_list_index = 0U;
    bool service_found = false;
    char actionURL[SSM_UPNP_ACTION_URL_SIZE] = "";
    SSM_UPNP_Device *current_device_node = NULL;
    SSM_UPNP_Service_ActionInvokeList *current_actionInvoke_node = NULL;
    SSM_UPNP_Service_ActionInvokeList *previous_actionInvoke_node = NULL;
    SSM_UPNP_Service *current_service_node = NULL;
    SSM_UPNP_Client_Service *service_element = NULL;
    bool mutex_locked = false;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SYSTEMUTIL_XML_Document_t xml_doc;
    SYSTEMUTIL_XML_NodeList_t service_type_nodelist = NULL;
    SYSTEMUTIL_XML_Node_t service_type_node = NULL;
    SYSTEMUTIL_XML_Attr_t service_type_attr = NULL;
    bool service_type_found = false;
    DOMString service_type_string = (DOMString)"";
    char service_type[SSM_UPNP_SERVICE_TYPE_SIZE] = "";

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoInvokeAction");

    xml_doc = p_event->event_data.invoke_action.action_request;

    /* Get the ServiceType attribute */
    service_type_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(xml_doc, (DOMString)"*");
    if (service_type_nodelist != NULL)
    {
        service_type_node = SYSTEMUTIL_XML_NodeList_item(service_type_nodelist, 0U);
        service_type_attr = SYSTEMUTIL_XML_Element_getAttributeNode((SYSTEMUTIL_XML_Element_t)service_type_node, (DOMString)"xmlns:u");
        if (service_type_attr == NULL)
        {
            service_type_found = false;
        }
        else
        {
            service_type_string = (DOMString)SYSTEMUTIL_XML_Node_getNodeValue((SYSTEMUTIL_XML_Node_t)service_type_attr);
            SSM_UPNP_DBG_INFO(("service_type_attr='%s", service_type_string));

            service_type_found = true;
        }
        SYSTEMUTIL_XML_NodeList_free(service_type_nodelist);

    }
    else
    {
        SSM_UPNP_DBG_WARN(("No elements in invokeAction XML !"));
        service_type_found = false;
    }

    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        mutex_locked = true;
        virtual_client_handle = p_event->virtual_client_handle;
        /*Get virtual client index*/
        if (SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            if ((SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true) &&
                (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true))
            {
                bool empty = true;

                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(f_SSM_UPNP_client->device_list, &empty)))
                {
                    SSM_UPNP_DBG_ERROR(("Unable to determine device list status"));
                }

                if (empty)
                {
                    SSM_UPNP_DBG_INFO(("No device in the list"));
                }
                else
                {
                    /*Get virtual service element*/
                    for (service_list_index = 0U; service_list_index < f_max_services_per_client; service_list_index++)
                    {
                        if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list != NULL)
                        {
                            if (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[service_list_index].service_handle == p_event->event_data.invoke_action.service_handle)
                            {
                                service_element = &(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[service_list_index]);
                                SSM_UPNP_DBG_INFO(("Found service %d from virtual service list", p_event->event_data.invoke_action.service_handle));
                                break;
                            }
                        }
                        else
                        {
                            SSM_UPNP_DBG_ERROR(("Service list is null"));
                            service_list_index = f_max_services_per_client; /* klocwork only one break allowed */
                        }
                    }

                    /*Get service information*/
                    if(service_element != NULL)
                    {
                        SYSTEMUTIL_DLIST_ListNode_t dev_list_node;
                        SYSTEMUTIL_DLIST_ListNode_t srv_list_node;

                        dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                                              &p_event->event_data.invoke_action.service_handle,
                                                              SSM_UPNP_FindListNode_DeviceByServiceHandle);

                        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
                        {
                            SSM_UPNP_DListNode *p_node_data = SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                            /*Get service information - action URL*/
                            current_device_node = (SSM_UPNP_Device *) p_node_data->node_data;

                            srv_list_node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                                                  &p_event->event_data.invoke_action.service_handle,
                                                                  SSM_UPNP_FindListNode_ServiceByHandle);

                            if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != srv_list_node)
                            {
                                p_node_data = SYSTEMUTIL_DLIST_NodeGet(srv_list_node);
                                current_service_node = (SSM_UPNP_Service *) p_node_data->node_data;
                                SSM_UPNP_StringCopy(actionURL, current_service_node->ControlURL, (size_t)SSM_UPNP_ACTION_URL_SIZE - 1U);
                                service_found = true;
                                SSM_UPNP_DBG_INFO(("Get service information, service handle %d, service type is %s, ControlURL is %s", p_event->event_data.invoke_action.service_handle, current_service_node->ServiceType, actionURL));
                            }
                        }
                    }
                }

                if((service_found == true) && (service_element != NULL) && (current_service_node != NULL))
                {
                    /*Add this action to action list*/
                    if(service_element->invoked_action_list == NULL)
                    {
                        SSM_UPNP_DBG_INFO(("Allocate memory for invoked action list"));
                        service_element->invoked_action_list = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Service_ActionInvokeList));

                        if(service_element->invoked_action_list == NULL)
                        {
                            SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_CallocStaticP"));
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Allocated memory for invoked action node: %s", p_event->event_data.invoke_action.ActionName));
                            current_actionInvoke_node = service_element->invoked_action_list;
                            current_actionInvoke_node->next_node = NULL;
                            status = SSM_UPNP_STATUS_OK;
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("invoked action list is not null"));
                        current_actionInvoke_node = service_element->invoked_action_list;

                        while(current_actionInvoke_node->next_node != NULL)
                        {
                            current_actionInvoke_node = (SSM_UPNP_Service_ActionInvokeList *)current_actionInvoke_node->next_node;
                        }

                        previous_actionInvoke_node = current_actionInvoke_node;
                        current_actionInvoke_node->next_node = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Service_ActionInvokeList));

                        if(current_actionInvoke_node->next_node == NULL)
                        {
                            SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                            current_actionInvoke_node = current_actionInvoke_node->next_node;
                        }
                        else
                        {
                            current_actionInvoke_node = (SSM_UPNP_Service_ActionInvokeList *)current_actionInvoke_node->next_node;
                            current_actionInvoke_node->next_node = NULL;
                            status = SSM_UPNP_STATUS_OK;
                        }
                    }

                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("Can not get service %d information", p_event->event_data.invoke_action.service_handle));
                }
            }
            else
            {
                SSM_UPNP_DBG_WARN(("UPnP is not initialised or client %d is not enabled", p_event->virtual_client_handle));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", p_event->virtual_client_handle));
        }

        if( !SYSTEM_STATUS_IS_OK(status) &&
           (p_event->event_data.invoke_action.action_request != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE) )
        {
            /*Free action request XML doc*/
            SYSTEMUTIL_XML_Document_free(p_event->event_data.invoke_action.action_request);
        }

        if((SYSTEM_STATUS_IS_OK(status)) &&
           (current_actionInvoke_node != NULL) && (current_device_node != NULL) && (current_service_node != NULL))
        {
            SSM_UPNP_VirtualClient * virclient = &f_SSM_UPNP_client->virtual_client_list[virtual_client_index];
            uint32_t timeout = (virclient->action_invoke_timeout != SSM_UPNP_CLIENT_TIMEOUT_INVALID)
                                                      ? (virclient->action_invoke_timeout)
                                                      : SSM_UPNP_ACTION_RESPONSE_TIMEOUT;
            /*Maintain action information*/
            SSM_UPNP_StringCopy(current_actionInvoke_node->invoked_action.ActionName, p_event->event_data.invoke_action.ActionName, (size_t)SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN - 1U);
            SSM_UPNP_StringCopy(current_actionInvoke_node->invoked_action.device_udn, current_device_node->UDN, (size_t)SSM_UPNP_DEVICE_UDN_SIZE - 1U);
            SSM_UPNP_StringCopy(current_actionInvoke_node->invoked_action.service_type, current_service_node->ServiceType, (size_t)SSM_UPNP_SERVICE_TYPE_SIZE - 1U);
            current_actionInvoke_node->invoked_action.service_handle = p_event->event_data.invoke_action.service_handle;
            current_actionInvoke_node->invoked_action.callback = p_event->event_data.invoke_action.callback;
            current_actionInvoke_node->invoked_action.user_tag = p_event->event_data.invoke_action.user_tag;
            current_actionInvoke_node->invoked_action.client_handle = p_event->virtual_client_handle;
            f_invoke_action_handle++;
            current_actionInvoke_node->invoked_action.action_handle = SSM_UPNP_ACTION_HANDLE_CREATE(
                                                                                virtual_client_index,
                                                                                  service_list_index,
                                                                              f_invoke_action_handle);
            current_actionInvoke_node->invoked_action.cookie = p_event->event_data.invoke_action.cookie;
            current_actionInvoke_node->next_node = NULL;

            {
                int l_upnp_status;

                /* If we have found a ServiceType attribute in the action request we'll use that one */
                /* If not we'll use the current service data                                         */

                if (service_type_found)
                {
                    strncpy(service_type, (char *)service_type_string, SSM_UPNP_SERVICE_TYPE_SIZE-1U);
                }
                else
                {
                    strncpy(service_type, current_service_node->ServiceType, SSM_UPNP_SERVICE_TYPE_SIZE-1U);
                }


                if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
                }
                else
                {
                    mutex_locked = false;
                }

                SSM_UPNP_DBG_INFO(("Action %s, alarm handle is %d", p_event->event_data.invoke_action.ActionName, current_actionInvoke_node->invoked_action.action_handle));

                SSM_UPNP_DBG_INFO(("Send action request, client handle: %d, device_udn: %s, service_type %s, service handle %d, action name: %s",
                                          p_event->virtual_client_handle,
                                          current_device_node->UDN,
                                          service_type,
                                          p_event->event_data.invoke_action.service_handle,
                                          p_event->event_data.invoke_action.ActionName));

                /*Send action request*/
                if ((l_upnp_status = UpnpSendActionAsync(f_SSM_UPNP_client->upnp_client_handle,
                                                          (int)timeout,
                                                          (const char *) actionURL,
                                                           service_type,
                                                           current_device_node->UDN,
                                                           p_event->event_data.invoke_action.action_request,
                                                           SSM_UPNP_ClientCallbackEventHandler,
                                                           (const void *) SSM_UPNP_INT_TO_PTR(current_actionInvoke_node->invoked_action.action_handle))) != UPNP_E_SUCCESS)
                {
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = l_upnp_status;
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_WARN(("Client %d failed to send action request: action name %s, upnp status %d", p_event->virtual_client_handle, p_event->event_data.invoke_action.ActionName, l_upnp_status));
                    current_actionInvoke_node->invoked_action.action_handle = SSM_UPNP_ACTION_HANDLE_INVALID;
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Successfully sent action request"));
                }

                l_upnp_status = l_upnp_status;

            }

            if(p_event->event_data.invoke_action.action_request != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
            {
                /*Free action request XML doc*/
                SYSTEMUTIL_XML_Document_free(p_event->event_data.invoke_action.action_request);
            }

            /*Error handling*/
            if((status != SSM_UPNP_STATUS_OK) && (current_actionInvoke_node != NULL))
            {
                SSM_UPNP_DBG_ERROR(("Error occurs, free the action node"));

                /*Free action node*/
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, current_actionInvoke_node);

                if(previous_actionInvoke_node != NULL)
                {
                    previous_actionInvoke_node->next_node = NULL;
                }
                else if(service_element!= NULL)
                {
                    service_element->invoked_action_list = NULL;
                }
                else
                { /* no else */
                }
            }
        }

        POST_MSG_COMPLETE(p_event, status)

        /* Unlock mutex */
        if(mutex_locked == true)
        {
            if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
            }
            else
            {
                mutex_locked = false;
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

}

/**@brief Subscribe to the events for a specific service on a device
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle
   @param[in] user_tag User data to be returned back with callback
   @param[in] event_callback callback to be called when events are received
   @param[in] error_callback callback to be called when errors
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Event subscription successful

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_SubscribeServiceEventsEx(SSM_UPNP_ClientHdl client_handle,
                                                            SSM_UPNP_ServiceHdl service_handle,
                                                            SSM_UPNP_UserTag user_tag,
                                                            SSM_UPNP_Client_Event_cb event_callback,
                                                            SSM_UPNP_Client_Error_cb error_callback)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_SubscribeServiceEventsEx");

    if((event_callback == NULL) || (service_handle == SSM_UPNP_SERVICE_HDL_INVALID))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.subscribe_event.service_handle = service_handle;
        payload.event_data.subscribe_event.user_tag = user_tag;
        payload.event_data.subscribe_event.callback = event_callback;
        payload.event_data.subscribe_event.error_callback = error_callback;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_SUBSCRIBE);
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS SSM_UPNP_Client_Subscribe_SetVirtualClientServiceListValues(uint32_t virtual_client_index, SSM_UPNP_ServiceHdl service_handle,
        SSM_UPNP_Client_Event_cb callback, SSM_UPNP_Client_Error_cb error_callback, SSM_UPNP_UserTag subs_user_tag, bool check_null_callback, bool * set_callbacks)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_Subscribe_SetVirtualClientServiceListValues");

    for(i = 0U; i < f_max_services_per_client; i++)
    {
        if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle == service_handle)
        {
            if((check_null_callback) && (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].callback != NULL))
            {
                SSM_UPNP_DBG_WARN(("Service %d is already being subscribed by client %d", service_handle, virtual_client_index));
            }
            else
            {
                /*Pass subscription callback and user tag*/
                SSM_UPNP_DBG_INFO(("Found service %d on client %d, pass subscription info", service_handle, virtual_client_index));
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].callback       = callback;
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].error_callback = error_callback;
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].subs_user_tag  = subs_user_tag;

                if (NULL != set_callbacks)
                {
                    *set_callbacks = true;
                }

                status = SSM_UPNP_STATUS_OK;
            }

            break;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoSubscribeServiceEvents(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index = 0U;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_Service *service = NULL;
    SSM_UPNP_Service_Subscription *current_subscription_node = NULL;
    bool new_subscription = false;
    bool mutex_locked = false;
    bool set_callbacks = false;
    SSM_UPNP_ServiceHdl service_handle;
    int l_upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoSubscribeServiceEvents");

    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        mutex_locked = true;
        virtual_client_handle = p_event->virtual_client_handle;
        service_handle = p_event->event_data.subscribe_event.service_handle;

        /*Get virtual client index*/
        if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle, &virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            /*Find out service information by service handle*/
            if(SSM_UPNP_ClientService_Find(service_handle, &service, NULL) == SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_INFO(("Found service %d information", service_handle));

                /*Prepare subscription request*/
                if ((SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true) &&
                    (service!= NULL) &&
                    (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true))
                {
                    if(service->subscription == NULL)
                    {
                        /*Allocate memory for service subscription list data structure*/
                        SSM_UPNP_DBG_INFO(("Allocate memory for service subscription list"));
                        service->subscription = (SSM_UPNP_Service_Subscription *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Service_Subscription));

                        if(service->subscription == NULL)
                        {
                            SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_CallocStaticP"));
                        }
                        else
                        {
                            new_subscription = true;
                            current_subscription_node = service->subscription;

                            SSM_UPNP_DBG_INFO(("Fill in subscription information"));

                            /*Fill in subscription information*/
                            current_subscription_node->subscribe_success = false;
                            *current_subscription_node->SID = '\0';
                            SSM_UPNP_StringCopy(current_subscription_node->service_type, service->ServiceType, (size_t)SSM_UPNP_SERVICE_TYPE_SIZE - 1U);
                            current_subscription_node->timeout = (int)f_subscription_duration;
                            current_subscription_node->service_handle = service_handle;
                            status = SSM_UPNP_STATUS_OK;
                        }
                    }
                    else
                    {
                        /*Service is already being subscribed*/
                        status = SSM_UPNP_STATUS_OK;
                        current_subscription_node = service->subscription;
                    }

                }
                else
                {
                    SSM_UPNP_DBG_WARN(("Upnp is not initialised or client is not enabled"));
                }

                /*Fill in subscription information to virtual service list*/
                if(status == SSM_UPNP_STATUS_OK)
                {
                    status = SSM_UPNP_Client_Subscribe_SetVirtualClientServiceListValues(virtual_client_index, service_handle,
                            p_event->event_data.subscribe_event.callback,
                            p_event->event_data.subscribe_event.error_callback,
                            p_event->event_data.subscribe_event.user_tag,
                            true, &set_callbacks);
                }

            }
        }

        POST_MSG_COMPLETE(p_event, status)

        if((status == SSM_UPNP_STATUS_OK) && (NULL != service) && (service->subscription_count == 0U) && (current_subscription_node != NULL))
        {
            if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
            }
            else
            {
                mutex_locked = false;
            }

            /*Send 1st subscription request*/
            l_upnp_status = UpnpSubscribe(f_SSM_UPNP_client->upnp_client_handle,
                    service->EventURL,
                    &current_subscription_node->timeout,
                    current_subscription_node->SID);

            if(l_upnp_status != UPNP_E_SUCCESS)
            {
                /* Set the last upnp failure */
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = l_upnp_status;
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Subscription failed on '%s' error=%d",service->EventURL, l_upnp_status));
            }
            else
            {
                SSM_UPNP_DBG_INFO(("SID %s, timeout=%d", current_subscription_node->SID, current_subscription_node->timeout));
            }
        }

        if(service != NULL)
        {
            if (NULL == current_subscription_node)
            {
                /* We failed before we did anything, so do nothing
                 */
            }
            else if(status == SSM_UPNP_STATUS_OK)
            {
                /* Count the success */
                service->subscription_count++;
                SSM_UPNP_DBG_INFO(("Successfully send subscription request, client_handle: %d, service handle %d, subscription count %d",
                        virtual_client_handle,
                        current_subscription_node->service_handle,
                        service->subscription_count));
            }
            /*Free subscription if it was newly added in error case*/
            else
            {
                if((new_subscription == true) && (service->subscription != NULL))
                {
                    SSM_UPNP_DBG_ERROR(("Error occurred, freeing subscription node"));
                    /*Free this subscription node*/
                    (void) MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, service->subscription);
                    service->subscription = NULL;
                }

                if (l_upnp_status != UPNP_E_SUCCESS)
                {
                    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = NULL;
                    /* increase the subscription_count so we correctly send the failure */
                    service->subscription_count++;

                    /* Send the failure to the clients
                     * This may remove / destroy the service to which we have a pointer
                     */
                    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                            &service->service_handle,
                            SSM_UPNP_FindListNode_DeviceByServiceHandle);

                    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
                    {
                        SSM_UPNP_DListNode *p_node_data = SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                        (void)SSM_UPNP_CLIENT_EventAutorenewalFailed_Internal(service, (SSM_UPNP_Device *)p_node_data->node_data, l_upnp_status, current_subscription_node->SID);
                    }

                    /* return to the correct value */
                    service->subscription_count--;
                }

                if(set_callbacks == true)
                {
                    /* Reset the vars (they are used to test if a subscription exists) */
                    (void) SSM_UPNP_Client_Subscribe_SetVirtualClientServiceListValues(virtual_client_index, service_handle,
                            NULL, NULL, 0U, false, NULL);

                }
            }
        }


        /* Unlock mutex */
        if(mutex_locked == true)
        {
            if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
            }
            else
            {
                mutex_locked = false;
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

}

/**@brief Set the action invoke timeout on a particular client
   @param[in] client_handle Client handle
   @param[in] timeout value
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Timeout value set.

*/
SYSTEM_STATUS SSM_UPNP_Client_SetActionTimeout( SSM_UPNP_ClientHdl client_handle,
                                                       uint32_t timeout)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_SetActionTimeout");

    if (client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID)
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.action_invoke_timeout = timeout;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_SET_ACTION_TIMEOUT);
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoSetActionTimeout( const SSM_UPNP_ClientEvent_Payload * p_event )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_client_index = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_SetActionTimeout");

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /*Get virtual client index*/
        if (SSM_UPNP_ClientVirClient_Get(p_event->virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            f_SSM_UPNP_client->virtual_client_list[virtual_client_index].action_invoke_timeout = p_event->event_data.action_invoke_timeout;
            status = SSM_UPNP_STATUS_OK;
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", p_event->virtual_client_handle));
        }
        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }
    POST_MSG_COMPLETE(p_event, status)
    SSM_UPNP_DBG_FN_EXIT(status);

}

/**@brief Unsubscribe to the device events for a particular service
   @param[in] client_handle Client handle
   @param[in] service_handle Service handle for which event subscription needs to be removed
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Client instance should have been created.
   @post Events subscription removed.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_UnSubscribeServiceEvents(SSM_UPNP_ClientHdl client_handle,
                                                              SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_UnSubscribeServiceEvents");

    if((service_handle == SSM_UPNP_SERVICE_HDL_INVALID) ||
       (client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.subscribe_event.service_handle = service_handle;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_UNSUBSCRIBE);
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoUnSubscribeServiceEvents(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_Service *service = NULL;
    uint32_t virtual_client_index = 0U;
    int l_upnp_status = UPNP_E_SUCCESS;
    uint32_t i = 0U;
    SSM_UPNP_Service_Subscription *current_subscription_node = NULL;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoUnSubscribeServiceEvents");


    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        virtual_client_handle = p_event->virtual_client_handle;
        service_handle = p_event->event_data.subscribe_event.service_handle;

        if(service_handle == SSM_UPNP_SERVICE_HDL_INVALID)
        {
            SSM_UPNP_DBG_ERROR(("Invalid service handle"));
        }
        /*Get virtual client index*/
        else if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            /*Find out the service node*/
            if(SSM_UPNP_ClientService_Find(service_handle,
                                                  &service,
                                                  NULL) != SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to get service %d information", service_handle));
            }
            else if(service->subscription == NULL)
            {
                SSM_UPNP_DBG_INFO(("Service %s is not being subscribed by client %d", service->ServiceType, virtual_client_handle));
            }
            else
            {
                current_subscription_node = service->subscription;

                if ((SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true) &&
                    (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true))
                {
                    status = SSM_UPNP_STATUS_OK;
                }
                else
                {
                    SSM_UPNP_DBG_WARN(("Upnp lib is not running or client is disabled"));
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", virtual_client_handle));
        }

        POST_MSG_COMPLETE(p_event, status)

        if((SYSTEM_STATUS_IS_OK(status)) && (NULL != service) && (NULL != current_subscription_node))
        {
            status = SSM_UPNP_STATUS_ERROR;

            /*Check subscription usage*/
            if(service->subscription_count == 1U)
            {
                /*Unsubscribe*/
                SSM_UPNP_DBG_INFO(("UpnpUnSubscribe service %u, SID='%s'", service_handle, current_subscription_node->SID));

                l_upnp_status = UpnpUnSubscribe(f_SSM_UPNP_client->upnp_client_handle, current_subscription_node->SID);
                if(l_upnp_status != UPNP_E_SUCCESS)
                {
                    SSM_UPNP_DBG_WARN(("Failed to unsubscribe service %d, SID %s", service_handle, current_subscription_node->SID));
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = l_upnp_status;
                }

                /*Destroy subscription node*/
                if(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, current_subscription_node) != MEMMAN_API_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Successfully remove subscription data"));
                    service->subscription = NULL;
                    status = SSM_UPNP_STATUS_OK;
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("Service %d subscription count is %d", service_handle, service->subscription_count));
            }

            /*Invalidate subscription information on this virtual client*/
            if(status == SSM_UPNP_STATUS_OK)
            {
                for(i = 0U; i < f_max_services_per_client; i++)
                {
                    /*Find out subscribed service in the list*/
                    if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle == service_handle)
                    {
                        if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].callback == NULL)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("service %d is not being subscribed by client %d", service_handle, virtual_client_handle));
                        }
                        else
                        {
                            /*Invalidate subscription information in virtual service list*/
                            f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].callback = NULL;
                            f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].subs_user_tag = 0U;
                            service->subscription_count--;
                            SSM_UPNP_DBG_INFO(("Successfully unsubscribe service %d, service subscription count %d", service_handle, service->subscription_count));
                        }

                        break;
                    }
                }
            }
        }


        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

}
/**@brief Get service IP address.
   @param[in] client_handle Client handle
   @param[in] service_hanlde Service handle
   @param[in/out] ip_address Buffer to store the IP address of requested service. Caller should
     ensure sufficient memory is allocated for the IP address.
   @pre  Client instance should have been created.
   @post Service IP retrieved
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetServiceIp(SSM_UPNP_ClientHdl client_handle,
                                                  SSM_UPNP_ServiceHdl service_handle,
                                                  char *ip_address)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_GetServiceIp");


    if((service_handle == SSM_UPNP_SERVICE_HDL_INVALID) ||
       (client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID) ||
       (ip_address == NULL))
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.get_service_ip_address.service_handle = service_handle;
        payload.event_data.get_service_ip_address.ip_address = ip_address;

        status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_GET_SERVICE_IP);
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

static void SSM_UPNP_Client_DoGetServiceIp(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_client_index = 0U;
    SSM_UPNP_Device *device = NULL;
    char device_ip_address[SSM_UPNP_IP_ADDR_LEN] = "";
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoGetServiceIp");

    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to lock SSM UPNP mutex"));
    }
    else
    {
        /*Get virtual client index*/
        if(SSM_UPNP_ClientVirClient_Get(p_event->virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            /*Find out service information*/
            if(SSM_UPNP_ClientService_Find(p_event->event_data.get_service_ip_address.service_handle, NULL, &device) != SSM_UPNP_STATUS_ERROR)
            {
                /*Get device IP address*/
                if(SSM_UPNP_ClientGetDeviceIP(device->device_desc_url, device_ip_address) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_WARN(("Failed to get device IP address from '%s'",device->device_desc_url));
                }
                else
                {
                    /*Pass device ip address*/
                    SSM_UPNP_StringCopy(p_event->event_data.get_service_ip_address.ip_address, device_ip_address, (size_t)SSM_UPNP_IP_ADDR_LEN - 1U);
                    SSM_UPNP_DBG_INFO(("Got service %d information, device UDN %s, ip address %s",
                                              p_event->event_data.get_service_ip_address.service_handle,
                                              device->UDN,
                                              p_event->event_data.get_service_ip_address.ip_address));
                    status = SSM_UPNP_STATUS_OK;
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to get service % information", p_event->event_data.get_service_ip_address.service_handle));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", p_event->virtual_client_handle));
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    POST_MSG_COMPLETE(p_event, status)

    SSM_UPNP_DBG_FN_EXIT(status);

}



/**@brief Get device description xml in text format.
   @param[in] client_handle Client handle
   @param[in] service_hanlde Service handle
   @param[in] ctx Client context
   @param[in] user_tag User data to be returned back with callback
   @param[in] callback Function to be called upon a device description request is processed.
   @pre  Client instance should have been created and service should have been registered earlier.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetDeviceDesc( SSM_UPNP_ClientHdl client_handle,
                                             SSM_UPNP_ServiceHdl service_handle,
                                             SYSTEMUTIL_CTX_Context ctx,
                                             SSM_UPNP_UserTag user_tag,
                                             SSM_UPNP_Client_DeviceDesc_cb callback)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_GetDeviceDesc");

    if((service_handle == SSM_UPNP_SERVICE_HDL_INVALID) ||
       (client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID) ||
       (ctx == NULL) ||
       (callback == NULL))
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.get_desc.service_handle = service_handle;
        payload.event_data.get_desc.ctx = ctx;
        payload.event_data.get_desc.user_tag = user_tag;
        payload.event_data.get_desc.desc_type = SSM_UPNP_DescTypeDevice;
        payload.event_data.get_desc.callback_tag.deviceDesc_cb = callback;

        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_GET_DESC_DOC);
        }
    }



    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Get service description xml in text format.
   @param[in] client_handle Client handle
   @param[in] service_hanlde Service handle
   @param[in] ctx Client context
   @param[in] user_tag User data to be returned back with callback
   @param[in] callback Function to be called upon a service description request is processed.
   @pre  Client instance should have been created and service should have been registered earlier.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
    This is a non-blocking method.
*/
    SYSTEM_STATUS SSM_UPNP_Client_GetServiceDesc( SSM_UPNP_ClientHdl client_handle,
                                                  SSM_UPNP_ServiceHdl service_handle,
                                                  SYSTEMUTIL_CTX_Context ctx,
                                                  SSM_UPNP_UserTag user_tag,
                                                  SSM_UPNP_Client_ServiceDesc_cb callback)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_GetServiceDesc");

    if((service_handle == SSM_UPNP_SERVICE_HDL_INVALID) ||
       (client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID) ||
       (ctx == NULL) ||
       (callback == NULL))
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        payload.post_on_completion = true;
        payload.virtual_client_handle = client_handle;
        payload.event_data.get_desc.service_handle = service_handle;
        payload.event_data.get_desc.ctx = ctx;
        payload.event_data.get_desc.user_tag = user_tag;
        payload.event_data.get_desc.desc_type = SSM_UPNP_DescTypeService;
        payload.event_data.get_desc.callback_tag.serviceDesc_cb = callback;

        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_GET_DESC_DOC);
        }
    }


    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


static void SSM_UPNP_Client_DoGetDescDoc(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    uint32_t virtual_client_index = 0U;
    SSM_UPNP_ServiceHdl service_handle;


    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    int l_upnp_status = UPNP_E_SUCCESS;
    SSM_UPNP_Service *service = NULL;
    SSM_UPNP_Device *device = NULL;
    char device_baseURL[SSM_UPNP_DEVICE_DESC_URL_MAXLEN] = "";
    SSM_UPNP_DescDownloadAsync *descRetrieve_details = NULL;
    char *URL= NULL;
    SYSTEMUTIL_CTX_Context l_context;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoGetDescDoc");

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED) != true)
    {
        SSM_UPNP_DBG_WARN(("UPnP library is not running"));

        POST_MSG_COMPLETE(p_event, status)

    }
    /* Lock mutex */
    else if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to lock SSM UPNP mutex"));
    }
    else
    {
        virtual_client_handle = p_event->virtual_client_handle;
        service_handle = p_event->event_data.get_desc.service_handle;

        /*Get virtual client index*/
        if(SSM_UPNP_ClientVirClient_Get(virtual_client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            /*Retrieve service information*/
            if(SSM_UPNP_ClientService_Find(service_handle, &service, &device) != SSM_UPNP_STATUS_ERROR)
            {
                SSM_UPNP_DBG_INFO(("Found service %d information: service description URL %s, device description URL %s",
                                          service_handle,
                                          service->serviceDesc_URL,
                                          device->device_desc_url));

                if((descRetrieve_details = (SSM_UPNP_DescDownloadAsync *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_DescDownloadAsync))) != NULL)
                {
                    status = SSM_UPNP_STATUS_OK;
                    /*Pass description retieval details*/
                    descRetrieve_details->client_handle = virtual_client_handle;
                    descRetrieve_details->service_handle = service_handle;
                    descRetrieve_details->ctx = p_event->event_data.get_desc.ctx;
                    descRetrieve_details->user_tag = p_event->event_data.get_desc.user_tag;
                    descRetrieve_details->desc_type = p_event->event_data.get_desc.desc_type;
                    descRetrieve_details->callback_tag.deviceDesc_cb = NULL;
                    descRetrieve_details->callback_tag.serviceDesc_cb = NULL;

                    if(p_event->event_data.get_desc.desc_type == SSM_UPNP_DescTypeDevice)
                    {
                        /*Get device description callback*/
                        descRetrieve_details->callback_tag.deviceDesc_cb = p_event->event_data.get_desc.callback_tag.deviceDesc_cb;

                        /*Get device description URL*/
                        URL = device->device_desc_url;

                        /*Get device baseURL*/
                        if(SSM_UPNP_PRIV_ClientBaseURLGet(device->device_desc_url, device_baseURL) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_WARN(("Failed to get base URL from '%s'",device->device_desc_url));
                            *device_baseURL = '\0';
                        }
                        else
                        {
                            SSM_UPNP_StringCopy(descRetrieve_details->device_baseURL,device_baseURL,(size_t)SSM_UPNP_DEVICE_DESC_URL_MAXLEN - 1U);
                        }
                    }
                    else if(p_event->event_data.get_desc.desc_type == SSM_UPNP_DescTypeService)
                    {
                        /*Get service description callback*/
                        descRetrieve_details->callback_tag.serviceDesc_cb = p_event->event_data.get_desc.callback_tag.serviceDesc_cb;
                        /*Get service description URL*/
                        URL = service->serviceDesc_URL;
                    }
                    else
                    { /* no else */
                    }
                }

            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to get service %d information", service_handle));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", virtual_client_handle));
        }

        POST_MSG_COMPLETE(p_event, status)

        if(status == SSM_UPNP_STATUS_OK)
        {
            /*Get context*/
            l_context = p_event->event_data.get_desc.ctx;

            /*Download description XML doc*/
            l_upnp_status = UpnpDownloadUrlItemAsync((const char *)URL,
                                        l_context,
                                        SSM_UPNP_Client_UpnpDownloadAsync_cb,
                                        (void *)descRetrieve_details);
            if(l_upnp_status != UPNP_E_SUCCESS)
            {
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = l_upnp_status;
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("UpnpDownloadUrlItemAsync failed: URL %s", URL));
            }

        }


        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    if((status == SSM_UPNP_STATUS_ERROR) && (descRetrieve_details != NULL))
    {
        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle,descRetrieve_details);
    }

    virtual_client_index = virtual_client_index;

    SSM_UPNP_DBG_FN_EXIT(status);

}

/**@brief Client releases the XML document been passed out.
  @param[in] xml_doc XML document to be released
  @pre  Client instance should have been created and service should have been registered earlier.
  @retval #SSM_UPNP_STATUS_OK
  @retval #SSM_UPNP_STATUS_ERROR if client/service handle is invalid or service is not known to client
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_XMLRelease(SYSTEMUTIL_XML_Document_t xml_doc)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_XMLRelease");

    payload.post_on_completion = false;
    payload.event_data.xml = xml_doc;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_RELEASE_XML);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoXMLRelease(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Document_t xml_doc;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoXMLRelease");

    xml_doc = p_event->event_data.xml;

    status = SSM_UPNP_FreeXML(g_SSM_UPNP_xml_info,
                              xml_doc);


    POST_MSG_COMPLETE(p_event, status)

    SSM_UPNP_DBG_FN_EXIT(0U);

}


/**@brief Get MAC address
   @param[out] mac_address MAC address
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP interface initialised
   @post SSM UPNP MAC address retrieved.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Client_GetMacAddress(SSM_UPNP_MacAddress mac_address)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ClientEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_GetMacAddress");

    payload.post_on_completion = true;
    payload.event_data.get_mac_address = (void *)mac_address;

    status = SSM_UPNP_PostMsgToClientQueue(&payload, SSM_UPNP_CLIENT_EVENT_GET_MAC_ADDRESS);

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

static void SSM_UPNP_Client_DoGetMacAddress(const SSM_UPNP_ClientEvent_Payload *p_event)
{
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoGetMacAddress");

    /* Lock mutex */
    if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        memcpy(p_event->event_data.get_mac_address, g_mac_address, sizeof(g_mac_address));
        *p_event->result = SSM_UPNP_STATUS_OK;

        SSM_UPNP_DBG_INFO(("Get MAC address %02x:%02x:%02x:%02x:%02x:%02x",
                                  g_mac_address[0],
                                  g_mac_address[1],
                                  g_mac_address[2],
                                  g_mac_address[3],
                                  g_mac_address[4],
                                  g_mac_address[5]));

        /* Unlock mutex */
        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    POST_MSG_COMPLETE(p_event, SSM_UPNP_STATUS_OK)

    SSM_UPNP_DBG_FN_EXIT(0U);

}

/** @brief UPNP client callback event handler
*/
int SSM_UPNP_ClientCallbackEventHandler(Upnp_EventType EventType, void *Event, void *Cookie)
{
#ifdef SSM_COMPONENT_TEST
    uint8_t *xmlbuf = NULL;
#endif
    int status = UPNP_E_INVALID_PARAM;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    SSM_UPNP_ClientEvent_Payload payload;
    /* Lint is happy if these lines are here rather than nested where used
       The problem is the conditional NULL check woke Lint up to the possibility that Event is NULL */
    struct Upnp_Discovery * discover_event = (struct Upnp_Discovery *)Event;
    struct Upnp_Action_Complete* action_complete_event = (struct Upnp_Action_Complete *)Event;
    struct Upnp_Event* state_var_event = (struct Upnp_Event *)Event;
    struct Upnp_Event_Subscribe *subFail_event = (struct Upnp_Event_Subscribe *)Event;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientCallbackEventHandler");

    if( (Event == NULL) && (EventType != UPNP_DISCOVERY_SEARCH_TIMEOUT) )
    {
        SSM_UPNP_DBG_WARN(("Event is null, type %d, cookie %x",EventType,Cookie));
    }
    else
    {
        switch(EventType)
        {
            case UPNP_DISCOVERY_ADVERTISEMENT_ALIVE:
            {
                SSM_UPNP_DBG_INFO(("DEVICE ALIVE EVENT"));

                SSM_UPNP_DBG_INFO(("Found device type %s, ErrCode %d, Expires %d, DeviceId %s, Location %s",
                                          discover_event->DeviceType,
                                          discover_event->ErrCode,
                                          discover_event->Expires,
                                          discover_event->DeviceId,
                                          discover_event->Location));

                if(SSM_UPNP_PRIV_IsLocalDevice(discover_event->DeviceId) == true)
                {
                    SSM_UPNP_DBG_INFO(("Discarding the search result as we are not interested in this local device '%s'",discover_event->DeviceId));
                }
                else
                {
                    payload.event_data.discovery_msg = (SSM_UPNP_Client_Discovery *)SSM_UPNP_GetSemControlledMem(&f_SSM_UPNP_ClientMessages);

                    if(payload.event_data.discovery_msg != NULL)
                    {
                        /* send the payload to the ITC queue */
                        payload.event_data.discovery_msg->Expires = discover_event->Expires;
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->DeviceId, discover_event->DeviceId, (size_t)LINE_SIZE - 1U);
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->DeviceType, discover_event->DeviceType, (size_t)LINE_SIZE - 1U);
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->Location, discover_event->Location, (size_t)LINE_SIZE - 1U);
                        payload.event_data.discovery_msg->MSearch = false;
                        payload.event_data.discovery_msg->client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL;

#ifdef ENABLE_LP64_SUPPORT
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uintptr_t)SSM_UPNP_CLIENT_EVENT_ALIVE,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uint32_t)SSM_UPNP_CLIENT_EVENT_ALIVE,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif
                        {
                            SSM_UPNP_DBG_WARN(("Failed to send message:SSM_UPNP_CLIENT_EVENT_ALIVE to ITC queue"));
                        }
                        else
                        {
                            status = UPNP_E_SUCCESS;
                            SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_ALIVE event..."));
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                    }
                }
                break;
            }

            case UPNP_DISCOVERY_ADVERTISEMENT_BYEBYE:
            {
                SSM_UPNP_DBG_INFO(("DEVICE BYEBYE EVENT"));

                SSM_UPNP_DBG_INFO(("Found device type %s, ErrCode %d, Expires %d, DeviceId %s, Location %s",
                                          discover_event->DeviceType,
                                          discover_event->ErrCode,
                                          discover_event->Expires,
                                          discover_event->DeviceId,
                                          discover_event->Location));

                if(SSM_UPNP_PRIV_IsLocalDevice(discover_event->DeviceId) == true)
                {
                    SSM_UPNP_DBG_INFO(("Discarding the search result as we are not interested in this local device '%s'",discover_event->DeviceId));
                }
                else if (SSM_UPNP_PRIV_IsDisableInProgress(&f_SSM_UPNP_ClientMessages) == true)
                {
                    SSM_UPNP_DBG_INFO(("Ignoring the Bye Bye result as UPnP stop is already in progress"));
                }
                /* Find out this device from device list */
                else
                {
                    payload.event_data.discovery_msg = (SSM_UPNP_Client_Discovery *)SSM_UPNP_GetSemControlledMem(&f_SSM_UPNP_ClientMessages);

                    if(payload.event_data.discovery_msg != NULL)
                    {
                        /* send the payload to the ITC queue */
                        payload.event_data.discovery_msg->Expires = discover_event->Expires;
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->DeviceId, discover_event->DeviceId, (size_t)LINE_SIZE - 1U);
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->DeviceType, discover_event->DeviceType, (size_t)LINE_SIZE - 1U);
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->Location, discover_event->Location, (size_t)LINE_SIZE - 1U);

#ifdef ENABLE_LP64_SUPPORT
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uintptr_t)SSM_UPNP_CLIENT_EVENT_BYEBYE,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uint32_t)SSM_UPNP_CLIENT_EVENT_BYEBYE,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif						
                        {
                            SSM_UPNP_DBG_WARN(("Failed to send message:SSM_UPNP_CLIENT_EVENT_BYEBYE to ITC queue"));
                        }
                        else
                        {
                            status = UPNP_E_SUCCESS;
                            SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_BYEBYE event..."));
                        }

                    }
                    else
                    {
                        SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                    }
                }
                break;
            }

            case UPNP_DISCOVERY_SEARCH_RESULT:
            {
                SSM_UPNP_DBG_INFO(("DEVICE SEARCH RESULT EVENT"));

                SSM_UPNP_DBG_INFO(("Found device type %s, ErrCode %d, Expires %d, DeviceId %s, Location %s",
                                          discover_event->DeviceType,
                                          discover_event->ErrCode,
                                          discover_event->Expires,
                                          discover_event->DeviceId,
                                          discover_event->Location));

                virtual_client_handle = (SSM_UPNP_ClientHdl)SSM_UPNP_PTR_TO_INT(Cookie);
                SSM_UPNP_DBG_INFO(("virtual_client_handle %d", virtual_client_handle));

                if(SSM_UPNP_PRIV_IsLocalDevice(discover_event->DeviceId) == true)
                {
                    SSM_UPNP_DBG_INFO(("Discarding the search result as we are not interested in this local device '%s'",discover_event->DeviceId));
                }
                else if (SSM_UPNP_PRIV_IsDisableInProgress(&f_SSM_UPNP_ClientMessages) == true)
                {
                    SSM_UPNP_DBG_INFO(("Ignoring the search result as UPnP stop is already in progress"));
                }
                else
                {
                    payload.event_data.discovery_msg = (SSM_UPNP_Client_Discovery *)SSM_UPNP_GetSemControlledMem(&f_SSM_UPNP_ClientMessages);

                    if(payload.event_data.discovery_msg != NULL)
                    {
                        /* send the payload to the ITC queue */
                        payload.virtual_client_handle = (SSM_UPNP_ClientHdl)SSM_UPNP_PTR_TO_INT(Cookie);
                        payload.event_data.discovery_msg->Expires = discover_event->Expires;
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->DeviceId, discover_event->DeviceId, (size_t)LINE_SIZE -1U);
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->DeviceType, discover_event->DeviceType, (size_t)LINE_SIZE - 1U);
                        SSM_UPNP_StringCopy(payload.event_data.discovery_msg->Location, discover_event->Location, (size_t)LINE_SIZE - 1U);
                        payload.event_data.discovery_msg->MSearch = true;
                        payload.event_data.discovery_msg->client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL;

#ifdef ENABLE_LP64_SUPPORT
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uintptr_t)SSM_UPNP_CLIENT_EVENT_SEARCH_RESULT,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uint32_t)SSM_UPNP_CLIENT_EVENT_SEARCH_RESULT,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif
                        {
                            SSM_UPNP_DBG_WARN(("Failed to send message:SSM_UPNP_CLIENT_EVENT_SEARCH_RESULT to ITC queue"));
                        }
                        else
                        {
                            status = UPNP_E_SUCCESS;
                            SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_SEARCH_RESULT event..."));
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                    }
                }
                break;
            }

            case UPNP_DISCOVERY_SEARCH_TIMEOUT:
            {
                SSM_UPNP_DBG_INFO(("SEARCH TIMEOUT"));

                /*Get search cookie*/
                virtual_client_handle = (SSM_UPNP_ClientHdl)SSM_UPNP_PTR_TO_INT(Cookie);

                SSM_UPNP_DBG_INFO(("Received UPNP_DISCOVERY_SERACH_TIMEOUT event, client_handle: %d",
                                          virtual_client_handle));
#ifndef SSM_COMPONENT_TEST
                /* Lock mutex */
                if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                {
#endif
                    /*Invalidate MSearch related data and cancel system alarm*/
                    if (SSM_UPNP_ClientMSearch_Remove(virtual_client_handle, false) == SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_INFO(("Successfully removed search data on client %d", virtual_client_handle));
                        status = UPNP_E_SUCCESS;
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Failed to remove search data on client %d", virtual_client_handle));
                    }
#ifndef SSM_COMPONENT_TEST
                    /* Unlock mutex */
                    if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
                    }
                }
#endif
                break;
            }

            case UPNP_CONTROL_ACTION_COMPLETE:
            {
                SSM_UPNP_DBG_INFO(("ACTION COMPLETE event - ErrCode %d Cookie %x",
                                              action_complete_event->ErrCode, Cookie));

                /* Grab the semaphore so that a second request will wait until this is finished */
                if(sem_wait(&g_SSM_UPNP_event_sem) == -1)
                {
                    SSM_UPNP_DBG_ERROR(("Couldn't get the event semaphore. errno %d", SSM_UPNP_GETERRNO()));
                }
                else
                {
                    /* send the action complete event payload to the ITC queue */
                    payload.event_data.action_complete.ErrCode         = action_complete_event->ErrCode;
                    payload.event_data.action_complete.ActionRequest   = action_complete_event->ActionRequest;
                    payload.event_data.action_complete.ActionResult    = action_complete_event->ActionResult;
                    payload.event_data.action_complete.action_event    = Cookie;

                    SSM_UPNP_DBG_INFO(("Passing ActionResult 0x%x, ActionRequest 0x%x", action_complete_event->ActionResult, action_complete_event->ActionRequest));

#ifdef ENABLE_LP64_SUPPORT
                    if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                            (uintptr_t)SSM_UPNP_CLIENT_EVENT_ACTION_COMPLETE,
                            (void *)&payload,
                            sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
                    if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                            (uint32_t)SSM_UPNP_CLIENT_EVENT_ACTION_COMPLETE,
                            (void *)&payload,
                            sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif
		      {
                        (void)sem_post(&g_SSM_UPNP_event_sem);
                        SSM_UPNP_DBG_WARN(("Failed to send message:SSM_UPNP_CLIENT_EVENT_ACTION_COMPLETE to ITC queue"));
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_ACTION_COMPLETE event..."));

                        status = UPNP_E_SUCCESS;
                    }
                }
                break;
            }

            case UPNP_EVENT_RECEIVED:

            {
                if(state_var_event->ChangedVariables == SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
                {
                    SSM_UPNP_DBG_INFO(("Changed Variable information missing from the event. Discarding event."));
                    break;
                }

                SSM_UPNP_DBG_INFO(("Eventing message received, EventKey %d",
                                          state_var_event->EventKey));

                /* Grab the semaphore so that a second request will wait until this is finished */
                if(sem_wait(&g_SSM_UPNP_event_sem) == -1)
                {
                    SSM_UPNP_DBG_ERROR(("Couldn't get the event semaphore. errno %d", SSM_UPNP_GETERRNO()));
                }
                else
                {
#ifdef SSM_COMPONENT_TEST
                    xmlbuf = NULL;
                    xmlbuf = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t)state_var_event->ChangedVariables, g_SSM_UPNP_xml_ctx);

                    if(xmlbuf != NULL)
                    {
                        SSM_UPNP_DBG_INFO(("Changed variables xml is %s", xmlbuf));
                        SYSTEMUTIL_XML_FreeDOMString(xmlbuf, g_SSM_UPNP_xml_ctx);
                        xmlbuf = NULL;
                    }

#endif
                    payload.event_data.state_var_event = (SSM_UPNP_Client_StateVarEvent *)SSM_UPNP_GetSemControlledMem(&f_SSM_UPNP_ClientMessages);

                    if(payload.event_data.state_var_event == NULL)
                    {
                        (void)sem_post(&g_SSM_UPNP_event_sem);
                        SSM_UPNP_DBG_ERROR(("Unable to allocate memory for State variable update event"));
                    }
                    else
                    {
                        /* send the state variable event payload to the ITC queue */
                        SSM_UPNP_StringCopy(payload.event_data.state_var_event->subs_id, (const char *)state_var_event->Sid, (size_t)SSM_UPNP_CLIENT_SID_MAXLEN - 1U);
                        SSM_UPNP_DBG_INFO(("SID %s", payload.event_data.state_var_event->subs_id));
                        payload.event_data.state_var_event->changed_variables =
                            SYSTEMUTIL_XML_DocumenttoString(state_var_event->ChangedVariables,
                                                            g_SSM_UPNP_xml_ctx);

#ifdef ENABLE_LP64_SUPPORT
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uintptr_t)SSM_UPNP_CLIENT_EVENT_SUBSCRIBE_EVENT,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
                        if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                                   (uint32_t)SSM_UPNP_CLIENT_EVENT_SUBSCRIBE_EVENT,
                                                   (void *)&payload,
                                                   sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif
                        {
                            (void)sem_post(&g_SSM_UPNP_event_sem);
                            SSM_UPNP_DBG_WARN(("Failed to send message SSM_UPNP_CLIENT_EVENT_SUBSCRIBE_EVENT to ITC queue"));
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_SUBSCRIBE_EVENT event..."));
                            status = UPNP_E_SUCCESS;
                        }
                    }
                }
                break;
            }

            case UPNP_EVENT_AUTORENEWAL_FAILED:
            {
                int errcode = subFail_event->ErrCode;
                SSM_UPNP_DBG_INFO(("Autorenewal subscription failed, SID: %s, Event URL: %s, ErrCode: %d",
                        subFail_event->Sid,subFail_event->PublisherUrl,errcode));

                payload.event_data.autorenewal_fail = (SSM_UPNP_Client_AutoRenewal_Fail *)SSM_UPNP_GetSemControlledMem(&f_SSM_UPNP_ClientMessages);
                if(payload.event_data.autorenewal_fail == NULL)
                {
                    (void)sem_post(&g_SSM_UPNP_event_sem);
                    SSM_UPNP_DBG_ERROR(("Unable to allocate memory for autorenewal fail event"));
                }
                else
                {
                    payload.event_data.autorenewal_fail->ErrCode = errcode;
                    SSM_UPNP_StringCopy(payload.event_data.autorenewal_fail->subs_id,
                            (const char *)subFail_event->Sid,
                            (size_t)SSM_UPNP_CLIENT_SID_MAXLEN - 1U);
#ifdef ENABLE_LP64_SUPPORT					
                    if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                            (uintptr_t)SSM_UPNP_CLIENT_EVENT_AUTORENEWAL_FAILED,
                            (void *)&payload,
                            sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
                    if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                            (uint32_t)SSM_UPNP_CLIENT_EVENT_AUTORENEWAL_FAILED,
                            (void *)&payload,
                            sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif
                    {
                        (void)sem_post(&g_SSM_UPNP_event_sem);
                        SSM_UPNP_DBG_ERROR(("Unable to allocate memory for autorenewal fail event"));
                    }
                    else
                    {
                        status = UPNP_E_SUCCESS;
                        SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_AUTORENEWAL_FAILED event..."));
                    }
                }

                break;
            }
            case UPNP_EVENT_SUBSCRIPTION_EXPIRED:
            {
                SSM_UPNP_Service_Subscription *current_subscription = NULL;
                SSM_UPNP_Service * service_node;

                SSM_UPNP_DBG_INFO(("Subscription expired, SID: %s, Event URL: %s, ErrCode: %d",
                                    subFail_event->Sid,
                                    subFail_event->PublisherUrl,
                                    subFail_event->ErrCode));

#ifndef SSM_COMPONENT_TEST

                /* Lock mutex */
                if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                {
#endif

                    /*Re-subscribe*/
                    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true)
                    {
                        SSM_UPNP_Device * notused_device_node;
                        current_subscription = SSM_UPNP_ClientSID_Find(subFail_event->Sid,
                                                                       &service_node,&notused_device_node);

                        if(current_subscription != NULL)
                        {
                            /*Set as invalid*/
                            *current_subscription->SID = '\0';

                            SSM_UPNP_DBG_INFO(("Calling UpnpSubscribe on '%s'", subFail_event->PublisherUrl));
                            if(UpnpSubscribe(f_SSM_UPNP_client->upnp_client_handle,
                                             subFail_event->PublisherUrl,
                                             &current_subscription->timeout,
                                             current_subscription->SID) != UPNP_E_SUCCESS)
                            {
                                SSM_UPNP_DBG_WARN(("UpnpSubscribe() failed url ='%s', free this subscription node",subFail_event->PublisherUrl));

                                /*Free this subscription node*/
                                if(SSM_UPNP_ClientSubscription_Remove(current_subscription->service_handle,
                                                                             subFail_event->Sid) != SSM_UPNP_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientSubscription_Remove failed"));
                                }
                            }
                            else
                            {
                                SSM_UPNP_DBG_INFO(("Successfully send subscription request, service handle: %d, service_type: %s",
                                                          current_subscription->service_handle,
                                                          current_subscription->service_type));
                                subFail_event = NULL;
                                status = UPNP_E_SUCCESS;
                            }
                        }
                        else
                        {
                            SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientSubscription_Remove failed"));
                        }
                    }

#ifndef SSM_COMPONENT_TEST

                    /* Unlock mutex */
                    if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
                    }
                }

#endif
                break;
            }

            default:
                SSM_UPNP_DBG_INFO(("SSM_UPNP_ClientCallbackEventHandle default, eventType = %d", EventType));
                break;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return (status);

}

/**@brief Remove virtual client in the list
   @param[in] client_handle Client handle
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_Del(SSM_UPNP_ClientHdl client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U, j = 0U;
    SSM_UPNP_ServiceMonitorList *serviceMonitor_node_destroy = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientVirClient_Del");

    if(f_SSM_UPNP_client!= NULL)
    {
        if(f_SSM_UPNP_client->virtual_client_list != NULL)
        {
            if(client_handle == SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID)
            {
                status = SSM_UPNP_STATUS_OK;
            }
            else
            {
                for(i = 0U; i < g_max_client_count; i++)
                {
                    if(f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle == client_handle)
                    {
                        SSM_UPNP_DBG_INFO(("Found virtual client %d", client_handle));

                        /*Invalidate this virtual client data*/
                        if(f_SSM_UPNP_client->virtual_client_list[i].service_list != NULL)
                        {
                            SSM_UPNP_DBG_INFO(("Reset service list on client %d", client_handle));

                            for(j = 0U; j < f_max_services_per_client; j++)
                            {
                                /*Invalidate virtual service list*/
                                f_SSM_UPNP_client->virtual_client_list[i].service_list[j].service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
                                f_SSM_UPNP_client->virtual_client_list[i].service_list[j].callback = NULL;
                                f_SSM_UPNP_client->virtual_client_list[i].service_list[j].error_callback = NULL;
                            }

                            /*Free virtual service list*/
                            SSM_UPNP_DBG_INFO(("Freeing service list for client %d", client_handle));
                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, f_SSM_UPNP_client->virtual_client_list[i].service_list);
                            f_SSM_UPNP_client->virtual_client_list[i].service_list = NULL;
                        }

                        /*Free mointor service list*/
                        while(f_SSM_UPNP_client->virtual_client_list[i].service_monitor_list != NULL)
                        {
                            /*Freeing monitor service node*/
                            SSM_UPNP_DBG_INFO(("Freeing monitor service node"));
                            serviceMonitor_node_destroy = f_SSM_UPNP_client->virtual_client_list[i].service_monitor_list;

                            f_SSM_UPNP_client->virtual_client_list[i].service_monitor_list = serviceMonitor_node_destroy->next_node;

                            /*Free service monitor filters*/
                            if (serviceMonitor_node_destroy->service_monitor.filters != NULL)
                            {
                                SSM_UPNP_DBG_INFO(("Freeing device property filters"));
                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, serviceMonitor_node_destroy->service_monitor.filters);
                            }

                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, serviceMonitor_node_destroy);
                        }

                        /*Reset virtual client data*/
                        f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
                        f_SSM_UPNP_client->virtual_client_list[i].service_monitor_list = NULL;
                        f_SSM_UPNP_client->virtual_client_list[i].virtual_client_enable = false;
                        f_SSM_UPNP_client->virtual_client_list[i].service_list = NULL;
                        f_SSM_UPNP_client->virtual_client_list[i].msearch_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                        f_SSM_UPNP_client->virtual_client_list[i].num_cached_services = 0U;
                        f_SSM_UPNP_client->virtual_client_list[i].action_invoke_timeout = SSM_UPNP_CLIENT_TIMEOUT_INVALID;
                        f_SSM_UPNP_client->virtual_client_count--;

                        /*Remove download listener*/
                        SSM_UPNP_ClientRemoveDownloadListener(client_handle);

                        status = SSM_UPNP_STATUS_OK;
                    }
                }
            }
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("No upnp client been created"));
    }


    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}


/**@brief Get virtual client index in virtual client list by client handle
          This should be called until it returns an error
          If the handle is set to SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL all valid handles are returned.
   @param[in] client_handle Client handle
   @param[in/out] virtual_client_index start pos of search and found pos or g_max_client_count if not found
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_GetNext( SSM_UPNP_ClientHdl client_handle,
                                                       uint32_t *virtual_client_index)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = *virtual_client_index;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientVirClient_GetNext");

    *virtual_client_index = g_max_client_count;

    if(SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID == client_handle)   /* historical check should not now happen */
    {
        SSM_UPNP_DBG_ERROR(("Client handle invalid"));
    }
    else if(f_SSM_UPNP_client!= NULL)
    {
        if(f_SSM_UPNP_client->virtual_client_list != NULL)
        {
            status = SSM_UPNP_STATUS_OK;

            while(i < g_max_client_count)
            {
                uint32_t handle = f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle;

                if((handle == client_handle) ||
                   ((SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL == client_handle) &&
                    (SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID != handle)))
                {
                    SSM_UPNP_DBG_INFO(("Found virtual client %d, client index %d", client_handle, i));
                    break;
                }

                i++;
            }

            *virtual_client_index = i;
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("No virtual client list"));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("No upnp client been created"));
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Get virtual client index by client handle in virtual client list
          This can be called when only one is expected to be found
   @param[in] client_handle Client handle
   @param[out] virtual_client_index Virtual client index
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_Get(SSM_UPNP_ClientHdl client_handle,
                                                         uint32_t *virtual_client_index)
{
    SYSTEM_STATUS status;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientVirClient_Get");

    *virtual_client_index = 0U;
    status = SSM_UPNP_ClientVirClient_GetNext(client_handle,virtual_client_index);

    if(*virtual_client_index == g_max_client_count)
    {
        SSM_UPNP_DBG_WARN(("Client handle invalid %d",client_handle));
        status = SSM_UPNP_STATUS_ERROR;
    }

    return status;
}


/**@brief Remove service in virtual service list
   @param[in] virtual_client_index Virtual client index in the list
   @param[in] service_handle Virtual service handle
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_ServiceDel(uint32_t virtual_client_index,
                                                                SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t j = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientVirClient_ServiceDel");


    if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID)
    {
        /*Find out virtual service*/
        if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list != NULL)
        {
            for(j = 0U; j < f_max_services_per_client; j++)
            {
                SSM_UPNP_DBG_INFO(("client index %d, service handle %d, service index %d,num_cached_service %d, current service handle %d",
                                          virtual_client_index,
                                          service_handle,
                                          j,
                                          f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services,
                                          f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].service_handle));

                if((f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].service_handle == service_handle) &&
                   (service_handle != SSM_UPNP_SERVICE_HDL_INVALID) &&
                   (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services > 0U))
                {
                    SSM_UPNP_DBG_INFO(("Found service %d, removing it from virtual service list", service_handle));

                    if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true)
                    {
                        /*Disable any activities on this service*/
                        if(SSM_UPNP_ClientVirService_Disable(virtual_client_index, j) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to disable activities on service %d", service_handle));
                        }
                    }

                    /*Invalidate virtual service data*/
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].callback = NULL;
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].error_callback = NULL;
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].subs_user_tag = 0U;
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].invoked_action_list = NULL;
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services--;

                    break;
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_INFO(("service list is null"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Get service usage in virtual client list
   @param[in] service_handle Virtual service handle
   @param[out] service_usage Service usage
*/
static SYSTEM_STATUS SSM_UPNP_ClientVirClient_ServiceGetUse(SSM_UPNP_ServiceHdl service_handle,
                                                                   uint32_t *service_usage)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i = 0U, j = 0U;
    uint32_t l_service_usage = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientVirClient_ServiceGetUse");

    if(f_SSM_UPNP_client!= NULL)
    {
        if(f_SSM_UPNP_client->virtual_client_list != NULL)
        {
            for(i = 0U; i < g_max_client_count; i++)
            {
                if((f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID) &&
                   (f_SSM_UPNP_client->virtual_client_list[i].service_list != NULL))
                {
                    /*Get service usage*/
                    for(j = 0U; j < f_max_services_per_client; j++)
                    {
                        if(f_SSM_UPNP_client->virtual_client_list[i].service_list[j].service_handle == service_handle)
                        {
                            SSM_UPNP_DBG_INFO(("Found service %d on virtual client %d",
                                                      service_handle,
                                                      f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle));
                            l_service_usage++;
                        }
                    }
                }
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("virtual client list is null"));
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("No upnp client been created"));
    }

    *service_usage = l_service_usage;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;

}

/**@brief Get service/device type from upnp formatted type
   @param[in] type_in_upnp Device/service type in upnp format
   @param[in] l_upnp_class Indicate if it is service type conversion or device type
   @param[out] token_type Device/service type, do not contain version information
*/
static SYSTEM_STATUS SSM_UPNP_ClientGetType(const char *type_in_upnp,
                                                   SSM_UPNP_Class l_upnp_class,
                                                   char *token_type)

{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    char *p = NULL;
    char *q = NULL;
    size_t i = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientGetType");

    if((type_in_upnp == NULL) || (token_type == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters"));
    }
    else if(strncmp(type_in_upnp, (const char *)"urn:", strlen((const char *)"urn:")) != 0)
    {
        if(l_upnp_class == SSM_UPNP_CLASS_DEVICE_TYPE)
        {
            status = SSM_UPNP_STATUS_OK;
            *token_type = '\0';
            SSM_UPNP_DBG_INFO(("Invalid device type, missing \"urn:\", ignore this notification", type_in_upnp));
        }
        else
        {
            SSM_UPNP_DBG_WARN(("Invalid type %s, missing \"urn:\"", type_in_upnp));
        }
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Type in upnp format is %s", type_in_upnp));

        switch(l_upnp_class)
        {
            case SSM_UPNP_CLASS_SERVICE_TYPE:
            {
                /*Get service type (does not have version information)*/
                SSM_UPNP_DBG_INFO(("Get service type"));
                p = strstr((char *)type_in_upnp, ":service:");
                i = strlen(":service:");

                break;
            }

            case SSM_UPNP_CLASS_DEVICE_TYPE:
            {
                /*Get device type (does not have version information)*/
                SSM_UPNP_DBG_INFO(("Get device type"));
                p = strstr((char *)type_in_upnp, ":device:");
                i = strlen(":device:");

                break;
            }

            case SSM_UPNP_CLASS_UNDEF:
            case SSM_UPNP_CLASS_LASTVALUE:
            default:
                SSM_UPNP_DBG_WARN(("Invalid parameter"));
                break;
        }

        if(p != NULL)
        {
            p += i;
            q = strstr(p, ":");

            if(q != NULL)
            {
                i = strlen(p) - strlen(q);
                SSM_UPNP_StringCopy(token_type, p, (size_t)i);
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("type (without version information) is %s", token_type));
            }
        }
    }

    if((status != SSM_UPNP_STATUS_OK) && (token_type != NULL))
    {
        *token_type = '\0';
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return (status);

}

/**@brief Get device IP address from device description URL
   IPV6  http://[FEDC:BA98:7654:3210:FEDC:BA98:7654:3210]:80/index.html
         minimum IPV6 address URL = http://[::192.9.5.5]/ipng
   IPV4  http://192.168.0.18:80/index.html
   see also: http://www.ietf.org/rfc/rfc2732.txt
   @param[in] device_desc_url Device description document URL
   @param[out] ip_address Device IP address
*/
static SYSTEM_STATUS SSM_UPNP_ClientGetDeviceIP(char *device_desc_url,
                                                char *ip_address)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    char *str_p = NULL;
    char *str_p2 = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientGetDeviceIP");

    if((ip_address == NULL) || (device_desc_url == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        str_p = strstr(device_desc_url, "//");

        if(str_p != NULL)
        {
            /* str_p set after //, so next char should be [ for IPV6 or integer for IPV4 */
            str_p += 2;

            if (str_p == NULL)
            {
                 /* error */
            } else if ((strlen(str_p) > 13) &&
                        (*str_p == '['))
            {
                /*IPV6 URL matching */
                (void)strncpy(ip_address, str_p, (size_t)SSM_UPNP_IP_ADDR_LEN-1U);
                ip_address[SSM_UPNP_IP_ADDR_LEN-1U] = '\0';
                status = SSM_UPNP_STATUS_OK;

                /* find port number separator*/
                str_p2 = strstr(ip_address, "]");

                if(str_p2 != NULL)
                {
                    /* could be terminating zero already */
                    (void)strncpy(str_p2+1, "\0", 1U);
                }
            }
            else
            {
               /* IPV4 URL matching */
               (void)strncpy(ip_address, str_p, (size_t)SSM_UPNP_NETWORK_IPV4_ADDR_LEN-1U);
               ip_address[SSM_UPNP_NETWORK_IPV4_ADDR_LEN-1U] = '\0';
               status = SSM_UPNP_STATUS_OK;

               /* find port number separator*/
               str_p2 = strstr(ip_address, ":");

               /* if not found then find separator */
               if(str_p2 == NULL)
               {
                    str_p2 = strstr(ip_address, "/");
               }

               if(str_p2 != NULL)
               {
                   (void)strncpy(str_p2, "\0", 1U);
               }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid device description url '%s'", device_desc_url));
        }

        SSM_UPNP_DBG_INFO(("Device address is '%s' found from '%s'", ip_address, device_desc_url));
    }

    device_desc_url = device_desc_url;
    SSM_UPNP_DBG_FN_EXIT(status);
    return (status);
}


/**@brief Find out the service information by service handle
   @param[in] service_handle Service handle
   @param[out] service Service information
   @param[out] device Device information
*/
static SYSTEM_STATUS SSM_UPNP_ClientService_Find(SSM_UPNP_ServiceHdl service_handle,
                                                        SSM_UPNP_Service **service,
                                                        SSM_UPNP_Device **device)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_Device *current_device_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t srv_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *p_node_data = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientService_Find");

    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                          &service_handle,
                                          SSM_UPNP_FindListNode_DeviceByServiceHandle);

    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
    {
        p_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
        current_device_node = (SSM_UPNP_Device *)p_node_data->node_data;

        srv_list_node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                              &service_handle,
                                              SSM_UPNP_FindListNode_ServiceByHandle);

        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != srv_list_node)
        {
            p_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(srv_list_node);

            /*Found the service*/
            status = SSM_UPNP_STATUS_OK;

            if(service != NULL)
            {
                *service = (SSM_UPNP_Service *)p_node_data->node_data;
            }

            if(device != NULL)
            {
                *device = current_device_node;
            }

            SSM_UPNP_DBG_INFO(("Found service in the list, service handle %d, service type %s", service_handle, ((SSM_UPNP_Service *)p_node_data->node_data)->ServiceType));
            SSM_UPNP_DBG_INFO(("%d services applied on device %s", current_device_node->service_count, current_device_node->UDN));

        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Register UPnP client
   @param[out] upnp_client_handle UPnP client handle
*/
SYSTEM_STATUS SSM_UPNP_ClientRegister(int *upnp_client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    int l_upnp_status;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientRegister");

    /* Register UPNP client */
    if((l_upnp_status = UpnpRegisterClient(SSM_UPNP_ClientCallbackEventHandler,
                                           upnp_client_handle,
                                           upnp_client_handle))!= UPNP_E_SUCCESS)
    {
        SSM_UPNP_DBG_ERROR(("UpnpRegisterClient() failed: status %d", l_upnp_status));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("Registered UPnP client %d", *upnp_client_handle));
    }

    l_upnp_status = l_upnp_status;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief UPnP client search for the devices in the network
   @param[in] upnp_client_handle UPnP client handle
   @param[in] client_handle Virtual client handle.
   @param[in] virtual_client_index Virtual client index.
   @param[in] expiry_time Max time to wait for the search reply (MX).
   @param[in] vendor_device_urn If NULL then search for all devices else targets vendor devices using specified urn.
*/
SYSTEM_STATUS SSM_UPNP_ClientMSearch( int upnp_client_handle,
                                      SSM_UPNP_ClientHdl client_handle,
                                      uint32_t virtual_client_index,
                                      uint32_t expiry_time,
                                      const char *vendor_device_urn)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    int l_upnp_status = UPNP_E_SUCCESS;
    const char *search_str;
    SYSTEMALARM_ALARM_INFO MSearchAlarm;
    SYSTEMALARM_ALARM_HANDLE *alarm_handle = &f_SSM_UPNP_client->msearch_alarm_handle;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientMSearch");

    if(vendor_device_urn == NULL)
    {
        /* Monitor all devices */
        search_str = f_ssdp_global;
    }
    else
    {
        /*Monitor a vendor specific device */
        search_str = vendor_device_urn;
    }

    if(status == SSM_UPNP_STATUS_OK)
    {
        /*In case of virtual client initialised MSearch*/
        if(client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL)
        {
            alarm_handle = &f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle;
        }

        /*Check if MSearch request is already in progress*/
        if(*alarm_handle == SYSTEMALARM_HANDLE_ILLEGAL)
        {
            SSM_UPNP_DBG_INFO(("M-Searching %s for %u [sec]...", search_str, expiry_time));

            /* Set up alarm to monitor if MSearch response is timeout*/
            MSearchAlarm.is_absolute = false;
            MSearchAlarm.alarm_data.rel_info.callback = SSM_UPNP_ClientMSearchTimeout;
            MSearchAlarm.alarm_data.rel_info.is_repeating = false;
            MSearchAlarm.alarm_data.rel_info.timeout = (1000U*((uint32_t)expiry_time + SSM_UPNP_MSEARCH_TIMEOUT_MARGIN));
            /*Pass client handle as user data*/
            MSearchAlarm.alarm_data.rel_info.user_data = (uint32_t)client_handle;
            SSM_UPNP_DBG_INFO(("Set alarm %dms for MSearch request", MSearchAlarm.alarm_data.rel_info.timeout));

            if(SYSTEMALARM_Set(&MSearchAlarm,alarm_handle) != SYSTEMALARM_STATUS_OK)
            {
                /* *alarm_handle will not have been set */
                SSM_UPNP_DBG_ERROR(("Failed to set timeout for action response event"));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                /*Search for target on the network*/
                l_upnp_status = UpnpSearchAsync( upnp_client_handle, (int)expiry_time, search_str,
                                                 (void *)SSM_UPNP_INT_TO_PTR(client_handle));
                if(l_upnp_status != UPNP_E_SUCCESS)
                {
                    f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = l_upnp_status;
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("UpnpSearchAsync() failed: status %d", l_upnp_status));

                    if(SYSTEMALARM_STATUS_OK != SYSTEMALARM_Cancel(*alarm_handle))
                    {
                        /* this may happen if things are so bad that the alarm has already fired */
                        SSM_UPNP_DBG_ERROR(("Failed to cancel timeout, handle - 0x%x", *alarm_handle));
                    }

                    *alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                }
            }
        }
        else
        {
            if(search_str == f_ssdp_global)
            {
                /* Done to keep current API behavoir */
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("MSearch is already in progress, try later"));
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_WARN(("Vendor device search is already in progress, try later"));
            }
        }
    }

    l_upnp_status = l_upnp_status;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}



/**@brief UnRegister UPnP client
   @param[in] upnp_client_handle UPnP client handle
*/
SYSTEM_STATUS SSM_UPNP_ClientUnRegister(int upnp_client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    int l_upnp_status;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientUnRegister");

    if((l_upnp_status = UpnpUnRegisterClient(upnp_client_handle))!= UPNP_E_SUCCESS)
    {
        SSM_UPNP_DBG_ERROR(("UpnpUnRegisterClient() failed: status = %d", l_upnp_status));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    l_upnp_status = l_upnp_status;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief remove all actions from the virtual client for a specific service
   The client (if enabled) will receive a error on the outstanding actions.
   @param[in] virtual_client_index Virtual client index in the list
   @param[in] virtual_service_index Virtual service handle
*/
static int SSM_UPNP_RemoveActionsFromServiceForVirtualClient(uint32_t virtual_client_index, uint32_t virtual_service_index)
{
    uint32_t actions_removed=0U;
    SSM_UPNP_Client_Service *service = NULL;
    SSM_UPNP_Service_ActionInvokeList *current_invoked_action = NULL;


    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_RemoveActionsFromServiceForVirtualClient");

    service = &(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[virtual_service_index]);

    if(service != NULL)
    {
        if(service->invoked_action_list != NULL)
         {
             SSM_UPNP_DBG_INFO(("Still have no responsed on outstanding actions"));
             current_invoked_action = service->invoked_action_list;

             while(current_invoked_action != NULL)
             {
                 /*Notify SSM Client that action response timeout as we have to cancel any activities applied on the device*/
                 SSM_UPNP_DBG_INFO(("Action %s has not got response yet, cancel this activity", current_invoked_action->invoked_action.ActionName));

                 actions_removed++;

                 if( (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID) &&
                     (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true) )
                 {
                     /*Remove this action node*/
                     (void)SSM_UPNP_ClientActionRemove(current_invoked_action, NULL,
                                                          virtual_client_index, virtual_service_index,
                                                          true, SSM_UPNP_SOAP_E_ACTION_FAILED, NULL);
                 }
                 else
                 {
                     /* Make sure that we can get out of the loop, when the virtual client is invalid or disabled*/
                     /* When disabling a client, the outstanding actions are already removed*/
                     break;
                 }

                 /* Get next action of the list, so that it can be removed (until NULL) */
                 current_invoked_action = service->invoked_action_list;
             }
             service->invoked_action_list = NULL;
         }
    }
   return actions_removed;
}



/**@brief Disable activities on service for an specific virtual client
   - canceling actions in flight by the virtual client (remove action nodes), calling the callback function with SSM_UPNP_SOAP_E_ACTION_FAILED.
   - remove subscriptions by the client on the service of the remote device.
   @param[in] virtual_client_index Virtual client index in the list
   @param[in] virtual_service_index Virtual service handle
*/
SYSTEM_STATUS SSM_UPNP_ClientVirService_Disable(uint32_t virtual_client_index, uint32_t virtual_service_index)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    int l_upnp_status = UPNP_E_SUCCESS;
    SSM_UPNP_Client_Service *service = NULL;
    SSM_UPNP_Service *current_service_node = NULL;
    SSM_UPNP_Service_Subscription *current_subscription = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientVirService_Disable");

    /*Remove any activities on this client*/
    if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list != NULL)
    {
        if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[virtual_service_index].service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
        {
            /*Remove Actions from the virtual client on this service */
            uint32_t number_removed_actions=0;
            number_removed_actions = SSM_UPNP_RemoveActionsFromServiceForVirtualClient(virtual_client_index,virtual_service_index);
            if (number_removed_actions > 0)
            {
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = SSM_UPNP_SOAP_E_ACTION_FAILED;
            }
            else
            {
                SSM_UPNP_DBG_INFO(("No active action requests from client"));
            }

            service = &(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[virtual_service_index]);

            if(service != NULL)
            {

                if(status == SSM_UPNP_STATUS_OK)
                {
                    /*Unsubscribe services if any*/
                    if(service->callback != NULL)
                    {
                        SSM_UPNP_DBG_INFO(("Unsubscribing service..."));

                        /*Get service information*/
                        if(SSM_UPNP_ClientService_Find(service->service_handle, &current_service_node, NULL) == SSM_UPNP_STATUS_OK)
                        {
                            /*Unsubscribe the service*/
                            if(current_service_node->subscription != NULL)
                            {
                                /*Unsubscribe service if subscription usage for this service is 1*/
                                if(current_service_node->subscription_count == 1U)
                                {
                                    SSM_UPNP_DBG_INFO(("Free subscription data"));
                                    current_subscription = current_service_node->subscription;
                                    if (current_subscription != NULL)
                                    {
                                        if ( strcmp(current_subscription->SID, "") == 0)
                                        {
                                            SSM_UPNP_DBG_INFO(("Can not unsubscribe service %s as SID is empty", current_subscription->service_type));
                                        }
                                        else if (!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED))
                                        {
                                            SSM_UPNP_DBG_INFO(("Can not unsubscribe service %s as UPnP is not running or client is disabled", current_subscription->service_type));
                                        }
                                        else
                                        {
                                            /*Unsubscribe service*/
                                            SSM_UPNP_DBG_INFO(("Unsubscribe service %s with SID ='%s'", current_subscription->service_type, current_subscription->SID));

                                            l_upnp_status = UpnpUnSubscribe(f_SSM_UPNP_client->upnp_client_handle, current_subscription->SID);
                                            if(l_upnp_status != UPNP_E_SUCCESS)
                                            {
                                                SSM_UPNP_DBG_WARN(("Error in UpnpUnSubscribe, status = %d",l_upnp_status));
                                                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = l_upnp_status;
                                            }
                                            SSM_UPNP_DBG_INFO(("UpnpUnSubscribe done"));

                                            /*Free subscription related data*/
                                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, current_service_node->subscription);
                                            current_service_node->subscription = NULL;
                                            current_service_node->subscription_count = 0U;
                                        }
                                    }
                                }
                                else
                                {
                                    current_service_node->subscription_count--;
                                    SSM_UPNP_DBG_INFO(("Service %d subscription count is %d, service is still being subscribed by clients",
                                                        service->service_handle,
                                                        current_service_node->subscription_count));
                                }
                            }
                        }
                        else
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to get service information"));
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("No subscribed services on client"));
                    }
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("service is null"));
            }
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("virtual service element is null"));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Disable any activities on virtual clients
*/
SYSTEM_STATUS SSM_UPNP_ClientVirClient_Disable(uint32_t virtual_client_index)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientVirClient_Disable");

    if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID)
    {
        if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true)
        {
            if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list != NULL)
            {
                SSM_UPNP_DBG_INFO(("Disable any activities on client %d", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle));

                /*Remove any activities on this client*/
                for(i = 0U; i < f_max_services_per_client; i++)
                {
                    if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
                    {
                        /*Disable activities on services*/
                        if(SSM_UPNP_ClientVirService_Disable(virtual_client_index,i) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to disable activities on service %d", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle));
                            break;
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Disabled activities on service %d", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle));
                        }
                    }
                }

                /*Remove MSearch alarm if the client still got un-responsed MSearch request*/
                if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
                {
                    SSM_UPNP_DBG_INFO(("Still have un-responsed MSearch request, cancel the alarm now"));

                    /*Cancel systemalarm*/
                    if(SYSTEMALARM_Cancel(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle) == SYSTEMALARM_STATUS_FAILED)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to cancel MSearch alarm on client %d", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle));
                    }
                    else
                    {
                        f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                        /*Check if client still got un-responsed Rescan request, if so, cancel it*/
                        if((f_SSM_UPNP_client->rescan_flag == true) &&
                           (f_SSM_UPNP_client->current_rescan_client_handle == f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle))
                        {
                            /*Reset rescan flag*/
                            f_SSM_UPNP_client->rescan_flag = false;
                        }
                    }
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("No un-processed MSearch"));
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("virtual service list is null "));
            }
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Client %d is not enabled", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Disable all virtual clients and notify SSM client that services are not active anymore
*/
SYSTEM_STATUS SSM_UPNP_ClientDisable(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDisable");

    /*Disable all virtual clients in the list*/
    if(f_SSM_UPNP_client->virtual_client_list != NULL)
    {
        for(i = 0U; i < g_max_client_count; i++)
        {
            if(SSM_UPNP_ClientVirClient_Disable(i) != SSM_UPNP_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to disable client, client index %u", i));
                break;
            }
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("virtual client list is null"));
    }

    if(status == SSM_UPNP_STATUS_OK)
    {
        /*Notify SSM Client that monitored services are inactive*/
        if(SSM_UPNP_ClientUpdateService( SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL, NULL, NULL,
                                         SSM_UPNP_SERVICE_STATUS_INACTIVE, false, NULL) == SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_INFO(("Notified SSM Client that service is not active anymore"));
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to update service status with SSM Client"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Destroy UPnP client.
   @param[in] client_handle client handle
*/
SYSTEM_STATUS SSM_UPNP_ClientRemove(SSM_UPNP_ClientHdl client_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t client_index = 0U;
    uint32_t service_usage = 0U;
    bool device_discarded = false;
    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    SSM_UPNP_VirtualClient *virtual_client = NULL;
    uint32_t i = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientRemove");

    status = SSM_UPNP_ClientVirClient_Get(client_handle, &client_index);

    /* Check if the client is enabled, and send the service notifications */
    if(SYSTEM_STATUS_IS_OK(status))
    {
        SSM_UPNP_DBG_INFO(("Virtual client index %u", client_index));
        virtual_client = &(f_SSM_UPNP_client->virtual_client_list[client_index]);
        SSM_UPNP_DBG_INFO(("Virtual client handle %d", virtual_client->virtual_client_handle));

        /* Now disable the client */
        if(SSM_UPNP_ClientVirClient_Disable(client_index) != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to disable client, client handle %d", client_handle));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("All activities on client %d are disabled", client_handle));
        }
    }

    /* Delete the service list */
    if(SYSTEM_STATUS_IS_OK(status) && (virtual_client != NULL))
    {
        if(virtual_client->service_list != NULL)
        {
            for(i=0U; i < f_max_services_per_client; i++)
            {
                service_handle = virtual_client->service_list[i].service_handle;

                if(service_handle == SSM_UPNP_SERVICE_HDL_INVALID)
                {
                    SSM_UPNP_DBG_INFO(("virtual_client->service_list[%u].service_handle is %d", i, virtual_client->service_list[i].service_handle));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("virtual_client->service_list[%u].service_handle is %d", i, service_handle));

                    /*Check service usage and remove the service from list*/
                    if(SSM_UPNP_ClientVirClient_ServiceGetUse(service_handle, &service_usage) != SSM_UPNP_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to get service usage"));
                    }
                    else if(service_usage == 1U)
                    {
                        /*Destroy service information if service usage is 1*/
                        SSM_UPNP_DBG_INFO(("Service usage is 1, so removing service information"));

                        if(SSM_UPNP_ClientRemoveService(service_handle, &device_discarded) != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Error in removing service"));
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Successfully discard service %d", service_handle));
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Discarding service %d on client %d", service_handle, client_handle));
                    }
                }
            }
        }
    }

    /* Even though we might have failed a couple of steps above, go ahead and destroy the client anyway */
    if(SSM_UPNP_ClientVirClient_Del(client_handle) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to delete the virtual client"));
        status = SSM_UPNP_STATUS_ERROR;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Check if X_NDS_Device_Type exists and matched the X_NDS_Device_type we asked for. Return false if this cannot be confirmed.
 *  @param[in] match_nds_device_type Monitored device type
 *  @param[in] x_nds_device_type the device_type (already read from the document).
 *
 */
static bool SSM_UPNP_X_NDS_Device_Matches(const char * match_nds_device_type,
                                          const char * x_nds_device_type)
{
    bool x_dns_device_type_matches = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_X_NDS_Device_Matches");
    SSM_UPNP_DBG_PARAM(("root_device_type %s, x_nds_device_type %s", match_nds_device_type, x_nds_device_type));

    if ('\0' == match_nds_device_type[0])
    {
        /* We don't care about X_NDS_Device_Type, so it matches  */
        x_dns_device_type_matches = true;
    }
    /*Device description is not available, so check cached X_NDS_Device_Type information*/
    else if ('\0' != x_nds_device_type[0])
    {
        SSM_UPNP_DBG_INFO(("X_NDS_Device type is %s",  x_nds_device_type));

        /* Does the type match the one we want? */
        if (strncmp(x_nds_device_type, match_nds_device_type, SSM_UPNP_DEVICE_TYPE_SIZE) == 0)
        {
            SSM_UPNP_DBG_INFO(("Matched X_NDS_Device_Type %s", x_nds_device_type));
            /* The header matches the desired header */
            x_dns_device_type_matches = true;
        }
    }
    else
    {
        /* Not a match */
    }

    SSM_UPNP_DBG_FN_EXIT(x_dns_device_type_matches);
    return x_dns_device_type_matches;
}

/**@brief Check device property against client device property filter. Return false if they are not matching.
 *  @param[in] property_value Device property value
 *  @param[in] string_handle Monitored device property string handle
 *
 */
static bool SSM_UPNP_Client_DeviceProperty_Check(const char *property_value,
                                                 SYSTEMSTRING_Handle string_handle)
{
    bool device_property_matches = false;
    uint8_t buffer[SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN];
    uint32_t bufferLength = SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN;
    uint32_t actualLength = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DeviceProperty_Check");

    /*Get monitored device propety value*/
    if (SYSTEMSTRING_GetBytes(string_handle,
                              SYSTEMSTRING_ENCODING_UNCHANGED,
                              bufferLength - 1U,  /* -1U to allow room for string termination in the buffer */
                              &actualLength,
                              buffer) != SYSTEMSTRING_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
    }
    else if (actualLength != strnlen(property_value, SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN))
    {
        buffer[actualLength] = '\0';
        SSM_UPNP_DBG_INFO(("X_NDS_stbCapability NOT match: property value %s, monitored type %s", property_value, buffer));
    }
    else
    {
        buffer[actualLength] = '\0';
        SSM_UPNP_DBG_INFO(("Device X_NDS_stbCapability %s monitored X_NDS_stbCapability %s", property_value, buffer));

        if (strncmp((char *)buffer, property_value, actualLength) == 0U)
        {
            /*Property matches*/
            device_property_matches = true;
            SSM_UPNP_DBG_INFO(("Matched X_NDS_stbCapability %s", buffer));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(device_property_matches);
    return device_property_matches;
}

/**@brief Check if device property exists and matched the monitored device property we asked for. Return false if this cannot be confirmed.
 *  @param[in] device_node Current device node
 *  @param[in] monitor_service Monitored service filter
 *
 */
static bool SSM_UPNP_Client_DeviceProperty_Matches(const SSM_UPNP_Device *device_node,
                                                   const SSM_UPNP_ServiceMonitor *monitor_service)
{
    bool device_property_matches = false;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    SSM_UPNP_Client_Device_Property *property = NULL;
    SSM_UPNP_DListNode *p_node_data = NULL;
    uint32_t filter_index = 0U;
    bool filter_set = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DeviceProperty_Matches");

    if(monitor_service == NULL)
    {
        SSM_UPNP_DBG_ERROR(("monitor_service is NULL"));
    }
    else if (device_node != NULL)
    {
        /* We don't care about device property, so it matches  */
        if (monitor_service->filter_count == 0U)
        {
            device_property_matches = true;
        }
        else
        {
            /*Check if device property is being monitored*/
            for (filter_index = 0U; filter_index < monitor_service->filter_count; filter_index++)
            {
                if ((monitor_service->filters[filter_index].filter.device_property.string_handle != SYSTEMSTRING_NULL_HANDLE) &&
                    (monitor_service->filters[filter_index].filter.device_property.type == SSM_UPNP_Device_PropertyType_StbCapability))
                {
                    device_property_matches = false;
                    filter_set = true;
                    if (device_node->property_list != NULL)
                    {
                        if (device_node->property_list->stbCapabilityList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                        {
                            node = SYSTEMUTIL_DLIST_First(device_node->property_list->stbCapabilityList);

                            while ((node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE) && (!device_property_matches))
                            {
                                if ((p_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(node)) != NULL)
                                {
                                    if ((property = (SSM_UPNP_Client_Device_Property *)p_node_data->node_data) != NULL)
                                    {
                                        device_property_matches = SSM_UPNP_Client_DeviceProperty_Check(property->data_tag.stbCapability,
                                                                                                       monitor_service->filters[filter_index].filter.device_property.string_handle);
                                    }
                                }
                                node = SYSTEMUTIL_DLIST_Next(device_node->property_list->stbCapabilityList,node);
                            }
                        }
                    }

                    if (!device_property_matches)
                    {
                        SSM_UPNP_DBG_INFO(("Device property stbCapability not match"));
                        break;
                    }
                }
            }

            if (!filter_set)
            {
                device_property_matches = true;
            }

        }
    }
    else
    {
        /*No else*/
    }

    SSM_UPNP_DBG_FN_EXIT(device_property_matches);
    return device_property_matches;
}

/**@brief Check if device property exists in device description and matched the monitored device property we asked for. Return false if this cannot be confirmed.
 *  @param[in] monitor_node Monitor service filter node
 *  @param[in] device_desc the document to test. NULL if x_nds_device_type is set
 *
 */
static bool SSM_UPNP_Client_DeviceXMLProperty_Matches(const SSM_UPNP_ServiceMonitorList *monitor_node,
                                                      SYSTEMUTIL_XML_Document_t device_desc)
{
    bool device_property_matches = false;
    SYSTEMUTIL_XML_NodeList_t nodelist = NULL;
    SYSTEMUTIL_XML_Node_t node = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    const DOMString p = NULL;
    uint32_t node_list_len = 0U;
    uint32_t i = 0U;
    bool filter_set = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DeviceXMLProperty_Matches");

    /*Get device property value from device description*/
    if (device_desc != NULL)
    {
        /*Get target node list if any*/
        nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_desc, (const DOMString)g_SSM_UPNP_X_NDS_Device_stbCapability);
        node_list_len = SYSTEMUTIL_XML_NodeList_length(nodelist);

        /*Client monitors device property*/
        if (monitor_node->service_monitor.filters != NULL)
        {
            uint32_t filter_index = 0U;
            SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;

            for (filter_index = 0U; filter_index < monitor_node->service_monitor.filter_count; filter_index++)
            {
                string_handle = monitor_node->service_monitor.filters[filter_index].filter.device_property.string_handle;
                if ((string_handle != SYSTEMSTRING_NULL_HANDLE) &&
                    (monitor_node->service_monitor.filters[filter_index].filter.device_property.type == SSM_UPNP_Device_PropertyType_StbCapability))
                {
                    /*Reset flag*/
                    device_property_matches = false;
                    filter_set = true;
                    if ((nodelist != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE) && (node_list_len != 0U))
                    {
                        i = 0U;
                        while((i < node_list_len) && (!device_property_matches))
                        {
                            node = SYSTEMUTIL_XML_NodeList_item(nodelist, i);
                            if(node != NULL)
                            {
                                text_node = SYSTEMUTIL_XML_Node_getFirstChild(node);

                                if(SYSTEMUTIL_XML_Node_getNodeType(text_node) == eTEXT_NODE)
                                {
                                    /*Get target value*/
                                    if((p = SYSTEMUTIL_XML_Node_getNodeValue(text_node)) != NULL)
                                    {
                                        /*Check if device property is being monitored*/
                                        device_property_matches = SSM_UPNP_Client_DeviceProperty_Check((char *)p, string_handle);
                                    }
                                }
                            }
                            i++;
                        }

                        if (!device_property_matches)
                        {
                            /*Device does not match monitored property filter, break the loop*/
                            SSM_UPNP_DBG_INFO(("Device property stbCapability not match"));
                            break;
                        }
                    }
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_INFO(("No device property filter set"));
        }

        if (nodelist != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
        {
            SYSTEMUTIL_XML_NodeList_free(nodelist);
        }

        if (!filter_set)
        {
            device_property_matches = true;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(device_property_matches);
    return device_property_matches;
}


/**@brief Check if device type and version match monitored filters. Return true if so, otherwise, return false.
   @param[in] device_type Device type
   @param[in] device_version Device version
   @param[in] monitored_device_type Monitored device type
   @param[in] monitored_device_version Monitored device version
*/
static bool SSM_UPNP_Client_MonitorDeviceType_Check(char *device_type,
                                                           char *device_version,
                                                           char *monitored_device_type,
                                                           uint32_t monitored_device_version)
{
    bool match_filter = false;
    char l_device_version[SSM_UPNP_CLIENT_DEVICE_VERSION_MAX] = "";
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_MonitorDeviceType_Check");

    /*Check if invalid parameters pass in*/
    if((device_type == NULL) || (device_version == NULL) || (monitored_device_type == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters"));
    }
    /*Check if the device type is being monitored*/
    else if(strcmp(device_type, monitored_device_type) == 0)
    {
        SSM_UPNP_DBG_INFO(("Device type %s is being monitored, check the version", device_type));

        /*Check monitored device version*/
        (void)snprintf(l_device_version, SSM_UPNP_CLIENT_DEVICE_VERSION_MAX, "%u", monitored_device_version);

        if(strcmp(l_device_version, device_version) == 0)
        {
            SSM_UPNP_DBG_INFO(("Device matches monitored device filter, device version %s", device_version));
            match_filter = true;
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Device version does not matches monitored device filter, device version %s", device_version));
        }
    }
    else if(strcmp(monitored_device_type, "*") == 0)
    {
        match_filter = true;
        SSM_UPNP_DBG_INFO(("Monitor all devices"));
    }
    else
    {
        SSM_UPNP_DBG_INFO(("device_type %s, monitored_device_type %s", device_type, monitored_device_type));
    }

    device_type = device_type;
    device_version = device_version;
    monitored_device_type = monitored_device_type;

    SSM_UPNP_DBG_FN_EXIT(0);
    return match_filter;
}


/**@brief Internal function to extract device related information from device description XML
   @param[in] device_desc Device description XML
   @param[in] target_name Target name
   @param[out] node_value Node value
   @param[in] value_maxlen Node value string max length
   @param[in] allow_empty  No error if target exists (empty string)
*/
static SYSTEM_STATUS SSM_UPNP_ClientDeviceInfo_Extract_Str(SYSTEMUTIL_XML_Document_t device_desc,
                                                                  const uint8_t *target_name,
                                                                  char *node_value,
                                                                  size_t value_maxlen,
                                                                  bool   allow_empty)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_NodeList_t nodelist = NULL;
    SYSTEMUTIL_XML_Node_t node = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    const DOMString p = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDeviceInfo_Extract");

    /*Get target node list*/
    nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_desc, target_name);

    if(nodelist != NULL)
    {
        if(SYSTEMUTIL_XML_NodeList_length(nodelist) != 0U)
        {
            node = SYSTEMUTIL_XML_NodeList_item(nodelist, 0U);
            if(node != NULL)
            {
                text_node = SYSTEMUTIL_XML_Node_getFirstChild(node);

                if(SYSTEMUTIL_XML_Node_getNodeType(text_node) == eTEXT_NODE)
                {
                    if((p = SYSTEMUTIL_XML_Node_getNodeValue(text_node)) != NULL)
                    {
                        SSM_UPNP_StringCopy(node_value,(const char *)p, value_maxlen - 1U);
                        SSM_UPNP_DBG_INFO(("Got device %s: %s", target_name, node_value));
                        status = SSM_UPNP_STATUS_OK;
                    }
                }
                else if( allow_empty == true )
                {
                    *node_value = 0;
                    SSM_UPNP_DBG_INFO(("Got device %s: null str", target_name));
                    status = SSM_UPNP_STATUS_OK;
                }
                else { /* no else */ }
            }
        }
    }

    /*Free all node lists*/
    if(nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(nodelist);
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Internal function to add service entries
   @param[in] MSearch Set as true if M-Search event is received
   @param[in] client_handle Client handle
   @param[in] service_index Service index in device description document
   @param[in] device_node Device entry
   @param[in] discovery_msg Discovery message, e.g.UPnP ALIVE event or MSearch response event
   @param[in] monitor_ex Flag set as true if client registers services through SSM_UPNP_Client_MonitorServicesEx
    Ignore this argument if MSearch flag set to false.
*/
static SYSTEM_STATUS SSM_UPNP_ClientAddService(bool MSearch,
                                               SSM_UPNP_ClientHdl client_handle,
                                               uint32_t service_index,
                                               SSM_UPNP_Device *device_node,
                                               SSM_UPNP_Client_Discovery *discovery_msg,
                                               bool monitor_ex)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_NodeList_t service_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t serviceType_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t serviceId_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t SCPDURL_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t ControlURL_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t eventSubURL_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t specVersion_nodelist = NULL;
    SYSTEMUTIL_XML_Node_t serviceType_node = NULL;
    SYSTEMUTIL_XML_Node_t serviceId_node = NULL;
    SYSTEMUTIL_XML_Node_t SCPDURL_node = NULL;
    SYSTEMUTIL_XML_Node_t ControlURL_node = NULL;
    SYSTEMUTIL_XML_Node_t eventSubURL_node = NULL;
    SYSTEMUTIL_XML_Node_t serviceType_Textnode = NULL;
    SYSTEMUTIL_XML_Node_t serviceId_Textnode = NULL;
    SYSTEMUTIL_XML_Node_t SCPDURL_Textnode = NULL;
    SYSTEMUTIL_XML_Node_t ControlURL_Textnode = NULL;
    SYSTEMUTIL_XML_Node_t eventSubURL_Textnode = NULL;
    SYSTEMUTIL_XML_Node_t specVersion_node = NULL;
    SYSTEMUTIL_XML_Node_t node = NULL;
    const uint8_t *serviceType = NULL;
    const uint8_t *serviceId = NULL;
    const uint8_t *SCPDURL = NULL;
    const uint8_t *ControlURL = NULL;
    const uint8_t *eventSubURL = NULL;
    const uint8_t *node_name = NULL;
    const uint8_t *node_value = NULL;
    uint32_t service_count = 0U, i= 0U, spec_version = 0U;
    SSM_UPNP_Service *current_service_node = NULL;
    SSM_UPNP_DListNode *list_node_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t listnode;
    bool new_services = true;
    char *end;
    char *service_desc_baseurl = device_node->baseURL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientAddService");

    SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Device description is %s\n",device_node->device_description);

    if (f_SSM_UPNP_client->virtual_client_list != NULL)
    {
        /*Get servicenode list*/
        service_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_node->device_description, (const DOMString)"service");
        if (service_nodelist != NULL)
        {
            if ((service_count = SYSTEMUTIL_XML_NodeList_length(service_nodelist)) != 0U)
            {
                SSM_UPNP_DBG_INFO(("Device %s has %u services", discovery_msg->DeviceId, service_count));

                /*Get serviceType*/
                serviceType_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_node->device_description, (const DOMString)"serviceType");
                /*Get serviceId*/
                serviceId_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_node->device_description, (const DOMString)"serviceId");
                /*Get SCPDURL*/
                SCPDURL_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_node->device_description, (const DOMString)"SCPDURL");
                /*Get controlURL*/
                ControlURL_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_node->device_description, (const DOMString)"controlURL");
                /*Get eventURL*/
                eventSubURL_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_node->device_description, (const DOMString)"eventSubURL");

                /*Get specVersion*/
                if ((specVersion_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_node->device_description, (const DOMString)"specVersion")) != NULL)
                {
                    specVersion_node = SYSTEMUTIL_XML_NodeList_item(specVersion_nodelist, 0U);
                    node = SYSTEMUTIL_XML_Node_getFirstChild(specVersion_node);

                    /*Get spec version*/
                    for (i = 0U; i < 2U; i++)
                    {
                        node_name = SYSTEMUTIL_XML_Node_getNodeName(node);
                        if (strcmp((char *)node_name, "minor") == 0)
                        {
                            node = SYSTEMUTIL_XML_Node_getFirstChild(node);
                            node_value = SYSTEMUTIL_XML_Node_getNodeValue(node);
                            spec_version = (uint32_t)strtol((char *)node_value, &end, 10);
                            SSM_UPNP_DBG_INFO(("Description spec minor version %u", spec_version));
                            break;
                        }
                        node = SYSTEMUTIL_XML_Node_getLastChild(specVersion_node);
                    }
                    SYSTEMUTIL_XML_NodeList_free(specVersion_nodelist);
                    specVersion_nodelist = NULL;
                }

                if ((serviceType_nodelist != NULL) && (serviceId_nodelist != NULL) && (SCPDURL_nodelist != NULL) && (ControlURL_nodelist != NULL) && (eventSubURL_nodelist != NULL))
                {
                    /*Reset the value*/
                    status = SSM_UPNP_STATUS_OK;

                    serviceType_node = SYSTEMUTIL_XML_NodeList_item(serviceType_nodelist, service_index);
                    serviceId_node = SYSTEMUTIL_XML_NodeList_item(serviceId_nodelist, service_index);
                    SCPDURL_node = SYSTEMUTIL_XML_NodeList_item(SCPDURL_nodelist, service_index);
                    ControlURL_node = SYSTEMUTIL_XML_NodeList_item(ControlURL_nodelist, service_index);

                    serviceType_Textnode = SYSTEMUTIL_XML_Node_getFirstChild(serviceType_node);
                    serviceId_Textnode = SYSTEMUTIL_XML_Node_getFirstChild(serviceId_node);
                    SCPDURL_Textnode = SYSTEMUTIL_XML_Node_getFirstChild(SCPDURL_node);
                    ControlURL_Textnode = SYSTEMUTIL_XML_Node_getFirstChild(ControlURL_node);

                    serviceType = SYSTEMUTIL_XML_Node_getNodeValue(serviceType_Textnode);
                    serviceId = SYSTEMUTIL_XML_Node_getNodeValue(serviceId_Textnode);
                    SCPDURL = SYSTEMUTIL_XML_Node_getNodeValue(SCPDURL_Textnode);
                    ControlURL = SYSTEMUTIL_XML_Node_getNodeValue(ControlURL_Textnode);
                    eventSubURL_node = SYSTEMUTIL_XML_NodeList_item(eventSubURL_nodelist, service_index);
                    if (eventSubURL_node == NULL)
                    {
                        SSM_UPNP_DBG_WARN(("No eventSubURL field in the description"));
                    }
                    else
                    {
                        eventSubURL_Textnode = SYSTEMUTIL_XML_Node_getFirstChild(eventSubURL_node);
                        if (eventSubURL_Textnode != NULL)
                        {
                            eventSubURL = SYSTEMUTIL_XML_Node_getNodeValue(eventSubURL_Textnode);
                        }
                    }
                    if ((serviceType != NULL) && (serviceId != NULL) && (SCPDURL != NULL) && (ControlURL != NULL) && (eventSubURL_node != NULL))
                    {
                        SSM_UPNP_ServiceKey servicekey;
                        servicekey.ServiceType = (char*)serviceType;
                        servicekey.ServiceId   = (char*)serviceId;
                        listnode = SYSTEMUTIL_DLIST_Find(device_node->service_list,&servicekey,
                                                         SSM_UPNP_FindListNode_ServiceByTypeandID);
                        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != listnode)
                        {
                            list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(listnode);
                            current_service_node = (SSM_UPNP_Service *) list_node_data->node_data;
                            new_services = false;
                            SSM_UPNP_DBG_INFO(("SSM UPnP client knows service: serviceId %s, serviceType %s", serviceId, serviceType));
                        }
                        else
                        {
                            bool addservice = true;
                            uint32_t stored_services_count = 0U;

                            current_service_node = NULL;
                            if (SSM_UPNP_STATUS_OK != SSM_UPNP_Client_CountStoredServices(&stored_services_count))
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to count services"));
                                addservice = false;
                            }
                            else if (stored_services_count >= (g_max_client_count * f_max_services_per_client))
                            {
                                SSM_UPNP_DBG_WARN(("Already downloaded max_services, ignoring %s", serviceId));
                                addservice = false;
                            }
                            else
                            {
                                /* MISRA */
                            }

                            if( addservice )
                            {
                                status = SSM_UPNP_CreateListNode(sizeof(SSM_UPNP_Service), SSM_UPNP_ListNodeTypeService, &list_node_data);
                                if(!SYSTEM_STATUS_IS_OK(status))
                                {
                                    SSM_UPNP_DBG_ERROR(("Cannot create list node for service..."));
                                }
                                else
                                {
                                    current_service_node = (SSM_UPNP_Service *)list_node_data->node_data;
                                    status = SSM_UPNP_DlistNodeAppend(device_node->service_list, list_node_data);
                                    if(!SYSTEM_STATUS_IS_OK(status))
                                    {
                                        if(SSM_UPNP_DestroyListNode(list_node_data) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to free the node"));
                                        }
                                        current_service_node = NULL;
                                    }
                                }
                            }
                            /*Copy service information to service list mentained by SSM*/
                            if (current_service_node != NULL)
                            {
                                SSM_UPNP_DBG_INFO(("About to copy service information"));
                                SSM_UPNP_StringCopy(current_service_node->ServiceType, (const char*)serviceType, (size_t)SSM_UPNP_SERVICE_TYPE_SIZE - 1U);
                                SSM_UPNP_StringCopy(current_service_node->ServiceId, (const char*)serviceId, (size_t)SSM_UPNP_SERVICE_ID_SIZE - 1U);
                                /*Initialise stuff*/
                                current_service_node->subscription = NULL;
                                current_service_node->subscription_count = 0U;

                                current_service_node->ControlURL = NULL;
                                current_service_node->EventURL = NULL;
                                current_service_node->service_description = NULL;

                                current_service_node->service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
                                current_service_node->desc_buffer = NULL;
                                current_service_node->service_ready= false;

                                if (monitor_ex)
                                {
                                    /*If service description download is not required, then this service is ready to be notified to client*/
                                    current_service_node->service_ready = true;
                                }

                                current_service_node->ControlURL = (char *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, (uint32_t)(strlen((char*)ControlURL)+strlen(service_desc_baseurl)+3U));
                                if (current_service_node->ControlURL != NULL)
                                {
                                    if (SSM_UPNP_PRIV_ClientURLBuilt(spec_version,
                                                                        (char*)ControlURL,
                                                                        service_desc_baseurl,
                                                                        current_service_node->ControlURL,
                                                                        strlen((char*)ControlURL)+strlen(service_desc_baseurl)+3U) != SSM_UPNP_STATUS_OK)
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Failed to build up absolute URL"));
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("ControlURL %s", current_service_node->ControlURL));
                                    }
                                }
                                else
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_CallocStaticP"));
                                }

                                if( eventSubURL != NULL )
                                {
                                    current_service_node->EventURL = (char *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, (uint32_t)(strlen((char*)eventSubURL)+strlen(service_desc_baseurl)+3U));
                                    if (current_service_node->EventURL != NULL)
                                    {
                                        if (SSM_UPNP_PRIV_ClientURLBuilt( spec_version,
                                                                     (char*)eventSubURL,
                                                                     service_desc_baseurl,
                                                                     current_service_node->EventURL,
                                                                     strlen((char*)eventSubURL)+strlen(service_desc_baseurl)+3U) != SSM_UPNP_STATUS_OK)
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_ERROR(("Failed to build up absolute URL"));
                                        }
                                        else
                                        {
                                            SSM_UPNP_DBG_INFO(("EventURL %s", current_service_node->EventURL));
                                        }
                                    }
                                    else
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Error in MEMAMN_API_AllocStaticP"));
                                    }
                                }

                                /*Build up the service description URL*/
                                if (status == SSM_UPNP_STATUS_OK)
                                {
                                    {
                                        if (SSM_UPNP_PRIV_ClientURLBuilt( spec_version,
                                                                     (char*)SCPDURL,
                                                                     service_desc_baseurl,
                                                                     current_service_node->serviceDesc_URL,
                                                                     strlen(service_desc_baseurl)+strlen((char*)SCPDURL)+3U) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to build up absolute URL"));
                                            status = SSM_UPNP_STATUS_ERROR;
                                        }
                                        else
                                        {
                                            SSM_UPNP_DBG_INFO(("serviceDesc_URL is %s", current_service_node->serviceDesc_URL));
                                        }

                                        if (status == SSM_UPNP_STATUS_OK)
                                        {
                                            /*Cache service description URL*/
                                            SSM_UPNP_DBG_INFO(("Add NO.%d service on device %s, seviceType: %s, serviceId: %s, service description URL: %s",
                                                                       service_index+1U,
                                                                       discovery_msg->DeviceId,
                                                                       current_service_node->ServiceType,
                                                                       current_service_node->ServiceId,
                                                                       current_service_node->serviceDesc_URL));

                                            device_node->service_count++;
                                            current_service_node->service_handle = f_SSM_UPNP_service_handle;
                                            SSM_UPNP_DBG_INFO(("Service handle 0x%x, service count %d",
                                                                       current_service_node->service_handle,
                                                                       device_node->service_count));
                                            f_SSM_UPNP_service_handle++;
                                        }
                                    }
                                }
                                else
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Error in MEMAMN_API_AllocStaticP"));
                                }
                            }
                        }

                        /*Download service description document if required*/
                        if ((status == SSM_UPNP_STATUS_OK) && (current_service_node != NULL) && (current_service_node->service_description == NULL) && (!monitor_ex))
                        {
                            status = SSM_UPNP_Client_DownloadDescDoc(current_service_node->serviceDesc_URL, discovery_msg);
                        }

                        if ((status == SSM_UPNP_STATUS_ERROR) &&
                            (new_services == true) &&
                            (current_service_node != NULL))
                        {
                            /*Delete service from list if any error occurred*/
                            SSM_UPNP_DBG_ERROR(("Error occurred, free service node been added"));
                            /*Free control URL*/
                            if (current_service_node->ControlURL != NULL)
                            {
                                SSM_UPNP_DBG_ERROR(("Free ControlURL"));
                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, current_service_node->ControlURL);
                            }

                            if (current_service_node->EventURL != NULL)
                            {
                                /*Free eventSubURL*/
                                SSM_UPNP_DBG_ERROR(("Free EventURL"));
                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, current_service_node->EventURL);
                            }
                            device_node->service_count--;
                            if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_RemoveListNode(device_node->service_list, listnode)))
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to remove device from list"));
                            }
                            if(SSM_UPNP_DestroyListNode(list_node_data) != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to free the node"));
                            }
                        }
                    }
                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("Error in device description XML"));
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Error in device description XML"));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Virtual client list is null"));
    }

    /*Free all node lists*/

    if (serviceType_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(serviceType_nodelist);
    }

    if (serviceId_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(serviceId_nodelist);
    }

    if (SCPDURL_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(SCPDURL_nodelist);
    }

    if (ControlURL_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(ControlURL_nodelist);
    }

    if (eventSubURL_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(eventSubURL_nodelist);
    }

    if (service_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(service_nodelist);
    }

    service_count = service_count;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS SSM_UPNP_PRIV_ClientBaseURLGet( const char *descURL,
                                         char *baseURL)
{
    char *q = NULL;
    size_t len = 0U, descURL_len = 0U;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    int counter=0;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_PRIV_ClientBaseURLGet");

    if((descURL_len = strlen(descURL)) > 0U)
    {
        q = strstr(descURL, "/");

        while(q != NULL)
        {
            q+=1;
            q = strstr(q, "/");
            counter++;

            if(q != NULL)
            {
                len = strlen(q);
            }
        }

        if (counter > 2)
        {
            /* more than 2 slashes in ipaddress like:
             http://192.168.0.0:8080/desc/ss.xml  */
            len = (descURL_len - len) + 1U;
            (void)strncpy(baseURL, (const char *)descURL, len);
            baseURL[len] = '\0';
        }
        else
        {
           /* only http://192.168.0.0:8080 kind of ip address */
           len = descURL_len;

           (void)strncpy(baseURL, (const char *)descURL, len);
           baseURL[len] = '/';
           baseURL[len+1] = '\0';
        }
        SSM_UPNP_DBG_INFO(("Get BaseURL %s based on description URL %s", baseURL, descURL));
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Invalid URL, strlen = %d",descURL_len));
    }

    descURL = descURL;
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Build up absolute URL
   @param[in] upnp_minor_spec_version Description spec version
   @param[in] URL URL to be built
   @param[in] baseURL base URL
   @param[out] absolute_URL absolute URL been built
   @param[in] url_maxlen absolute URL string max length
*/
SYSTEM_STATUS SSM_UPNP_PRIV_ClientURLBuilt(uint32_t upnp_minor_spec_version,
                                           const char *URL,
                                           const char *baseURL,
                                           char *absolute_URL,
                                           size_t url_maxlen)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    char isrelativeURL[2] = "";
    char *q = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_PRIV_ClientURLBuilt");

    /* Accept absolute URL only if description version is 1.0*/
    if(strstr(URL, "://") != NULL)
    {
        if(upnp_minor_spec_version == 0U)
        {
            /*absolute URLs are allowed in DA 1.0 but not higher */
            SSM_UPNP_DBG_INFO(("Source URL is absolute URL %s", URL));
            SSM_UPNP_StringCopy(absolute_URL, URL, url_maxlen - 1U);
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Invalid URL %s, spec minor version %u", URL, upnp_minor_spec_version));
        }
    }
    else
    {
        SSM_UPNP_StringCopy(isrelativeURL, URL, 1U);
        SSM_UPNP_DBG_INFO(("isrelativeURL is %s, baseURL is %s", isrelativeURL, baseURL));

        if(strcmp(isrelativeURL, "/") == 0)
        {
            SSM_UPNP_DBG_INFO(("URL %s is a relative URL start with /", URL));
            q = strstr(baseURL, "//");

            if(q != NULL)
            {
                q+=2;
                q = strstr(q, "/");

                if(q != NULL)
                {
                    /* need to remove the path of the base url */
                    /* http://192.168.0.1:8080/mybase/dev.xml ==> http://192.168.0.1:8080 */
                    SSM_UPNP_DBG_INFO(("baseURL is %s", baseURL));
                    SSM_UPNP_StringCopy(absolute_URL, baseURL, strlen(baseURL) - strlen(q));
                    SSM_UPNP_StringCat(absolute_URL, URL, url_maxlen);
                    SSM_UPNP_DBG_INFO(("absolute_URL is %s", absolute_URL));
                }
                else
                {
                    /* no need to truncate the base url, it does not contain a slash */
                    SSM_UPNP_StringCopy(absolute_URL, baseURL, url_maxlen - 1U);
                    SSM_UPNP_StringCat(absolute_URL, URL, url_maxlen);
                    SSM_UPNP_DBG_INFO(("absolute_URL is %s", absolute_URL));
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Invalid service desc path '%s'",baseURL));
            }
        }
        else
        {
            int len;
            SSM_UPNP_StringCopy(absolute_URL, baseURL, url_maxlen - 1U);

            /* make sure that the concatenation is creating correct URL */
            /* hence check if the baseURL contains a trailing slash,
               since that is not guaranteed by the baseURL coming from the device description */
            len = strlen(baseURL);
            if (len > 0)
            {
                if (baseURL[len-1] != '/')
                {
                    SSM_UPNP_StringCat(absolute_URL, "/", url_maxlen);
                }
            }
            SSM_UPNP_StringCat(absolute_URL, URL, url_maxlen);
            SSM_UPNP_DBG_INFO(("Absolute URL is %s",absolute_URL));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Update SSM client with monitored service status.
   @param[in] client_handle Client handle or SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL.
   @param[in] device_node Device monitored services applied on. NULL refers all devices in the list.
   @param[in] service_node Specific services will be notified to SSM client.
   @param[in] service_status Service status (e.g. active or inactive)
   @param[in] MSearch Flag indicates if MSearch response event received.
   @param[in] device_desc_doc Device description XML document. Ignore this argument if service status is inactive.
*/
static SYSTEM_STATUS SSM_UPNP_ClientUpdateService(SSM_UPNP_ClientHdl   client_handle,
                                                  const SSM_UPNP_Device *device_node,
                                                  SSM_UPNP_Service *service_node,
                                                  SSM_UPNP_SERVICE_STATUS service_status,
                                                  bool MSearch,
                                                  SYSTEMUTIL_XML_Document_t device_desc_doc)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_Device *current_device_node = NULL;
    SSM_UPNP_ServiceMonitorList *current_serviceMonitor = NULL;
    SSM_UPNP_Service *current_service_node = NULL;
    SSM_UPNP_ClientServiceInfo **service_monitored = NULL;
    size_t monitored_service_count = 0U;
    uint32_t i = 0U, j = 0U, temp = 0U, max_num_service = 0U, dlna_count = 0U;
    uint32_t virtual_client_index = 0U;
    char service_type[SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE] = "";
    char device_type[SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN] = "";
    char device_version[SSM_UPNP_CLIENT_DEVICE_VERSION_MAX] = "";
    bool device_monitored = false;
    bool new_service = true;
    SYSTEMUTIL_XML_NodeList_t nodelist = NULL;
    SYSTEMUTIL_XML_Node_t node = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    char *q = NULL, *end;
    char dlna_element_value[SSM_UPNP_CLIENT_DEVICE_DLNA_MAXLEN] = "";
    char dlna_dev_class[SSM_UPNP_CLIENT_DEVICE_DLNA_CLASS_MAXLEN] = "";
    char dlna_major_version[SSM_UPNP_CLIENT_DEVICE_DLNA_VERSION_MAXLEN] = "";
    char dlna_minor_version[SSM_UPNP_CLIENT_DEVICE_DLNA_VERSION_MAXLEN] = "";
    bool service_type_match;
    bool service_type_wild;
    bool max_serviceCount_match = false;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t srv_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_node_data = NULL;
    uint32_t dlna_info_length;
    uint32_t dlna_dev_class_length;
    char *device_class;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientUpdateService");
    SSM_UPNP_DBG_PARAM(("client_handle %d, device_node 0x%x, service_node 0x%x, service_status 0x%x, MSearch %d, device_desc_doc 0x%x",
                         client_handle,    device_node,      service_node,      service_status,      MSearch,    device_desc_doc));

    if(status == SSM_UPNP_STATUS_OK)
    {
        /*Check if service status on all devices will be updated*/
        if(device_node == NULL)
        {
            SYSTEMUTIL_DLIST_Count_t num_services;

            dev_list_node = SYSTEMUTIL_DLIST_First(f_SSM_UPNP_client->device_list);

            /*Find out number of services applied on all devices*/
            SSM_UPNP_DBG_INFO(("Services status on all devices will be updated"));

            while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
            {
                list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                current_device_node = (SSM_UPNP_Device *)list_node_data->node_data;

                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Count(current_device_node->service_list, &num_services)))
                {
                    SSM_UPNP_DBG_ERROR(("Unable to get count of services"));
                }
                else
                {
                    max_num_service += (uint32_t) num_services;
                }

                dev_list_node = SYSTEMUTIL_DLIST_Next(f_SSM_UPNP_client->device_list, dev_list_node);
            }

            SSM_UPNP_DBG_INFO(("%u services are available on network", max_num_service));
        }

        for(j = 0U; j < g_max_client_count; j++)
        {
            /*Specific virtual clients needed to be updated, so find out virtual client index*/
            if(client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL)
            {
                if(SSM_UPNP_ClientVirClient_Get(client_handle, &virtual_client_index) == SSM_UPNP_STATUS_ERROR)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to get client %d information", client_handle));
                }
            }
            /*All virtual clients needed to be notified*/
            else
            {
                virtual_client_index = j;
            }

            if(status == SSM_UPNP_STATUS_ERROR)
            {
                current_serviceMonitor = NULL;
                SSM_UPNP_DBG_ERROR(("Error occurred"));
            }
            else if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle == SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID)
            {
                current_serviceMonitor = NULL;
            }
            /*Check if this virtual client is enabled or not, if so, update it with monitored service status*/
            else if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true)
            {
                current_serviceMonitor = f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list;
            }
            else
            {
                /*No need to update if client is currently disable*/
                current_serviceMonitor = NULL;
                SSM_UPNP_DBG_INFO(("Client %d is disabled, no need to notify it with service status", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle));
            }

            while(current_serviceMonitor != NULL)
            {
                SSM_UPNP_DBG_INFO(("Monitored service list is not null, update SSM Client with service information"));

                /*Reset local variables*/
                monitored_service_count = 0U;
                device_monitored = false;
                current_device_node = NULL;
                *device_version = '\0';
                max_serviceCount_match = false;

                /*Check if service on all devices will be updated*/
                if(device_node == NULL)
                {
                    dev_list_node = SYSTEMUTIL_DLIST_First(f_SSM_UPNP_client->device_list);
                }
                else
                {
                    /*Update SSM Client with service status on a specific device*/
                    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                                          device_node->UDN,
                                                          SSM_UPNP_FindListNode_DeviceByUDN);
                    SSM_UPNP_DBG_INFO(("Update service status on device %s", device_node->UDN));
                }

                while( SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node )
                {
                    list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                    current_device_node = (SSM_UPNP_Device *)list_node_data->node_data;

                    device_monitored = false;
                    *device_type = '\0';
                    q = NULL;
                    SSM_UPNP_DBG_INFO(("%d services applied on device %s", current_device_node->service_count, current_device_node->UDN));

                    /*Get device type(without version information)*/
                    if(SSM_UPNP_ClientGetType(current_device_node->device_type, SSM_UPNP_CLASS_DEVICE_TYPE, device_type) == SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_INFO(("Device type is %s", device_type));
                        /*Get device version*/
                        status = SSM_UPNP_ClientGetDeviceVerFromType(current_device_node->device_type,device_type, device_version);

                        /*In case of service inactive event, send out notification to client(s) anyway*/
                        /*In case of MSearch response or ALIVE event, check persistent query to send out notification if required*/
                        if( (status == SSM_UPNP_STATUS_OK) &&
                            ((service_status == SSM_UPNP_SERVICE_STATUS_INACTIVE) ||
                             (MSearch == true) ||
                             ((MSearch == false) && (current_serviceMonitor->service_monitor.persistent_query == true))))
                        {
                            if (!SSM_UPNP_X_NDS_Device_Matches( current_serviceMonitor->service_monitor.match_x_nds_device_type,
                                                                current_device_node->x_nds_device_type))
                            {
                                SSM_UPNP_DBG_INFO(("X_NDS_Device type does not match current filter node"));
                            }
                            else if (!SSM_UPNP_Client_DeviceProperty_Matches( current_device_node,
                                                                              (SSM_UPNP_ServiceMonitor*)&current_serviceMonitor->service_monitor))
                            {
                                SSM_UPNP_DBG_INFO(("Device property is not matching"));
                            }
                            /*Check device type, version with monitored filter*/
                            else if(SSM_UPNP_Client_MonitorDeviceType_Check( device_type,
                                                                             device_version,
                                                                             current_serviceMonitor->service_monitor.DeviceType,
                                                                             (uint32_t)current_serviceMonitor->service_monitor.device_version) == true)
                             {
                                 device_monitored = true;
                                 SSM_UPNP_DBG_INFO(("Current monitored device node: device type %s, version %d",
                                                    current_serviceMonitor->service_monitor.DeviceType,
                                                    current_serviceMonitor->service_monitor.device_version));
                            }
                            else
                            {
                                SSM_UPNP_DBG_INFO(("Device type/version does not matches current filter node"));
                            }
                        }
                    }

                    /*Get service list*/
                    if( status == SSM_UPNP_STATUS_ERROR ) { /* do nothing */ }
                    else if(service_node != NULL)
                    {
                        /*Only update new services status been added*/
                        srv_list_node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                                              &service_node->service_handle,
                                                              SSM_UPNP_FindListNode_ServiceByHandle);
                        SSM_UPNP_DBG_INFO(("Update new services been added (partial service list)"));
                    }
                    else
                    {
                        /*Pass entire service list*/
                        srv_list_node = SYSTEMUTIL_DLIST_First(current_device_node->service_list);
                        SSM_UPNP_DBG_INFO(("Update all services status on device"));
                    }

                    max_serviceCount_match = false;
                    /*Check if device has monitored service type*/
                    while((srv_list_node != NULL) && (device_monitored == true) &&
                          (status == SSM_UPNP_STATUS_OK) && ( max_serviceCount_match == false))
                    {
                        /*Reset local flags*/
                        new_service = true;
                        *service_type = '\0';

                        list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(srv_list_node);

                        if(NULL != list_node_data)
                        {
                            current_service_node = (SSM_UPNP_Service *)list_node_data->node_data;

                            /*Get serviceType(does not contain version information)*/
                            if(SSM_UPNP_ClientGetType(current_service_node->ServiceType, SSM_UPNP_CLASS_SERVICE_TYPE, service_type) == SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_INFO(("service type is %s monitor_type is %s", service_type, current_serviceMonitor->service_monitor.ServiceType));
                                /*Check if the service type is being monitored*/
                                service_type_match = (strcmp(service_type, current_serviceMonitor->service_monitor.ServiceType) == 0);
                                service_type_wild = (strcmp(current_serviceMonitor->service_monitor.ServiceType, "*") == 0);

                                if(service_type_match || service_type_wild)
                                {
                                    /*Check if client already knows this service*/
                                    for(i = 0U; i < f_max_services_per_client; i++)
                                    {
                                        if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle == current_service_node->service_handle)
                                        {
                                            if(service_status == SSM_UPNP_SERVICE_STATUS_ACTIVE)
                                            {
                                                SSM_UPNP_DBG_INFO(("Client %d already knows service %d, no need to notify the client",
                                                                          f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle,
                                                                          current_service_node->service_handle));
                                            }

                                            new_service = false;
                                            break;
                                        }
                                    }

                                    SSM_UPNP_DBG_INFO(("new_service %d status %d",new_service,service_status));
                                    if(((new_service == true) && (service_status == SSM_UPNP_SERVICE_STATUS_ACTIVE)) ||
                                       ((new_service == false) && (service_status == SSM_UPNP_SERVICE_STATUS_INACTIVE)))
                                    {
                                        /*Service status on a specific device will be updated to SSM client*/
                                        if(device_node != NULL)
                                        {
                                            /*Set max number of services with monitored service type on the device*/
                                            max_num_service = current_device_node->service_count;
                                            SSM_UPNP_DBG_INFO(("services on device %s are being monitored", current_device_node->UDN));
                                        }

                                        SSM_UPNP_DBG_INFO(("Service %s is being monitored", current_service_node->ServiceType));

                                        /*Build up monitored service data structure*/
                                        if(service_monitored == NULL)
                                        {
                                            SSM_UPNP_DBG_INFO(("Allocate memroy for service_monitored"));
                                            service_monitored = (SSM_UPNP_ClientServiceInfo **) MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, max_num_service, sizeof(SSM_UPNP_ClientServiceInfo *));

                                            if(service_monitored == NULL)
                                            {
                                                status = SSM_UPNP_STATUS_ERROR;
                                                SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_CallocStaticP"));
                                            }
                                            else
                                            {
                                                /*Initialise service_monitored array*/
                                                SSM_UPNP_DBG_INFO(("Initialise monitored service array"));

                                                for(i = 0U; i < max_num_service; i++)
                                                {
                                                    service_monitored[i]= NULL;
                                                }
                                            }
                                        }

                                        if(service_monitored != NULL)
                                        {
                                            /*Fill in monitored service data*/
                                            SSM_UPNP_DBG_INFO(("Service_monitored is not null, fill in data"));

                                            if(service_status == SSM_UPNP_SERVICE_STATUS_ACTIVE)
                                            {
                                                if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services == f_max_services_per_client)
                                                {
                                                    max_serviceCount_match = true;
                                                    SSM_UPNP_DBG_INFO(("Ignore updating service %s on client, max number of services(%d) SSM supports",
                                                                              current_service_node->ServiceType,
                                                                              f_max_services_per_client));
                                                }

                                                for(i = 0U; i < f_max_services_per_client; i++)
                                                {
                                                    if((f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle == SSM_UPNP_SERVICE_HDL_INVALID) &&
                                                       ((current_serviceMonitor->service_monitor.callback != NULL) || (current_serviceMonitor->service_monitor.callback_ex != NULL) || (current_serviceMonitor->service_monitor.callback_int != NULL))&&
                                                       (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services < f_max_services_per_client))
                                                    {
                                                        f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle = current_service_node->service_handle;
                                                        f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services++;
                                                        SSM_UPNP_DBG_INFO(("Added service to virtual client: client index %d, client handle %d, service index %d, service handle %d, num_cached_service %d",
                                                                                  virtual_client_index,
                                                                                  f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle,
                                                                                  i,
                                                                                  f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[i].service_handle,
                                                                                  f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services));
                                                        break;
                                                    }
                                                }
                                            }

                                            if(max_serviceCount_match == false)
                                            {
                                                SSM_UPNP_DBG_INFO(("Allocate memory for No.%d monitored service", monitored_service_count+1U));
                                                service_monitored[monitored_service_count] = (SSM_UPNP_ClientServiceInfo *) MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_ClientServiceInfo));

                                                if(service_monitored[monitored_service_count] == NULL)
                                                {
                                                    status = SSM_UPNP_STATUS_ERROR;
                                                    SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_CallocStaticP"));
                                                }
                                            }

                                            if( (status != SSM_UPNP_STATUS_OK) || (max_serviceCount_match == true))
                                            {
                                                /* Klocwork doesn't like multiple breaks */
                                            }
                                            else
                                            {
                                                /*Initialise elements*/
                                                service_monitored[monitored_service_count]->service_struct.device_udn              = NULL;
                                                service_monitored[monitored_service_count]->service_struct.device_friendly_name    = NULL;
                                                service_monitored[monitored_service_count]->service_struct.dlna_info               = NULL;
                                                service_monitored[monitored_service_count]->service_struct.dlna_info_count         = 0U;
                                                service_monitored[monitored_service_count]->service_struct.service_type            = NULL;

                                                service_monitored[monitored_service_count]->service_struct.device_udn = (const char *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, (uint32_t)(strlen(current_device_node->UDN) + 1U));
                                                if(service_monitored[monitored_service_count]->service_struct.device_udn == NULL)
                                                {
                                                    status = SSM_UPNP_STATUS_ERROR;
                                                    SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_CallocStaticP"));
                                                }
                                            }


                                            if( (status != SSM_UPNP_STATUS_OK) || (max_serviceCount_match == true))
                                            {
                                                /* Klocwork doesn't like multiple breaks */
                                            }
                                            else
                                            {
                                                /*Fill in device UDN*/
                                                SSM_UPNP_DBG_INFO(("Fill in monitored device info: device_udn is %s", current_device_node->UDN));
                                                SSM_UPNP_StringCopy((char *)service_monitored[monitored_service_count]->service_struct.device_udn, (const char *)current_device_node->UDN, strlen((const char *)current_device_node->UDN));
                                                /*Pass device friendly name*/
                                                service_monitored[monitored_service_count]->service_struct.device_friendly_name = (DOMString)current_device_node->friendly_name;

                                                SSM_UPNP_DBG_INFO(("No.%d monitored service information: device_udn is %s, device friendly name %s",
                                                                          monitored_service_count+1U,
                                                                          service_monitored[monitored_service_count]->service_struct.device_udn,
                                                                          service_monitored[monitored_service_count]->service_struct.device_friendly_name));

                                                service_monitored[monitored_service_count]->service_struct.service_type = (const char *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, (uint32_t)(strlen(current_service_node->ServiceType) + 1U));

                                                if(service_monitored[monitored_service_count]->service_struct.service_type != NULL)
                                                {
                                                    /*Fill in service type*/
                                                    SSM_UPNP_DBG_INFO(("Fill in monitored service info: ServiceType %s", current_service_node->ServiceType));
                                                    SSM_UPNP_StringCopy((char *)service_monitored[monitored_service_count]->service_struct.service_type, current_service_node->ServiceType, strlen(current_service_node->ServiceType));
                                                    SSM_UPNP_DBG_INFO(("No.%d monitored service information: service_type is %s", monitored_service_count+1U, service_monitored[monitored_service_count]->service_struct.service_type));

                                                    if (current_service_node->service_description)
                                                    {
                                                        /*Pass service description XML*/
                                                        SSM_UPNP_DBG_INFO(("Pass service description XML"));
                                                        if(SSM_UPNP_Client_PassXML(g_SSM_UPNP_xml_info,
                                                                                   current_service_node->service_description) == SSM_UPNP_STATUS_OK)
                                                        {
                                                            service_monitored[monitored_service_count]->service_description = current_service_node->service_description;
                                                        }
                                                        else
                                                        {
                                                            status = SSM_UPNP_STATUS_ERROR;
                                                        }
                                                        if( status == SSM_UPNP_STATUS_OK)
                                                        {
                                                            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("service description XML parsed to SSM Client is %s\n",
                                                                                               service_monitored[monitored_service_count]->service_description);

                                                            /*Fill in service handle in service monitor data*/
                                                            service_monitored[monitored_service_count]->service_struct.service_handle = current_service_node->service_handle;
                                                        }
                                                    }
                                                    else
                                                    {
                                                        /*Fill in service handle in service monitor data*/
                                                        service_monitored[monitored_service_count]->service_struct.service_handle = current_service_node->service_handle;
                                                    }
                                                    if( (service_status == SSM_UPNP_SERVICE_STATUS_ACTIVE) && ( status == SSM_UPNP_STATUS_OK))
                                                    {
                                                        if(device_desc_doc != NULL)
                                                        {
                                                            /*Get DLNA information if applicable*/
                                                            nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_desc_doc, (const DOMString)"dlna:X_DLNADOC");

                                                            if(nodelist != NULL)
                                                            {
                                                                if((dlna_count = SYSTEMUTIL_XML_NodeList_length(nodelist)) != 0U)
                                                                {
                                                                    SSM_UPNP_DBG_INFO(("DLNA info count %d", dlna_count));

                                                                    for(i = 0U; i < dlna_count; i++)
                                                                    {
                                                                        /*Reset flags*/
                                                                        *dlna_dev_class = '\0';
                                                                        q = NULL;

                                                                        node = SYSTEMUTIL_XML_NodeList_item(nodelist, i);

                                                                        if(node != NULL)
                                                                        {
                                                                            text_node = SYSTEMUTIL_XML_Node_getFirstChild(node);

                                                                            if(SYSTEMUTIL_XML_Node_getNodeType(text_node) == (SYSTEMUTIL_XML_NODE_TYPE)eTEXT_NODE)
                                                                            {
                                                                                SSM_UPNP_StringCopy(dlna_element_value, (const char *)SYSTEMUTIL_XML_Node_getNodeValue(text_node), (size_t)SSM_UPNP_CLIENT_DEVICE_DLNA_MAXLEN - 1U);
                                                                                SSM_UPNP_DBG_INFO(("Got DLNA device: %s", dlna_element_value));

                                                                                /*Get major version*/
                                                                                q = dlna_element_value;
                                                                                q = q + (strlen(dlna_element_value) - 4U);
                                                                                SSM_UPNP_StringCopy(dlna_major_version, q, 1U);

                                                                                /*Get minor version*/
                                                                                q = dlna_element_value;
                                                                                q = q + (strlen(dlna_element_value) - 2U);
                                                                                SSM_UPNP_StringCopy(dlna_minor_version, q, 2U);

                                                                                /*Get DLNA device class*/
                                                                                dlna_info_length = (uint32_t)(strlen(dlna_element_value)) - 5U;
                                                                                if(dlna_info_length < SSM_UPNP_CLIENT_DEVICE_DLNA_CLASS_MAXLEN)
                                                                                {
                                                                                    /* Klockwork cannot detect that dlna_info_length must be < SSM_UPNP_CLIENT_DEVICE_DLNA_MAXLEN */
                                                                                    SSM_UPNP_StringCopy(dlna_dev_class, (const char *)dlna_element_value, (size_t)dlna_info_length);
                                                                                }
                                                                                else
                                                                                {
                                                                                    SSM_UPNP_DBG_ERROR(("UDN too long"));
                                                                                }

                                                                                SSM_UPNP_DBG_INFO(("DLNA class is %s, major version %s, minor version %s", dlna_dev_class, dlna_major_version, dlna_minor_version));

                                                                                /*Fill in DLNA information*/
                                                                                if(service_monitored[monitored_service_count]->service_struct.dlna_info == NULL)
                                                                                {
                                                                                    /*Allocate memory for DLNA information*/
                                                                                    SSM_UPNP_DBG_INFO(("Allocate memory for DLNA info"));
                                                                                    service_monitored[monitored_service_count]->service_struct.dlna_info = (SSM_UPNP_ClientDlnaStruct *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, dlna_count, sizeof(SSM_UPNP_ClientDlnaStruct));

                                                                                    if(service_monitored[monitored_service_count]->service_struct.dlna_info == NULL)
                                                                                    {
                                                                                        status = SSM_UPNP_STATUS_ERROR;
                                                                                        SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                                                                                    }
                                                                                    else
                                                                                    {
                                                                                        /*Initialise dlna info variables*/
                                                                                        for(temp = 0U; temp < dlna_count; temp++)
                                                                                        {
                                                                                            service_monitored[monitored_service_count]->service_struct.dlna_info[temp].device_class = NULL;
                                                                                            service_monitored[monitored_service_count]->service_struct.dlna_info[temp].version_major = 0U;
                                                                                            service_monitored[monitored_service_count]->service_struct.dlna_info[temp].version_minor = 0U;
                                                                                        }

                                                                                        service_monitored[monitored_service_count]->service_struct.dlna_info_count = dlna_count;
                                                                                    }
                                                                                }

                                                                                if(service_monitored[monitored_service_count]->service_struct.dlna_info != NULL)
                                                                                {
                                                                                    /*Fill in DLNA data*/
                                                                                    SSM_UPNP_DBG_INFO(("Fill in DLNA info"));
                                                                                    dlna_dev_class_length = (uint32_t)strlen(dlna_dev_class);
                                                                                    device_class = (char*)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, dlna_dev_class_length+1U);
                                                                                    service_monitored[monitored_service_count]->service_struct.dlna_info[i].device_class = (const char *)device_class;

                                                                                    if(device_class != NULL)
                                                                                    {
                                                                                        SSM_UPNP_StringCopy(device_class, (const char*)dlna_dev_class, (size_t)dlna_dev_class_length);

                                                                                        SSM_UPNP_CLEARERRNO();
                                                                                        service_monitored[monitored_service_count]->service_struct.dlna_info[i].version_major = (uint32_t)strtol(dlna_major_version, &end, 10);

                                                                                        if(SSM_UPNP_GETERRNO() != 0)
                                                                                        {
                                                                                            status = SSM_UPNP_STATUS_ERROR;
                                                                                            SSM_UPNP_DBG_WARN(("Failed to get DLNA major version, errno is %d", SSM_UPNP_GETERRNO()));
                                                                                        }

                                                                                        SSM_UPNP_CLEARERRNO();
                                                                                        service_monitored[monitored_service_count]->service_struct.dlna_info[i].version_minor = (uint32_t)strtol(dlna_minor_version, &end, 10);

                                                                                        if(SSM_UPNP_GETERRNO() != 0)
                                                                                        {
                                                                                            status = SSM_UPNP_STATUS_ERROR;
                                                                                            SSM_UPNP_DBG_WARN(("Failed to get DLNA minor version, errno is %d", SSM_UPNP_GETERRNO()));
                                                                                        }

                                                                                        SSM_UPNP_DBG_INFO(("DLNA device class %s, major version %d, minor version %d",
                                                                                                              dlna_dev_class,
                                                                                                              service_monitored[monitored_service_count]->service_struct.dlna_info[i].version_major,
                                                                                                              service_monitored[monitored_service_count]->service_struct.dlna_info[i].version_minor));
                                                                                    }
                                                                                    else
                                                                                    {
                                                                                        status = SSM_UPNP_STATUS_ERROR;
                                                                                        SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                                                                                    }
                                                                                }
                                                                            }
                                                                            else
                                                                            {
                                                                                status = SSM_UPNP_STATUS_ERROR;
                                                                                SSM_UPNP_DBG_WARN(("Failed to extract DLNA information"));
                                                                            }
                                                                        }
                                                                        else
                                                                        {
                                                                            status = SSM_UPNP_STATUS_ERROR;
                                                                            SSM_UPNP_DBG_WARN(("Failed to extract DLNA information"));
                                                                        }
                                                                        if( status == SSM_UPNP_STATUS_ERROR )
                                                                        {
                                                                            break;
                                                                        }
                                                                    }
                                                                }
                                                                else
                                                                {
                                                                    status = SSM_UPNP_STATUS_ERROR;
                                                                    SSM_UPNP_DBG_WARN(("Failed to extract DLNA information"));
                                                                }

                                                                /*Free node list*/
                                                                SYSTEMUTIL_XML_NodeList_free(nodelist);
                                                            }
                                                            else
                                                            {
                                                                SSM_UPNP_DBG_INFO(("No DLNA information"));
                                                            }

                                                        }

                                                    }
                                                }
                                                else
                                                {
                                                    status = SSM_UPNP_STATUS_ERROR;
                                                    SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_CallocStaticP"));
                                                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, (char *)service_monitored[monitored_service_count]->service_struct.device_udn);
                                                    service_monitored[monitored_service_count]->service_struct.device_udn = NULL;
                                                }
                                                if( status == SSM_UPNP_STATUS_OK )
                                                {
                                                    monitored_service_count++;
                                                }
                                            }
                                        }
                                    }
                                }
                                else
                                {
                                    new_service = false;
                                    SSM_UPNP_DBG_INFO(("Service %s does not match current monitored service type %s, keep checking service list",
                                                              service_type,
                                                              current_serviceMonitor->service_monitor.ServiceType));
                                }
                            }
                            else
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to get service type"));
                            }

                            if(status != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("Error occurred status = %u, service type is %s", status,current_service_node->ServiceType));
                            }
                            /*Client already knows max number of services SSM supoorts */
                            else if( max_serviceCount_match == true)
                            {
                                /*exit loop*/
                            }
                            else if(new_service == true)
                            {
                                if(device_node != NULL)
                                {
                                    SSM_UPNP_DBG_INFO(("Update service %s status on device %s", current_service_node->ServiceType, current_device_node->UDN));
                                }
                                else
                                {
                                    SSM_UPNP_DBG_INFO(("Update service %s status on all devices", current_service_node->ServiceType));
                                }
                            }
                            else
                            {
                                /*Nothing to do*/
                            }
                        }

                        srv_list_node = (service_node == NULL)
                                        ? SYSTEMUTIL_DLIST_Next(current_device_node->service_list, srv_list_node)
                                        : NULL;
                    }


                    if(status != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Error occurred status = %u, device UDN is %s", status,current_device_node->UDN));
                        dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                    }
                    else if(device_node != NULL)
                    {
                        /*Quit the loop if service on specific device is notified to SSM client*/
                        SSM_UPNP_DBG_INFO(("Update service status on device %s", current_device_node->UDN));
                        dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                    }
                    else if(max_serviceCount_match == true)
                    {
                        dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                    }
                    else
                    {
                        dev_list_node = SYSTEMUTIL_DLIST_Next(f_SSM_UPNP_client->device_list, dev_list_node);
                    }
                }

                if(status == SSM_UPNP_STATUS_OK)
                {
                    if((service_monitored != NULL) && (0U != monitored_service_count))
                    {
                        /*Call monitor service callback*/
                        SSM_UPNP_DBG_INFO(("Updating SSM Client with monitored service, service_status is %d", service_status));

                        if((current_serviceMonitor->service_monitor.callback     != NULL) ||
                           (current_serviceMonitor->service_monitor.callback_ex  != NULL) ||
                           (current_serviceMonitor->service_monitor.callback_int != NULL) )
                        {
                            SSM_UPNP_Client_CallCallback(&current_serviceMonitor->service_monitor,
                                                                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle,
                                                                monitored_service_count, service_monitored, service_status);
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Callback is null, no need to update service %s status with SSM client", current_serviceMonitor->service_monitor.ServiceType));
                        }
                    }
                }
                /*Release the copy of XML on clients if they just been added in case of error*/
                else if(service_monitored != NULL)
                {
                    for(i= 0U; i < max_num_service; i++)
                    {
                        if(service_monitored[i] != NULL)
                        {
                            if(service_monitored[i]->service_description != NULL)
                            {
                                (void)SSM_UPNP_FreeXML(g_SSM_UPNP_xml_info,
                                                       service_monitored[i]->service_description);
                                virtual_client_index++;
                                (void) SSM_UPNP_ClientVirClient_GetNext(client_handle, &j);
                            }
                        }
                    }
                }
                else { /* no else */ }

                /*Free memory been allocated*/
                if(service_monitored != NULL)
                {
                    SSM_UPNP_DBG_INFO(("Free memory"));

                    for(i= 0U; i < max_num_service; i++)
                    {
                        if(service_monitored[i] != NULL)
                        {
                            if(service_monitored[i]->service_struct.service_type != NULL)
                            {
                                SSM_UPNP_DBG_INFO(("Free service type"));
                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, (char *)service_monitored[i]->service_struct.service_type);
                            }

                            if(service_monitored[i]->service_struct.device_udn != NULL)
                            {
                                SSM_UPNP_DBG_INFO(("Free device udn"));
                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, (char *)service_monitored[i]->service_struct.device_udn);
                            }

                            if(service_monitored[i]->service_struct.dlna_info != NULL)
                            {
                                for(temp = 0U; temp < dlna_count; temp++)
                                {
                                    if(service_monitored[i]->service_struct.dlna_info[temp].device_class != NULL)
                                    {
                                        SSM_UPNP_DBG_INFO(("Free DLNA device class"));
                                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, (void *)service_monitored[i]->service_struct.dlna_info[temp].device_class);
                                    }
                                }

                                SSM_UPNP_DBG_INFO(("Free DLNA info"));
                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, service_monitored[i]->service_struct.dlna_info);
                            }

                            SSM_UPNP_DBG_INFO(("Free No.%d monitored service info", i+1U));
                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, service_monitored[i]);
                        }
                    }

                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, service_monitored);
                    service_monitored = NULL;
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("No service matches current monitored service type %s, checking next monitored service node", current_serviceMonitor->service_monitor.ServiceType));
                }

                if(status != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error occurred in updating services, status = %u",status));
                    break;
                }

                current_serviceMonitor = (SSM_UPNP_ServiceMonitorList *)current_serviceMonitor->next_node;
            }

            /*Exit the loop if error occurred*/
            if(status != SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Error occurred, status = %u",status));
            }

            /*Exit the loop if specific virtual client need to be updated*/
            if((client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL) ||
               (status != SSM_UPNP_STATUS_OK) )
            {
                break;
            }
        }
    }

    service_node = service_node;
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Internal function to get device version from device type
   @param[in] upnp_deviceType DeviceType in upnp format
   @param[in] device_type extracted from UPnP device type (see #SSM_UPNP_ClientGetType)
   @param[out] device_version Monitored device version
*/
static SYSTEM_STATUS SSM_UPNP_ClientGetDeviceVerFromType( const char *upnp_deviceType,
                                                          const char *device_type,
                                                          char *device_version)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_OK;
    char *temp = NULL;
    char *l_device_version = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientGetDeviceVerFromType");

    if ((upnp_deviceType != NULL) ||
        (device_type != NULL))
    {
        /*Get device version*/
        temp = strstr(upnp_deviceType, ":device:");

        if(temp != NULL)
        {
            if(strlen(temp) > (strlen(":device:")+ strlen(device_type)+strlen(":")))
            {
                l_device_version = temp + strlen(":device:")+ strlen(device_type) + 1U;

                if(l_device_version == NULL)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_WARN(("Failed to get device version from '%s'",upnp_deviceType));
                }
                else
                {
                    /*Pass back version information*/
                    SSM_UPNP_StringCopy(device_version, l_device_version, (size_t)SSM_UPNP_CLIENT_DEVICE_VERSION_MAX - 1U);
                    SSM_UPNP_DBG_INFO(("device version is %s", device_version));
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Invalid device type '%s'", upnp_deviceType));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid UPnP device type %s", upnp_deviceType));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Input arguments NULL"));
        status = SSM_UPNP_STATUS_ERROR;
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Internal function to check if the device is being monitored
   @param[in] upnp_deviceType DeviceType in upnp format
   @param[in] MSearch Flat to indicate if MSearch event is received
   @param[in] client_handle Virtual client handle which trigered MSearch request
   @param[out] num_DeviceTypeMatch Number of devices that SSM client interested
   @param[out] device_type Monitored device type, does not include version information
   @param[out] device_version Monitored device version
*/
static SYSTEM_STATUS SSM_UPNP_ClientDeviceTypeCheck( const char *upnp_deviceType,
                                                     bool MSearch,
                                                     SSM_UPNP_ClientHdl client_handle,
                                                     int *num_DeviceTypeMatch,
                                                     char *device_type,
                                                     char *device_version)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_ServiceMonitorList *current_serviceMonitor = NULL;
    int deviceTypeMatch_count = 0;
    uint32_t i = 0U;
    uint32_t virtual_client_index = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDeviceTypeCheck");

    /*Get virtual client index if this client initialised MSearch request*/
    if((MSearch == true) && (client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL))
    {

        if(SSM_UPNP_ClientVirClient_Get(client_handle, &virtual_client_index) != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to get virtual client index, client handle %d", client_handle));
        }
    }

    if((upnp_deviceType != NULL) && (status == SSM_UPNP_STATUS_OK))
    {
        /*Get device type(does not contain version information)*/
        if(SSM_UPNP_ClientGetType(upnp_deviceType, SSM_UPNP_CLASS_DEVICE_TYPE, device_type) == SSM_UPNP_STATUS_OK)
        {
            if(strcmp(device_type, "") != 0)
            {
                SSM_UPNP_DBG_INFO(("device type without version information is %s", device_type));

                /*Get device version*/
                if(SSM_UPNP_ClientGetDeviceVerFromType(upnp_deviceType,
                                                              device_type,
                                                              device_version) != SSM_UPNP_STATUS_ERROR)
                {
                    /*Check if device type is being monitored or not*/
                    if((f_SSM_UPNP_client->virtual_client_list != NULL) && (device_version != NULL) && (status == SSM_UPNP_STATUS_OK))
                    {
                        for(i = 0U; i < g_max_client_count; i++)
                        {
                            if((f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID) &&
                               (f_SSM_UPNP_client->virtual_client_list[i].virtual_client_enable == true))
                            {
                                current_serviceMonitor = f_SSM_UPNP_client->virtual_client_list[i].service_monitor_list;

                                while(current_serviceMonitor != NULL)
                                {
                                    /*In case of MSearch response or ALIVE event, check persistent query to add service accordingly*/
                                    /*For ALIVE event, add new service to the list only if persistent query is true*/
                                    /*For MSearch event, add new service to the list anyway*/
                                    if((MSearch == true) ||
                                       ((MSearch == false) && (current_serviceMonitor->service_monitor.persistent_query == true)))
                                    {
                                        /*Check if the device type is being monitored*/
                                        if(SSM_UPNP_Client_MonitorDeviceType_Check(device_type,
                                                                                          device_version,
                                                                                          current_serviceMonitor->service_monitor.DeviceType,
                                                                                          (uint32_t)current_serviceMonitor->service_monitor.device_version) == true)
                                        {
                                            deviceTypeMatch_count++;
                                            break;
                                        }

                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("Persistent query is false"));
                                    }

                                    current_serviceMonitor = (SSM_UPNP_ServiceMonitorList *)current_serviceMonitor->next_node;
                                }
                            }
                        }
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Error occurred"));
                    }
                }
                else
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Error getting device version"));
                }
            }
            else
            {
                SSM_UPNP_DBG_INFO(("Device type %s", device_type));
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to get device type"));
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        deviceTypeMatch_count = 0;
    }

    *num_DeviceTypeMatch = deviceTypeMatch_count;

    SSM_UPNP_DBG_INFO(("Device type %s matches %d monitor service filters", upnp_deviceType, deviceTypeMatch_count));

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Send out action result message to SSM Client and remove this action node from the list
   @param[in] action  to be removed.
   @param[in] prev    previous action in list or NULL if first in list.
   @param[in] virtual_client_index client which owns the service list.
   @param[in] service_list_index service list that contains action node.
   @param[in] action_timeout True refers action timeout
   @param[in] error_code UPnP error code
   @param[in] action_result Action result in string format
*/
static void SSM_UPNP_ClientActionRemove( SSM_UPNP_Service_ActionInvokeList* action,
                                         SSM_UPNP_Service_ActionInvokeList* prev,
                                         uint32_t virtual_client_index,
                                         uint32_t service_list_index,
                                         bool service_disable,
                                         int32_t error_code,
                                         SYSTEMUTIL_XML_Document_t action_result)
{
    SSM_UPNP_VirtualClient *virtual_client = &(f_SSM_UPNP_client->virtual_client_list[virtual_client_index]);
    SSM_UPNP_Client_Service *service = &(virtual_client->service_list[service_list_index]);
    SSM_UPNP_ClientHdl client_handle = virtual_client->virtual_client_handle;
    const char *error_text = SSM_UPNP_PARSING_NO_ERROR_TEXT;
    SYSTEM_STATUS action_status;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientActionRemove");

    if (action->invoked_action.callback == NULL)
    {
        SSM_UPNP_DBG_ERROR(("Invalid action callback"));
    }
    else if (virtual_client->virtual_client_enable != true)
    {
        SSM_UPNP_DBG_INFO(("Virtual client disabled"));
    }
    else
    {
        if (service_disable)
        {
            /* Do nothing */
        }
        else if (error_code == UPNP_E_TIMEDOUT)
        {
            SSM_UPNP_DBG_INFO(("Action response timeout, action name %s", action->invoked_action.ActionName));

            if (action_result != NULL)
            {
                /* free the XML */
                SYSTEMUTIL_XML_Document_free(action_result);
                action_result = NULL;
            }
            error_code = SSM_UPNP_SOAP_E_ACTION_TIMEOUT;
        }
        else if (NULL == action_result)
        {
            SSM_UPNP_DBG_ERROR(("Action result is null, upnp error code %d",error_code));
        }
        else
        {
            /*MISRA*/
        }

        action_status   = (error_code == UPNP_E_SUCCESS) ? SSM_UPNP_STATUS_OK : SSM_UPNP_STATUS_ERROR;

        if (error_code != UPNP_E_SUCCESS)
        {
            /*The error_text will be pointing in the xml document, or a static if the errorDescription does not exist*/
            bool itemFound = false;

            SSM_UPNP_DBG_INFO(("error_code %d", error_code));
            /*Parse the errorDescription from the action result, this contains the string*/
            itemFound = SSM_UPNP_GetFirstElementItemReferenced(action_result,"errorDescription",&error_text);
            if(itemFound == false)
            {
                 /*Could not parse out the errorDescription text from action_result, item does not exist */
                 error_text = SSM_UPNP_PARSING_FAILED_TEXT;
            }
            if(error_text == NULL)
            {
                 /*Could not parse out the errorDescription text from action_result, text is empty */
                 error_text = SSM_UPNP_PARSING_NO_ERROR_TEXT;
            }
        }

        if(action->invoked_action.callback != NULL)
        {
            action->invoked_action.callback(client_handle,
                                    service->service_handle,
                                    action->invoked_action.user_tag,
                                    action_status,
                                    error_code,
                                    error_text,
                                    action_result);
        }
    }

    /*Destroy this node*/
    if (NULL == prev)
    {
        service->invoked_action_list = (SSM_UPNP_Service_ActionInvokeList *)action->next_node;
    }
    else
    {
        prev->next_node = action->next_node;
    }
    SSM_UPNP_DBG_INFO(("Remove this action from list"));
    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, action);

    SSM_UPNP_DBG_INFO(("Post action result semaphore"));
    (void)sem_post(&g_SSM_UPNP_event_sem);
    action_result = action_result;
    SSM_UPNP_DBG_FN_EXIT(0);
}

/**@brief Device advertisement message timeout handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
void SSM_UPNP_ClientDeviceTimeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDeviceTimeout");

    /*Fill in payload data*/
    payload.event_data.timeout_event.alarm_handle = handle;
    payload.event_data.timeout_event.handle = data;

#ifdef ENABLE_LP64_SUPPORT
    if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                               (uintptr_t)SSM_UPNP_CLIENT_EVENT_DEVICE_TIMEOUT,
                               (void *)&payload,
                               sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
    if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                               (uint32_t)SSM_UPNP_CLIENT_EVENT_DEVICE_TIMEOUT,
                               (void *)&payload,
                               sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif
    {
        SSM_UPNP_DBG_WARN(("Failed to send message:SSM_UPNP_CLIENT_EVENT_DEVICE_TIMEOUT to ITC queue"));
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Posting SSM_UPNP_CLIENT_EVENT_DEVICE_TIMEOUT event..."));
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}

/**@brief Service subscription timeout
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
void SSM_UPNP_ClientSubscribeTimeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    SSM_UPNP_Device *current_device_node = NULL;
    SSM_UPNP_DListNode *list_node_data;
    SSM_UPNP_DeviceHdl device_handle = (SSM_UPNP_DeviceHdl)data;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t list_node;
    SSM_UPNP_Service *p_service;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientSubscribeTimeout");

    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                          (void *)SSM_UPNP_INT_TO_PTR(device_handle),
                                          SSM_UPNP_FindListNode_DeviceByHandle);

    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == dev_list_node)
    {
        SSM_UPNP_DBG_WARN(("Failed to find device for subscription handle 0x%x", handle));
    }
    else
    {
        list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
        current_device_node = (SSM_UPNP_Device *)list_node_data->node_data;

        SSM_UPNP_DBG_INFO(("Removing device %s", current_device_node->UDN));

        list_node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                          (void *)SSM_UPNP_INT_TO_PTR(handle),
                                          SSM_UPNP_FindListNode_ServiceBySubscriptionAlarm);

        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
        {
            list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
            p_service = (SSM_UPNP_Service *)(list_node_data->node_data);

            SSM_UPNP_DBG_INFO(("Found subscription node in the list"));
            /*Set flag to false*/
            p_service->subscription->subscribe_success = false;
            p_service->subscription->alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        }
    }

    /*Post subscription semaphore*/
    (void)sem_post(&g_SSM_UPNP_event_sem);
    SSM_UPNP_DBG_INFO(("Posting f_SSM_UPNP_SubscribeComplete_sem"));

    SSM_UPNP_DBG_FN_EXIT(0);

}

/**@brief MSearch alarm timeout handler
   @param[in] handle The alarms handle.
   @param[in] data Alarm callback user data.
*/
void SSM_UPNP_ClientMSearchTimeout(SYSTEMALARM_ALARM_HANDLE handle, uint32_t data)
{
    SSM_UPNP_ClientHdl client_handle = (SSM_UPNP_ClientHdl)data;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientMSearchTimeout");

    /*Invalidate MSearch related data*/
    if(SSM_UPNP_ClientMSearch_Remove(client_handle, true) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to remove MSearch related data"));
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}

/**@brief Find out the service node by SID
   @param[in] SID Unique subscription ID
   @param[out] service_node Service node
   @param[out] device_node Device node
*/
static SSM_UPNP_Service_Subscription *SSM_UPNP_ClientSID_Find(const Upnp_SID SID,
                                                              SSM_UPNP_Service **service_node,
                                                              SSM_UPNP_Device **device_node)
{
    bool service_found = false;
    SSM_UPNP_Device *current_device_node = NULL;
    SSM_UPNP_Service_Subscription *current_subscription_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t srv_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *p_node_data = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientSID_Find");

    if(strcmp(SID, "") != 0)
    {
        dev_list_node = SYSTEMUTIL_DLIST_First(f_SSM_UPNP_client->device_list);

        while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
        {
            p_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
            current_device_node = (SSM_UPNP_Device *)p_node_data->node_data;

            srv_list_node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                                  SID,
                                                  SSM_UPNP_FindListNode_ServiceBySubscriptionSID);

            if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != srv_list_node)
            {
                p_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(srv_list_node);

                SSM_UPNP_DBG_INFO(("Found service with SID: %s", SID));
                service_found = true;
                *service_node = (SSM_UPNP_Service *)p_node_data->node_data;
                *device_node = current_device_node;
                current_subscription_node = (*service_node)->subscription;
                break;
            }

            dev_list_node = SYSTEMUTIL_DLIST_Next(f_SSM_UPNP_client->device_list, dev_list_node);
        }
    }

    if(service_found != true)
    {
        SSM_UPNP_DBG_ERROR(("Invalid SID: '%s'", SID));
    }

    SSM_UPNP_DBG_FN_EXIT(0);
    return current_subscription_node;

}

/**@brief Create eventing message, add UPnP format header, parse it to SSM client
   @param[in] changed_variables Eventing message returned by UPnP
   @param[out] num_variables Number of changed variables
*/
static SYSTEM_STATUS SSM_UPNP_ClientEventing_Process( DOMString changed_variables,
                                                      uint32_t *num_variables)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Document_t eventing_message = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_NodeList_t nodelist = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientEventing_Process");

    if(changed_variables != NULL)
    {
        SSM_UPNP_DBG_INFO(("Changed state variable XML passed by UPnP is %s", changed_variables));

        if(SYSTEMUTIL_XML_ParseBuffer(changed_variables, &eventing_message, g_SSM_UPNP_xml_ctx) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_XML_ParseBuffer failed in parsing eventing message"));
        }
        else if(eventing_message != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
        {
            SSM_UPNP_DBG_INFO(("Getting number of changed variables"));

            /* Get number of variables */
            nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(eventing_message, (const DOMString)"e:property");

            if(nodelist != NULL)
            {
                *num_variables = SYSTEMUTIL_XML_NodeList_length(nodelist);
                SSM_UPNP_DBG_INFO(("Number of changed variables is %u", *num_variables));
                status = SSM_UPNP_STATUS_OK;
            }
        }
        else
        {
            /* Empty branch */
        }

    }

    if(status != SSM_UPNP_STATUS_OK)
    {
        /*Error case*/
        *num_variables = 0U;
        SSM_UPNP_DBG_ERROR(("Error in the XML passed by UPnP"));
    }

    if(eventing_message != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        SYSTEMUTIL_XML_Document_free(eventing_message);
    }

    /*Free all node lists*/
    if(nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(nodelist);
    }
    changed_variables = changed_variables;
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Remove subscription node in SSM UPnP client data
   @param[in] service_handle Service handle
   @param[in] SID Subcription ID
*/
static SYSTEM_STATUS SSM_UPNP_ClientSubscription_Remove( SSM_UPNP_ServiceHdl service_handle,
                                                         Upnp_SID SID)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_Service *service = NULL;
    SSM_UPNP_Service_Subscription *current_subscription_node = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientSubscription_Remove");

    /*Find out service information*/
    if(SSM_UPNP_ClientService_Find(service_handle, &service, NULL) != SSM_UPNP_STATUS_ERROR)
    {
        SSM_UPNP_DBG_INFO(("Got service %d information", service_handle));

        if(service->subscription != NULL)
        {
            current_subscription_node = service->subscription;

            /*Unsubscribe*/
            if(strcmp(current_subscription_node->SID, SID) == 0)
            {
                /*Destroy node*/
                SSM_UPNP_DBG_INFO(("Destroying subscription node, SID: %s", SID));

                if(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, current_subscription_node) != MEMMAN_API_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error in MEMMAN_API_FreeStaticP"));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Successfully remove node in subscription list"));
                    service->subscription = NULL;
                    status = SSM_UPNP_STATUS_OK;
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Invalid SID: %s", SID));
            }
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Can not find service %d information", service_handle));
    }

    SID = SID;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Checks if a service handel exist on the device
   @param[in] device_node the device to be checked on the service handle
   @param[in] service_handle the service handle to search for in the device
   @return true service exist in device
   @return false service does not exist in device
*/
static bool SSM_UPNP_ServiceInDevice(const SSM_UPNP_Device *device_node,const SSM_UPNP_ServiceHdl service_handle)
{
    bool ServiceFound = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ServiceInDevice");


    if (service_handle != SSM_UPNP_SERVICE_HDL_INVALID )
    {
        SYSTEMUTIL_DLIST_ListNode_t srv_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        SYSTEMUTIL_DLIST_ListNode_t service_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
        SSM_UPNP_Service *current_service_node = NULL;
        SSM_UPNP_DListNode *p_node;

        service_node = SYSTEMUTIL_DLIST_First(device_node->service_list);

        /* Loop over all services in this device */
        while(service_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            srv_list_node = service_node;
            service_node = SYSTEMUTIL_DLIST_Next(device_node->service_list, srv_list_node);

            p_node = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(srv_list_node);
            current_service_node = (SSM_UPNP_Service *)p_node->node_data;

            if (service_handle == current_service_node->service_handle)
            {
                /* Service handle is the same */
                ServiceFound = true;
                break;
            }
         }
    }

    SSM_UPNP_DBG_FN_EXIT(ServiceFound);
    return ServiceFound;
}



/**@brief remove all actions from any virtual client for this device and containing services.
   if any actions are removed for a specific virtual client, then the last_upnp_error for the virtual client is updated
   @param[in] device_uuid Removed device uuid
*/
static void SSM_UPNP_RemoveActionsForDevice(const SSM_UPNP_Device *device_node)
{
    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    uint32_t virtual_client_index;
    uint32_t j;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_RemoveActionsForDevice");

    /* Remove all actions for all services on this Device for all clients*/
    for (virtual_client_index=0;virtual_client_index<g_max_client_count;virtual_client_index++)
    {
        /* Ignore all unused clients*/
        if( f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID)
        {
            /* Check all services for this client */
            for(j = 0U; j < f_max_services_per_client; j++)
            {
                service_handle = f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[j].service_handle;
                if (SSM_UPNP_ServiceInDevice(device_node, service_handle))
                {
                    /* Service of client is one of the upnp services of the UPnP Device*/
                    uint32_t number_removed_actions = 0U;
                    /* Remove the outstanding actions from the virtual client*/
                    number_removed_actions = SSM_UPNP_RemoveActionsFromServiceForVirtualClient(virtual_client_index, j);
                    if (number_removed_actions > 0)
                    {
                        /* There where actions removed, so update the last error */
                        SSM_UPNP_DBG_INFO(("Removed %d actions for [%d][%d]", number_removed_actions, virtual_client_index, j));
                        f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = SSM_UPNP_SOAP_E_ACTION_FAILED;
                    }
                }
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}


/**@brief Remove device node from device list maintained by client
   @param[in] device_uuid Removed device uuid
   @param[in/out] device_desc_doc Pointer to the device description document. Will be set to NULL upon successful deletion.
*/
SYSTEM_STATUS SSM_UPNP_ClientRemoveDevice(char *device_uuid, SYSTEMUTIL_XML_Document_t *device_desc_doc)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_Device *current_device_node;
    SSM_UPNP_Service *current_service_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t srv_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t delete_service_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *p_node;
    uint32_t i = 0U;

    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    bool has_device_desc = true;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientRemoveDevice");

    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list, device_uuid, SSM_UPNP_FindListNode_DeviceByUDN);

    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == dev_list_node)
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Device %s is not registered with client", device_uuid));
    }
    else
    {
        p_node = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
        current_device_node = (SSM_UPNP_Device *)p_node->node_data;

        /* remove all actions from any virtual client from the upnp device */
        SSM_UPNP_RemoveActionsForDevice(current_device_node);

        /*If the device has service SSM Client interested, send message to it*/
        if(SSM_UPNP_ClientUpdateService(SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL,current_device_node,NULL,
                                        SSM_UPNP_SERVICE_STATUS_INACTIVE,false,NULL) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to update service with SSM Client"));
        }

        SSM_UPNP_DBG_INFO(("Remove service list, %d services applied on the device...", current_device_node->service_count));

        delete_service_node = SYSTEMUTIL_DLIST_First(current_device_node->service_list);

        while(delete_service_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            srv_list_node = delete_service_node;
            delete_service_node = SYSTEMUTIL_DLIST_Next(current_device_node->service_list, srv_list_node);

            p_node = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(srv_list_node);
            current_service_node = (SSM_UPNP_Service *)p_node->node_data;

            SSM_UPNP_DBG_INFO(("Removing service data, service type %s, service handle %d", current_service_node->ServiceType, current_service_node->service_handle));
            service_handle = current_service_node->service_handle;

            /*Invalidate virtual service element*/
            for(i = 0U; i < g_max_client_count; i++)
            {
                if(SSM_UPNP_ClientVirClient_ServiceDel(i, service_handle) != SSM_UPNP_STATUS_OK)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to invalidate virtual service data"));
                }
            }

            if(SSM_UPNP_ClientDestroyService(service_handle) != SSM_UPNP_STATUS_ERROR)
            {
                SSM_UPNP_DBG_INFO(("Successfully remove service %d in service list", service_handle));
            }
            else
            {
                SSM_UPNP_DBG_WARN(("Failed to remove service %d information", service_handle));
            }
        }

        if(NULL == current_device_node->device_description)
        {
            has_device_desc = false;
        }

        /*Remove device property List*/
        if (current_device_node->property_list != NULL)
        {
            if (current_device_node->property_list->stbCapabilityList != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
            {
                status = SSM_UPNP_DestroyList(current_device_node->property_list->stbCapabilityList);
            }

            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, current_device_node->property_list);
        }

        if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_RemoveListNode(f_SSM_UPNP_client->device_list, dev_list_node)))
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to remove device from list"));
        }
        else
        {
            if(has_device_desc && (device_desc_doc != NULL))
            {
                *device_desc_doc = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
            }

            /*Decrease internal service handle*/
            f_SSM_UPNP_client->device_count--;
            SSM_UPNP_DBG_INFO(("Device removed from client"));
            status = SSM_UPNP_STATUS_OK;
        }
    }


    device_uuid = device_uuid;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Process action result from client
   @param[in] action_data Action related data
   @param[in] error_code UPnP error code for action
   @param[in] action_result Action result string
*/
void SSM_UPNP_ClientActionResult_Process(uint32_t action_handle,
                                                int32_t error_code,
                                                SYSTEMUTIL_XML_Document_t action_result)
{
    uint32_t virtual_client_index = SSM_UPNP_ACTION_HANDLE_CLIENT(action_handle);
    uint32_t service_list_index = SSM_UPNP_ACTION_HANDLE_SERVICE(action_handle);
    SSM_UPNP_Client_Service *service;
    SSM_UPNP_Service_ActionInvokeList *current_action_node = NULL;
    SSM_UPNP_Service_ActionInvokeList *prev_action_node = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientActionResult_Process");

    SSM_UPNP_DBG_INFO(("Processing action response handle: %d",action_handle));

    if(error_code != UPNP_E_SUCCESS)
    {
        f_SSM_UPNP_client->virtual_client_list[virtual_client_index].last_upnp_error = error_code;
    }

    if(f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list == NULL)
    {
       SSM_UPNP_DBG_INFO(("No service list for action handle %x",action_handle));
    }
    else
    {

        service = &f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_list[service_list_index];
        current_action_node = service->invoked_action_list;
        while (current_action_node != NULL)
        {
            if (current_action_node->invoked_action.action_handle == action_handle)
            {
                break;
            }
            prev_action_node = current_action_node;
            current_action_node = (SSM_UPNP_Service_ActionInvokeList *)current_action_node->next_node;
        }

        /*Call action callback and remove  this action node from list*/
        if (current_action_node != NULL)
        {
            SSM_UPNP_DBG_INFO(("device UDN: %s, service_type: %s, service handle %d, client handle: %d",
                                      current_action_node->invoked_action.device_udn,
                                      current_action_node->invoked_action.service_type,
                                      current_action_node->invoked_action.service_handle,
                                      current_action_node->invoked_action.client_handle));
            SSM_UPNP_ClientActionRemove(current_action_node,prev_action_node,
                                               virtual_client_index,service_list_index,
                                               false,error_code,action_result);
        }
        else
        {
            if (NULL != action_result)
            {
                /* delete action result, it is there and the UPnP stack is still running (e.g, the memory pool is still there */
                SYSTEMUTIL_XML_Document_free(action_result);
                action_result = NULL;
            }
            SSM_UPNP_DBG_INFO(("Unknown action %x, do not process, posting event semaphore",action_handle));
            (void)sem_post(&g_SSM_UPNP_event_sem);
        }
    }
    SSM_UPNP_DBG_FN_EXIT(0);
}


/**@brief Remove MSearch related data
   @param[in] client_handle Virtual client handle
   @param[in] alarm_timeout Flag indicates if systemalarm timeout handler being called
*/
static SYSTEM_STATUS SSM_UPNP_ClientMSearch_Remove(SSM_UPNP_ClientHdl client_handle,
                                                          bool alarm_timeout)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_client_index = 0U;
    SYSTEMALARM_ALARM_HANDLE alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientMSearch_Remove");

    /*Verify client handle*/
    if((client_handle == SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL) && (f_SSM_UPNP_client != NULL))
    {
        alarm_handle = f_SSM_UPNP_client->msearch_alarm_handle;
        status = SSM_UPNP_STATUS_OK;
    }
    /*Get virtual client index*/
    else if(SSM_UPNP_ClientVirClient_Get(client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
    {
        alarm_handle = f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle;
        status = SSM_UPNP_STATUS_OK;
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Invalid client handle %d", client_handle));
    }

    if(status == SSM_UPNP_STATUS_OK)
    {
        /*MSearch response come back before system alarm timeout*/
        if((alarm_timeout == false) && (alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL))
        {
            /*Cancel system alarm*/
            if(SYSTEMALARM_Cancel(alarm_handle) != SYSTEMALARM_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to cancel MSearch response alarm"));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                SSM_UPNP_DBG_INFO(("Successfully cancel MSearch alarm"));
            }
        }

        if(status != SSM_UPNP_STATUS_ERROR)
        {
            /*Invalidate MSearch data*/
            if(client_handle == SSM_UPNP_VIRTUAL_CLIENT_HDL_ALL)
            {
                f_SSM_UPNP_client->msearch_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
            }
            else
            {
                f_SSM_UPNP_client->virtual_client_list[virtual_client_index].msearch_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                /*Reset Rescan flag if this MSearch is response to Rescan request*/
                if((f_SSM_UPNP_client->rescan_flag == true) && (f_SSM_UPNP_client->current_rescan_client_handle == client_handle))
                {
                    SSM_UPNP_DBG_INFO(("Reset Rescan flag"));
                    f_SSM_UPNP_client->rescan_flag = false;
                    f_SSM_UPNP_client->current_rescan_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
                }
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0);
    return status;
}

/**@brief Remove service node from service list mentained by client
   @param[in] service_handle Service handle
   @param[out] device_deleted Flag indicates if the device is removed
*/
static SYSTEM_STATUS SSM_UPNP_ClientRemoveService(SSM_UPNP_ServiceHdl service_handle,
                                                         bool *device_deleted)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_Device *current_device_node = NULL;
    bool service_found = false;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t srv_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *p_node_data = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientRemoveService");

    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                          &service_handle,
                                          SSM_UPNP_FindListNode_DeviceByServiceHandle);

    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
    {
        p_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
        current_device_node = (SSM_UPNP_Device *)p_node_data->node_data;

        srv_list_node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                              &service_handle,
                                              SSM_UPNP_FindListNode_ServiceByHandle);

        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != srv_list_node)
        {
            p_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(srv_list_node);

            SSM_UPNP_DBG_INFO(("Found service %d on device %s, device friendly name %s, %d services applied on the device",
                                      service_handle,
                                      current_device_node->UDN,
                                      current_device_node->friendly_name,
                                      current_device_node->service_count));
            service_found = true;
        }
    }

    if((service_found == true) && (current_device_node != NULL))
    {
        bool empty = false;

        if(SSM_UPNP_ClientDestroyService(service_handle) != SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to remove service %d", service_handle));
        }
        else
        {
            status = SSM_UPNP_STATUS_OK;
        }

        if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(current_device_node->service_list, &empty)))
        {
            SSM_UPNP_DBG_ERROR(("Failed to determine if service list empty"));
        }

        if(empty)
        {
            /*Remove device on the list*/
            SSM_UPNP_DBG_INFO(("Only service %d applied on device %d, removing this device",
                                      service_handle,
                                      current_device_node->device_handle));

            if(SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL) != SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to remove device"));
            }
            else
            {
                *device_deleted = true;
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("Successfully remove service %d", service_handle));
            }
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Invalid service handle %d", service_handle));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Destroy a service data mentained by SSM UPnP client
   @param[in] service_handle Service handle
*/
static SYSTEM_STATUS SSM_UPNP_ClientDestroyService(SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_Device *current_device_node = NULL;
    SSM_UPNP_Service *service_node_destroy = NULL;

    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t srv_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_node_data = NULL;

    SSM_UPNP_Service_Subscription *current_subscription_node = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDestroyService");

    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                          &service_handle,
                                          SSM_UPNP_FindListNode_DeviceByServiceHandle);

    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
    {
        list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
        current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;


        srv_list_node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                              &service_handle,
                                              SSM_UPNP_FindListNode_ServiceByHandle);

        if(srv_list_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(srv_list_node);
            service_node_destroy = (SSM_UPNP_Service *) list_node_data->node_data;
        }

        /*Free memory been allocated for this service node*/
        if(service_node_destroy != NULL)
        {
            if(status != SSM_UPNP_STATUS_ERROR)
            {
                /*Remove service subscription data*/
                if(service_node_destroy->subscription != NULL)
                {
                    SSM_UPNP_DBG_INFO(("Removing service subscription data"));
                    current_subscription_node = service_node_destroy->subscription;

                    if (strcmp(current_subscription_node->SID, "") == 0)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Cannot unsubscribe service, SID is empty"));
                    }
                    else if (!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED))
                    {
                        SSM_UPNP_DBG_INFO(("Cannot unsubscribe service, UPnP is not running or client is not enabled"));
                    }
                    else
                    {
                        /*Unsubscribe, if the service has a valid SID*/

                        SSM_UPNP_DBG_INFO(("Unsubscribe %u SID='%s'",f_SSM_UPNP_client->upnp_client_handle, current_subscription_node->SID));
                        if(UpnpUnSubscribe(f_SSM_UPNP_client->upnp_client_handle, current_subscription_node->SID) != UPNP_E_SUCCESS)
                        {
                            SSM_UPNP_DBG_WARN(("Fail to unsubscribe service, SID is %s", current_subscription_node->SID));
                        }
                    }
                }

                SSM_UPNP_DBG_INFO(("Destroying service data, service type %s ", service_node_destroy->ServiceType));

                if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_RemoveListNode(current_device_node->service_list, srv_list_node)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to destroy service data"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Service %d removed from device %s", service_handle, current_device_node->UDN));

                    current_device_node->service_count--;
                    SSM_UPNP_DBG_INFO(("%d services remaining on device %s", current_device_node->service_count, current_device_node->UDN));
                }
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/* callback client with vendor device information */
static void SSM_UPNP_Client_CallVendorDevCallback(const SSM_UPNP_VirtualClient *virtual_client,
                                                         const SSM_UPNP_ClientVendorDeviceStruct *device)
{
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_CallVendorDevCallback");
    virtual_client->vendor_device_cb(virtual_client->virtual_client_handle, device);
    SSM_UPNP_DBG_FN_EXIT(0);
}


static void SSM_UPNP_Client_CallCallback(const SSM_UPNP_ServiceMonitor *service_monitor,
                                                SSM_UPNP_ClientHdl client_handle,
                                                size_t num_services,
                                                SSM_UPNP_ClientServiceInfo **service_struct,
                                                SSM_UPNP_SERVICE_STATUS service_status)
{
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_CallCallback");


    SSM_UPNP_DBG_INFO(("num_services %u  ", num_services));

    if (((service_monitor->callback != NULL) || (service_monitor->callback_int != NULL))  &&
       (num_services > 0))
    {
        /* Call the callback with old service_struct */
        uint32_t i = 0U;
        SSM_UPNP_ClientServiceStruct *  l_service_struct;
        SSM_UPNP_ClientServiceStruct ** p_service_struct;

        l_service_struct = (SSM_UPNP_ClientServiceStruct *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, num_services, sizeof(SSM_UPNP_ClientServiceStruct));
        if (l_service_struct != NULL)
        {
            p_service_struct = (SSM_UPNP_ClientServiceStruct **)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, num_services, sizeof(SSM_UPNP_ClientServiceStruct *));
            if (p_service_struct != NULL)
            {
                for(i = 0U; i < num_services; i++)
                {
                    p_service_struct[i] = &l_service_struct[i];

                    /* service_struct[i]->service_struct is of type: SSM_UPNP_ClientServiceStructEx */
                    /* so the data has to be copied over into struct SSM_UPNP_ClientServiceStruct */
                    l_service_struct[i].device_udn            = service_struct[i]->service_struct.device_udn;
                    l_service_struct[i].device_friendly_name  = service_struct[i]->service_struct.device_friendly_name;
                    l_service_struct[i].dlna_info             = service_struct[i]->service_struct.dlna_info;
                    l_service_struct[i].dlna_info_count       = service_struct[i]->service_struct.dlna_info_count;
                    l_service_struct[i].service_type          = service_struct[i]->service_struct.service_type;
                    l_service_struct[i].service_handle        = service_struct[i]->service_struct.service_handle;
                    l_service_struct[i].service_description   = service_struct[i]->service_description;
                    SSM_UPNP_DBG_INFO(("Service index %d device udn %s, service handle %u", i, l_service_struct[i].device_udn, l_service_struct[i].service_handle));
                }

                if(service_monitor->callback != NULL)
                {
                    SSM_UPNP_DBG_INFO(("Call callback"));
                    service_monitor->callback(client_handle, num_services, p_service_struct, service_status);
                }
               else
                {
                    SSM_UPNP_DBG_INFO(("Call callback_int"));
                    service_monitor->callback_int(client_handle, num_services, p_service_struct, service_status, service_monitor->user_tag);
                }
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_service_struct);
            }
            else
            {
                 SSM_UPNP_DBG_ERROR(("Could not allocate memory for p_service_struct"));
            }
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, l_service_struct);
        }
        else
        {
             SSM_UPNP_DBG_ERROR(("Could not allocate memory for l_service_struct"));
        }
    }
    else if ((service_monitor->callback_ex != NULL)  &&
             (num_services > 0))
    {
        /* Call the callback with the service_struct_ex */
        uint32_t i = 0U;
        SSM_UPNP_ClientServiceStructEx ** p_service_struct_ex;

        p_service_struct_ex = (SSM_UPNP_ClientServiceStructEx **)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, num_services, sizeof(SSM_UPNP_ClientServiceStructEx *));
        if ( p_service_struct_ex != NULL)
        {
            /* copy over the entries of the struct */
            for(i = 0U; i < num_services; i++)
            {
                p_service_struct_ex[i] = &(service_struct[i]->service_struct);

                SSM_UPNP_DBG_INFO(("Service index %d device udn %s, service handle %u", i, service_struct[i]->service_struct.device_udn, service_struct[i]->service_struct.service_handle));
            }

            SSM_UPNP_DBG_INFO(("Call callback_ex"));
            service_monitor->callback_ex(client_handle, num_services, p_service_struct_ex, service_status);
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, p_service_struct_ex);
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Could not allocate memory for SSM_UPNP_ClientServiceStructEx"));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Invalid callback or num_services = 0"));
    }

    /* due to not being const */
    service_struct = service_struct;

    SSM_UPNP_DBG_FN_EXIT(0);
}


static void SSM_UPNP_Client_CallErrorCallbacks(const SSM_UPNP_Service *service_node, int32_t error_code)
{
    uint32_t i = 0U;
    uint32_t j = 0U;
    uint32_t z = 0U;
    SYSTEM_EXCEPTION_Type system_error_code = SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(error_code);

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_CallErrorCallback");

    /*Send eventing message to all subscribed client*/
    for(i = 0U; i < service_node->subscription_count; i++)
    {
        SSM_UPNP_DBG_INFO(("subscription_count, %u", service_node->subscription_count));

        for(j = 0U; j < g_max_client_count; j++)
        {
            SSM_UPNP_DBG_INFO(("g_max_client_count, %u", g_max_client_count));

            if( (f_SSM_UPNP_client->virtual_client_list[j].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID) &&
                (f_SSM_UPNP_client->virtual_client_list[j].virtual_client_enable == true) )
            {
                SSM_UPNP_DBG_INFO(("virtual_client_handle, %u", f_SSM_UPNP_client->virtual_client_list[j].virtual_client_handle));

                if(f_SSM_UPNP_client->virtual_client_list[j].service_list != NULL)
                {
                    SSM_UPNP_DBG_INFO(("service_list"));

                    for(z = 0U; z < f_max_services_per_client; z++)
                    {
                        SSM_UPNP_DBG_INFO(("f_max_services_per_client, %u", f_max_services_per_client));

                        if(f_SSM_UPNP_client->virtual_client_list[j].service_list[z].service_handle == service_node->service_handle)
                        {
                            SSM_UPNP_DBG_INFO(("found service in list"));

                            if(f_SSM_UPNP_client->virtual_client_list[j].service_list[z].error_callback != NULL)
                            {
                                SSM_UPNP_DBG_INFO(("error_callback"));

                                f_SSM_UPNP_client->virtual_client_list[j].service_list[z].error_callback(
                                        f_SSM_UPNP_client->virtual_client_list[j].virtual_client_handle,
                                        service_node->service_handle,
                                        f_SSM_UPNP_client->virtual_client_list[j].service_list[z].subs_user_tag,
                                        system_error_code);
                            }

                            break;
                        }
                    }
                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("virtual client element is null"));
                }
            }
            else
            {
                SSM_UPNP_DBG_INFO(("No need to send eventing message to SSM Client as UPnP client is disabled or invalid client handle"));
            }
        }
    }


    SSM_UPNP_DBG_FN_EXIT(0);
}


static void SSM_UPNP_Client_CallEventCallback(SSM_UPNP_ClientHdl client_handle,
                                                     SSM_UPNP_ServiceHdl service_handle,
                                                     const SSM_UPNP_Client_Service *client_service,
                                                     const DOMString changed_variables,
                                                     size_t num_variables)
{
    SYSTEMUTIL_XML_Document_t event_xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_CallEventCallback");

    if(SYSTEMUTIL_XML_ParseBuffer(changed_variables,
                                  &event_xml,
                                  g_SSM_UPNP_xml_ctx) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_XML_ParseBuffer failed in passing eventing message"));
    }
    else
    {
        /* Client will free the event xml once it has processed it */
        client_service->callback(client_handle,
                                 service_handle,
                                 client_service->subs_user_tag,
                                 (size_t) num_variables,
                                 event_xml);
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}


static void SSM_UPNP_Client_CallGetDescCallback(const SSM_UPNP_DescDownloadAsync *descDetails,
                                                const uint8_t *buffer,
                                                SYSTEM_STATUS return_status)
{
    char *baseURL = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_CallGetDescCallback");

    if(descDetails->desc_type == SSM_UPNP_DescTypeDevice)
    {
        if(return_status != SSM_UPNP_STATUS_ERROR)
        {
            /*Get device baseURL*/
            if((baseURL = (char *)descDetails->ctx->allocFn((uint32_t)strlen(descDetails->device_baseURL) + 1U)) != NULL)
            {
                SSM_UPNP_StringCopy(baseURL,descDetails->device_baseURL,strlen(descDetails->device_baseURL));
            }
        }

        /*Call client with retrieved description doc*/
        descDetails->callback_tag.deviceDesc_cb(descDetails->client_handle,
                                                descDetails->service_handle,
                                                descDetails->user_tag,
                                                baseURL,
                                                (char *)buffer);
    }
    else
    {
        /*Call client with retrieved description doc*/
        SSM_UPNP_DBG_INFO(("Response back client 0x%x with service(0x%x) description",
                             descDetails->client_handle, descDetails->service_handle));

        descDetails->callback_tag.serviceDesc_cb(descDetails->client_handle,
                                                 descDetails->service_handle,
                                                 descDetails->user_tag,
                                                 (char *)buffer);
    }

    SSM_UPNP_DBG_FN_EXIT(0);

}

static void SSM_UPNP_Client_UpnpDownloadAsync_cb(int return_status,
                                                        uint8_t *buffer,
                                                        uint8_t *contentType,
                                                        void *cookie)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t virtual_client_index = 0U;
    bool client_found = false;
    SYSTEMUTIL_CTX_Context ctx = NULL;
#ifndef SSM_COMPONENT_TEST
    bool mutex_locked = false;
#endif
    SSM_UPNP_ClientEvent_Payload payload;
    SSM_UPNP_DescDownloadAsync *desc_details = (SSM_UPNP_DescDownloadAsync *)cookie;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_UpnpDownloadAsync_cb");

    SSM_UPNP_DBG_INFO(("UPnP async download response status %d", return_status));

    if(desc_details != NULL)
    {
        /*Check client handle is still valid or not*/
        if(desc_details->client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID)
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle"));
        }

#ifndef SSM_COMPONENT_TEST
        else if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to lock g_SSM_UPNP_Client_mutex"));
        }

#endif
        else if(SSM_UPNP_ClientVirClient_Get(desc_details->client_handle,
                                                    &virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            client_found = true;
#ifndef SSM_COMPONENT_TEST
            mutex_locked = true;
#endif
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", desc_details->client_handle));
#ifndef SSM_COMPONENT_TEST
            mutex_locked = true;
#endif
        }

        /*Get context*/
        ctx = desc_details->ctx;

        if(client_found == true)
        {
            /*Ignore contentType*/
            if(contentType != NULL)
            {
                (void)(ctx->freeFn(contentType));
                contentType = NULL;
            }

            /*Free buffer in case of error*/
            if((return_status != UPNP_E_SUCCESS) && (buffer != NULL))
            {
                (void)(ctx->freeFn(buffer));
                buffer = NULL;
                SSM_UPNP_DBG_ERROR(("Error in the response, free description buffer"));
            }
        }

        if(client_found == true)
        {
            if(return_status != UPNP_E_SUCCESS)
            {
                status = SSM_UPNP_STATUS_ERROR;
            }

            /*Post event to thread to process this response*/
            payload.event_data.downloadAsync_response.description_msg = (SSM_UPNP_DescDownloadAsync *)cookie;
            payload.event_data.downloadAsync_response.buffer = buffer;
            payload.event_data.downloadAsync_response.status = status;

#ifdef ENABLE_LP64_SUPPORT
            if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                       (uintptr_t)SSM_UPNP_CLIENT_EVENT_DESC_DOWNLOAD_EVENT,
                                       (void *)&payload,
                                       sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#else
            if(SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                       (uint32_t)SSM_UPNP_CLIENT_EVENT_DESC_DOWNLOAD_EVENT,
                                       (void *)&payload,
                                       sizeof(SSM_UPNP_ClientEvent_Payload)) != SYSTEMITC_OK)
#endif
			
            {
                SSM_UPNP_DBG_WARN(("Failed to send message:SSM_UPNP_CLIENT_EVENT_DESC_DOWNLOAD_EVENT to ITC queue"));
            }
            else
            {
                SSM_UPNP_DBG_INFO(("Posted SSM_UPNP_CLIENT_EVENT_DESC_DOWNLOAD_EVENT event..."));
            }
        }
        /*Free memory in case of error*/
        else
        {
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, desc_details);
        }

#ifndef SSM_COMPONENT_TEST

        if(mutex_locked == true)
        {
            if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to unlock g_SSM_UPNP_Client_mutex"));
            }
        }

#endif
    }
    contentType = contentType;
    virtual_client_index = virtual_client_index;

    SSM_UPNP_DBG_FN_EXIT(0);
}

static SYSTEM_STATUS SSM_UPNP_Client_DownloadAsyncResponse(SSM_UPNP_Client_DownloadResponse response)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_client_index = 0U;
    SSM_UPNP_ClientHdl client_handle = response.description_msg->client_handle;
    SSM_UPNP_ServiceHdl service_handle = response.description_msg->service_handle;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DownloadAsyncResponse");

    if((service_handle == SSM_UPNP_SERVICE_HDL_INVALID) ||
       (client_handle == SSM_UPNP_CLIENT_HANDLE_INVALID))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters"));
    }
    else if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /*Check if client and service is still valid or not*/
        if(SSM_UPNP_ClientVirClient_Get(client_handle,&virtual_client_index) == SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_Client_CallGetDescCallback(response.description_msg,
                                                response.buffer,
                                                response.status);
            status = SSM_UPNP_STATUS_OK;
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid client handle %d", client_handle));
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Failed to lock SSM UPNP mutex"));
    }


    virtual_client_index = virtual_client_index;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SSM_UPNP_Client_PassXML(SYSTEMUTIL_DLIST_List_t xml_doc_list,
                                             SYSTEMUTIL_XML_Document_t xml_doc)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_ClientXMLInfo *node_data = NULL;
    SSM_UPNP_DListNode *list_node_data = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_PassXML");

    node = SYSTEMUTIL_DLIST_Find(xml_doc_list,
                                 (const void *)xml_doc,
                                 SSM_UPNP_FindListNode_XMLByDoc);

    if(node == SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_CreateListNode(sizeof(SSM_UPNP_ClientXMLInfo), SSM_UPNP_ListNodeTypeXML, &list_node_data)))
        {
            SSM_UPNP_DBG_ERROR(("Failed to create list node"));
        }
        else if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_DlistNodeAppend(xml_doc_list, (void *)list_node_data)))
        {
            SSM_UPNP_DBG_ERROR(("Failed to append new node for XML 0x%x to the list", xml_doc));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Creating reference for XML doc 0x%x", xml_doc));
            node_data = (SSM_UPNP_ClientXMLInfo *)list_node_data->node_data;
            node_data->usage_count = 1U;
            node_data->xml = xml_doc;
            status = SSM_UPNP_STATUS_OK;
        }
    }
    else if((list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
    {
        SSM_UPNP_DBG_ERROR(("Failed to get node data"));
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Adding user to XML doc 0x%x", xml_doc));
        node_data = (SSM_UPNP_ClientXMLInfo *)list_node_data->node_data;
        node_data->usage_count++;
        status = SSM_UPNP_STATUS_OK;
    }


    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Internal function to extract device property information from device description XML
   @param[in] device_desc Device description XML
   @param[in] device_node Current device node
*/
static SYSTEM_STATUS SSM_UPNP_ClientDeviceProperty_Extract(SYSTEMUTIL_XML_Document_t device_desc,
                                                           SSM_UPNP_Device *device_node)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_NodeList_t nodelist = NULL;
    SYSTEMUTIL_XML_Node_t node = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    const DOMString p = NULL;
    uint32_t node_list_len = 0U, i = 0U;
    bool empty = true;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDeviceProperty_Extract");

    /*Get target node list*/
    nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_desc, (const DOMString)g_SSM_UPNP_X_NDS_Device_stbCapability);

    if(nodelist != NULL)
    {
        if((node_list_len = SYSTEMUTIL_XML_NodeList_length(nodelist)) != 0U)
        {
            for (i = 0U; i < node_list_len; i++)
            {
                node = SYSTEMUTIL_XML_NodeList_item(nodelist, i);
                if(node != NULL)
                {
                    text_node = SYSTEMUTIL_XML_Node_getFirstChild(node);

                    if(SYSTEMUTIL_XML_Node_getNodeType(text_node) == eTEXT_NODE)
                    {
                        if((p = SYSTEMUTIL_XML_Node_getNodeValue(text_node)) != NULL)
                        {
                            SSM_UPNP_DBG_INFO(("Got device property %s: %s", g_SSM_UPNP_X_NDS_Device_stbCapability, p));
                            status = SSM_UPNP_STATUS_OK;

                            if (device_node->property_list == NULL)
                            {
                                /* Create property_list */
                                if ((device_node->property_list = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Client_Device_Property))) == NULL)
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    i = node_list_len;
                                }
                                else
                                {
                                    device_node->property_list->stbCapabilityList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                                }
                            }

                            if (status == SSM_UPNP_STATUS_OK)
                            {
                                if (device_node->property_list->stbCapabilityList == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                                {
                                    /* Create stbCapabilityList list */
                                    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&device_node->property_list->stbCapabilityList,
                                                                                    g_SSM_UPNP_ctx,
                                                                                    SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Failed to create stbCapabilityList"));
                                        device_node->property_list->stbCapabilityList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                                        i = node_list_len;
                                    }
                                }

                                if (device_node->property_list->stbCapabilityList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                                {
                                    SSM_UPNP_DListNode * list_node = NULL;
                                    SSM_UPNP_Client_Device_Property *property_data = NULL;

                                    list_node = (SSM_UPNP_DListNode *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_DListNode));
                                    if (list_node != NULL)
                                    {
                                        property_data = (SSM_UPNP_Client_Device_Property *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Client_Device_Property));
                                        if (property_data != NULL)
                                        {
                                            list_node->node_data = (void *)property_data;
                                            list_node->node_type = SSM_UPNP_ListNodeTypeClientDeviceProperty;

                                            /*Copy stbCapability*/
                                            SSM_UPNP_StringCopy(property_data->data_tag.stbCapability,(const char *)p, SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN - 1U);

                                            if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DlistNodeAppend(device_node->property_list->stbCapabilityList,
                                                                                              (void *) list_node)))
                                            {
                                                status = SSM_UPNP_STATUS_ERROR;
                                                SSM_UPNP_DBG_ERROR(("Failed to append property node to the list"));

                                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, property_data);
                                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, list_node);
                                                i = node_list_len;
                                            }
                                        }
                                        else
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_ERROR(("Failed to allocate memory for property"));
                                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, list_node);
                                            i = node_list_len;
                                        }
                                    }
                                    else
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for property list node"));
                                        i = node_list_len;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("No device property information"));
    }

    if (status != SSM_UPNP_STATUS_OK)
    {
        if (device_node->property_list != NULL)
        {
            if (device_node->property_list->stbCapabilityList != NULL)
            {
                if (SYSTEMUTIL_DLIST_IsEmpty(device_node->property_list->stbCapabilityList, &empty) == SYSTEMUTIL_STATUS_OK)
                {
                    if (empty)
                    {
                        /* Destroy the list */
                        SSM_UPNP_DBG_INFO(("Destroy the dlist"));
                        if(SYSTEMUTIL_DLIST_Destroy(device_node->property_list->stbCapabilityList) != SYSTEMUTIL_STATUS_OK)
                        {
                            SSM_UPNP_DBG_ERROR(("Unable to destroy the list!"));
                        }
                    }
                }
            }

            if (device_node->property_list)
            {
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, device_node->property_list);
            }
        }
    }

    /*Free all node lists*/
    if(nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(nodelist);
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Process downloaded device description document: add device entry and download service description if needed
   @param[in] download_data Cookie passed to UPnP when trigering the download
   @param[in] desc_buffer Device description document in text format
*/
static SYSTEM_STATUS SSM_UPNP_ClientDeviceDescProcess(SSM_UPNP_Client_Download *download_data, uint8_t *desc_buffer)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Document_t desc_xml = NULL, device_desc = NULL;
    SYSTEMUTIL_XML_NodeList_t device_node_list = NULL, dev_type_list = NULL, dev_udn_list = NULL, temp_list = NULL, URLBase_nodelist = NULL, specVersion_list = NULL;
    SYSTEMUTIL_XML_Node_t device_node = NULL, dev_type_node = NULL, dev_udn_node = NULL, deleted_node = NULL, temp_node = NULL, text_node = NULL, udn_node = NULL, URLBase_node = NULL, cloned_node = NULL, specVersion_node = NULL;
    uint32_t device_list_length = 0U, i = 0U, download_index = 0U, j = 0U;
    SYSTEMUTIL_XML_Node_t desc_node = NULL;
    const DOMString URLBase = NULL;
    SSM_UPNP_Client_Discovery *discovery_msg = NULL;
    SSM_UPNP_Client_Download *l_download_data = NULL;
    SSM_UPNP_Device *current_device_node = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDeviceDescProcess");

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_ParseBuffer((const uint8_t *)desc_buffer, &desc_xml, g_SSM_UPNP_xml_ctx)))
    {
        /*Free description buffer after parsing to XML format*/
        (void)g_SSM_UPNP_download_ctx->freeFn(desc_buffer);

        /* Get the device list in case it is an embedded device */
        if((device_node_list = SYSTEMUTIL_XML_Document_getElementsByTagName(desc_xml, (const DOMString)"device")) == NULL)
        {
            SSM_UPNP_DBG_ERROR(("Failed to get the device list"));
        }
        /* Go through the device list and pickup the correct description document */
        else if ((device_list_length = SYSTEMUTIL_XML_NodeList_length(device_node_list)) != 0U)
        {
            uint32_t udnlist_len = 0U, typelist_len = 0U;
            SYSTEMUTIL_XML_NODE_TYPE typetext_nodetype, udntext_nodetype;
            const uint8_t *dev_type = NULL;
            const uint8_t *dev_udn = NULL;
            bool match_type, match_udn;

            for(i=0U; i < device_list_length; i++)
            {
                status = SSM_UPNP_STATUS_ERROR;
                device_desc = NULL;

                device_node = SYSTEMUTIL_XML_NodeList_item(device_node_list, i);
                dev_type_list = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)device_node, (const DOMString)"deviceType");
                dev_udn_list = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)device_node, (const DOMString)"UDN");

                udnlist_len = SYSTEMUTIL_XML_NodeList_length(dev_udn_list);
                typelist_len = SYSTEMUTIL_XML_NodeList_length(dev_type_list);

                if((udnlist_len != 0U) && (typelist_len != 0U))
                {
                    /* Pick up the first entry which will be the device type for this device */
                    dev_type_node = SYSTEMUTIL_XML_NodeList_item(dev_type_list, 0U);
                    text_node = SYSTEMUTIL_XML_Node_getFirstChild(dev_type_node);

                    /* Pick up device udn */
                    dev_udn_node = SYSTEMUTIL_XML_NodeList_item(dev_udn_list, 0U);
                    udn_node = SYSTEMUTIL_XML_Node_getFirstChild(dev_udn_node);

                    typetext_nodetype = SYSTEMUTIL_XML_Node_getNodeType(text_node);
                    udntext_nodetype = SYSTEMUTIL_XML_Node_getNodeType(udn_node);
                    if ((typetext_nodetype == eTEXT_NODE) && (udntext_nodetype == eTEXT_NODE))
                    {
                        dev_type = SYSTEMUTIL_XML_Node_getNodeValue(text_node);
                        dev_udn = SYSTEMUTIL_XML_Node_getNodeValue(udn_node);

                        download_index = 0U;
                        while (download_index < f_max_concurrent_downloads)
                        {
                            l_download_data = &f_SSM_UPNP_client->download_list[download_index];

                            if (strcmp(l_download_data->url, download_data->url) == 0)
                            {

                                /* As the first element in download data is discovery message typecast to get the data */
                                discovery_msg = (SSM_UPNP_Client_Discovery *)l_download_data;
                                match_type = (strcmp((char *)dev_type, discovery_msg->DeviceType) == 0);
                                match_udn = (strcmp((char *)dev_udn, discovery_msg->DeviceId) == 0);

                                SSM_UPNP_DBG_INFO(("dev_type %s, dev_udn %s, discovery_msg->DeviceType %s, discovery_msg->DeviceId %s",
                                    dev_type, dev_udn, discovery_msg->DeviceType, discovery_msg->DeviceId));

                                if (match_type && match_udn)
                                {
                                    SSM_UPNP_DBG_INFO(("Found the device description for %s", discovery_msg->DeviceType));

                                    /* Form the device description document from node */
                                    if(SYSTEMUTIL_XML_Document_createDocument(&device_desc, g_SSM_UPNP_xml_ctx) != SYSTEMUTIL_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_ERROR(("Couldn't create XML doc"));
                                        status = SSM_UPNP_STATUS_ERROR;
                                    }
                                    else if(SYSTEMUTIL_XML_Document_importNode(device_desc, device_node, true, &desc_node) != SYSTEMUTIL_STATUS_OK)
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_XML_Document_importNode failed"));
                                    }
                                    else if(SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)device_desc, desc_node) != SYSTEMUTIL_STATUS_OK)
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Couldn't append node to XML doc"));
                                        SYSTEMUTIL_XML_Node_free(desc_node);
                                    }
                                    else
                                    {
                                        /* Remove the embedded device list from this node if any */
                                        temp_list = SYSTEMUTIL_XML_Document_getElementsByTagName(device_desc, (const DOMString)"deviceList");
                                        if(SYSTEMUTIL_XML_NodeList_length(temp_list) != 0U)
                                        {
                                            /* Pick up the first entry which will be the embedded device list */
                                            temp_node = SYSTEMUTIL_XML_NodeList_item(temp_list, 0U);
                                            if (SYSTEMUTIL_XML_Node_removeChild(SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)device_desc), temp_node, &deleted_node) == SYSTEMUTIL_STATUS_OK)
                                            {
                                                SYSTEMUTIL_XML_Node_free(deleted_node);
                                            }
                                            else
                                            {
                                                /* We haven't been able to remove the embedded device list */
                                                SSM_UPNP_DBG_ERROR(("Unable to remove child of the device node"));
                                                status = SSM_UPNP_STATUS_ERROR;
                                            }
                                            SYSTEMUTIL_XML_NodeList_free(temp_list);
                                            temp_list = NULL;
                                        }
                                        else
                                        {
                                            SSM_UPNP_DBG_INFO(("The device type %s doesn't contain an embedded device list", discovery_msg->DeviceType));
                                        }

                                        /*Check if device desc doc got URLBase element, if so append URLBase to device desc*/
                                        URLBase_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(desc_xml, (const DOMString)"URLBase");
                                        if (URLBase_nodelist != NULL)
                                        {
                                            /*Device got URLBase element*/
                                            if (SYSTEMUTIL_XML_NodeList_length(URLBase_nodelist) != 0U)
                                            {
                                                URLBase_node = SYSTEMUTIL_XML_NodeList_item(URLBase_nodelist, 0U);
                                                text_node = SYSTEMUTIL_XML_Node_getFirstChild(URLBase_node);
                                                if (SYSTEMUTIL_XML_Node_getNodeType(text_node) == (SYSTEMUTIL_XML_NODE_TYPE)eTEXT_NODE)
                                                {
                                                    URLBase = SYSTEMUTIL_XML_Node_getNodeValue(text_node);
                                                    if (URLBase != NULL)
                                                    {
                                                        SSM_UPNP_DBG_INFO(("Device URLBase is %s", URLBase));
                                                        /*Append URLBase element to device desc XML*/
                                                        if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t)device_desc,"URLBase", URLBase) != SSM_UPNP_STATUS_OK)
                                                        {
                                                            status = SSM_UPNP_STATUS_ERROR;
                                                            SSM_UPNP_DBG_ERROR(("Failed to append URLBase element to device description doc"));
                                                        }
                                                    }
                                                }
                                            }

                                            /*Free nodelist*/
                                            SYSTEMUTIL_XML_NodeList_free(URLBase_nodelist);
                                        }
                                        else
                                        {
                                            SSM_UPNP_DBG_INFO(("Device does not has URLBase element"));
                                        }

                                        /*Get spec version*/
                                        SSM_UPNP_DBG_INFO(("Extract spec version information"));

                                        specVersion_list = SYSTEMUTIL_XML_Document_getElementsByTagName(desc_xml, (const DOMString)"specVersion");

                                        if (specVersion_list != NULL)
                                        {
                                            /*Get specVersion and append it to device description doc*/
                                            if (SYSTEMUTIL_XML_NodeList_length(specVersion_list) != 0U)
                                            {
                                                temp_node = SYSTEMUTIL_XML_NodeList_item(specVersion_list, 0U);
                                                cloned_node = SYSTEMUTIL_XML_Node_cloneNode(temp_node, true, g_SSM_UPNP_xml_ctx);
                                                if (SYSTEMUTIL_XML_Document_importNode(device_desc, cloned_node, true, &specVersion_node)== SYSTEMUTIL_STATUS_OK)
                                                {
                                                    if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)device_desc, specVersion_node) == SYSTEMUTIL_STATUS_OK)
                                                    {
                                                        status = SSM_UPNP_STATUS_OK;
                                                    }
                                                }
                                                SYSTEMUTIL_XML_Node_free(cloned_node);
                                            }
                                            /*Free nodelist*/
                                            SYSTEMUTIL_XML_NodeList_free(specVersion_list);
                                        }
                                        else
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_ERROR(("Failed to get spec version"));
                                        }

                                        SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Device desc XML doc without embedded information is %s\n", device_desc);
                                    }

                                    /*Update download listeners and process the downloaded document accordingly*/
                                    if ((status == SSM_UPNP_STATUS_OK) && (device_desc != NULL))
                                    {
                                        SYSTEMUTIL_DLIST_ListNode_t dev_list_node;
                                        j = 0U;
                                        while(j <= g_max_client_count)
                                        {
                                            if (l_download_data->p_processing[j].handle != SSM_UPNP_CLIENT_HANDLE_INVALID)
                                            {
                                                l_download_data->p_processing[j].p_fn(l_download_data->p_processing[j].handle,
                                                                                      discovery_msg,
                                                                                      device_desc,
                                                                                      NULL);
                                            }
                                            j++;
                                        }

                                        /*Free the device discovery message block if device entry is not added at all*/
                                        dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                                                              discovery_msg,
                                                                              SSM_UPNP_FindListNode_DeviceByDiscoveryMsg);
                                        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == dev_list_node)
                                        {
                                            (void)SYSTEMUTIL_XML_Document_free(device_desc);
                                        }
                                        else
                                        {
                                            SSM_UPNP_DListNode * list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                                            current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;
                                            if (current_device_node->device_description != device_desc)
                                            {
                                                /* We do have this device added, but we already have a device description for it
                                                so we don't need this one. */
                                                (void)SYSTEMUTIL_XML_Document_free(device_desc);
                                            }
                                            else
                                            {
                                                SSM_UPNP_ClientDiscoveryDeviceDescFree(current_device_node);
                                            }
                                        }
                                    }
                                    break;
                                }
                                else
                                {
                                    status = SSM_UPNP_STATUS_OK;
                                }
                            }
                            download_index++;
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_ERROR(("device type/udn not a text node"));
                    }
                    SYSTEMUTIL_XML_NodeList_free(dev_type_list);
                    SYSTEMUTIL_XML_NodeList_free(dev_udn_list);
                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("No device type/udn elements in the device description"));
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("device list NULL"));
        }

        /* Free all node lists */
        if (device_node_list != NULL)
        {
            SYSTEMUTIL_XML_NodeList_free(device_node_list);
        }
        if (temp_list != NULL)
        {
            SYSTEMUTIL_XML_NodeList_free(temp_list);
        }
        if (desc_xml != NULL)
        {
            SYSTEMUTIL_XML_Document_free(desc_xml);
        }
    }
    else
    {
        (void)g_SSM_UPNP_download_ctx->freeFn(desc_buffer);
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Failed to parse device description buffer to XML format"));
    }

    download_data = download_data;
    desc_buffer = desc_buffer;
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Function pointer to process the downloaded documents response to MSearch event
*/
static void SSM_UPNP_ClientMSearchDownloadProcess(SSM_UPNP_ClientHdl client_handle,
                                                         SSM_UPNP_Client_Discovery *discovery_msg,
                                                         SYSTEMUTIL_XML_Document_t device_desc,
                                                         SSM_UPNP_Service *service_node)
{
    SSM_UPNP_ClientDownloadProcessFn(true, client_handle, discovery_msg, device_desc, service_node);
}

/**@brief Function pointer to process the downloaded documents response to ALIVE event
*/
static void SSM_UPNP_ClientALIVEDownloadProcess(SSM_UPNP_ClientHdl client_handle,
                                                         SSM_UPNP_Client_Discovery *discovery_msg,
                                                         SYSTEMUTIL_XML_Document_t device_desc,
                                                         SSM_UPNP_Service *service_node)
{
    SSM_UPNP_ClientDownloadProcessFn(false, client_handle, discovery_msg, device_desc, service_node);
}

/**@brief Internal function pointer to process the downloaded documents
   @param[in] MSearch Set as true if M-Search event is received
   @param[in] client_handle Client handle
   @param[in] discovery_msg Discovery message, e.g.UPnP ALIVE event or MSearch response event
   @param[in] device_desc Device description document
   @param[in] service_node Service information. To be set only in case of service description download response
*/
static void SSM_UPNP_ClientDownloadProcessFn(bool MSearch,
                                                    SSM_UPNP_ClientHdl client_handle,
                                                    SSM_UPNP_Client_Discovery *discovery_msg,
                                                    SYSTEMUTIL_XML_Document_t device_desc,
                                                    SSM_UPNP_Service *service_node)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_OK;
    SYSTEMUTIL_XML_NodeList_t serviceType_nodelist = NULL;
    SYSTEMUTIL_XML_Node_t serviceType_node = NULL;
    SSM_UPNP_ServiceMonitorList *current_serviceMonitor = NULL;
    uint32_t i, service_count, service_usage = 0U;
    const uint8_t *serviceType = NULL;
    uint32_t virtual_client_index = 0U;
    SYSTEMUTIL_XML_Node_t serviceType_textNode = NULL;
    bool service_monitored = false, new_device = false, monitor_ex = true;
    bool service_type_match;
    bool service_type_wild;
    bool new_service = true;
    SSM_UPNP_Device *current_device_node = NULL;
    SSM_UPNP_Service *current_service_node = NULL;
    char l_deviceType[SSM_UPNP_DEVICE_TYPE_SIZE] = ""; /*Device type with version information*/
    char friendlyName[SSM_UPNP_DEVICE_FRIENDLYNAME_LEN] = "";
    char modelName[SSM_UPNP_DEVICE_MODEL_NAME_LEN] = "";
    char UDN[SSM_UPNP_DEVICE_UDN_SIZE] = "";
    char service_type[SSM_UPNP_CLIENT_SERVICE_TYPE_SIZE] = ""; /*Does not have version information*/
    char service_desc_path[SSM_UPNP_SERVICE_DESC_URL_LEN] = "";
    char device_type[SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN] = "";/*Device type without version information*/
    char device_version[SSM_UPNP_CLIENT_DEVICE_VERSION_MAX] = "";/*Device version*/
    SYSTEMALARM_ALARM_INFO aliveAlarm;
    char l_x_nds_device_type[SSM_UPNP_DEVICE_TYPE_SIZE] = "";
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDownloadProcessFn");

    service_node = service_node;

    /*Get device type and version from discovery event*/
    if(SSM_UPNP_ClientGetType(discovery_msg->DeviceType, SSM_UPNP_CLASS_DEVICE_TYPE, device_type) != SSM_UPNP_STATUS_OK)
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientGetType failed"));
    }
    else if (SSM_UPNP_ClientGetDeviceVerFromType(discovery_msg->DeviceType,
                                                        device_type,
                                                        device_version) != SSM_UPNP_STATUS_OK)
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientGetDeviceVerFromType failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_ListNode_t dev_list_node;
        dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                              discovery_msg,
                                              SSM_UPNP_FindListNode_DeviceByDiscoveryMsg);
        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
        {
            SSM_UPNP_DListNode * list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
            current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;
        }

        /*Get service information from device doc*/
        serviceType_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_desc, (const DOMString)"serviceType");
        if (serviceType_nodelist != NULL)
        {
            if ((service_count = SYSTEMUTIL_XML_NodeList_length(serviceType_nodelist)) != 0U)
            {
                SSM_UPNP_DBG_INFO(("Device %s has %d services", discovery_msg->DeviceId, service_count));

                i = 0U;
                while( (i < service_count) && (status == SSM_UPNP_STATUS_OK) )
                {
                    serviceType = NULL;
                    service_monitored = false;
                    *service_type = '\0';
                    status = SSM_UPNP_STATUS_ERROR;
                    new_service = true;
                    monitor_ex = true;
                    serviceType_node = SYSTEMUTIL_XML_NodeList_item(serviceType_nodelist, i);

                    if (serviceType_node != NULL)
                    {
                        serviceType_textNode = SYSTEMUTIL_XML_Node_getFirstChild(serviceType_node);
                        if (SYSTEMUTIL_XML_Node_getNodeType(serviceType_textNode) == eTEXT_NODE)
                        {
                            serviceType = SYSTEMUTIL_XML_Node_getNodeValue(serviceType_textNode);
                        }
                    }

                    if (serviceType != NULL)
                    {
                        SSM_UPNP_DBG_INFO(("Found No.%d service: %s on device %s", i+1U, serviceType, discovery_msg->DeviceId));

                        /*A service description download completes. We need to iterate through
                                the remaining services and check if their downloads are required.*/
                        if (service_node != NULL)
                        {
                            if (strcmp(service_node->ServiceType, (char *)serviceType) == 0)
                            {
                                new_service = false;
                                status = SSM_UPNP_STATUS_OK;
                                SSM_UPNP_DBG_INFO(("Service entry is %s: handle 0x%x service type %s",
                                                             (service_node->service_description != NULL) ? "cached" : "available",
                                                              service_node->service_handle,
                                                             (service_node->service_description != NULL) ? service_node->ServiceType : "..."));
                            }
                        }

                        if (new_service == true)
                        {
                            current_service_node = NULL;
                            if (current_device_node != NULL)
                            {
                                bool first_service = false;
                                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(current_device_node->service_list, &first_service)))
                                {
                                    SSM_UPNP_DBG_ERROR(("Failed to determine if service list empty"));
                                }
                                else if( !first_service )
                                /*SSM knows this device, so check if we have entry for this service*/
                                {
                                    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_Find(current_device_node->service_list,
                                                                       serviceType,
                                                                       SSM_UPNP_FindListNode_ServiceByType);
                                    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != node)
                                    {
                                        SSM_UPNP_DListNode * list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(node);
                                        status = SSM_UPNP_STATUS_OK;
                                        current_service_node = (SSM_UPNP_Service *) list_node_data->node_data;
                                        service_monitored = ((current_service_node->service_description == NULL) &&
                                                                                                    (!current_service_node->service_ready));
                                        monitor_ex = !service_monitored;
                                    }
                                    SSM_UPNP_DBG_INFO(("service type is %s monitored %d node %x current_service_node %x",
                                                               serviceType,service_monitored,node,current_service_node));
                                }
                                else { /* no else */ }
                            }

                            /*Service is new, check if the service type is monitored by any clients*/
                            if (current_service_node == NULL)
                            {
                                if (SSM_UPNP_ClientGetType((char *)serviceType, SSM_UPNP_CLASS_SERVICE_TYPE, (char *)service_type) == SSM_UPNP_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_INFO(("service type is %s", service_type));
                                    virtual_client_index = 0U;
                                    status = SSM_UPNP_ClientVirClient_GetNext(client_handle, &virtual_client_index);
                                    if( status != SSM_UPNP_STATUS_OK )
                                    {
                                        SSM_UPNP_DBG_ERROR(("Failed to get virtual client index, client handle %d", client_handle));
                                    }
                                }
                                else
                                {
                                    SSM_UPNP_DBG_ERROR(("Failed to get service type"));
                                    status = SSM_UPNP_STATUS_ERROR;
                                }

                                if( status == SSM_UPNP_STATUS_OK )
                                {
                                    /*Get X_NDS_Device_Type*/
                                    if (SSM_UPNP_ClientDeviceInfo_Extract(device_desc, (const uint8_t*)g_SSM_UPNP_X_NDS_Device_Type, l_x_nds_device_type, SSM_UPNP_DEVICE_TYPE_SIZE) != SSM_UPNP_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_INFO(("No x_nds_device_type filed"));
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("x_nds_device_type %s", l_x_nds_device_type));
                                    }

                                    while( virtual_client_index < g_max_client_count)
                                    {
                                        /*Go through monitor service list on virtual client and check if service type matches any of the filters*/
                                        if (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_enable == true)
                                        {
                                            if (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services < f_max_services_per_client)
                                            {
                                                /*Get monitor service list*/
                                                if (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list != NULL)
                                                {
                                                    current_serviceMonitor = f_SSM_UPNP_client->virtual_client_list[virtual_client_index].service_monitor_list;
                                                    while (current_serviceMonitor != NULL)
                                                    {
                                                        SSM_UPNP_DBG_INFO(("current service monitoring node: serviceType is %s, client handle %d",
                                                                                  current_serviceMonitor->service_monitor.ServiceType,
                                                                                  f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle));
                                                        /*In case of MSearch response or ALIVE event, check persistent query to add service accordingly*/
                                                        /*For ALIVE event, add new service to the list only if persistent query is true*/
                                                        /*For MSearch event, add new service to the list anyway*/
                                                        if ((MSearch == true) || ((MSearch == false) && (current_serviceMonitor->service_monitor.persistent_query == true)))
                                                        {
                                                            /*Check if the service type is being monitored*/
                                                            service_type_match = (strcmp(service_type, current_serviceMonitor->service_monitor.ServiceType) == 0);
                                                            service_type_wild = (strcmp(current_serviceMonitor->service_monitor.ServiceType, "*") == 0);
                                                            if (service_type_match || service_type_wild)
                                                            {
                                                                /* Check to see if we are only interested in X_NDS_Device_Type */
                                                                if(!SSM_UPNP_X_NDS_Device_Matches(current_serviceMonitor->service_monitor.match_x_nds_device_type, l_x_nds_device_type))
                                                                {
                                                                    SSM_UPNP_DBG_INFO(("Device does not match X_NDS_Device_Type"));
                                                                }
                                                                /*Check with device properties to see if matching any monitored type*/
                                                                else if (!SSM_UPNP_Client_DeviceXMLProperty_Matches(current_serviceMonitor, device_desc))
                                                                {
                                                                    SSM_UPNP_DBG_INFO(("Device property does not match"));
                                                                }
                                                                else if (SSM_UPNP_Client_MonitorDeviceType_Check(device_type,
                                                                                                                   device_version,
                                                                                                                   current_serviceMonitor->service_monitor.DeviceType,
                                                                                                                   (uint32_t)current_serviceMonitor->service_monitor.device_version) == true)
                                                                {
                                                                    /*Just add SSM Client interested device*/
                                                                    status = SSM_UPNP_STATUS_OK;
                                                                    service_monitored = true;
                                                                    if (!current_serviceMonitor->service_monitor.monitor_ex)
                                                                    {
                                                                        monitor_ex = false;
                                                                    }
                                                                    SSM_UPNP_DBG_INFO(("Service type %s is being monitored by client %d monitor_ex %d",
                                                                                              service_type,
                                                                                              f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle,
                                                                                              current_serviceMonitor->service_monitor.monitor_ex));


                                                                    break;
                                                                }
                                                                else{/* no else */ }
                                                            }
                                                            else
                                                            {
                                                                SSM_UPNP_DBG_INFO(("Service %s does not matches current monitor service node, keep checking", service_type));
                                                            }
                                                        }
                                                        else
                                                        {
                                                            SSM_UPNP_DBG_INFO(("MSearch persistent query is false"));
                                                        }
                                                        current_serviceMonitor = (SSM_UPNP_ServiceMonitorList *)current_serviceMonitor->next_node;
                                                    }
                                                }
                                                else
                                                {
                                                    SSM_UPNP_DBG_INFO(("Client is not monitoring any services", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].virtual_client_handle));
                                                }
                                            }
                                            else
                                            {
                                                SSM_UPNP_DBG_INFO(("Client already knows %d services", f_SSM_UPNP_client->virtual_client_list[virtual_client_index].num_cached_services));
                                            }
                                        }
                                        virtual_client_index++;
                                        (void) SSM_UPNP_ClientVirClient_GetNext(client_handle, &virtual_client_index);
                                    }
                                }
                                if( (status == SSM_UPNP_STATUS_OK) && (service_monitored == true) )
                                {
                                    /*Add device entry*/
                                    if (current_device_node == NULL)
                                    {
                                        new_device = true;
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_INFO(("Device %s has monitored service, adding device entry", discovery_msg->DeviceId));
                                        /*Get required device type*/
                                        if (SSM_UPNP_ClientDeviceInfo_Extract(device_desc, (const uint8_t*)"deviceType", l_deviceType, SSM_UPNP_DEVICE_TYPE_SIZE) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to extract deviceType from device description XML"));
                                        }
                                        /*Get required friendly name*/
                                        else if (SSM_UPNP_ClientDeviceInfo_Extract_Str(device_desc, (const uint8_t*)"friendlyName", friendlyName, SSM_UPNP_DEVICE_FRIENDLYNAME_LEN, true) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to extract friendlyName from device description XML"));
                                        }
                                        /*Get required modelName*/
                                        else if (SSM_UPNP_ClientDeviceInfo_Extract_Str(device_desc, (const uint8_t*)"modelName", modelName, SSM_UPNP_DEVICE_MODEL_NAME_LEN,true) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_WARN(("Failed to extract modelName from device description XML"));
                                        }
                                        /*Get required UDN*/
                                        else if (SSM_UPNP_ClientDeviceInfo_Extract(device_desc, (const uint8_t*)"UDN", UDN, SSM_UPNP_DEVICE_UDN_SIZE) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to extract UDN from device description XML"));
                                        }
                                        else
                                        {
                                            SSM_UPNP_DListNode * new_list_node_data = NULL;

                                            if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_CreateListNode(sizeof(SSM_UPNP_Device), SSM_UPNP_ListNodeTypeDevice, &new_list_node_data)))
                                            {
                                                SSM_UPNP_DBG_ERROR(("Cannot create list node for device..."));
                                            }
                                            else
                                            {
                                                if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_DlistNodeAppend(f_SSM_UPNP_client->device_list, new_list_node_data)))
                                                {
                                                    SSM_UPNP_DBG_ERROR(("Cannot append node to list for device..."));
                                                }
                                                else
                                                {
                                                    current_device_node = (SSM_UPNP_Device *)new_list_node_data->node_data;
                                                    current_device_node->service_list = SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                                                    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&current_device_node->service_list,
                                                                                                          g_SSM_UPNP_ctx,
                                                                                                          g_max_client_count * f_max_services_per_client)))
                                                    {
                                                        SSM_UPNP_DBG_ERROR(("Failed to create service list"));
                                                        /* free off current_device_node */
                                                        (void)SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL);
                                                        current_device_node = NULL;
                                                    }
                                                }
                                            }
                                            if (current_device_node != NULL)
                                            {
                                                /*Fill in device information*/
                                                SSM_UPNP_StringCopy(current_device_node->device_type, l_deviceType, (size_t)SSM_UPNP_DEVICE_TYPE_SIZE - 1U);
                                                SSM_UPNP_StringCopy(current_device_node->friendly_name, friendlyName, (size_t)SSM_UPNP_DEVICE_FRIENDLYNAME_LEN - 1U);
                                                SSM_UPNP_StringCopy(current_device_node->UDN, UDN, (size_t)SSM_UPNP_DEVICE_UDN_SIZE - 1U);
                                                SSM_UPNP_StringCopy(current_device_node->device_desc_url, discovery_msg->Location, SSM_UPNP_DEVICE_DESC_URL_MAXLEN - 1U);
                                                SSM_UPNP_StringCopy(current_device_node->x_nds_device_type, l_x_nds_device_type, SSM_UPNP_DEVICE_TYPE_SIZE - 1U);
                                                current_device_node->device_handle = f_SSM_Client_DeviceHandle;
                                                current_device_node->deviceAdv_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                                                current_device_node->expiry_time = (int16_t)discovery_msg->Expires;
                                                current_device_node->device_description = device_desc;
                                                /* Extract service information from device description XML*/
                                                current_device_node->service_count = 0U;
                                                current_device_node->property_list = NULL;

                                                SSM_UPNP_DBG_INFO(("Device information: deviceType is %s, friendlyName is %s, model_name is %s, UDN is %s",
                                                                             l_deviceType,
                                                                             current_device_node->friendly_name,
                                                                             modelName,
                                                                             UDN));

                                                f_SSM_Client_DeviceHandle++;
                                                status = SSM_UPNP_STATUS_OK;

                                                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_ClientDeviceProperty_Extract(device_desc, current_device_node)))
                                                {
                                                    status = SSM_UPNP_STATUS_ERROR;
                                                    SSM_UPNP_DBG_ERROR(("Failed to get device property information"));
                                                }
                                                else if( SYSTEM_STATUS_IS_OK(SSM_UPNP_ClientDeviceInfo_Extract(device_desc,
                                                                                                      (const DOMString)"URLBase",
                                                                                                      service_desc_path,
                                                                                (size_t)SSM_UPNP_SERVICE_DESC_URL_LEN - 1U )) )
                                                {
                                                    /* KW */
                                                     SSM_UPNP_DBG_INFO(("URLBase element found in device description XML, value = '%s'",service_desc_path));
                                                }
                                                else
                                                {
                                                    /* KW */
                                                    SSM_UPNP_DBG_INFO(("No URLBase element in device description XML, get device desc doc location"));
                                                }

                                                if (strlen(service_desc_path) == 0)
                                                {
                                                    SSM_UPNP_DBG_INFO(("URLBase empty: get device desc doc location"));
                                                    /*Get device description location URL base*/
                                                    if (SSM_UPNP_PRIV_ClientBaseURLGet(discovery_msg->Location,service_desc_path) != SSM_UPNP_STATUS_OK)
                                                    {
                                                        status = SSM_UPNP_STATUS_ERROR;
                                                        SSM_UPNP_DBG_ERROR(("Failed to get baseURL"));
                                                    }
                                                    else
                                                    {
                                                        SSM_UPNP_DBG_INFO(("service_desc_path %s", service_desc_path));
                                                    }
                                                }

                                                if( status == SSM_UPNP_STATUS_OK )
                                                {
                                                    SSM_UPNP_StringCopy(current_device_node->baseURL, service_desc_path, (size_t)LINE_SIZE -1U);
                                                    f_SSM_UPNP_client->device_count++;
                                                }
                                            }
                                        }
                                    }
                                }
                                else
                                {
                                    status = SSM_UPNP_STATUS_OK;
                                    SSM_UPNP_DBG_INFO(("Service type %s is not monitored", service_type));
                                }
                            }
                            if( (status == SSM_UPNP_STATUS_OK) && (service_monitored == true) &&
                                (current_device_node != NULL) )  /* lint can't work out status ok means not null */
                            {
                                /*Add service entry if needed and download service description*/
                                status = SSM_UPNP_ClientAddService(MSearch,
                                                                   client_handle,
                                                                   i,
                                                                   current_device_node,
                                                                   discovery_msg,
                                                                   monitor_ex);
                                if (status != SSM_UPNP_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_ERROR(("Failed to add NO.%d service", i+1U));
                                }
                            }
                        }
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to get No.%d service information", i+1U));
                    }
                    i++;
                }

                if (current_device_node != NULL)
                {
                    SYSTEMUTIL_DLIST_ListNode_t serv_list_node = SYSTEMUTIL_DLIST_First(current_device_node->service_list);
                    /*Error occurred in adding services, so remove the device entry if clients do not know any of these services yet*/
                    if (status != SSM_UPNP_STATUS_OK)
                    {
                        if (new_device == true)
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to add device entry"));
                            (void)SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL);
                        }
                        /*If client do not know any of these services, we can safely remove the device entry*/
                        else
                        {
                            service_usage = 0U;
                            while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != serv_list_node)
                            {
                                SSM_UPNP_DListNode * list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(serv_list_node);
                                SSM_UPNP_Service * service = (SSM_UPNP_Service *) list_node_data->node_data;
                                serv_list_node = SYSTEMUTIL_DLIST_Next(current_device_node->service_list, serv_list_node);
                                if (SSM_UPNP_ClientVirClient_ServiceGetUse(service->service_handle,
                                                                                  &service_usage) != SSM_UPNP_STATUS_ERROR)
                                {
                                    if (service_usage > 0U)
                                    {
                                        break;
                                    }
                                }
                            }
                            /*Remove device if no service is known to client*/
                            if (service_usage == 0U)
                            {
                                (void)SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL);
                            }
                        }
                    }
                    /*Check if all services on this device are ready, i.e. all service description documents are available*/
                    else if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != serv_list_node)
                    {
                        while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != serv_list_node)
                        {
                            SSM_UPNP_DListNode * list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(serv_list_node);
                            SSM_UPNP_Service * service = (SSM_UPNP_Service *) list_node_data->node_data;
                            if (!service->service_ready)
                            {
                                break;
                            }
                            serv_list_node = SYSTEMUTIL_DLIST_Next(current_device_node->service_list, serv_list_node);
                        }
                        /*Device is ready to be notified to the monitored clients*/
                        if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == serv_list_node)
                        {
                            if (current_device_node->deviceAdv_alarm_handle == SYSTEMALARM_HANDLE_ILLEGAL)
                            {

                                /*Set device ALIVE alarm*/
                                aliveAlarm.is_absolute = false;
                                aliveAlarm.alarm_data.rel_info.callback = SSM_UPNP_ClientDeviceTimeout;
                                aliveAlarm.alarm_data.rel_info.is_repeating = false;
                                aliveAlarm.alarm_data.rel_info.timeout = ((uint32_t)discovery_msg->Expires+SSM_UPNP_DEVICE_ALIVE_TIMEOUT_MARGIN )*1000U;
                                aliveAlarm.alarm_data.rel_info.user_data = current_device_node->device_handle;

                                SSM_UPNP_DBG_INFO(("Set alarm (%d)ms for device advertisement message, device_uuid: %s",
                                                           aliveAlarm.alarm_data.rel_info.timeout, current_device_node->UDN));
                                if (SYSTEMALARM_Set(&aliveAlarm,&current_device_node->deviceAdv_alarm_handle) != SYSTEMALARM_STATUS_OK)
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("(0x%x) failed to set timeout for device alive event for device '%s'", current_device_node->device_handle, current_device_node->UDN));
                                }
                            }

                            /*All services are ready, so update client with service discovery*/
                            status = SSM_UPNP_ClientUpdateService(client_handle,current_device_node,NULL,
                                                                  SSM_UPNP_SERVICE_STATUS_ACTIVE,MSearch,device_desc);
                            if (status != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientUpdateService Failed"));
                            }
                        }
                    }
                    else{ /* no else */ }
                }

            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Error to get serviceType information from device description XML"));
        }

        if (serviceType_nodelist != NULL)
        {
            SYSTEMUTIL_XML_NodeList_free(serviceType_nodelist);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
}

static SYSTEM_STATUS SSM_UPNP_Client_CountStoredServices(uint32_t * count)
{

    SSM_UPNP_Device *current_device_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *p_node_data = NULL;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_CountStoredServices");

    if (NULL == count)
    {
        SSM_UPNP_DBG_ERROR(("Bad Parameter"));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        (*count) = 0U;
        dev_list_node = SYSTEMUTIL_DLIST_First(f_SSM_UPNP_client->device_list);

        while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
        {
            p_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
            current_device_node = (SSM_UPNP_Device *)p_node_data->node_data;

            (*count) += current_device_node->service_count;

            dev_list_node = SYSTEMUTIL_DLIST_Next(f_SSM_UPNP_client->device_list, dev_list_node);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

/* Download device or service description document if required */
static SYSTEM_STATUS SSM_UPNP_Client_DownloadDescDoc( char *desc_URL, SSM_UPNP_Client_Discovery *discovery_msg)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t download_index;
    bool embedded_device;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DownloadDescDoc");

    embedded_device = SSM_UPNP_ClientGetDownloadIndex(desc_URL, discovery_msg->DeviceId, &download_index);
    if (download_index == f_max_concurrent_downloads)
    {
        /*No free download slot, add to pending downloads list*/
        if (SSM_UPNP_ClientAddToPendingDownload(discovery_msg) < f_max_pending_downloads)
        {
            status = SSM_UPNP_STATUS_OK;
            SSM_UPNP_DBG_INFO(("Added description download(URL %s) to pending download list", desc_URL));
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to add description download to pending queue: %s pending list is full",desc_URL));
        }
    }
    else
    {
        /* To find the empty slot check for device id field to be 0 */
        if ((!embedded_device) && (f_SSM_UPNP_client->download_list[download_index].discovery_msg.DeviceId[0] == '\0'))
        {
            SSM_UPNP_ClientAddDownloadListener(download_index, discovery_msg->MSearch, discovery_msg->client_handle);

            /* Copy the discovery message data to the download list */
            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].discovery_msg.DeviceId, discovery_msg->DeviceId, (size_t)LINE_SIZE - 1U);
            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].discovery_msg.DeviceType, discovery_msg->DeviceType, (size_t)LINE_SIZE - 1U);
            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].discovery_msg.Location, discovery_msg->Location, (size_t)LINE_SIZE - 1U);
            f_SSM_UPNP_client->download_list[download_index].discovery_msg.client_handle = discovery_msg->client_handle;
            f_SSM_UPNP_client->download_list[download_index].discovery_msg.MSearch = discovery_msg->MSearch;
            f_SSM_UPNP_client->download_list[download_index].discovery_msg.Expires = discovery_msg->Expires;

            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].url, desc_URL, (size_t)LINE_SIZE - 1U);

            /*Download device description XML doc*/
            if (UpnpDownloadUrlItemAsync(desc_URL,
                    g_SSM_UPNP_download_ctx,
                    SSM_UPNP_Client_DiscoveryDownloadAsync_cb,
                    &(f_SSM_UPNP_client->download_list[download_index])) != UPNP_E_SUCCESS)
            {
                SSM_UPNP_DBG_ERROR(("Failed to download description for device %s URL: %s", discovery_msg->DeviceId, desc_URL));
                SSM_UPNP_ClientFreeDownloadInstance(desc_URL);
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("Downloading description: device uuid %s type %s URL %s",
                        discovery_msg->DeviceId,
                        discovery_msg->DeviceType,
                        desc_URL));
            }
        }
        /* In case of embedded device, add new download entry which listeners to same device URL downloading*/
        else if (embedded_device)
        {
            /* Copy the discovery message data to the download list */
            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].discovery_msg.DeviceId, discovery_msg->DeviceId, (size_t)LINE_SIZE - 1U);
            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].discovery_msg.DeviceType, discovery_msg->DeviceType, (size_t)LINE_SIZE - 1U);
            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].discovery_msg.Location, discovery_msg->Location, (size_t)LINE_SIZE - 1U);
            f_SSM_UPNP_client->download_list[download_index].discovery_msg.client_handle = discovery_msg->client_handle;
            f_SSM_UPNP_client->download_list[download_index].discovery_msg.MSearch = discovery_msg->MSearch;
            f_SSM_UPNP_client->download_list[download_index].discovery_msg.Expires = discovery_msg->Expires;

            SSM_UPNP_StringCopy(f_SSM_UPNP_client->download_list[download_index].url, desc_URL, (size_t)LINE_SIZE - 1U);
            SSM_UPNP_ClientAddDownloadListener(download_index, discovery_msg->MSearch, discovery_msg->client_handle);
            status = SSM_UPNP_STATUS_OK;
        }
        /*An existing download matches the attempted download URL, so add the download listener*/
        else
        {
            SSM_UPNP_ClientAddDownloadListener(download_index, discovery_msg->MSearch, discovery_msg->client_handle);
            status = SSM_UPNP_STATUS_OK;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Internal function to process device discovery message(i.e. UPnP ALIVE/MSearch event)
   @param[in] discovery_msg Discovery message, e.g.UPnP ALIVE event or MSearch response event
   @param[in] pending_download Flag indicates if the discovery event is pulled out from pending download list
    Ignore this argument if MSearch flag set to false.
*/
static SYSTEM_STATUS SSM_UPNP_ClientDiscoveryMsgProcess(SSM_UPNP_Client_Discovery *discovery_msg,
                                                               bool pending_download)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_Device *current_device_node = NULL;
    SYSTEMALARM_ALARM_INFO aliveAlarm;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node;
    bool l_device_list_is_full = false;
    bool download_desc = false;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDiscoveryMsgProcess");

    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,discovery_msg,
                                          SSM_UPNP_FindListNode_DeviceByDiscoveryMsg);
    /*Device is not new*/
    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
    {
        SSM_UPNP_DListNode * list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
        current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;
        /*Reset device advertisement alarm if this is an ALIVE message, no need to reset the alarm if the event is from pending download list*/
        if ((discovery_msg->MSearch == false) && (pending_download == false))
        {
            /*Client already knows this device, check alive alarm is timeout. If not, cancel the alarm and reset it.*/
            if (current_device_node->deviceAdv_alarm_handle != SYSTEMALARM_HANDLE_ILLEGAL)
            {
                if (SYSTEMALARM_Cancel(current_device_node->deviceAdv_alarm_handle) == SYSTEMALARM_STATUS_FAILED)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to cancel alarm for device %s",current_device_node->UDN));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Reset device advertisement alarm for device %s",current_device_node->UDN));
                    current_device_node->deviceAdv_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                    /*Reset the alarm*/
                    aliveAlarm.is_absolute = false;
                    aliveAlarm.alarm_data.rel_info.callback = SSM_UPNP_ClientDeviceTimeout;
                    aliveAlarm.alarm_data.rel_info.is_repeating = false;
                    aliveAlarm.alarm_data.rel_info.timeout = ((uint32_t)discovery_msg->Expires+SSM_UPNP_DEVICE_ADVERT_TIMEOUT_MARGIN)*1000U;
                    aliveAlarm.alarm_data.rel_info.user_data = current_device_node->device_handle;

                    if (SYSTEMALARM_Set(&aliveAlarm,&current_device_node->deviceAdv_alarm_handle) != SYSTEMALARM_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("(0x%x) failed to set timeout for device alive event %s", current_device_node->device_handle, current_device_node->UDN));
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_OK;
                        SSM_UPNP_DBG_INFO(("Successfully reset device advertisement alarm, device uuid: %s", discovery_msg->DeviceId));
                    }
                }

            }
        }
        else
        {
            status = SSM_UPNP_STATUS_OK;
        }

        /*If device description is available, go through the document to make sure all monitored service entries are added/downloaded.
                If device description is not available:
                    In case of MSearch response, we need to download a copy of device description.
                    In case of ALIVE event, ignoring this event*/
        if ((status == SSM_UPNP_STATUS_OK) &&
            (discovery_msg->client_handle != SSM_UPNP_CLIENT_HANDLE_INVALID))
        {
            if (current_device_node->device_description != NULL)
            {
                SSM_UPNP_ClientDownloadProcessFn(discovery_msg->MSearch,
                                                 discovery_msg->client_handle,
                                                 discovery_msg,
                                                 current_device_node->device_description,
                                                 NULL);
            }
            else if (discovery_msg->MSearch)
            {
                if (current_device_node->device_description == NULL)
                {
                    download_desc = true;
                    SSM_UPNP_DBG_INFO(("Trying to download the description document deviceId %s", discovery_msg->DeviceId));
                }
            }
            else
            {
                /*Ignore this ALIVE event*/
            }
        }
    }

    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_IsFull(f_SSM_UPNP_client->device_list, &l_device_list_is_full))
    {
        SSM_UPNP_DBG_ERROR(("Failed to check device list"));
    }
    else if (l_device_list_is_full)
    {
        SSM_UPNP_DBG_WARN(("Device List is full, ignoring the device %s", discovery_msg->DeviceId));
        status = SSM_UPNP_STATUS_OK;
    }
    else
    {
        /*Device is new to SSM, download the description document*/
        SSM_UPNP_DBG_INFO(("Device %s is new, trying to download the description document from %s", discovery_msg->DeviceId, discovery_msg->Location));
        download_desc = true;
        status = SSM_UPNP_STATUS_OK;
    }

    if ((status == SSM_UPNP_STATUS_OK) && (download_desc))
    {
        status = SSM_UPNP_Client_DownloadDescDoc(discovery_msg->Location, discovery_msg);
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Remove download listener
   @param[in] client_handle Virtual client the download listener to be removed.
*/
static void SSM_UPNP_ClientRemoveDownloadListener(SSM_UPNP_ClientHdl client_handle)
{
    uint32_t i = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientRemoveDownloadListener");

    while(i < f_max_concurrent_downloads)
    {
        uint32_t j = 0U;
        while (j <= g_max_client_count)
        {
            if (f_SSM_UPNP_client->download_list[i].p_processing[j].handle == client_handle)
            {
                f_SSM_UPNP_client->download_list[i].p_processing[j].handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
                f_SSM_UPNP_client->download_list[i].p_processing[j].p_fn = NULL;
                break;
            }
            j++;
        }
        i++;
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}

/**@brief Remove download instance by URL
   @param[in] url URL to be downloaded
*/
static void SSM_UPNP_ClientFreeDownloadInstance(char *url)
{
    uint32_t i = 0U, j = 0U;
    SSM_UPNP_Client_Download *download_details = NULL;
    char l_url[LINE_SIZE] = "";
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientFreeDownloadInstance");

    if( (url != NULL) && *url )
    {
        SSM_UPNP_StringCopy(l_url, url, (size_t)LINE_SIZE-1U);
        for(i =0U; i < f_max_concurrent_downloads; i++)
        {
            download_details = &f_SSM_UPNP_client->download_list[i];

            if (strcmp(download_details->url, l_url) == 0)
            {
                SSM_UPNP_DBG_INFO(("Freeing download index %d : %s : %s",
                                                        i, download_details->url, l_url));
                /*Initialise discovery message variables*/
                SSM_UPNP_ResetDiscoveryMsg ( &download_details->discovery_msg );                

                download_details->url[0U] = '\0';
                j = 0U;
                while(j <= g_max_client_count)
                {
                    download_details->p_processing[j].handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
                    download_details->p_processing[j].p_fn = NULL;
                    j++;
                }
            }
        }
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Null URL"));
    }

    url = url;
    SSM_UPNP_DBG_FN_EXIT(0);
}

/**@brief Add client as download listener
   @param[in] download_index Download index
   @param[in] MSearch MSearch flag
   @param[in] client_handle Client handle to ba added as download listener
*/
static void SSM_UPNP_ClientAddDownloadListener(uint32_t download_index,
                                                      bool MSearch,
                                                      SSM_UPNP_ClientHdl client_handle)
{
    uint32_t i = 0U, free_index = 0U;
    SSM_UPNP_Client_Discovery *l_discovery_msg = NULL;
    SSM_UPNP_Client_DownloadProcessFn p_Fn = NULL;
    bool free_found = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientAddDownloadListener");

    while(i <= g_max_client_count)
    {
        if ((f_SSM_UPNP_client->download_list[download_index].p_processing[i].handle == SSM_UPNP_CLIENT_HANDLE_INVALID) &&
            (free_found == false))
        {
            free_found = true;
            free_index = i;
        }

        if ((f_SSM_UPNP_client->download_list[download_index].p_processing[i].handle != SSM_UPNP_CLIENT_HANDLE_INVALID)&&
            (f_SSM_UPNP_client->download_list[download_index].p_processing[i].handle == client_handle))
        {
            /* The discovery data is stored as 1st element in download */
            l_discovery_msg = (SSM_UPNP_Client_Discovery *)(&f_SSM_UPNP_client->download_list[download_index]);

            if (l_discovery_msg->MSearch == MSearch)
            {
                /*No need to add new listener as we already have processing entry for the same discovery event type*/
                break;
            }
        }
        i++;
    }

    if ((i > g_max_client_count) && (free_found == true))
    {
        f_SSM_UPNP_client->download_list[download_index].p_processing[free_index].handle = client_handle;

        if (MSearch == true)
        {
            p_Fn = SSM_UPNP_ClientMSearchDownloadProcess;
        }
        else
        {
            p_Fn = SSM_UPNP_ClientALIVEDownloadProcess;
        }
        f_SSM_UPNP_client->download_list[download_index].p_processing[free_index].p_fn = p_Fn;
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}

/*Free device description if all clients register service through SSM_UPNP_Client_MonitorServicesEx - WP790*/
static void SSM_UPNP_ClientDiscoveryDeviceDescFree(SSM_UPNP_Device *device_node)
{
    SYSTEMUTIL_DLIST_ListNode_t serv_list_node = SYSTEMUTIL_DLIST_First(device_node->service_list);
    bool empty = false;
    bool free_xml = true;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_ClientDiscoveryDeviceDescFree");

    /*Free device description if all clients register service through SSM_UPNP_Client_MonitorServicesEx - WP790*/
    if (device_node->device_description != NULL)
    {
        serv_list_node = SYSTEMUTIL_DLIST_First(device_node->service_list);

        while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != serv_list_node)
        {
            SSM_UPNP_DListNode * list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(serv_list_node);
            SSM_UPNP_Service * service = (SSM_UPNP_Service *) list_node_data->node_data;

            if (!service->service_ready)
            {
                /* Service is not ready yet - service information has not been fully retrieved,
                e.g. service description document download has not returned*/
                free_xml = false;
            }
            else if ((service->service_ready) && (service->service_description))
            {
                /* Service description document is available - client register service through SSM_UPNP_Client_MonitorServices.
                So we DO need to keep copy of device description*/
                free_xml = false;
            }
            else
            {
                /*Service is ready*/
            }

            if (!free_xml)
            {
                break;
            }
            serv_list_node = SYSTEMUTIL_DLIST_Next(device_node->service_list, serv_list_node);
        }

        if(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(device_node->service_list, &empty)))
        {
            if ((!empty) && (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == serv_list_node))
            {
                SSM_UPNP_DBG_INFO(("Freeing device(handle 0x%x) description document 0x%x", device_node->device_handle, device_node->device_description));
                (void)SYSTEMUTIL_XML_Document_free(device_node->device_description);
                device_node->device_description = NULL;
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}

static void *SSM_UPNP_ClientThread(void *handle)
{
    SSM_UPNP_Client_ActionComplete *action_payload;
    SSM_UPNP_Client_DownloadResponse downloadAsync_response;
    SSM_UPNP_ClientHdl virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
    SSM_UPNP_Client_TimeoutEvent timeout_data;
    void            *payload = NULL;
    SSM_UPNP_Client_Discovery *discovery_msg = NULL;
    uint32_t virtual_client_index = 0U;
    SSM_UPNP_Device *current_device_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t dev_list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_node_data = NULL;
    uint32_t i, j = 0U;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event = 0U;
    size_t payloadsize = 0U;
#else
    uint32_t event = 0U;
    uint32_t payloadsize = 0U;
#endif /*ENABLE_LP64_SUPPORT*/

    DIAG_DECLARE_FUNCTION("SSM_UPNP_ClientThread");

    if(NULL == (payload = MEMMAN_API_AllocStaticAlignP(gpSSM_UPNP_MemoryPoolHandle, SYSTEMITC_API_MAX_PAYLOAD_SIZE, SSM_UPNP_PAYLOAD_WORD_ALIGNED)))
    {
        SSM_UPNP_DBG_ERROR(("Unable to allocate memory for payload"));
    }
    else
    {
        /*Allocate memory for UPnP status listeners*/
        SSM_UPNP_listener = (SSM_UPNP_Listener *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, f_max_upnp_listeners, sizeof(SSM_UPNP_Listener));

        if(SSM_UPNP_listener == NULL)
        {
            SSM_UPNP_DBG_ERROR(("Failed to allocate memory for SSM UPNP status listener structure"));
        }
        else
        {
            /* Initialise the virtual client list */
            for(i=0U; i<f_max_upnp_listeners; i++)
            {
                SSM_UPNP_listener[i].listener_handle = SSM_UPNP_LISTENER_HDL_INVALID;
                SSM_UPNP_listener[i].listener_ex = true;
                SSM_UPNP_listener[i].upnp_status = SSM_UPNP_STATUS_UNDEF;
            }

            /* Allocate memory for client data structure */
            f_SSM_UPNP_client = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Client));

            if(f_SSM_UPNP_client != NULL)
            {
                if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&f_SSM_UPNP_client->device_list, g_SSM_UPNP_ctx, g_max_client_count * f_max_services_per_client)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to create device list"));
                }
                else
                {
                    f_SSM_UPNP_client->device_count = 0U;
                    f_SSM_UPNP_client->virtual_client_count = 0U;
                    f_SSM_UPNP_client->rescan_flag = false;
                    f_SSM_UPNP_client->current_rescan_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
                    f_SSM_UPNP_client->ssm_upnp_client_enable = false;
                    f_SSM_UPNP_client->msearch_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                    f_SSM_UPNP_client->virtual_client_list = NULL;

                    if(NULL == (f_SSM_UPNP_client->virtual_client_list = (SSM_UPNP_VirtualClient *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_max_client_count, sizeof(SSM_UPNP_VirtualClient))))
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for virtual client list"));
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Memory allocated for virtual client list successfully"));

                        /* Initialise the virtual client list */
                        for(i=0U; i<g_max_client_count; i++)
                        {
                            f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle = SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID;
                            f_SSM_UPNP_client->virtual_client_list[i].service_monitor_list = NULL;
                            f_SSM_UPNP_client->virtual_client_list[i].service_list = NULL;
                            f_SSM_UPNP_client->virtual_client_list[i].virtual_client_enable = false;
                            f_SSM_UPNP_client->virtual_client_list[i].msearch_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                            f_SSM_UPNP_client->virtual_client_list[i].num_cached_services = 0U;
                            f_SSM_UPNP_client->virtual_client_list[i].action_invoke_timeout = SSM_UPNP_CLIENT_TIMEOUT_INVALID;
                        }

                        f_max_xml_doc_count = g_max_client_count * f_max_services_per_client;
                        f_SSM_UPNP_client->download_list = NULL;
                        f_SSM_UPNP_client->pending_download_list = NULL;
                    }

                    /* Allocate memory for download data structure */
                    if (NULL == (f_SSM_UPNP_client->download_list = (SSM_UPNP_Client_Download*)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, f_max_concurrent_downloads, sizeof(SSM_UPNP_Client_Download))))
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for download list"));
                    }
                    else if (NULL == (f_SSM_UPNP_client->pending_download_list = (SSM_UPNP_Client_Discovery *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, f_max_pending_downloads, sizeof(SSM_UPNP_Client_Discovery))))
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for download list"));
                    }
                    else
                    {
                        f_SSM_UPNPClientThread_Running = true;

                        /* Initialise download data structure */
                        i = 0U;
                        while( (i<f_max_concurrent_downloads) && (f_SSM_UPNPClientThread_Running == true))
                        {
                            SSM_UPNP_ResetDiscoveryMsg ( &f_SSM_UPNP_client->download_list[i].discovery_msg );

                            f_SSM_UPNP_client->download_list[i].url[0U] = '\0';
                            f_SSM_UPNP_client->download_list[i].p_processing = NULL;

                            /* Allocate memory for download processing data structure */
                            if (NULL == (f_SSM_UPNP_client->download_list[i].p_processing = (SSM_UPNP_Client_DownloadProcessing*)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_max_client_count+1U, sizeof(SSM_UPNP_Client_DownloadProcessing))))
                            {
                                f_SSM_UPNPClientThread_Running = false;
                                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for download list"));
                            }
                            else
                            {
                                /* Initialise download processing data structure */
                                for(j = 0U; j <= g_max_client_count; j++)
                                {
                                    f_SSM_UPNP_client->download_list[i].p_processing[j].handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
                                    f_SSM_UPNP_client->download_list[i].p_processing[j].p_fn = NULL;
                                }
                            }
                            i++;
                        }

                        if (f_SSM_UPNPClientThread_Running == true)
                        {
                            /* Initialise pending download list */
                            for (j = 0U; j < f_max_pending_downloads; j++)
                            {
                                SSM_UPNP_ResetDiscoveryMsg ( &f_SSM_UPNP_client->pending_download_list[j] );
                            }
                        }
                    }
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for SSM UPNP client structure"));
            }

            while(f_SSM_UPNPClientThread_Running == true)
            {
                /* Waiting for an event posted into the ITC queue */
                if(SYSTEMITC_API_PendEvent(fpSSM_UPNPClient_Queue, SYSTEMITC_API_PEND_FOREVER) != SYSTEMITC_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Error in SYSTEMITC_API_PendEvent"));
                    break;
                }

                /* Read message from queue */
                payloadsize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;

                if(SYSTEMITC_API_ReadEvent(fpSSM_UPNPClient_Queue, &event, payload, &payloadsize) != SYSTEMITC_OK)
                {
                    SSM_UPNP_DBG_INFO(("Message receive failed"));
                }
                else if(payloadsize != sizeof(SSM_UPNP_ClientEvent_Payload))
                {
                    SSM_UPNP_DBG_ERROR(("invalid ITC payload received!"));
                }
                else
                {
                    SSM_UPNP_ClientEvent_Payload *p_event = payload;

                    /* Now got a message, do something with it */
                    SSM_UPNP_DBG_INFO(("Message received OK event id %d",event));

                    switch(event)
                    {
                        case SSM_UPNP_CLIENT_EVENT_UPNP_START :
                        {
                            SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                            status = SSM_UPNP_Client_DoUpnpStart(g_SSM_UPNP_hostIP);

                            UpdateCallListeners();

                            POST_MSG_COMPLETE(p_event, status)
                        } break;


                        case SSM_UPNP_CLIENT_EVENT_UPNP_STOP :
                        {
                            SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                            dev_list_node = SYSTEMUTIL_DLIST_First(f_SSM_UPNP_client->device_list);

                            while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
                            {
                                list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                                current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;

                                dev_list_node = SYSTEMUTIL_DLIST_Next(f_SSM_UPNP_client->device_list, dev_list_node);

                                SSM_UPNP_DBG_INFO(("Removing device %s in the list", current_device_node->UDN));

                                if(SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL) != SSM_UPNP_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_ERROR(("Failed to remove device %s", current_device_node->UDN));
                                    status = SSM_UPNP_STATUS_ERROR;
                                }
                            }

                            status = SSM_UPNP_Client_DoUpnpStop();

                            UpdateCallListeners();

                            POST_MSG_COMPLETE(p_event, status)
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_SET_CLIENT_STRING_PROPERTY:
                        {
                            SSM_UPNP_Client_DoSetClientStringProperty(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_SET_CLIENT_LANG_PROPERTY:
                        {
                            SSM_UPNP_Client_DoSetClientLangProperty(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_UPNP_ENABLE :
                        {
                            SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                            status = SSM_UPNP_Client_DoUpnpEnable();

                            UpdateCallListeners();

                            POST_MSG_COMPLETE(p_event, status)

                        } break;

                        case SSM_UPNP_CLIENT_EVENT_UPNP_DISABLE :
                        {
                            SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                            SSM_UPNP_PRIV_UpdateDisableInProgress(&f_SSM_UPNP_ClientMessages, true);
                            status = SSM_UPNP_Client_DoUpnpDisable();

                            if(SSM_UPNP_ClientDisable() != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to disable virtual clients"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }

                            UpdateCallListeners();

                            POST_MSG_COMPLETE(p_event, status)
                            SSM_UPNP_PRIV_UpdateDisableInProgress(&f_SSM_UPNP_ClientMessages, false);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_ADD :
                        {
                            uint32_t listener_index;
                            SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

                            /*If listener count has reached max number of listeners, SSM should reject any registration request then*/
                            for(listener_index = 0U; listener_index < f_max_upnp_listeners; listener_index++)
                            {
                                if(SSM_UPNP_listener[listener_index].listener_handle == SSM_UPNP_LISTENER_HDL_INVALID)
                                {
                                    SSM_UPNP_listener[listener_index].listener_handle = listener_index;
                                    *p_event->event_data.listener_add.listener_handle = listener_index;
                                    SSM_UPNP_listener[listener_index].upnp_status = p_event->event_data.listener_add.upnp_status;
                                    SSM_UPNP_listener[listener_index].listener_ex = p_event->event_data.listener_add.listener_ex;

                                    if(SSM_UPNP_listener[listener_index].listener_ex == true)
                                    {
                                        SSM_UPNP_listener[listener_index].callback_tag.callback_ex = p_event->event_data.listener_add.callback_tag.callback_ex;
                                        SSM_UPNP_listener[listener_index].user_tag = p_event->event_data.listener_add.user_tag;
                                    }
                                    else
                                    {
                                        SSM_UPNP_listener[listener_index].callback_tag.callback = p_event->event_data.listener_add.callback_tag.callback;
                                    }

                                    status = SSM_UPNP_STATUS_OK;
                                    SSM_UPNP_DBG_INFO(("Successfully register UPnP listener %d", listener_index));
                                    break;
                                }
                            }

                            POST_MSG_COMPLETE(p_event, status)

                        } break;

                        case SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_DEL :
                        {
                            uint32_t listener_index;
                            SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

                            for(listener_index = 0U; listener_index < f_max_upnp_listeners; listener_index++)
                            {
                                /*Find out the listener from local UPnP listener array*/
                                if(SSM_UPNP_listener[listener_index].listener_handle == p_event->event_data.listener_handle)
                                {
                                    SSM_UPNP_listener[listener_index].listener_handle = SSM_UPNP_LISTENER_HDL_INVALID;

                                    if(SSM_UPNP_listener[listener_index].listener_ex == true)
                                    {
                                        SSM_UPNP_listener[listener_index].callback_tag.callback_ex = NULL;
                                        SSM_UPNP_listener[listener_index].user_tag = 0U;
                                    }
                                    else
                                    {
                                        SSM_UPNP_listener[listener_index].callback_tag.callback = NULL;
                                    }

                                    SSM_UPNP_listener[listener_index].listener_ex = true;
                                    SSM_UPNP_listener[listener_index].upnp_status = SSM_UPNP_STATUS_UNDEF;
                                    status = SSM_UPNP_STATUS_OK;
                                    SSM_UPNP_DBG_INFO(("Unregister UPnP listener %d", p_event->event_data.listener_handle));
                                    break;
                                }
                            }

                            POST_MSG_COMPLETE(p_event, status)
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_UPNP_LISTENER_UPDATE :
                        {
                            SSM_UPNP_CallListenerCallback(&SSM_UPNP_listener[p_event->event_data.listener_handle], g_SSM_UPNP_Status, true);

                        } break;

                        case SSM_UPNP_CLIENT_EVENT_CREATE:
                        {
                            SSM_UPNP_Client_DoCreate(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_DESTROY:
                        {
                            SSM_UPNP_Client_DoDestroy(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_ENABLE:
                        {
                            SSM_UPNP_Client_DoEnable(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_DISABLE:
                        {
                            SSM_UPNP_Client_DoDisable(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_GET_LAST_UPNP_EXCEPTION:
                        {
                            SSM_UPNP_Client_DoGetLastUpnpException(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_RESCAN_SERVICES:
                        {
                            SSM_UPNP_Client_DoRescanServices(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_MONITOR_SERVICES:
                        {
                            SSM_UPNP_Client_DoMonitorServices(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_DISCOVER_DEVICES:
                        {
                            SSM_UPNP_Client_DoDiscoverVendorDevices(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_DISCARD_SERVICE:
                        {
                            SSM_UPNP_Client_DoDiscardService(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_INVOKE_ACTION:
                        {
                            SSM_UPNP_Client_DoInvokeAction(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_SUBSCRIBE:
                        {
                            SSM_UPNP_Client_DoSubscribeServiceEvents(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_UNSUBSCRIBE:
                        {
                            SSM_UPNP_Client_DoUnSubscribeServiceEvents(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_SET_ACTION_TIMEOUT:
                        {
                            SSM_UPNP_Client_DoSetActionTimeout(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_GET_SERVICE_IP:
                        {
                            SSM_UPNP_Client_DoGetServiceIp(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_GET_DESC_DOC:
                        {
                            SSM_UPNP_Client_DoGetDescDoc(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_GET_MAC_ADDRESS:
                        {
                            SSM_UPNP_Client_DoGetMacAddress(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_RELEASE_XML:
                        {
                            SSM_UPNP_Client_DoXMLRelease(p_event);
                        } break;

                        case SSM_UPNP_CLIENT_EVENT_ALIVE:
                        {
                            char device_type[SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN] = "";/*Device type without version information*/
                            char device_version[SSM_UPNP_CLIENT_DEVICE_VERSION_MAX];
                            int num_dev_monitored = 0;

                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_ALIVE"));

                            if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                            {
                                /*Get the payload data*/
                                discovery_msg = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.discovery_msg;

                                if (discovery_msg != NULL)
                                {
                                    /* If the client is disabled we don't want to process this message */
                                    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == false)
                                    {
                                        SSM_UPNP_DBG_INFO(("Discarding the ALIVE event - UPNP client is not enabled"));
                                    }
                                    else if (SSM_UPNP_ClientDeviceTypeCheck(discovery_msg->DeviceType,
                                                                              false,
                                                                              virtual_client_handle,
                                                                              &num_dev_monitored,
                                                                              device_type,
                                                                              device_version) == SSM_UPNP_STATUS_ERROR)
                                    {
                                        SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientDeviceTypeCheck failed"));
                                    }
                                    /* SSM Client is interested in this new device */
                                    else if (num_dev_monitored > 0)
                                    {
                                        if (SSM_UPNP_ClientDiscoveryMsgProcess(discovery_msg,
                                                                                      false) != SSM_UPNP_STATUS_OK)
                                        {
                                           SSM_UPNP_DBG_ERROR(("Failed to process ALIVE event"));
                                        }


                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("Discarding the ALIVE event"));
                                    }
                                    (void) SSM_UPNP_FreeSemControlledMem(&f_SSM_UPNP_ClientMessages, discovery_msg);                                    
                                }

                                /* Now unlock the mutex */
                                if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex)!= SYSTEMUTIL_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_ERROR(("Failed to unlock client mutex"));
                                }
                            }
                            else
                            {
                                SSM_UPNP_DBG_WARN(("Discarding as ALIVE event is null"));
                            }
#ifdef SSM_COMPONENT_TEST
                            SSM_UPNP_DBG_INFO(("Post semaphore to sync up alive event with test code"));
                            (void)sem_post(&g_SSM_UPNP_test_event_alive_bye_bye_sem);
#endif
                            break;
                        }

                        case SSM_UPNP_CLIENT_EVENT_BYEBYE:
                        {
                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_BYEBYE"));
                            /* Lock mutex */
                            if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                            {
                                /*Get the payload data*/
                                discovery_msg = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.discovery_msg;

                                if (discovery_msg != NULL)
                                {
                                    /*Find out this device from device list*/
                                    dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,discovery_msg,
                                                                          SSM_UPNP_FindListNode_DeviceByDiscoveryMsg);
                                    if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
                                    {
                                        list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                                        current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;
                                        SSM_UPNP_DBG_INFO(("Updating SSM's clients that device is not available"));

                                        /*Remove device from device list maintained by SSM*/
                                        SSM_UPNP_DBG_INFO(("Removing device from list"));
                                        if (SSM_UPNP_ClientRemoveDevice(discovery_msg->DeviceId, NULL) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to remove device %s", discovery_msg->DeviceId));
                                        }
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_WARN(("Can not find device in the list, deviceID %s, device type %s", discovery_msg->DeviceId, discovery_msg->DeviceType));
                                    }
                                    /* Free the discovery message */
                                    if (SSM_UPNP_FreeSemControlledMem(&f_SSM_UPNP_ClientMessages,discovery_msg) != SSM_UPNP_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_ERROR(("unable to free the discovery message, pool handle %d", gpSSM_UPNP_MemoryPoolHandle));
                                    }
                                }
                                else
                                {
                                    SSM_UPNP_DBG_WARN(("Discarding as BYEBYE event is null"));
                                }
#ifdef SSM_COMPONENT_TEST
                                SSM_UPNP_DBG_INFO(("Post semaphore to sync up alive event with test code"));
                                (void)sem_post(&g_SSM_UPNP_test_event_alive_bye_bye_sem);
#endif
                                (void)SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex);
                            }
                            break;
                        }

                        case SSM_UPNP_CLIENT_EVENT_SEARCH_RESULT:
                        {
                            char device_type[SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN] = "";/*Device type without version information*/
                            char device_version[SSM_UPNP_CLIENT_DEVICE_VERSION_MAX];
                            int num_dev_monitored = 0;

                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_SEARCH_RESULT"));
                            /* Lock mutex */
                            if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                            {
                                /*Get the payload data*/
                                virtual_client_handle = ((SSM_UPNP_ClientEvent_Payload *)payload)->virtual_client_handle;

                                /*Get the payload data*/
                                discovery_msg = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.discovery_msg;

                                if (discovery_msg == NULL)
                                {
                                    SSM_UPNP_DBG_WARN(("Discarding SEARCH RESULT as event is null"));
                                }
                                /* If the client is disabled we don't want to process this message */
                                else if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == false)
                                {
                                    SSM_UPNP_DBG_WARN(("Discarding SEARCH RESULT event - UPNP client is not enabled"));
                                }
                                else
                                {
                                    /* Get virtual client index */
                                    virtual_client_index = 0U;
                                    (void) SSM_UPNP_ClientVirClient_GetNext(virtual_client_handle, &virtual_client_index);
                                    while (virtual_client_index < g_max_client_count)
                                    {
                                        /* First check if this was a vendor device search */
                                        if (f_SSM_UPNP_client->virtual_client_list[virtual_client_index].vendor_device_cb != NULL)
                                        {
                                            SSM_UPNP_ClientVendorDeviceStruct device;
                                            char *str_p;
                                            char *str_p2;

                                            SSM_UPNP_DBG_INFO(("We have a vendor device response %s, location %s", discovery_msg->DeviceId, discovery_msg->Location));

                                            device.expire = (uint32_t)discovery_msg->Expires;
                                            (void)memset(device.ip_address, '\0', SSM_UPNP_IP_ADDR_LEN);

                                            str_p = strstr(discovery_msg->Location, "//");

                                            if (str_p != NULL)
                                            {
                                                str_p += 2;

                                                SSM_UPNP_StringCopy(device.ip_address, str_p, (size_t)SSM_UPNP_IP_ADDR_LEN - 1U);

                                                str_p2 = strstr(device.ip_address, ":");

                                                if (str_p2 == NULL)
                                                {
                                                    str_p2 = strstr(device.ip_address, "/");
                                                }

                                                if (str_p2 != NULL)
                                                {
                                                    /* str_p2 points to end of ip address in device.ip_address, there's always
                                                       1 char left due to its max length SSM_UPNP_IP_ADDR_LEN and the actual ip address only needs 15 chars */
                                                    *str_p2 = '\0';

                                                    SSM_UPNP_Client_CallVendorDevCallback(&f_SSM_UPNP_client->virtual_client_list[virtual_client_index], &device);
                                                }
                                            }
                                        }
                                        virtual_client_index++;
                                        (void) SSM_UPNP_ClientVirClient_GetNext(virtual_client_handle, &virtual_client_index);
                                    }

                                    if (SSM_UPNP_ClientDeviceTypeCheck(discovery_msg->DeviceType,
                                                                              true,
                                                                              discovery_msg->client_handle,
                                                                              &num_dev_monitored,
                                                                              device_type,
                                                                              device_version) != SSM_UPNP_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientDeviceTypeCheck failed"));
                                    }
                                    /* SSM Client is interested in this new device */
                                    else if (num_dev_monitored > 0)
                                    {
                                        if (SSM_UPNP_ClientDiscoveryMsgProcess(discovery_msg,
                                                                                      false) != SSM_UPNP_STATUS_OK)
                                        {
                                           SSM_UPNP_DBG_ERROR(("Failed to process SEARCH RESULT event"));
                                        }
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("Discarding the SEARCH_RESULT event"));
                                    }
                                }

                                (void) SSM_UPNP_FreeSemControlledMem(&f_SSM_UPNP_ClientMessages, discovery_msg);                                
                                /* Now unlock the mutex */
                                if(SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex)!= SYSTEMUTIL_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_ERROR(("Failed to unlock client mutex"));
                                }
                            }

                            break;
                        }

                        case SSM_UPNP_CLIENT_EVENT_ACTION_COMPLETE:
                        {
                            /* Lock mutex */
                            if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                            {
                                SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_ACTION_COMPLETE"));

                                /*Get the payload data*/
                                action_payload = &(((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.action_complete);

                                if(action_payload != NULL)
                                {
                                    SSM_UPNP_ClientActionResult_Process(SSM_UPNP_PTR_TO_INT(action_payload->action_event),
                                                                        (int32_t)action_payload->ErrCode,
                                                                        action_payload->ActionResult);

                                    /* Free the action request (it is not used)*/
                                    SSM_UPNP_DBG_INFO(("Passing ActionResult 0x%x, ActionRequest 0x%x", action_payload->ActionResult, action_payload->ActionRequest));

                                    if (action_payload->ActionRequest != NULL)
                                    {
                                        (void)SYSTEMUTIL_XML_Document_free(action_payload->ActionRequest);
                                        action_payload->ActionRequest = NULL;
                                    }
                                }
                                else
                                {
                                    (void)sem_post(&g_SSM_UPNP_event_sem);
                                    SSM_UPNP_DBG_ERROR(("NULL action payload passed!"));
                                }

                                (void)SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex);
                            }

                            break;
                        }


                        case SSM_UPNP_CLIENT_EVENT_DEVICE_TIMEOUT:
                        {
                            /* Lock mutex */
                            if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                            {
                                SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_DEVICE_TIMEOUT"));
                                /*Get the payload data*/
                                timeout_data.handle = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.timeout_event.handle;

                                dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                                                      SSM_UPNP_INT_TO_PTR(timeout_data.handle),
                                                                      SSM_UPNP_FindListNode_DeviceByHandle);

                                if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
                                {
                                    list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                                    current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;

                                    SSM_UPNP_DBG_ERROR(("Removing device '%s' due to timeout on alive events", current_device_node->UDN));

                                    /*Delete alarm handle*/
                                    current_device_node->deviceAdv_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;

                                    /*Remove device from the list*/
                                    if(SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL) != SSM_UPNP_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_ERROR(("Failed to remove device %s", current_device_node->UDN));
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("Device advertisement timeout, removed from the list"));
                                    }
                                }

                                (void)SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex);
                            }
                            break;
                        }

                        case SSM_UPNP_CLIENT_EVENT_SUBSCRIBE_EVENT:
                        {
                            uint32_t num_variables = 0U, z = 0U;
                            SSM_UPNP_Service_Subscription *subscription_node = NULL;
                            SSM_UPNP_Service *service_node;
                            SSM_UPNP_Client_StateVarEvent *state_var_event = NULL;

                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_SUBSCRIBE_EVENT"));

                            /* Lock mutex */
                            if(SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                            {
                                /* Get the payload data */
                                state_var_event = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.state_var_event;

                                if(state_var_event != NULL)
                                {
                                    /* Find out the service node */
                                    SSM_UPNP_Device * notused_device_node;
                                    SSM_UPNP_DBG_INFO(("Finding service node by SID"));
                                    subscription_node = SSM_UPNP_ClientSID_Find(state_var_event->subs_id, &service_node,&notused_device_node);


                                    if(subscription_node != NULL)
                                    {
                                        /*Process eventing message*/
                                        if(SSM_UPNP_ClientEventing_Process( state_var_event->changed_variables,
                                                                            &num_variables) != SSM_UPNP_STATUS_ERROR)
                                        {
                                            /*Send out eventing message to SSM Client*/
                                            SSM_UPNP_DBG_INFO(("Sending eventing message to SSM Client,service handle: %d, servict_type: %s,num_variable: %d",
                                                               subscription_node->service_handle,
                                                               subscription_node->service_type,
                                                               num_variables));

                                            /*Send eventing message to all subscribed client*/
                                            for(i = 0U; i < service_node->subscription_count; i++)
                                            {
                                                for(j = 0U; j < g_max_client_count; j++)
                                                {
                                                    if((f_SSM_UPNP_client->virtual_client_list[j].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID) &&
                                                       (f_SSM_UPNP_client->virtual_client_list[j].virtual_client_enable == true))
                                                    {
                                                        if(f_SSM_UPNP_client->virtual_client_list[j].service_list != NULL)
                                                        {
                                                            for(z = 0U; z < f_max_services_per_client; z++)
                                                            {
                                                                if(f_SSM_UPNP_client->virtual_client_list[j].service_list[z].service_handle == service_node->service_handle)
                                                                {
                                                                    if(f_SSM_UPNP_client->virtual_client_list[j].service_list[z].callback != NULL)
                                                                    {
                                                                        SSM_UPNP_Client_CallEventCallback( f_SSM_UPNP_client->virtual_client_list[j].virtual_client_handle,
                                                                                                           subscription_node->service_handle,
                                                                                                           &f_SSM_UPNP_client->virtual_client_list[j].service_list[z],
                                                                                                           state_var_event->changed_variables,
                                                                                                           (size_t) num_variables);
                                                                    }
                                                                    else
                                                                    {
                                                                        SSM_UPNP_DBG_WARN(("Event Subscription callback is null for client_index %u handle %u",
                                                                                             j, f_SSM_UPNP_client->virtual_client_list[j].virtual_client_handle));
                                                                    }
                                                                    break;
                                                                }
                                                            }
                                                        }
                                                        else
                                                        {
                                                            SSM_UPNP_DBG_ERROR(("virtual client element is null"));
                                                        }
                                                    }
                                                    else
                                                    {
                                                        SSM_UPNP_DBG_INFO(("No need to send eventing message to SSM Client as UPnP client is disabled or invalid client handle"));
                                                    }
                                                }
                                            }
                                        }
                                        else
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to process eventing message"));
                                        }
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_ERROR(("Invalid SID: %s", state_var_event->subs_id));
                                    }

                                    /* Free the state variable string */
                                    if(state_var_event->changed_variables != NULL)
                                    {
                                        SYSTEMUTIL_XML_FreeDOMString(state_var_event->changed_variables, g_SSM_UPNP_xml_ctx);
                                    }

                                    /* Free the allocated memory for this event */
                                    (void) SSM_UPNP_FreeSemControlledMem(&f_SSM_UPNP_ClientMessages, state_var_event);
                                    (void)SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex);
                                }
                                else
                                {
                                    SSM_UPNP_DBG_ERROR(("NULL state variable event pointer passed"));
                                }

                                SSM_UPNP_DBG_INFO(("Post event completed semaphore"));

                                (void)sem_post(&g_SSM_UPNP_event_sem);

                                (void)SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex);
                            }

                            break;
                        }

                        case SSM_UPNP_CLIENT_EVENT_DESC_DOWNLOAD_EVENT:
                        {
                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_DESC_DOWNLOAD_EVENT"));

                            downloadAsync_response = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.downloadAsync_response;

                            if(SSM_UPNP_Client_DownloadAsyncResponse(downloadAsync_response) != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to process UPnP async download response"));
                            }

                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle,downloadAsync_response.description_msg);

                            break;
                        }

                        case SSM_UPNP_CLIENT_EVENT_STOP:
                        {
                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_STOP"));

                            f_SSM_UPNPClientThread_Running = false;

                            break;
                        }

                        case SSM_UPNP_CLIENT_EVENT_DISCOVERY_DESC_DOWNLOAD_RESPONSE:
                        {
                            SSM_UPNP_Client_Download *download_data = NULL;
                            uint8_t *desc_buffer = NULL;
                            SSM_UPNP_Service *current_service_node = NULL;
                            bool service_valid = false;
                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_DISCOVERY_DESC_DOWNLOAD_RESPONSE"));

                            /* Lock mutex */
                            if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_Client_mutex) == SYSTEMUTIL_STATUS_OK)
                            {
                                /* Get the payload data */
                                download_data = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.discovery_download_msg.download_data;
                                desc_buffer = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.discovery_download_msg.buffer;

                                if(download_data == NULL)
                                {
                                    SSM_UPNP_DBG_INFO(("Null download data"));
                                }
                                else
                                {
                                    /*Get download data*/
                                    if (download_data->discovery_msg.DeviceId[0] == '\0')
                                    {
                                        SSM_UPNP_DBG_INFO(("Discovery message null"));
                                    }
                                    else
                                    {
                                        discovery_msg = (SSM_UPNP_Client_Discovery *)download_data;
                                        dev_list_node = SYSTEMUTIL_DLIST_Find(f_SSM_UPNP_client->device_list,
                                                                              discovery_msg,
                                                                              SSM_UPNP_FindListNode_DeviceByDiscoveryMsg);
                                        if(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
                                        {
                                            SYSTEMUTIL_DLIST_ListNode_t serv_list_node;
                                            list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                                            current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;

                                            if (current_device_node->device_description)
                                            {
                                                /*Find service entry*/
                                                serv_list_node = SYSTEMUTIL_DLIST_First(current_device_node->service_list);
                                                while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != serv_list_node)
                                                {
                                                    list_node_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(serv_list_node);
                                                    current_service_node = (SSM_UPNP_Service *) list_node_data->node_data;
                                                    if (strcmp(current_service_node->serviceDesc_URL, download_data->url) == 0)
                                                    {
                                                        if (desc_buffer != NULL)
                                                        {
                                                            SSM_UPNP_DBG_INFO(("Service description download response: handle 0x%x type %s id %s url %s",
                                                                                      current_service_node->service_handle,
                                                                                      current_service_node->ServiceType,
                                                                                      current_service_node->ServiceId,
                                                                                      current_service_node->serviceDesc_URL));
                                                            /*Process to XML format*/
                                                            if (SYSTEMUTIL_XML_ParseBuffer(desc_buffer,
                                                                                           &current_service_node->service_description,
                                                                                           g_SSM_UPNP_xml_ctx) != SYSTEMUTIL_STATUS_OK)

                                                            {
                                                                SSM_UPNP_DBG_ERROR(("Failed to parse XML for '%s'",current_service_node->serviceDesc_URL));
                                                            }
                                                            /*Increase XML usage count*/
                                                            else if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_Client_PassXML(g_SSM_UPNP_xml_info, current_service_node->service_description)))
                                                            {
                                                                SSM_UPNP_DBG_ERROR(("Failed to add XML"));
                                                                (void)SYSTEMUTIL_XML_Document_free(current_service_node->service_description);
                                                                current_service_node->service_description = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
                                                            }
                                                            else
                                                            {
                                                                /* If the client is disabled we don't want to process this message */
                                                                if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == false)
                                                                {
                                                                    SSM_UPNP_DBG_WARN(("Discarding DOWNLOAD RESPONSE event - UPNP client is not enabled"));
                                                                }
                                                                else
                                                                {
                                                                    /*Service description responses back, this service is ready to be notified*/
                                                                    current_service_node->service_ready = true;

                                                                    /*Update service doc download listeners and check if remaining services on same device need to be downloaded*/
                                                                    for (i = 0U; i <= g_max_client_count; i++)
                                                                    {
                                                                        if ((download_data->p_processing[i].handle != SSM_UPNP_CLIENT_HANDLE_INVALID) &&
                                                                           (download_data->p_processing[i].p_fn != NULL))
                                                                        {
                                                                            download_data->p_processing[i].p_fn(download_data->p_processing[i].handle,
                                                                                                                (SSM_UPNP_Client_Discovery *)download_data,
                                                                                                                current_device_node->device_description,
                                                                                                                current_service_node);
                                                                            service_valid = true;
                                                                        }
                                                                    }
                                                                }
                                                                /*
                                                                 Service is not monitored any more....
                                                                 Once upon a time this could not happen since device and all services were downloaded before carrying on...
                                                                 If no client is interested we can remove the device
                                                                 Why here? if more services exist they may not get downloaded because we just failed to process this one
                                                                           which means update service won't get called and the device will just hang around
                                                                */
                                                                if (service_valid == false)
                                                                {
                                                                    SSM_UPNP_DBG_INFO(("Service %d not wanted", current_service_node->service_handle));
                                                                    if (SSM_UPNP_ClientDestroyService(current_service_node->service_handle) != SSM_UPNP_STATUS_OK)
                                                                    {
                                                                        SSM_UPNP_DBG_ERROR(("Failed to remove service %d", current_service_node->service_handle));
                                                                    }
                                                                    else
                                                                    {
                                                                        SSM_UPNP_DBG_INFO(("Removing device with UDN '%s' with %d services", current_device_node->UDN,
                                                                                                                                  current_device_node->service_count));
                                                                        if (SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL) != SSM_UPNP_STATUS_OK)
                                                                        {
                                                                            SSM_UPNP_DBG_ERROR(("Failed to remove device with UDN '%s'", current_device_node->UDN));
                                                                        }
                                                                    }
                                                                }
                                                            }

                                                        }
                                                        else
                                                        {
                                                            SSM_UPNP_DBG_ERROR(("Failed to download service(handle 0x%x) description: type %s, id %s, url ='%s'",
                                                                                        current_service_node->service_handle,
                                                                                        current_service_node->ServiceType,
                                                                                        current_service_node->ServiceId,
                                                                                        current_service_node->serviceDesc_URL));

                                                            /*Remove device from the list*/
                                                            if (SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL) != SSM_UPNP_STATUS_OK)
                                                            {
                                                                SSM_UPNP_DBG_ERROR(("Failed to remove device with UDN '%s'", current_device_node->UDN));
                                                            }
                                                        }
                                                        break;
                                                    }
                                                    serv_list_node = SYSTEMUTIL_DLIST_Next(current_device_node->service_list, serv_list_node);
                                                }
                                            }
                                            else if (desc_buffer != NULL)
                                            {
                                                /*Process downloaded device description document*/
                                                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_ClientDeviceDescProcess(download_data,desc_buffer)))
                                                {
                                                    SSM_UPNP_DBG_ERROR(("Failed to process downloaded device(uuid: %s) description document",
                                                                                discovery_msg->DeviceId));
                                                }
                                                desc_buffer = NULL;
                                            }
                                            else
                                            {
                                                /* Do nothing */
                                                SSM_UPNP_DBG_ERROR(("Device description buffer is NULL: uuid %s type %s", current_device_node->UDN, current_device_node->device_type));
                                            }
                                        }
                                        else
                                        {
                                            /*Downloaded URL does not match the device URL in discovery event, so this is an service download response.
                                                                As the device entry is not exists anymore, we have to discard the downloaded doc*/
                                            if (strcmp(discovery_msg->Location, download_data->url) != 0)
                                            {
                                                SSM_UPNP_DBG_INFO(("Downloaded service description from URL %s, discard the document as service entry is not available anymore",
                                                                          download_data->url));
                                            }
                                            /*Device entry is not exist, add the entry if necessary*/
                                            else if (desc_buffer != NULL)
                                            {
                                                /*Process downloaded device description document*/
                                                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_ClientDeviceDescProcess(download_data,desc_buffer)))
                                                {
                                                    SSM_UPNP_DBG_ERROR(("Failed to process downloaded device(uuid: %s) description document",
                                                                                discovery_msg->DeviceId));
                                                }
                                                desc_buffer = NULL;
                                            }
                                            else{ /* no else */ }
                                        }
                                    }
                                    /* We're now done with this download instance */
                                    SSM_UPNP_ClientFreeDownloadInstance(download_data->url);

                                    /*Free downloaded description buffer*/
                                    if (desc_buffer != NULL)
                                    {
                                        (void)g_SSM_UPNP_download_ctx->freeFn(desc_buffer);
                                    }

                                }
                                /*Pull out the first instance of pending download list */
                                SSM_UPNP_ClientProcessPendingDownload();
                                (void)SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_Client_mutex);
                            }
                            break;
                        }
                        case SSM_UPNP_CLIENT_EVENT_AUTORENEWAL_FAILED:
                        {
                            SSM_UPNP_Client_AutoRenewal_Fail* faildata = ((SSM_UPNP_ClientEvent_Payload *)payload)->event_data.autorenewal_fail;
                            SYSTEM_STATUS stat = SSM_STATUS_OK;
                            SSM_UPNP_Service * service_node;
                            SSM_UPNP_Device * device_node;
                            SSM_UPNP_Service_Subscription *current_subscription;

                            SSM_UPNP_DBG_INFO(("SSM_UPNP_CLIENT_EVENT_AUTORENEWAL_FAILED errcode %d subscription %s",
                                                                                faildata->ErrCode,faildata->subs_id));

                            current_subscription = SSM_UPNP_ClientSID_Find(faildata->subs_id, &service_node, &device_node);

                            if( current_subscription == NULL )
                            {
                                SSM_UPNP_DBG_INFO(("Ignoring unknown subscription"));
                            }
                            else
                            {
                                stat = SSM_UPNP_CLIENT_EventAutorenewalFailed_Internal(service_node, device_node, faildata->ErrCode, faildata->subs_id);
                            }

                            (void) SSM_UPNP_FreeSemControlledMem(&f_SSM_UPNP_ClientMessages, faildata);
                            break;
                        }
                        case SSM_UPNP_CLIENT_EVENT_UPNP_ADVERTISE:
                        {
                            SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
                            status = SSM_UPNP_Client_DoUpnpAdvertise();
                            POST_MSG_COMPLETE(p_event, status)
                            break;
                        }

                        default:
                            SSM_UPNP_DBG_WARN(("Unknown event"));
                            break;
                    }
                }
            }
        }

        if(f_SSM_UPNP_client != NULL)
        {
            if(f_SSM_UPNP_client->virtual_client_list != NULL)
            {
                /*Remove all virtual clients in the list*/
                for(i = 0U; i < g_max_client_count; i++)
                {
                    if(f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle != SSM_UPNP_VIRTUAL_CLIENT_HDL_INVALID)
                    {
                        if(SSM_UPNP_ClientRemove(f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle) != SSM_UPNP_STATUS_OK)
                        {
                            SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientRemove() failed: client %d", f_SSM_UPNP_client->virtual_client_list[i].virtual_client_handle));
                        }
                    }
                }
            }

            dev_list_node = SYSTEMUTIL_DLIST_First(f_SSM_UPNP_client->device_list);

            while(SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != dev_list_node)
            {
                list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(dev_list_node);
                current_device_node = (SSM_UPNP_Device *) list_node_data->node_data;

                dev_list_node = SYSTEMUTIL_DLIST_Next(f_SSM_UPNP_client->device_list, dev_list_node);

                if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_ClientRemoveDevice(current_device_node->UDN, NULL)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to remove device '%s'", current_device_node->UDN));
                }
            }

            if(!SYSTEM_STATUS_IS_OK(SSM_UPNP_DestroyList(f_SSM_UPNP_client->device_list)))
            {
                SSM_UPNP_DBG_ERROR(("Failed to destroy device list"));
            }


            if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true)
            {
                /*Unregister UPnP client*/
                if(SSM_UPNP_ClientUnRegister(f_SSM_UPNP_client->upnp_client_handle)!= SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to unregister Upnp client %d", f_SSM_UPNP_client->upnp_client_handle));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Unregistered UPnP client"));
                }
            }

            if(NULL != f_SSM_UPNP_client->virtual_client_list)
            {
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, f_SSM_UPNP_client->virtual_client_list);
            }

            /*Free download data*/
            if (NULL != f_SSM_UPNP_client->download_list)
            {
                for(i = 0U; i < f_max_concurrent_downloads; i++)
                {
                    if (NULL != f_SSM_UPNP_client->download_list[i].p_processing)
                    {
                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, f_SSM_UPNP_client->download_list[i].p_processing);
                    }
                }
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, f_SSM_UPNP_client->download_list);
            }

            /*Free pending download list*/
            if (NULL != f_SSM_UPNP_client->pending_download_list)
            {
                /* Free the array of pending downloads */
                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, f_SSM_UPNP_client->pending_download_list);
            }

            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, f_SSM_UPNP_client);
            f_SSM_UPNP_client = NULL;
        }

        /*Remove all UPnP listeners*/
        if(NULL != SSM_UPNP_listener)
        {
            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, SSM_UPNP_listener);
            SSM_UPNP_listener = NULL;
        }

        SSM_UPNP_DBG_INFO(("About to free the payload"));

        /* Free the payload */
        if(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, payload) != MEMMAN_API_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to free the payload, pool handle %d", gpSSM_UPNP_MemoryPoolHandle));
        }

    }

    handle = handle;

    SSM_UPNP_DBG_FN_EXIT(0);
    return NULL;
}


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
SYSTEM_STATUS SSM_UPNP_PostMsgToClientQueue(SSM_UPNP_ClientEvent_Payload *p_payload, uint32_t event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    sem_t completion_sem;
    /* addresses of the above stack variables in the payload is frowned upon by Klokwork
       because this code stops until completion it is ok
       because this func is called from multiple threads this is the lesser of 2 evils
       static vars cannot be used and mallocing things would be silly */
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_PostMsgToClientQueue");

    p_payload->p_completion_sem = NULL;

    if(p_payload->post_on_completion == true)
    {
        if(-1 != sem_init(&completion_sem, 0, 0U))
        {
            p_payload->p_completion_sem = &completion_sem;
        }
    }

    p_payload->result = &status;


#ifdef ENABLE_LP64_SUPPORT
    if(SYSTEMITC_OK == SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                               (uintptr_t)event,
                                               p_payload,
                                               sizeof(SSM_UPNP_ClientEvent_Payload)))
#else
    if(SYSTEMITC_OK == SYSTEMITC_API_PostEvent(fpSSM_UPNPClient_Queue,
                                               event,
                                               p_payload,
                                               sizeof(SSM_UPNP_ClientEvent_Payload)))
#endif
    {
        if(p_payload->post_on_completion == true)
        {
            if(NULL != p_payload->p_completion_sem)
            {
                SSM_UPNP_DBG_INFO(("Pending on response to event 0x%x",event));
                (void) sem_wait(&completion_sem);
                /* Status will have now been updated by the ITC handler */
                (void) sem_destroy(&completion_sem);
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to create semaphore for request - may cause timing issue..."));
            }
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
    }

    p_payload->p_completion_sem = NULL;
    p_payload->result = NULL;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Go through the Listeners and update with the new status
  * @param[in] new status
  */
static void UpdateCallListeners(void)
{
    /* f_SSM_UPNP_Client_state contains the current state       (in a format including init)
     * g_SSM_UPNP_Status       contains the last reported state (in a different format, for the API)
     */
    uint32_t new_upnp_status = 0U;
    uint32_t i = 0U;

    SSM_UPNP_DBG_FN_ENTRY("UpdateCallListeners");

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED))
    {
        new_upnp_status |= SSM_UPNP_STATUS_ENABLED;
    }

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED))
    {
        new_upnp_status |= SSM_UPNP_STATUS_STARTED;
    }

    SSM_UPNP_DBG_INFO(("UPnP status old: 0x%x current: 0x%x", g_SSM_UPNP_Status, new_upnp_status));

    if (new_upnp_status != g_SSM_UPNP_Status)
    {
        for (i=0U; i < f_max_upnp_listeners; i++)
        {
            if (SSM_UPNP_listener[i].listener_handle != SSM_UPNP_LISTENER_HDL_INVALID)
            {
                SSM_UPNP_CallListenerCallback(&SSM_UPNP_listener[i], new_upnp_status, false);
            }
        }

        g_SSM_UPNP_Status = new_upnp_status;
        SSM_UPNP_DBG_INFO(("UPnP status updated to 0x%x", g_SSM_UPNP_Status));
    }

    SSM_UPNP_DBG_FN_EXIT(0);
}

/** @brief try to subscribe after SID failure
    possible reason for failure: invalid SID, device has cleared his SID cache.
*/
static bool SSM_UPNP_Client_ResubscribeAfterFailure(Upnp_SID SID)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_Resubscribe");

    /*Re-subscribe only if SSM is enabled*/
    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED) == true)
    {
        SSM_UPNP_Device * notused_device_node;
        SSM_UPNP_Service * service_node;
        SSM_UPNP_Service_Subscription *current_subscription = NULL;
        int l_upnp_status = UPNP_E_SUCCESS;

        current_subscription = SSM_UPNP_ClientSID_Find(SID, &service_node, &notused_device_node);
        if( (current_subscription != NULL) &&
            (service_node != NULL) )
        {
            /*Set as invalid*/
            *current_subscription->SID = '\0';

            SSM_UPNP_DBG_INFO(("Calling UpnpSubscribe on '%s'", service_node->EventURL));
            l_upnp_status = UpnpSubscribe( f_SSM_UPNP_client->upnp_client_handle,
                                           service_node->EventURL,
                                           &current_subscription->timeout,
                                           current_subscription->SID);

            if(l_upnp_status != UPNP_E_SUCCESS)
            {
               SSM_UPNP_DBG_ERROR(("UpnpSubscribe() failed %d on '%s', free this subscription node", l_upnp_status, service_node->EventURL));

               /*Free this subscription node*/
               if(SSM_UPNP_ClientSubscription_Remove(current_subscription->service_handle,
                                                     SID) != SSM_UPNP_STATUS_OK)
               {
                    SSM_UPNP_DBG_ERROR(("SSM_UPNP_ClientSubscription_Remove failed"));
               }
            }
            else
            {
                SSM_UPNP_DBG_INFO(("Successfully send subscription request, service handle: %d, service_type: %s SID: %s timeout:%d",
                                    current_subscription->service_handle,
                                    current_subscription->service_type,
                                    current_subscription->SID,
                                    current_subscription->timeout));
                status = SSM_UPNP_STATUS_OK;
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Could not find service with SID='%s'",SID));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief process the failure of the renewal of the subscription
    possible reason for failures:
    - device left the network (socket errors)
    - invalid SID
*/
static SYSTEM_STATUS SSM_UPNP_CLIENT_EventAutorenewalFailed_Internal(SSM_UPNP_Service * service_node, SSM_UPNP_Device * device_node, int32_t error_code, Upnp_SID sid)
{
     SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

     SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_CLIENT_EventAutorenewalFailed_Internal");

     SSM_UPNP_DBG_INFO(("errcode %d service 0x%x device 0x%x", error_code, service_node->service_handle, device_node->device_handle));

     if( (UPNP_E_SOCKET_CONNECT == error_code) ||
         (UPNP_E_SOCKET_WRITE   == error_code) ||
         (UPNP_E_SOCKET_READ    == error_code) ||
         (UPNP_E_BAD_HTTPMSG   == error_code) ||
         (UPNP_E_SOCKET_ERROR   == error_code)||
         (UPNP_E_TIMEDOUT       == error_code) )
     {
         SSM_UPNP_DBG_INFO(("Removing device %s", device_node->UDN));
         status = SSM_UPNP_ClientRemoveDevice(device_node->UDN, NULL);

         if(status != SSM_STATUS_OK)
         {
             SSM_UPNP_DBG_WARN(("Failed to remove service %d or device %s", service_node->service_handle,device_node->UDN));
         }
     }
     else
     {
         status = SSM_UPNP_Client_ResubscribeAfterFailure(sid);
         if (status != SSM_UPNP_STATUS_OK)
         {
             /* Call the error callback for each client */
             SSM_UPNP_Client_CallErrorCallbacks(service_node, error_code);
         }
     }

     service_node = service_node;

     SSM_UPNP_DBG_FN_EXIT(status);
     return status;

}



/** @brief Calls the UPNP listener callback directly or via IPC
  * @param[in] listener Callback to be called with parameters
  * @param[in] new_status New UPnP status
  * @param[in] update_listener Set to true if it is called during listener registering, false in any other cases.
  * @return SSM_UPNP_STATUS_OK or SSM_UPNP_STATUS_ERROR
  *
  */
static void SSM_UPNP_CallListenerCallback(const SSM_UPNP_Listener *listener, SSM_UPNP_STATUS new_status, bool update_listener)
{
    uint32_t status_change;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_CallListenerCallback");

    if(update_listener == true)
    {
        status_change = g_SSM_UPNP_Status | new_status;
    }
    else
    {
        status_change = g_SSM_UPNP_Status ^ new_status;
    }

    if(listener->upnp_status & status_change)
    {
        if(listener->listener_ex == false)
        {
            bool new_status_as_bool = SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED);
            listener->callback_tag.callback(listener->listener_handle, new_status_as_bool);
        }
        else
        {
            listener->callback_tag.callback_ex(listener->listener_handle, new_status, listener->user_tag);
        }
    }

    update_listener = update_listener;

    SSM_UPNP_DBG_FN_EXIT(0);
}


/** @brief Given a DOM element, this routine searches for the first element
    named by the input string item, and returns its value as a string.
    The string is pointing into the xml structure.
    @param[in] element the document (or part of) to search the item
    @param[in] item the item to search for.
    @param[out] value the value of the item (can be NULL).
    @return true item exist, false item does not exist
  */
bool SSM_UPNP_GetFirstElementItemReferenced( SYSTEMUTIL_XML_Document_t element,
                                             const char *item, const char **value )
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;
    bool valueCorrect =  false;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_GetFirstElementItemReferenced");

    (*value) = NULL;

    nodeList = SYSTEMUTIL_XML_Document_getElementsByTagName( element, (const DOMString) item );

    if( nodeList == NULL )
    {
         valueCorrect =  false;
    }
    else if( ( tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, 0U ) ) == NULL )
    {
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        valueCorrect =  false;
    }
    else
    {
        textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );

        (*value) = (const char *)SYSTEMUTIL_XML_Node_getNodeValue( textNode ) ;

        SYSTEMUTIL_XML_NodeList_free( nodeList );
        valueCorrect =  true;
    }

    SSM_UPNP_DBG_FN_EXIT(valueCorrect);
    return valueCorrect;
}


/** @brief function to check if the UPnP stack is running
    @return true == running
  */
bool SSM_UPNP_CLIENT_IsUPnPRunning(void)
{
   return SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED);
}

/** @brief function to reset the discovery data */
static void SSM_UPNP_ResetDiscoveryMsg ( SSM_UPNP_Client_Discovery *discovery_data )
{
    memset( discovery_data, 0, sizeof(SSM_UPNP_Client_Discovery) );
    discovery_data->client_handle = SSM_UPNP_CLIENT_HANDLE_INVALID;
}

/** @brief Advertise the server side UPNP operations.
 *
 * Called in Client thread
 *
 *  @retval SSM_UPNP_STATUS_OK in case of success
 *  @retval SSM_UPNP_STATUS_ERROR in case of failure
 */
static SYSTEM_STATUS SSM_UPNP_Client_DoUpnpAdvertise(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DeviceEvent_Payload payload;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoUpnpAdvertise");

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_STARTED))
    {
        if(SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Client_state, SSM_UPNP_STATE_ENABLED))
        {
            status = SSM_UPNP_STATUS_OK;
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Incorrect state to Advertise UPNP 0x%x", f_SSM_UPNP_Client_state));
        }
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Incorrect state to Advertise UPNP 0x%x", f_SSM_UPNP_Client_state));
    }

    if(status == SSM_UPNP_STATUS_OK)
    {
        /* Enable the device second */
        payload.post_on_completion = false;
        status = SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_INTERFACE_ADVERTISE);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            SSM_UPNP_DBG_WARN(("Failed to Advertise UPnP device interface"));
        }
    }
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

