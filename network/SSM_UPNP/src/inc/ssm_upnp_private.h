/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:
    This module provides all the functions necessary for SSM Shared Planner
    common interface.

*************************************************************************/

#ifndef SSM_UPNP_PRIVATE_H
#define SSM_UPNP_PRIVATE_H

#include <semaphore.h>

#include <stdint.h>
#include "systemalarm.h"
#include "systemutil_dlist.h"
#include <upnp.h>
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"
#include "ssm_upnp_client.h"
#include "memman_api.h"

/*
 The following macros cause trouble in Klokwork until this is fixed by fair means or foul
 the equivalents will be used

#define SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE    SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE
#define SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE    SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE
#define SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE       SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE
#define SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE      SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE
#define SSM_SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE   SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE
#define SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE  SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE
*/

#define SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE   (NULL)
#define SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE   (NULL)
#define SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE      (NULL)
#define SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE     (NULL)
#define SSM_SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE  (NULL)
#define SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE (NULL)

/** @brief Defines the configuration filename */
#ifdef SSM_COMPONENT_TEST
    extern char* g_test_ssm_upnp_cfg;
    #define SSM_UPNP_CONFIG_FILENAME    g_test_ssm_upnp_cfg
#else
    #define SSM_UPNP_CONFIG_FILENAME    "ssm_upnp.cfg"
#endif

/** @brief Defines the maximum lenght for the pool name */
#define SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH            64U

/** @brief Defines the name for the configuration section in the config file */
#define SSM_MEMORY_POOL_SECTION_NAME                    "MEMORY_CONFIGURATION"

/** @brief Defines the name for the key for the pool name */
#define SSM_UPNP_MEMORY_POOL_SECTION_POOL_NAME_KEY      "POOL_NAME_SSM_UPNP"

/** @brief Defines the name for the key for the pool size */
#define SSM_UPNP_MEMORY_POOL_SECTION_POOL_SIZE_KEY      "POOL_SIZE_SSM_UPNP"

/** @brief Defines the name for the key for the pool flags */
#define SSM_UPNP_MEMORY_POOL_SECTION_POOL_FLAGS_KEY     "POOL_FLAGS_SSM_UPNP"

/** @brief Defines the name for the key for the pool name */
#define SSM_UPNP_XML_MEMORY_POOL_SECTION_POOL_NAME_KEY  "POOL_NAME_SSM_UPNP_XML"

/** @brief Defines the name for the key for the pool size */
#define SSM_UPNP_XML_MEMORY_POOL_SECTION_POOL_SIZE_KEY  "POOL_SIZE_SSM_UPNP_XML"

/** @brief Defines the name for the key for the pool flags */
#define SSM_UPNP_XML_MEMORY_POOL_SECTION_POOL_FLAGS_KEY "POOL_FLAGS_SSM_UPNP_XML"

/** @brief Defines the name for the key for the pool name */
#define SSM_UPNP_DOWNLOAD_MEMORY_POOL_SECTION_POOL_NAME_KEY  "POOL_NAME_SSM_UPNP_DOWNLOAD"

/** @brief Defines the name for the key for the pool size */
#define SSM_UPNP_DOWNLOAD_MEMORY_POOL_SECTION_POOL_SIZE_KEY  "POOL_SIZE_SSM_UPNP_DOWNLOAD"

/** @brief Defines the name for the key for the pool flags */
#define SSM_UPNP_DOWNLOAD_MEMORY_POOL_SECTION_POOL_FLAGS_KEY "POOL_FLAGS_SSM_UPNP_DOWNLOAD"

/** @brief Device description document URL*/
#define SSM_UPNP_DEVICE_DESC_URL_MAXLEN  180U

/** @brief Length of the service description URL */
#define SSM_UPNP_SERVICE_DESC_URL_LEN      256U

/** @brief Length of schema string. */
#define SSM_UPNP_DEVICE_SCHEMA_LEN      32U

    /** @brief Length ip address(string). */
#define SSM_UPNP_NETWORK_IPV4_ADDR_LEN 16U

    /** @brief Length of an mac address (string). */
#define SSM_UPNP_MAC_ADDR_LEN 13U

/** @brief ServiceId  length */
#define SSM_UPNP_SERVICE_ID_SIZE 90U

/** @brief Device type length*/
#define SSM_UPNP_DEVICE_TYPE_SIZE       128U

/** @brief Model description name string length*/
#define SSM_UPNP_SERVICE_DESC_NAME_MAXLEN    256U

    /** @brief Length of an UDN (string). */
#define SSM_UPNP_DEVICE_UDN_SIZE              42U

/** @brief Device friendly name string length*/
#define SSM_UPNP_DEVICE_FRIENDLYNAME_LEN   64U

/** @brief Device model name string length*/
#define SSM_UPNP_DEVICE_MODEL_NAME_LEN           32U

/** @brief Device model number string length*/
#define SSM_UPNP_DEVICE_MODEL_NUMBER_LEN        32U

/** @brief Device FEATURE LIST string length*/
#define SSM_UPNP_DEVICE_X_NDS_STB_FEATURE_LIST_LEN        256U

/** @brief Device smard card id length*/
#define SSM_UPNP_DEVICE_X_NDS_SC_ID_LEN 11U

/** @brief Device model description string length*/
#define SSM_UPNP_DEVICE_MODEL_DESC_LEN          256U

/** @brief Device manufacturer string length*/
#define SSM_UPNP_DEVICE_MANUFACTURER_LEN        64U

/** @brief Home network ID string length*/
#define SSM_UPNP_HOMENETWORK_ID_LEN             16U

/** @brief Maximum length of service variable name*/
#define SSM_UPNP_DEVICE_VAR_NAME_MAXLEN 32U

/** @brief Maximum action name length */
#define SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN 64U

/** @brief length of sendEvent flag on state variable*/
#define SSM_UPNP_STATE_VAR_SENDEVENTS_MAXLEN 4U

/** @brief length of service type length*/
#define SSM_UPNP_SERVICE_TYPE_SIZE      150U

/** @brief duration of an MSEARCH (alarm setting) */
#define SSM_UPNP_CLIENT_MSEARCH_EXPIRY         5U

/** @brief Length of the directory path where UPnP service description files are stored */
#define SSM_UPNP_DESC_ROOT_DIR_LEN        64U

 /** @brief size of the device error */
#define SSM_UPNP_DEVICE_ERR_STRING_SIZE     180U

/** @brief size of service description URL */
#define SSM_UPNP_CLIENT_SERVICE_DESC_URL_LEN        (512U)

/** @brief size of the device version string */
#define SSM_UPNP_CLIENT_DEVICE_VERSION_MAX          (64U)

/** @brief size of the X_DLNADOC string */
#define SSM_UPNP_CLIENT_DEVICE_DLNA_MAXLEN          (256U)

/** @brief size of the DLNA device class string (taken from X_DLNADOC) */
#define SSM_UPNP_CLIENT_DEVICE_DLNA_CLASS_MAXLEN    (20U)

/** @brief size of UPnP Subscription identifier SID */
#define SSM_UPNP_CLIENT_SID_MAXLEN                  (44U)

/** @brief size of an Msearch device string */
#define SSM_UPNP_SEARCH_STR_SIZE                     (180U)

/** @brief size of an DLNA version (taken from X_DLNADOC) */
#define SSM_UPNP_CLIENT_DEVICE_DLNA_VERSION_MAXLEN    (3U)

/** @brief size of an NDS CHIP ID, taken from UPnP device description */
#define SSM_UPNP_X_NDS_CHIP_ID_LEN                  ((uint32_t)32U)

/** @brief size of an NDS STBCAPABILITY taken from UPnP device description */
#define SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN         (256U)

/** @brief Device type length*/
#define SSM_UPNP_CLIENT_PROPERTY_MAXLEN             (128U)

/** @brief Device type length*/
#define SSM_UPNP_DEVICE_PROPERTY_MAXLEN             (128U)

/** @brief Device DRM Listening Port Number length*/
#define SSM_UPNP_DEVICE_X_NDS_PORTNUMBER_LEN             (256U)

/** @brief Device Identifier length*/
#define SSM_UPNP_DEVICE_X_NDS_DEVICE_IDENTIFIER_LEN              (36U)

/** @brief NDS Model Num length*/
#define SSM_UPNP_DEVICE_X_NDS_MODELNUM_LEN              (128U)

/** @brief Household Token length*/
#define SSM_UPNP_DEVICE_X_NDS_HOUSEHOLD_TOKEN_LEN              (128U)

#define SSM_UPNP_DEVICE_X_CISCO_DEVICE_ID_LEN           ((uint32_t)32U)
#define SSM_UPNP_DEVICE_VIDEOSCAPE_URL_LEN        (256U)

#define SSM_UPNP_DEVICE_X_NDS_HOUSEHOLD_ID_LEN (20U)

/** @brief To create an action handle from a client index, service index and incrementing uint16_t value  
           and extract the values */
#define SSM_UPNP_ACTION_HANDLE_CREATE(c,s,v)    (((c)<<24) + ((s)<<16) + (v))
#define SSM_UPNP_ACTION_HANDLE_CLIENT(hdl)      ((hdl)>>24)
#define SSM_UPNP_ACTION_HANDLE_SERVICE(hdl)     ((((hdl)<<8)>>24))
#define SSM_UPNP_ACTION_HANDLE_INVALID          0xffffffffU    /* invalid because not expecting 256 clients */

#define SSM_UPNP_SOAP_E_ACTION_FAILED_TEXT "Action failed"

/* @brief Global SSM_UPNP memory pool handle pointer */
extern MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_MemoryPoolHandle;

/** @brief Description document type */
typedef enum SSM_UPNP_DescType_Tag
{
    SSM_UPNP_DescTypeUndefined = 0,
    SSM_UPNP_DescTypeDevice,
    SSM_UPNP_DescTypeService,
    SSM_UPNP_DescType_LastValue
}SSM_UPNP_DescType;

/** @brief State variable data structure */
typedef struct SSM_UPNP_StateVar_Info_Tag
{
    char VariableName[SSM_UPNP_DEVICE_VAR_NAME_MAXLEN];
    bool sendEvents;
    char *VariableStrVal;
    SYSTEMUTIL_XML_Document_t state_var_xml;
} SSM_UPNP_StateVar_Info;

/** @brief Action data structure */
typedef struct SSM_UPNP_Service_Action_Tag
{
    char ActionName[SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN];
    SSM_UPNP_Service_Action_Sync_Callback_t action_sync_callback;
    SSM_UPNP_Service_Action_Async_Callback_t action_async_callback;
    uint32_t VariableCount;
} SSM_UPNP_Service_Action;

/** @brief Invoked action data structure */
typedef struct SSM_UPNP_Service_ActionInvoke_Tag
{
    SSM_UPNP_ClientHdl client_handle;
    char ActionName[SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN];
    uint32_t action_handle;
    SSM_UPNP_Client_Action_cb callback;
    char device_udn[SSM_UPNP_DEVICE_UDN_SIZE];
    char service_type[SSM_UPNP_SERVICE_TYPE_SIZE];
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_UserTag user_tag;
    void *cookie;
} SSM_UPNP_Service_ActionInvoke;

typedef struct SSM_UPNP_Service_ActionInvokeList_Tag
{
    SSM_UPNP_Service_ActionInvoke invoked_action;
    struct SSM_UPNP_Service_ActionInvokeList_Tag *next_node;
} SSM_UPNP_Service_ActionInvokeList;

/** @brief Subscription data structure */
typedef struct SSM_UPNP_Service_Subscription_Tag
{
    char service_type[SSM_UPNP_SERVICE_TYPE_SIZE];
    SSM_UPNP_ServiceHdl service_handle;
    Upnp_SID SID;
    SYSTEMALARM_ALARM_HANDLE alarm_handle;
    bool subscribe_success;
    int timeout;
} SSM_UPNP_Service_Subscription;

/** @brief Service data structure. This will be used by both device and client
  * interfaces, and both these interfaces fill up the details they need.
  */
typedef struct SSM_UPNP_Service_Tag
{
    uint32_t service_handle;
    uint8_t service_version;
    char ServiceId[SSM_UPNP_SERVICE_ID_SIZE];
    char ServiceType[SSM_UPNP_SERVICE_TYPE_SIZE];
    char serviceDesc_name[SSM_UPNP_SERVICE_DESC_NAME_MAXLEN];
    char serviceDesc_URL[SSM_UPNP_SERVICE_DESC_URL_LEN];
    SYSTEMUTIL_XML_Document_t service_description;
    char *EventURL;
    char *ControlURL;
    Upnp_SID SID;
    SYSTEMUTIL_DLIST_List_t state_var_list;
    SYSTEMUTIL_DLIST_List_t action_list;
    SSM_UPNP_Service_Subscription *subscription;
    uint32_t numAction;
    uint32_t subscription_count;
    char *desc_buffer;
    bool service_ready; /* True if all required service information has been captured*/
} SSM_UPNP_Service;

/** @brief Structure to store the virtual service information */
typedef struct SSM_UPNP_VirtualService_Tag
{
    SSM_UPNP_ServiceHdl service_handle;
} SSM_UPNP_VirtualService;

/** @brief Device property data*/
typedef struct SSM_UPNP_Device_Property_Tag
{
    SSM_UPNP_Device_PropertyType property;
    union
    {
        SYSTEMSTRING_Handle string_handle;
    }data_tag;
} SSM_UPNP_Device_Property;

/** @brief Device property list */
typedef struct SSM_UPNP_DevicePropertyList_Tag
{
    SYSTEMUTIL_DLIST_List_t stbCapabilityList; /*stbCapability list*/
} SSM_UPNP_DevicePropertyList;

/** @brief Device property list */
typedef struct SSM_UPNP_DeviceAddPropertyList_Tag
{
    SYSTEMSTRING_Handle appURLHeader; /*Application-URL header*/
} SSM_UPNP_DeviceAddnlPropertyList;

/** @brief Structure to store the virtual device information */
typedef struct SSM_UPNP_VirtualDevice_Tag
{
    SSM_UPNP_DeviceHdl device_handle;
    bool device_enabled;
    bool device_ready;
    uint32_t service_count;
    SSM_UPNP_VirtualService **service_list;
    SSM_UPNP_DevicePropertyList *property_list; /*Device property list*/
} SSM_UPNP_VirtualDevice;

/** @brief Device property data*/
typedef struct SSM_UPNP_Client_Device_Property_Tag
{
    union
    {
        char stbCapability[SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN];
    }data_tag;
} SSM_UPNP_Client_Device_Property;


/** @brief Structure to store the device information */
typedef struct SSM_UPNP_Device_Tag
{
    SSM_UPNP_DeviceType local_device_type;
    SSM_UPNP_DeviceHdl device_handle;
    int upnp_device_handle;
    SYSTEMALARM_ALARM_HANDLE deviceAdv_alarm_handle;
    int16_t expiry_time;
    char UDN[SSM_UPNP_DEVICE_UDN_SIZE];
    char device_type[SSM_UPNP_DEVICE_TYPE_SIZE];
    char friendly_name[SSM_UPNP_DEVICE_FRIENDLYNAME_LEN];
    uint32_t dev_ver;
    char home_network_id[SSM_UPNP_HOMENETWORK_ID_LEN];
    char device_desc_url[SSM_UPNP_DEVICE_DESC_URL_MAXLEN];
    char x_nds_device_type[SSM_UPNP_DEVICE_TYPE_SIZE];
    SYSTEMUTIL_XML_Document_t device_description;
    bool upnp_device_enable;
    uint32_t max_virtual_device_count;
    uint32_t max_services_per_vir_dev;
    uint32_t virtual_device_count;
    uint32_t virtual_device_enable_count;
    uint32_t virtual_device_ready_count;
    uint32_t max_service_count;
    uint32_t service_count;
    uint32_t expected_service_count;
    SYSTEMUTIL_THR_Mutex_t device_mutex;
    SSM_UPNP_VirtualDevice **virtual_device_list;
    SYSTEMUTIL_DLIST_List_t service_list;
    char *desc_buffer;
    char baseURL[LINE_SIZE];
    int last_upnp_error;
    SSM_UPNP_DevicePropertyList *property_list;
    SSM_UPNP_DeviceAddnlPropertyList addnl_property_list; /* Additional Device property list*/
} SSM_UPNP_Device;

/** @brief Data structure for storing the UPnP library start/stop listeners */
typedef struct SSM_UPNP_Listener_Tag
{
    SSM_UPNP_ListenerHdl listener_handle;       /*!< @brief Listener handle */
    bool listener_ex;                           /*!< @brief Flag indicates if the listener is registered through SSM_UPNP_RegisterUPnPListenerEx*/
    union
    {
        SSM_UPNP_StartStopCallback_t callback; /*!< @brief UPnP status listener callback, registered by SSM_UPNP_RegisterUPnPListener */
        SSM_UPNP_StatusCallback_t callback_ex; /*!< @brief UPnP status listener callback, registered by SSM_UPNP_RegisterUPnPListenerEx */
    }callback_tag;
    SSM_UPNP_STATUS upnp_status;               /*!< @brief Registered UPnP event */
    SSM_UPNP_UserTag user_tag;                 /*!< @brief User tag client registered */
} SSM_UPNP_Listener;


/** @brief Data structure IPC */
typedef struct SSM_IPC_CALL_TAG
{
    uint32_t requestID;
    sem_t callReturned;
    void * return_value;
    uint16_t return_length;
} SSM_IPC_CALL;



/** @brief Data structure Semaphore controlled memory */
typedef struct SSM_UPNP_SemControlledMem_Tag
{
    sem_t access_sem;           /*!< @brief counting semaphore for amount of concurrent slots */
    sem_t access_struct_sem;    /*!< @brief semaphore to update internal structure */
    uint32_t unit_size;         /*!< @brief allocated size */
    uint32_t num_units;         /*!< @brief amount of slots */
    uint8_t *memory;            /*!< @brief the allocated memory */
    bool *unit_used;            /*!< @brief indicator if the unit is being used (array of slots) */
    bool is_disable_in_progress;/*!< @brief the SSM UPNP disable in-progress state */
} SSM_UPNP_SemControlledMem;

#define POST_MSG_COMPLETE(p_event, status)          if (NULL != ((p_event)->p_completion_sem)) \
                                                    {\
                                                        *(p_event)->result = (status);\
                                                        (void)sem_post((p_event)->p_completion_sem);\
                                                    }


/** @brief Initialise diagnostics for the ssm server
  */
SYSTEM_STATUS SSM_UPNP_DiagInit(void);

/** @brief This function returns an SSM pool name and its size
  * @param[out] name SSM pool name read from the config file (can be NULL)
  * @param[in] name_key Memory pool name key in config file
  * @param[in] size_key Memory pool size key in config file
  * @param[in] flags_key Memory pool flags key in config file
  * @param[in] maxNameLength maximum length for the SSM pool name
  * @param[out] size SSM pool size in byte
  * @param[out] flags Memory pool flags
  * @return SSM_UPNP_STATUS_OK or SSM_UPNP_STATUS_ERROR
  */
SYSTEM_STATUS SSM_UPNP_ReadMemoryPoolConfiguration(const char *filename,
                                              char *name,
                                              const char* name_key,
                                              const char* size_key,
                                              const char* flags_key,
                                              uint32_t maxNameLength,
                                              uint32_t* size,
                                              uint32_t* flags);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ActionByName(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_StateVarByName(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceById(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceByHandle(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceByType(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceBySubscriptionAlarm(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceByTypeandID(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_ServiceBySubscriptionSID(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByServiceHandle(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByHandle(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByUDN(const void *data, const void *key);

/**  @brief SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t Search action name in the list.
     @param[in]  data   list node to be compared.
     @param[in]  key    user defined key to be used in comparison function :
                            action name.
     @return returns 0 when the list node data matches.
*/
int32_t SSM_UPNP_FindListNode_DeviceByDiscoveryMsg(const void *data, const void *key);


/**  @brief Create semaphore controlled memory
     @param[in]  pool The memory pool to allocate memory from.
     @param[in]  size The amount of bytes wanted for each item
     @param[in]  num  Amount of items wanted
     @param[out]  p_mem  the semaphore control structure

     @return returns #SSM_UPNP_STATUS_OK on success
*/
SYSTEM_STATUS SSM_UPNP_CreateSemControlledMemory(MEMMAN_API_MemoryPoolHandle *pool,
                                                 uint32_t size,
                                                 uint32_t num,
                                                 SSM_UPNP_SemControlledMem * p_mem);

/**  @brief Destroy the semaphore controlled memory
     @param[in]  pool The memory pool to allocate memory from.
     @param[in]  p_mem  the semaphore control structure

     @return returns #SSM_UPNP_STATUS_OK on success
*/
SYSTEM_STATUS SSM_UPNP_DestroySemControlledMemory(MEMMAN_API_MemoryPoolHandle *pool, SSM_UPNP_SemControlledMem * p_mem);

/** @brief Allocate memory only if semaphore wait is successful, thus limiting
    number of Device messages to MAX_CONCURRENT_CLIENT_MSG

     @param[in]  p_mem The control structure.
     @return The memory pointer
 */
void* SSM_UPNP_GetSemControlledMem (SSM_UPNP_SemControlledMem * p_mem);

/**  @brief Free and post semaphore
    number of Device messages to MAX_CONCURRENT_CLIENT_MSG

     @param[in]  p_mem The control structure.
     @param[in] item The data to be released.
     @return returns #SSM_UPNP_STATUS_OK on success
 */
SYSTEM_STATUS SSM_UPNP_FreeSemControlledMem (SSM_UPNP_SemControlledMem * p_mem, void *item);

/** @brief Append the source string to destination sting. The maximal length of
    the target string must be provided to eliminate the risk of memory
    overridden. The str_dst will end with '\0'.

    @param[in,out] str_dst          Destination string appended
    @param[in]     str_src          Source string to be copied
    @param[in]     str_dest_max_len Number of bytes of memory allocated to str_dst
  */
void SSM_UPNP_StringCat(char * str_dst, const char * str_src, size_t str_dest_max_len);

/** @brief Copy source string to target string. Target string is always be null-terminated
  *
  * @param[in,out] str_dst Destination string to be replaced (and allocated if needed)
  * @param[in]str_src Source string to be copied
  * @param[in]n Number of bytes to be copied
  * @return true == success
  */
bool SSM_UPNP_StringCopyAndAlloc(char ** str_dst,
                           const char * str_src,
                           size_t n);

/** @brief Copy source string to target string. Target string is always be null-terminated
  * Caller needs to make sure target string has the capacity of n characters, i.e. n should
  * not more than target_string_max_length - 1U.
  *
  * @param[in,out] str_dst Destination string to be replaced
  * @param[in]str_src Source string to be copied
  * @param[in]n Number of bytes to be copied
  */
void SSM_UPNP_StringCopy(char * str_dst,
                           const char * str_src,
                           size_t n);

/**@brief Function to retrieve the state.
   The actual states are bits in the variable
   @param[in] state The variable that contains the state.
   @param[in] flag_to_check The state (bit) to check.
   @return the state.
  */
bool SSM_UPNP_STATE_get_state(uint32_t const * state,  const uint32_t flag_to_check);

/**@brief Function to set the state.
   The actual states are bits in the variable.
   @param[in] state The variable that contains the state.
   @param[in] flag_to_check The state (bit) to set.
  */
void SSM_UPNP_STATE_set_state(uint32_t * state,  const uint32_t flag_to_check);

/**@brief Function to clear the state.
   The actual states are bits in the variable.
   @param[in] state The variable that contains the state.
   @param[in] flag_to_check The state (bit) to clear.
  */
void SSM_UPNP_STATE_clear_state(uint32_t * state,  const uint32_t flag_to_check);

/**@brief Function to calculate the memory requirements of SSM_UPNP
   @return amount of bytes needed.
  */
#ifdef ENABLE_LP64_SUPPORT  
size_t SSM_UPNP_DM_GetMemoryRequirements(void);
#else
uint32_t SSM_UPNP_DM_GetMemoryRequirements(void);
#endif
/**@brief Function to convert the upnp error into a system exception type
   @param[in] upnp_error The upnp error defined by the UPnP stack.
   @return system exception type
  */
SYSTEM_EXCEPTION_Type SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(int upnp_error);

/**@brief Function to check if the UUID contains the mac address & key of this instance
   @param[in] UUID the UUID of the detected device.
   @return true  the device is a local device
   @return false the device is a remote device (e.g. not running on the same box)
  */
bool SSM_UPNP_PRIV_IsLocalDevice(const char* UUID);

void SSM_UPNP_PRIV_UpdateDisableInProgress(SSM_UPNP_SemControlledMem *p_mem, bool disable_progress);

bool SSM_UPNP_PRIV_IsDisableInProgress(SSM_UPNP_SemControlledMem *p_mem);

/* @brief SSM UPNP context */
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_ctx;

extern char g_SSM_UPNP_hostIP[];


extern SYSTEMUTIL_DLIST_List_t g_SSM_UPNP_xml_info;


#endif /* SSM_UPNP_PRIVATE_H */
