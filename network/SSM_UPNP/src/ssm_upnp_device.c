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

    Description:
    This module has the SSM UPNP device implementation.

*************************************************************************/

/* WARN  : all xml parsing errors, eventing not done,...
 * ERROR : all system errors: mutexes, semphores, memory allocation
 */


#include "ssm_upnp_debug_private.h"
#include <stdarg.h>
#include <dirent.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#include <upnp.h>

#include "system_common.h"
#include "memman_api.h"
#include "systemutil_ctx.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "ssm_upnp_common.h"
#include "ssm_upnp_xml_private.h"
#include "ssm_upnp_pthread_private.h"
#include "ssm_upnp_dlist_private.h"
#include "ssm_upnp_device_private.h"
#include "ssm_upnp_client_private.h"
#include "ssm_upnp_private.h"
#include <unistd.h>

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

#ifdef SSM_MEMWATCH
#include <memwatch.h>
#include <memwatch_memman_fake.h>
#endif

#ifdef SSM_COMPONENT_TEST
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_TEST_ctx;
#endif

/* ######################### GLOBAL DECLARATION ############################################### */

#define SSM_UPNP_HDL_INVALID                  (0x7FFFFFFF)
#define SSM_UPNP_URL_SIZE                     (200U)
#define SSM_UPNP_SERVICE_SCPDURL_LEN          (256U)
#define SSM_UPNP_DES_DIR_SIZE                 (200U)
#define SSM_UPNP_PAYLOAD_WORD_ALIGNED         (4U)
#define SSM_UPNP_ACTION_RESPONSE_SIZE         (92U)
#define SSM_UPNP_STATE_VAR_MAX                (10U)
#define SSM_UPNP_ACTION_REQ_ERROR_CODE_INVALID (0xFFFFFFFF)
#define SSM_UPNP_HOMENETWORK_SECTION_LEN      (32U)
#define SSM_UPNP_INVALID_FD                   (-1)
#define SSM_UPNP_BUFFER_SIZE                  (1024U)

#define INVALID_SLOT                          (0xFF)

#define SSM_UPNP_URN_SIZE                     ((uint32_t)SSM_UPNP_URL_SIZE)
#define SSM_UPNP_NAMESPACE_PREFIX_LEN         ((uint32_t)10U)
#define SSM_UPNP_NDS_PROFILE_LEN              ((uint32_t)2U)
#define SSM_UPNP_NDS_NAMESPACE_ATTRIB         "xmlns:"
#define SSM_UPNP_NAMESPACE_ATTRIB_LEN         (SSM_UPNP_NAMESPACE_PREFIX_LEN + ((uint32_t)(sizeof(SSM_UPNP_NDS_NAMESPACE_ATTRIB) - (size_t)1U)))
#define SSM_UPNP_CONFIG_MANIFEST_NAME         ":X_NDS_Configuration_Manifest"
#define SSM_UPNP_CONFIG_MANIFEST_NAME_LEN     ((sizeof(SSM_UPNP_CONFIG_MANIFEST_NAME) - (size_t)1U) + (size_t)SSM_UPNP_NAMESPACE_PREFIX_LEN)
#define SSM_UPNP_CHIP_ID_NAME                 ":X_NDS_ChipID"
#define SSM_UPNP_CHIP_ID_NAME_LEN             ((sizeof(SSM_UPNP_CHIP_ID_NAME) - (size_t)1U) + (size_t)SSM_UPNP_NAMESPACE_PREFIX_LEN)
#define SSM_UPNP_DEVICE_TYPE_NAME             ":X_NDS_Device_Type"
#define SSM_UPNP_DEVICE_TYPE_NAME_LEN         ((sizeof(SSM_UPNP_DEVICE_TYPE_NAME) - (size_t)1U) + (size_t)SSM_UPNP_NAMESPACE_PREFIX_LEN)
#define SSM_UPNP_NDS_NAMESPACE_URL            "www.nds.com"
#define SSM_UPNP_DEVICE_STB_CAPABILITY        ":X_NDS_stbCapability"
#define SSM_UPNP_DEVICE_STB_CAPABILITY_LEN    ((sizeof(SSM_UPNP_DEVICE_STB_CAPABILITY) - (size_t)1U) + (size_t)SSM_UPNP_NAMESPACE_PREFIX_LEN)
#define SSM_UPNP_DEVICE_STB_CAPABILITY_LIST   ":X_NDS_stbCapabilityList"
#define SSM_UPNP_DEVICE_STB_CAPABILITY_LIST_LEN    ((sizeof(SSM_UPNP_DEVICE_STB_CAPABILITY_LIST) - (size_t)1U) + (size_t)SSM_UPNP_NAMESPACE_PREFIX_LEN)
#define SSM_UPNP_NAMESPACE_MAX                50U
#define SSM_UPNP_UUIDSTRIPFROMUDN_INDEX       (5U)  /*index in UDN to remove the uuid: prefix 6 bytes but starting with 0 hence 5*/

/* Information for custom X_NDS fields */
char g_SSM_UPNP_NDS_profile[SSM_UPNP_NDS_PROFILE_LEN];
char g_SSM_UPNP_Namespace_prefix[SSM_UPNP_NAMESPACE_PREFIX_LEN];
char g_SSM_UPNP_Namespace_Attrib[SSM_UPNP_NAMESPACE_ATTRIB_LEN];
char g_SSM_UPNP_Namespace_URN[SSM_UPNP_URN_SIZE];
/* The test to display in the document (not the values) */
char g_SSM_UPNP_X_NDS_Configuration_Manifest[SSM_UPNP_CONFIG_MANIFEST_NAME_LEN];
char g_SSM_UPNP_X_NDS_ChipID[SSM_UPNP_CHIP_ID_NAME_LEN];
char g_SSM_UPNP_X_NDS_Device_Type[SSM_UPNP_DEVICE_TYPE_NAME_LEN];
char g_SSM_UPNP_X_NDS_Device_stbCapability[SSM_UPNP_DEVICE_STB_CAPABILITY_LEN];

/* Store string to help clients create their chosen device type */
char g_SSM_UPNP_DeviceType_xNDS_Product_Media_Server[SSM_UPNP_DEVICE_TYPE_SIZE];
char g_SSM_UPNP_DeviceType_xNDS_Product_Media_Renderer[SSM_UPNP_DEVICE_TYPE_SIZE];
char g_SSM_UPNP_DeviceType_xNDS_Product_Remote_UI_Server[SSM_UPNP_DEVICE_TYPE_SIZE];

/** @brief SSM UPNP root device list*/
SSM_UPNP_Device *g_SSM_UPNP_device_list = NULL;

/** @brief the device actions comming to SSM from the UPnP stack */
SSM_UPNP_SemControlledMem g_SSM_UPNP_DeviceMessages;

/* @brief Maximum root devices supported */
uint32_t g_SSM_UPNP_max_rootdevice_count;

/* ######################### GLOBAL DECLARATION ############################################### */
/* @brief The mac address */
extern char g_SSM_UPNP_MacAddr[SSM_UPNP_MAC_ADDR_LEN];

extern SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_mutex;

/** @brief State of the Device (init / start / enabled) protected by g_SSM_UPNP_mutex */
static uint32_t f_SSM_UPNP_Device_state = 0U;

/* @brief SSM UPNP XML context */
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_xml_ctx;

/* @brief SSM UPNP context */
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_ctx;

/** @brief NDS device model description*/
extern uint8_t g_UPnP_Device_ModelDesc[SSM_UPNP_DEVICE_MODEL_DESC_LEN];

/** @brief NDS device model number */
extern uint8_t g_UPnP_Device_ModelNum[SSM_UPNP_DEVICE_MODEL_NUMBER_LEN];

/** @brief NDS device friendly name*/
extern uint8_t g_UPnP_Device_FriendlyName[SSM_UPNP_DEVICE_FRIENDLYNAME_LEN];

/** @brief NDS device manufacturer*/
extern uint8_t g_UPnP_Device_Manufacturer[SSM_UPNP_DEVICE_MANUFACTURER_LEN];

/** @brief NDS device model name*/
extern uint8_t g_UPnP_Device_ModelName[SSM_UPNP_DEVICE_MODEL_NAME_LEN];

/** @brief NDS X_NDS_Configuration_Manifest */
extern uint8_t g_UPnP_Device_X_NDS_Configuration_Manifest[SSM_UPNP_DEVICE_DESC_URL_MAXLEN];

/** @brief NDS X_NDS_Chip_ID */
extern uint8_t g_UPnP_Device_X_NDS_Chip_ID[SSM_UPNP_X_NDS_CHIP_ID_LEN];

/** @brief The properties values that will go into the device description */
extern uint8_t* g_UPnP_Device_Property_Strings[SSM_UPNP_DevicePropertyType_LastValue];
/** @brief The length of the properties values that will go into the device description */
extern uint32_t g_UPnP_Device_Property_StringsLen[SSM_UPNP_DevicePropertyType_LastValue];
/** @brief The property name that will go into the device description*/
extern char* g_UPnP_Device_Property_StringsKey[SSM_UPNP_DevicePropertyType_LastValue];

/* ############################### LOCAL VARIABLE DECLARATIONS ################################ */
/** @brief The root directory where all XML service descriptions are stored and served from */
static char f_SSM_UPNP_desc_root_dir[SSM_UPNP_DESC_ROOT_DIR_LEN];
/** @brief boolean to use if the root dir has been set before, if set before it won't set again */
static bool f_SSM_UPNP_desc_root_dir_set = false;

/** @brief The directory where all fragment XML service descriptions are stored and served from */
static char f_SSM_UPNP_frag_desc_root_dir[SSM_UPNP_DESC_ROOT_DIR_LEN];

static SSM_UPNP_DeviceHdl f_SSM_UPNP_device_handle = 1U;
static SSM_UPNP_ServiceHdl f_SSM_UPNP_service_handle = 1U;

/** @brief Thread object for thread generation and management*/
#ifdef SSM_COMPONENT_TEST
/* Avoid invalid klocwork warning by initialising in test harness */
extern SYSTEMUTIL_THR_Thread_t f_SSM_UPNP_DeviceThread;
#else
static SYSTEMUTIL_THR_Thread_t f_SSM_UPNP_DeviceThread = SYSTEMUTIL_THR_INITIALIZER;
#endif

static void SSM_UPNP_Device_DoSetDeviceStringProperty(const SSM_UPNP_DeviceEvent_Payload *p_event);

/* @brief Global SSM_UPNP pointer to the Server ITC Queue */
static SYSTEMITC_API_QUEUE *fpSSM_UPNPDevice_Queue = NULL;

/* @brief Global variable holding the state of the SSM UPnP thread */
static bool f_SSM_UPNPDeviceThread_Running = false;

/* @brief Local semaphores for SSM UPnP device interface */
static sem_t f_SSM_UPNP_device_stop_sem;

/* @brief The default expire time of the device (read from config file) */
static uint32_t f_SSM_UPNP_DefaultExpiry;

/* @brief The maximum amount of actions per service (read from config file) */
static uint32_t f_SSM_Max_Actions_Service;

/** @brief Maximum GENA subscription duration allowed by device (read from config file) */
static uint32_t f_SSM_UPNP_max_gena_sub_duration;

/* @brief The domain name of a specific service to overrule the default Upnp domain (read from config file) */
char g_UPnP_Device_Schema[SSM_UPNP_DEVICE_SCHEMA_LEN];
/* @brief introduced for VWS device */
char g_Videoscape_Device_Schema[SSM_UPNP_DEVICE_SCHEMA_LEN];
/* ######################### LOCAL FUNCTIONS ################################################## */
/**@brief Remove service information from virtual service list
   @param[in] device UPnP root device
   @param[in] virtual_device_index Virtual device index
   @param[in] service_handle Service handle to be removed
*/
static SYSTEM_STATUS SSM_UPNP_VirtualService_Remove(SSM_UPNP_Device *device,
                                                    uint32_t virtual_device_index,
                                                    SSM_UPNP_ServiceHdl service_handle);

/**@brief Remove virtual device from upnp root device
   @param[in] device UPnP root device
   @param[in] virtual_device_index Virtual device index to be removed
*/
static SYSTEM_STATUS SSM_UPNP_VirtualDevice_Remove(SSM_UPNP_Device *root_device, uint32_t virtual_device_index);

static SYSTEM_STATUS SSM_UPNP_Service_Remove(SSM_UPNP_Device *device, SSM_UPNP_ServiceHdl service_handle);

/**@brief Create UPnP device description xml doc

   @param[in] virtual_device_index Virtual device index to be enabled
   @param[in] root_device UPnP root device
   @param[out] device_desc_doc Device description XML doc
*/
static SYSTEM_STATUS SSM_UPNP_DeviceDescription_Create(uint32_t virtual_device_index,
                                                       SSM_UPNP_Device *root_device,
                                                       SYSTEMUTIL_XML_Document_t *device_desc_doc);

/**@brief Adds a callback on a service action for a particular service instance
*/
static SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_Addcallback( SSM_UPNP_ServiceHdl service_handle,
                                                                       const char * action_name,
                                                                       SSM_UPNP_Service_Action_Sync_Callback_t sync_callback,
                                                                       SSM_UPNP_Service_Action_Async_Callback_t async_callback,
                                                                       bool sync_action);

static SYSTEM_STATUS SSM_UPNP_Service_ActionInfo_Extract(SSM_UPNP_Service *service_node,
                                           SYSTEMUTIL_XML_Document_t service_desc_doc,
                                           const char *service_type);


static SYSTEM_STATUS SSM_UPNP_Service_StateVar_Info_Extract(SSM_UPNP_Service *service_node,
                                           SYSTEMUTIL_XML_Document_t service_desc_doc,
                                           const char *service_type);

/**@brief Get SSM upnp root device data and device mutex given the device type
   @param[in] device_type Device type
   @param[out] root_device UPNP root device data
   @param[out] device_mutex UPNP root device mutex
*/
static SYSTEM_STATUS SSM_UPNP_Device_RootDevice_get(const char * device_type,
                                                    SSM_UPNP_Device **root_device,
                                                    SYSTEMUTIL_THR_Mutex_t **device_mutex);

/**@brief Get SSM upnp root device data, device mutex and virtual device index by virtual device handle
   @param[in] device_handle Virtual device handle
   @param[out] root_device UPNP root device data
   @param[out] device_mutex UPNP root device mutex
   @param[out] virtual_device_index Virtual device index in the list
*/
static SYSTEM_STATUS SSM_UPNP_Device_VirtualDevice_get( SSM_UPNP_DeviceHdl device_handle,
                                                        SSM_UPNP_Device **root_device,
                                                        SYSTEMUTIL_THR_Mutex_t **device_mutex,
                                                        uint32_t *virtual_device_index);

/*Find out this service from the list by service handle and get upnp root device information
   @param[in] service_handle Service handle
   @param[out] root_device UPNP root device data
   @param[out] device_mutex UPNP root device mutex
   @param[out] virtual_device_index Virtual device index
   @param[out] service_node Service data
*/
static SYSTEM_STATUS SSM_UPNP_Service_VirtualDevice_get( SSM_UPNP_ServiceHdl service_handle,
                                                         SSM_UPNP_Device **root_device,
                                                         SYSTEMUTIL_THR_Mutex_t **device_mutex,
                                                         uint32_t *virtual_device_index,
                                                         SSM_UPNP_Service **service_node);

static SYSTEM_STATUS SSM_UPNP_Service_Subscription_Request_Handler(struct Upnp_Subscription_Request * sub_req_event);
static void SSM_UPNP_Device_ActionRequestProcess(SSM_UPNP_DeviceAction * p_action);
static SYSTEM_STATUS SSM_UPNP_Device_CallCallback(const SSM_UPNP_Service_Action *action_node,
                                                         uint32_t service_handle,
                                                         bool *sync_action_req,
                                                         SSM_UPNP_DeviceAction * p_action);

static void* SSM_UPNP_DeviceThread(void* handle);

/*To copy the fragment descriptors from the frag folder to the root directory
   @param[in] src_dir Directory points to the fragment desc folder
   @param[indest_Dir Directory points to the root folder
   @retval #SSM_UPNP_STATUS_OK on success
   @retval #SSM_UPNP_STATUS_ERROR on failure
 */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_CopyFragDesc2RootDir( const char *src_dir, const char *dest_dir );

/*Copies the source file contents to the destination file path provided
   @param[in] source_file path of the source file that needs to be copied from
   @param[in] dest_file path path of the destination file into which the contents of the source file should be copied
   @retval #SSM_UPNP_STATUS_OK on success
   @retval #SSM_UPNP_STATUS_ERROR on failure
 */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_CopyFile( const char *src_file, const char *dest_file );

/*Creates the unavailable directory
   @param[in] dir path of the directory to be created
 */
SSM_PRIVATE void SSM_UPNP_mkdir(const char *dir);

/*Create UPNP_Device_Prop array from properties stored in Virtual Device.
  @param[in] p_device Pointer to root device containing device properties.
  @param[out] prop_list Property List array is alloted and pointer set.
  @param[out] p_num_props Number of properties set in the prop_list array.
 */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_DEVICE_PrepareDeviceProps (SSM_UPNP_Device *p_device, struct UPNP_Device_Prop **prop_list, uint32_t *p_num_props);

/*Frees the UPnP device Property array
  @param[in] prop_list Pointer to the array of properties
  @param[in] num_props Number of elements in array
 */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_DEVICE_FreeDeviceProps (struct UPNP_Device_Prop *prop_list, uint32_t num_props);

#ifdef SSM_COMPONENT_TEST_PRINT
static void SSM_COMPONENT_TEST_PRINT_NODE( const char * format,
                                           char * action_name,
                                           SYSTEMUTIL_XML_Node_t node)
{
    if( node != SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
    {
        uint8_t* p = SYSTEMUTIL_XML_PrintNode(node);
        if (p != NULL)
        {
            printf(format, action_name, p);
        }
        SYSTEMUTIL_XML_FreeDOMString(p, g_SSM_UPNP_xml_ctx);
    }
}
#else
    #define SSM_COMPONENT_TEST_PRINT_NODE(x,y,z)
#endif

/* ######################### SSM UPNP DEVICE API FUNCTIONS ##################################### */


SYSTEM_STATUS SSM_UPNP_Device_Init(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_UPNP_INIT_ERROR;
    SYSTEM_STATUS thread_status = SSM_UPNP_STATUS_OK;
    uint32_t cookie = 0U;
    uint32_t i = 0U, j = 0U, k = 0U;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    char value[SSM_UPNP_HOMENETWORK_SECTION_LEN] = "";
    uint32_t len_type;
    uint32_t len_homenetwork_id;
    uint32_t len_schema = SSM_UPNP_DEVICE_SCHEMA_LEN,len_vso_schema=SSM_UPNP_DEVICE_SCHEMA_LEN;
    uint32_t len_upnp_desc_root_dir = SSM_UPNP_DESC_ROOT_DIR_LEN;
    uint32_t len_urn = SSM_UPNP_URN_SIZE;
    uint32_t len_namespace_prefix = SSM_UPNP_NAMESPACE_PREFIX_LEN;
    uint32_t len_nds_profile = SSM_UPNP_NDS_PROFILE_LEN;
    bool config_file_opened = false;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Init");

    /* This function is called from SSM_UPNP_Init where g_SSM_UPNP_mutex is already locked */
    /* Check if we are already initialised */
    if (!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_INIT))
    {
        /* Create the systemitc queue */
        if (NULL == (fpSSM_UPNPDevice_Queue = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SYSTEMITC_API_QUEUE))))
        {
            SSM_UPNP_DBG_FATAL(("Failed to alloc memory for queue"));
        }
        else if (SYSTEMITC_API_CreateEventQueue(fpSSM_UPNPDevice_Queue) != SYSTEMITC_OK)
        {
            SSM_UPNP_DBG_FATAL(("Failed to initialise ITC queue"));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("fpSSM_UPNPDevice_Queue created 0x%x", fpSSM_UPNPDevice_Queue));

            /* Initialise SYSTEMITC Queue */
            if (SSM_UPNP_STATUS_OK != SSM_UPNP_PTHREAD_Spawn (&f_SSM_UPNP_DeviceThread,
                    SYSTEMUTIL_THR_STATE_DEFAULT,
                    "ssm_upnp.cfg",
                    "SSM_UPNP_DEVICE",
                    SSM_UPNP_DeviceThread,
                    SSM_UPNP_INT_TO_PTR(cookie) ))
            {
                thread_status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_FATAL(("Failed to create SSM UPNP thread"));
            }
            else if(-1 == sem_init(&f_SSM_UPNP_device_stop_sem, 0, 0U))
            {
                SSM_UPNP_DBG_FATAL(("UPnP Device Stop Semaphore creation failed"));
            }
            else if (SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("unable to open config file '%s'",SSM_UPNP_CONFIG_FILENAME));
            }
            else
            {
                config_file_opened = true;
                /*Read UPNP device information from config file*/
                SSM_UPNP_DBG_INFO(("config file opened!"));

                if (SYSTEMCONFIG_GetStringValue( fileHandle,
                        "FUSION_HOME_NETWORK",
                        "UPNP_DESC_ROOT_DIR",
                        &len_upnp_desc_root_dir,
                        f_SSM_UPNP_desc_root_dir)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read UPNP_DESC_ROOT_DIR from the config file"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "UPNP_DEVICE_SCHEMA",
                        &len_schema,
                        g_UPnP_Device_Schema)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the UPnP schema string from the config file"));
                }
		 else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "VSO_DEVICE_SCHEMA",
                        &len_vso_schema,
                         g_Videoscape_Device_Schema)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the Videoscape  schema string from the config file"));
                }
                else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "MAX_ROOT_DEVICES",
                        &g_SSM_UPNP_max_rootdevice_count)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read MAX_ROOT_DEVICES from the config file"));
                }
                else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "MAX_DEVICE_SUB_DURATION",
                        &f_SSM_UPNP_max_gena_sub_duration)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read MAX_DEVICE_SUB_DURATION from the config file"));
                }
                else if(g_SSM_UPNP_max_rootdevice_count != ((uint32_t)SSM_UPNP_DeviceType_LastValue - 1U))
                {
                    SSM_UPNP_DBG_ERROR(("Max root devices from config %u doesn't match supported root devices by interface %u", g_SSM_UPNP_max_rootdevice_count, (uint32_t)SSM_UPNP_DeviceType_LastValue - 1U));
                }
                else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "MAX_CONCURRENT_ACTIONS_PER_SERVICE",
                        &f_SSM_Max_Actions_Service)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read MAX_CONCURRENT_ACTIONS_PER_SERVICE from the config file"));
                }
                else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                        "FUSION_HOME_NETWORK",
                        "DEFAULT_EXPIRY_TIME",
                        &f_SSM_UPNP_DefaultExpiry)
                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read DEFAULT_EXPIRY_TIME from the config file"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                                        "FUSION_HOME_NETWORK",
                                                        "X_NDS_SCHEMA_URN",
                                                        &len_urn,
                                                        g_SSM_UPNP_Namespace_URN)
                                                        != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Unable to read X_NDS_SCHEMA_URN from the config file"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                                    "FUSION_HOME_NETWORK",
                                                    "X_NDS_PROFILE",
                                                    &len_nds_profile,
                                                    g_SSM_UPNP_NDS_profile)
                                                    != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Unable to read X_NDS_PROFILE from the config file"));
                }
                else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                                     "FUSION_HOME_NETWORK",
                                                     "X_NDS_NAMESPACE_PREFIX",
                                                     &len_namespace_prefix,
                                                     g_SSM_UPNP_Namespace_prefix)
                                                     != SYSTEMCONFIG_STATUS_OK)
                {
                     SSM_UPNP_DBG_ERROR(("Unable to read X_NDS_NAMESPACE_PREFIX from the config file"));
                }
                else
                {
                    (void)snprintf(g_SSM_UPNP_Namespace_Attrib,             SSM_UPNP_NAMESPACE_ATTRIB_LEN,      "%s%s", SSM_UPNP_NDS_NAMESPACE_ATTRIB, g_SSM_UPNP_Namespace_prefix);
                    (void)snprintf(g_SSM_UPNP_X_NDS_Device_Type,            SSM_UPNP_DEVICE_TYPE_NAME_LEN,      "%s%s", g_SSM_UPNP_Namespace_prefix,   SSM_UPNP_DEVICE_TYPE_NAME);
                    (void)snprintf(g_SSM_UPNP_X_NDS_Device_stbCapability, SSM_UPNP_DEVICE_STB_CAPABILITY_LEN,  "%s%s", g_SSM_UPNP_Namespace_prefix, SSM_UPNP_DEVICE_STB_CAPABILITY);

                    /* Start with success status */
                    status = SSM_UPNP_CreateSemControlledMemory(gpSSM_UPNP_MemoryPoolHandle,
                            sizeof(SSM_UPNP_DeviceAction),
                            f_SSM_Max_Actions_Service,
                            &g_SSM_UPNP_DeviceMessages);

                    SSM_UPNP_DBG_INFO(("Got root device count %d", g_SSM_UPNP_max_rootdevice_count));

                    /* Allocate memory for the device list */
                    g_SSM_UPNP_device_list = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_max_rootdevice_count, sizeof(SSM_UPNP_Device));
                    if (g_SSM_UPNP_device_list != NULL)
                    {
                        SSM_UPNP_DeviceType dev_type;
                        uint32_t x_nds_len_type = 0U;
                        uint32_t nr_enabled_services_before_start = 0U;
                        i = 0U;

                        /* Start with success status */
                        status = SSM_UPNP_STATUS_OK;

                        /* Get details for each root device */
                        for(dev_type=SSM_UPNP_DeviceType_MediaServer; dev_type < SSM_UPNP_DeviceType_LastValue; dev_type++)
                        {
                            /*Reset variables here*/
                            len_type = SSM_UPNP_DEVICE_TYPE_SIZE;
                            x_nds_len_type = SSM_UPNP_DEVICE_TYPE_SIZE;
                            len_homenetwork_id = SSM_UPNP_HOMENETWORK_ID_LEN;

                            (void)snprintf(value, SSM_UPNP_HOMENETWORK_SECTION_LEN, "FUSION_HOME_NETWORK_DEVICE_%d", dev_type);
                            SSM_UPNP_DBG_INFO(("Reading config values for device %d", i));
                            if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                    value,
                                    "HOME_NETWORK_ID",
                                    &len_homenetwork_id,
                                    g_SSM_UPNP_device_list[i].home_network_id)
                                    != SYSTEMCONFIG_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("unable to read the HOME_NETWORK_ID from the config file"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                            else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                    value,
                                    "MAX_VIRTUAL_DEVICE_COUNT",
                                    &(g_SSM_UPNP_device_list[i].max_virtual_device_count))
                                    != SYSTEMCONFIG_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("unable to read the MAX_VIRTUAL_DEVICE_COUNT from the config file"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                            else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                    value,
                                    "MAX_SERVICE_COUNT_PER_VIRTUAL_DEVICE",
                                    &(g_SSM_UPNP_device_list[i].max_services_per_vir_dev))
                                    != SYSTEMCONFIG_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("unable to read the MAX_SERVICE_COUNT_PER_DEVICE from the config file"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                            else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                    value,
                                    "DEVICE_TYPE",
                                    &len_type,
                                    g_SSM_UPNP_device_list[i].device_type)
                                    != SYSTEMCONFIG_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("unable to read the UPnP device type from the config file"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                            else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                    value,
                                    "DEVICE_VERSION",
                                    &(g_SSM_UPNP_device_list[i].dev_ver))
                                    != SYSTEMCONFIG_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("unable to read the UPnP device version from the config file"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                            else  if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                        value,
                                        "X_NDS_DEVICE_TYPE",
                                        &x_nds_len_type,
                                        g_SSM_UPNP_device_list[i].x_nds_device_type)
                                        != SYSTEMCONFIG_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("unable to read X_NDS_DEVICE_TYPE from the config file"));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                            else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                             value,
                                                             "NUM_ENABLED_SERVICES_BEFORE_START",
                                                              &nr_enabled_services_before_start)  != SYSTEMCONFIG_STATUS_OK)
                            {
                                 SSM_UPNP_DBG_ERROR(("unable to read NUM_ENABLED_SERVICES_BEFORE_START"));
                            }
                            else
                            {
                                /* store the amount of services that needs to be enabled before starting the device */
                                g_SSM_UPNP_device_list[i].expected_service_count = nr_enabled_services_before_start;

                                /* Store the type of the device so that we can reference updates to it to device
                                    manager clients. This all assumes that items in teh config file are ordered correctly
                                    of course...*/
                                g_SSM_UPNP_device_list[i].local_device_type = dev_type;

                                SSM_UPNP_DBG_INFO(("homenetwork ID is %s", g_SSM_UPNP_device_list[i].home_network_id));
                                SSM_UPNP_DBG_INFO(("amount of services to enable before starting device %d",nr_enabled_services_before_start));

                                /* We read all the entries for the device. Initialise the root device data. */
                                g_SSM_UPNP_device_list[i].max_service_count = g_SSM_UPNP_device_list[i].max_services_per_vir_dev * \
                                g_SSM_UPNP_device_list[i].max_virtual_device_count;
                                SSM_UPNP_DBG_INFO(("max_service_count is %d, max_services_per_vir_dev is %d, max_virtual_device_count is %d",
                                g_SSM_UPNP_device_list[i].max_service_count,
                                g_SSM_UPNP_device_list[i].max_services_per_vir_dev,
                                g_SSM_UPNP_device_list[i].max_virtual_device_count));
                                g_SSM_UPNP_device_list[i].expiry_time = 0;
                                g_SSM_UPNP_device_list[i].device_description = NULL;
                                g_SSM_UPNP_device_list[i].service_count = 0U;
                                g_SSM_UPNP_device_list[i].virtual_device_count = 0U;
                                g_SSM_UPNP_device_list[i].virtual_device_enable_count = 0U;
                                g_SSM_UPNP_device_list[i].virtual_device_ready_count = 0U;
                                g_SSM_UPNP_device_list[i].upnp_device_enable = false;
                                g_SSM_UPNP_device_list[i].last_upnp_error = UPNP_E_SUCCESS;
                                g_SSM_UPNP_device_list[i].addnl_property_list.appURLHeader = SYSTEMSTRING_NULL_HANDLE;

                                if (!(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&g_SSM_UPNP_device_list[i].service_list,
                                        g_SSM_UPNP_ctx,
                                        g_SSM_UPNP_device_list[i].max_service_count))))
                                {
                                    SSM_UPNP_DBG_ERROR(("Device service list init failure"));
                                    status = SSM_UPNP_STATUS_ERROR;
                                }

                                /* Initialise the device mutex */
                                else if(SYSTEMUTIL_THR_MutexInit(&(g_SSM_UPNP_device_list[i].device_mutex),
                                        NULL,
                                        g_SSM_UPNP_ctx) != SYSTEMUTIL_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_ERROR(("Device mutex init failure"));
                                    status = SSM_UPNP_STATUS_ERROR;
                                }
                                else
                                {
                                    /*Create virtual device list*/
                                    g_SSM_UPNP_device_list[i].virtual_device_list = (SSM_UPNP_VirtualDevice **)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].max_virtual_device_count, sizeof(SSM_UPNP_VirtualDevice *));
                                    if (g_SSM_UPNP_device_list[i].virtual_device_list == NULL)
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for virtual device list"));
                                    }
                                }
                                if (status == SSM_UPNP_STATUS_OK)
                                {
                                    SSM_UPNP_VirtualDevice * virtual_device_list;
                                    /* Initialise virtual device list */
                                    SSM_UPNP_DBG_INFO(("Initialise virtual device list elements"));

                                    virtual_device_list = (SSM_UPNP_VirtualDevice *) MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].max_virtual_device_count, sizeof(SSM_UPNP_VirtualDevice));
                                    if (virtual_device_list == NULL)
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Error in allocating memory for virtual device list. Cleanup to follow."));
                                    }
                                    else
                                    {
                                        /* Initialise virtual device list element */
                                        j = 0U;
                                        while( (j < g_SSM_UPNP_device_list[i].max_virtual_device_count) && (status == SSM_UPNP_STATUS_OK) )
                                        {
                                            SSM_UPNP_VirtualService * virtual_service_list;

                                            g_SSM_UPNP_device_list[i].virtual_device_list[j] = &virtual_device_list[j];

                                            g_SSM_UPNP_device_list[i].virtual_device_list[j]->device_handle = SSM_UPNP_DEVICE_HDL_INVALID;
                                            g_SSM_UPNP_device_list[i].virtual_device_list[j]->device_enabled = false;
                                            g_SSM_UPNP_device_list[i].virtual_device_list[j]->device_ready = false;
                                            g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_count = 0U;
                                            g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list = NULL;
                                            g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list = NULL;

                                            /*Create virtual service list*/
                                            g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list = \
                                                    (SSM_UPNP_VirtualService **)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].max_services_per_vir_dev, sizeof(SSM_UPNP_VirtualService *));
                                            if (g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list == NULL)
                                            {
                                                status = SSM_UPNP_STATUS_ERROR;
                                                SSM_UPNP_DBG_ERROR(("Error allocating memory for virtual device service list"));
                                            }
                                            else
                                            {
                                                virtual_service_list = (SSM_UPNP_VirtualService *) MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].max_services_per_vir_dev, sizeof(SSM_UPNP_VirtualService));
                                                if (virtual_service_list == NULL)
                                                {
                                                    status = SSM_UPNP_STATUS_ERROR;
                                                    SSM_UPNP_DBG_ERROR(("Could not allocate memory for virtual device service list"));
                                                }
                                                else
                                                {
                                                    /* Initialise virtual service list element */
                                                    for (k = 0U; k < g_SSM_UPNP_device_list[i].max_services_per_vir_dev; k++)
                                                    {
                                                        SSM_UPNP_DBG_INFO(("Initialise virtual device element"));
                                                        g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list[k] = &virtual_service_list[k];

                                                        g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list[k]->service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
                                                    }

                                                    /*Create device property list*/
                                                    g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list =
                                                            (SSM_UPNP_DevicePropertyList *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_DevicePropertyList));

                                                    /* Initialise device property list element */
                                                    if (g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list == NULL)
                                                    {
                                                        status = SSM_UPNP_STATUS_ERROR;
                                                        SSM_UPNP_DBG_ERROR(("Could not allocate memory for device property list"));
                                                    }
                                                    else
                                                    {
                                                        g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list->stbCapabilityList = SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                                                    }
                                                }
                                            }
                                            j++;
                                        }
                                    }

                                }
                            }
                            if (status != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("Error occurred. Cleanup to follow."));
                                break;
                            }
                            else
                            {
                                /* Device configuration all correctly found so move on to the next index */
                                i++;
                            }
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_ERROR(("Could not allocate memory for device list"));
                    }

                }
            }

            if((i == g_SSM_UPNP_max_rootdevice_count) && (status == SSM_UPNP_STATUS_OK))
            {
                SSM_UPNP_DBG_INFO(("SSM UPNP successfully initialised"));
                SSM_UPNP_STATE_set_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_INIT);
            }
            else if (status != SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Error occurred in initialising SSM UPNP device interface. Cleaning up..."));


                /* Join the thread */
                if (thread_status == SSM_UPNP_STATUS_OK)
                {
                    /* Send the termination message to the queue */
#ifdef ENABLE_LP64_SUPPORT
                    if (SYSTEMITC_API_PostEvent(fpSSM_UPNPDevice_Queue,
                            (uintptr_t)SSM_UPNP_DEVICE_EVENT_STOP,
                            NULL,
                            0U) != SYSTEMITC_OK)
#else
                    if (SYSTEMITC_API_PostEvent(fpSSM_UPNPDevice_Queue,
                            SSM_UPNP_DEVICE_EVENT_STOP,
                            NULL,
                            0U) != SYSTEMITC_OK)
#endif
                    {
                        SSM_UPNP_DBG_WARN(("Failed to send message to fpSSM_UPNPDevice_Queue"));
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("SSM_UPNP_DEVICE_EVENT_STOP event post"));

                        SSM_UPNP_DBG_INFO(("Waiting for SSM UPnP device stop semaphore"));
                        (void)sem_wait(&f_SSM_UPNP_device_stop_sem);
                        SSM_UPNP_DBG_INFO(("Got SSM UPnP device stop semaphore"));

                        SSM_UPNP_DBG_INFO(("Joining f_SSM_UPNP_DeviceThread"));

                        if (SSM_UPNP_PTHREAD_join(&f_SSM_UPNP_DeviceThread) != SSM_UPNP_STATUS_OK)
                        {
                            SSM_UPNP_DBG_WARN(("Error when joining thread"));
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("f_SSM_UPNP_DeviceThread terminated"));
                        }
                    }
                }

                /* Free the memory allocated for queue */
                if (fpSSM_UPNPDevice_Queue != NULL)
                {
                    SSM_UPNP_DBG_INFO(("About to delete fpSSM_UPNPDevice_Queue 0x%x", fpSSM_UPNPDevice_Queue));
                    if (SYSTEMITC_API_DeleteEventQueue(fpSSM_UPNPDevice_Queue) != SYSTEMITC_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to delete fpSSM_UPNPDevice_Queue"));
                    }

                    if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, fpSSM_UPNPDevice_Queue) != MEMMAN_API_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to deallocate fpSSM_UPNPDevice_Queue"));
                    }

                    fpSSM_UPNPDevice_Queue = NULL;
                }

                /* Destroy any semaphores we might have created */
                (void)sem_destroy(&f_SSM_UPNP_device_stop_sem);

                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DestroySemControlledMemory(gpSSM_UPNP_MemoryPoolHandle, &g_SSM_UPNP_DeviceMessages)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to destroy device message memory"));
                }

                /* Scan the global device list */
                if (g_SSM_UPNP_device_list != NULL)
                {
                    /* Scan through each root device */
                    for (i = 0U; i < g_SSM_UPNP_max_rootdevice_count; i++)
                    {
                        SSM_UPNP_DBG_INFO(("Parsing the root device %d", i));

                        /* Scan the virtual device list for this root device */
                        if (g_SSM_UPNP_device_list[i].virtual_device_list != NULL)
                        {
                            for (j = 0U; j < g_SSM_UPNP_device_list[i].max_virtual_device_count; j++)
                            {
                                if (g_SSM_UPNP_device_list[i].virtual_device_list[j] != NULL)
                                {
                                    if(g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list != NULL)
                                    {
                                        for (k = 0U; k < g_SSM_UPNP_device_list[i].max_services_per_vir_dev; k++)
                                        {
                                            if (g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list[k] != NULL)
                                            {
                                                (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list[k]);
                                            }
                                        }
                                        SSM_UPNP_DBG_INFO(("Free the root virtual service list for a virtual device"));
                                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list);
                                    }

                                    /* Free device property list */
                                    if (g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list != NULL)
                                    {
                                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list);
                                    }
                                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[j]);
                                }
                            }
                            SSM_UPNP_DBG_INFO(("Free the virtual device list"));
                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list);
                        }
                    }
                    /* Free the device list memory */
                    SSM_UPNP_DBG_INFO(("Free the root device list"));
                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list);
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Unknown error"));
            }
        }

        /* Close the config file if we opened it */
        if(config_file_opened == true)
        {
            (void)SYSTEMCONFIG_CloseFile(fileHandle);
        }
    }
    else
    {
        SSM_UPNP_DBG_INFO(("SSM UPNP interface already initialised"));
        status = SSM_UPNP_STATUS_OK;
    }

    thread_status = thread_status;
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief SSM terminates UPNP device interface.
*/
SYSTEM_STATUS SSM_UPNP_Device_Term(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Term");

    /* This function is called from SSM_UPNP_Init/Term where g_SSM_UPNP_mutex is already locked */
    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_INIT))
    {
        /* make sure that the root dir of the web dir is being reset */
	SSM_UPNP_PRIV_ResetWebDirectory();

        if(gpSSM_UPNP_MemoryPoolHandle !=NULL)
        {
            /* Send the termination message to the ITC queue */
#ifdef ENABLE_LP64_SUPPORT
            if (SYSTEMITC_API_PostEvent(fpSSM_UPNPDevice_Queue,
                    (uintptr_t)SSM_UPNP_DEVICE_EVENT_STOP,
                    NULL,
                    0U) != SYSTEMITC_OK)
#else
            if (SYSTEMITC_API_PostEvent(fpSSM_UPNPDevice_Queue,
                    SSM_UPNP_DEVICE_EVENT_STOP,
                    NULL,
                    0U) != SYSTEMITC_OK)
#endif                    
            {
                SSM_UPNP_DBG_WARN(("Failed to send message to ITC queue"));
            }
            else
            {
                SSM_UPNP_DBG_INFO(("SSM_UPNP_DEVICE_EVENT_STOP event post"));

                SSM_UPNP_DBG_INFO(("Waiting for SSM UPnP device stop semaphore"));
                (void)sem_wait(&f_SSM_UPNP_device_stop_sem);
                SSM_UPNP_DBG_INFO(("Got SSM UPnP device stop semaphore"));

                /*Destroy semaphores*/
                if(sem_destroy(&f_SSM_UPNP_device_stop_sem)!=0)
                {
                    SSM_UPNP_DBG_WARN(("Failed to f_SSM_UPNP_device_stop_sem semaphore"));
                }

                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DestroySemControlledMemory(gpSSM_UPNP_MemoryPoolHandle, &g_SSM_UPNP_DeviceMessages)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to destroy device message memory"));
                }


                SSM_UPNP_DBG_INFO(("Joining f_SSM_UPNP_DeviceThread"));

                if (SSM_UPNP_PTHREAD_join(&f_SSM_UPNP_DeviceThread) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_WARN(("Error when joining thread"));
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("f_SSM_UPNP_DeviceThread terminated"));
                }

                /* Free the memory allocated for queue */
                if (fpSSM_UPNPDevice_Queue != NULL)
                {
                    SSM_UPNP_DBG_INFO(("About to delete fpSSM_UPNPDevice_Queue 0x%x", fpSSM_UPNPDevice_Queue));
                    if (SYSTEMITC_API_DeleteEventQueue(fpSSM_UPNPDevice_Queue) != SYSTEMITC_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to delete ITC queue"));
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("fpSSM_UPNPDevice_Queue deleted"));
                    }

                    if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, fpSSM_UPNPDevice_Queue) != MEMMAN_API_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to deallocate ITC queue"));
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_OK;
                    }
                    fpSSM_UPNPDevice_Queue = NULL;
                }

                SSM_UPNP_STATE_clear_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_INIT);
            }
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("SSM UPNP device interface is already terminated"));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_LP64_SUPPORT
size_t SSM_UPNP_Device_GetMemoryRequirements(void)
#else
uint32_t SSM_UPNP_Device_GetMemoryRequirements(void)
#endif
{

#ifdef ENABLE_LP64_SUPPORT
    size_t memory_size = 0U;
#else
    uint32_t memory_size = 0U;
#endif
    uint32_t i = 0U, j = 0U;
    SYSTEMCONFIG_HANDLE fileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    char value[SSM_UPNP_HOMENETWORK_SECTION_LEN] = "";
    uint32_t max_root_devices = 0U;
    uint32_t max_services = 0U;
    uint32_t len_upnp_desc_root_dir = SSM_UPNP_DESC_ROOT_DIR_LEN;
    uint32_t len_upnp_frag_desc_root_dir = SSM_UPNP_DESC_ROOT_DIR_LEN;

    DIR * XML_description_dir;
    uint32_t max_actions = 0U;
    uint32_t max_state_variables = 0U;
    uint32_t max_virtual_device_count = 0U;
    uint32_t max_services_per_vir_dev = 0U;
    uint32_t stack_size = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_GetMemoryRequirements");

    /* UPnP Device queue */
    memory_size += sizeof(SYSTEMITC_API_QUEUE);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    /* UPnP Device message payload */
    memory_size += SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

    if (SYSTEMCONFIG_OpenFile(SSM_UPNP_CONFIG_FILENAME, &fileHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("unable to open config file"));
    }
    else
    {
        if(SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                        "SYSTEMUTIL_THREAD",
                                        "SSM_UPNP_DEVICE_STACKSIZE",
                                        &stack_size)
           != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read SSM_UPNP_CLIENT_STACKSIZE."));
        }
        else if (SYSTEMCONFIG_GetStringValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "UPNP_DESC_ROOT_DIR",
                                             &len_upnp_desc_root_dir,
                                             f_SSM_UPNP_desc_root_dir)
                                             != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read the UPnP device root directory path from the config file"));
        }
        else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                              "FUSION_HOME_NETWORK",
                                              "MAX_ROOT_DEVICES",
                                              &max_root_devices)
                                              != SYSTEMCONFIG_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to read the root device count from the config file"));
        }
        else if(max_root_devices != ((uint32_t)SSM_UPNP_DeviceType_LastValue - 1U))
        {
            SSM_UPNP_DBG_ERROR(("Max root devices from config %u doesn't match supported root devices by interface %u", max_root_devices, (uint32_t)SSM_UPNP_DeviceType_LastValue - 1U));
        }
        else
        {

            /* Root devices */
            memory_size += sizeof(SSM_UPNP_Device) * max_root_devices;
            memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

            /* Get details for each root device */
            for(i=0U; i < max_root_devices; i++)
            {
                (void)snprintf(value,SSM_UPNP_HOMENETWORK_SECTION_LEN, "FUSION_HOME_NETWORK_DEVICE_%d", i+1U);
                SSM_UPNP_DBG_INFO(("Reading config values for device %d", i));
                if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                      value,
                                                      "MAX_VIRTUAL_DEVICE_COUNT",
                                                      &max_virtual_device_count)
                                                      != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the MAX_VIRTUAL_DEVICE_COUNT from the config file"));
                    i = max_root_devices;
                }
                else if (SYSTEMCONFIG_GetIntegerValue(fileHandle,
                                                      value,
                                                      "MAX_SERVICE_COUNT_PER_VIRTUAL_DEVICE",
                                                      &max_services_per_vir_dev)
                                                      != SYSTEMCONFIG_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("unable to read the MAX_SERVICE_COUNT_PER_DEVICE from the config file"));
                    i = max_root_devices;
                }
                else
                {
                    /* Virtual devices - we need to read the config file here to check how many
                                        virtual devices are allowed in each root device. */
                    memory_size += max_virtual_device_count * sizeof(SSM_UPNP_VirtualDevice *);
                    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

                    memory_size += max_virtual_device_count * sizeof(SSM_UPNP_VirtualDevice);
                    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);
                    /* Initialise virtual device list element */
                    for (j = 0U; j < max_virtual_device_count; j++)
                    {
                        memory_size += max_services_per_vir_dev * sizeof(SSM_UPNP_VirtualService *);
                        memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

                        memory_size += max_services_per_vir_dev * sizeof(SSM_UPNP_VirtualService);
                        memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);

                        memory_size += sizeof(SSM_UPNP_DevicePropertyList);
                        memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);
                    }

                    max_services += max_services_per_vir_dev;
                }
            }
        }

        /* Read fragment descriptor directory path */
        if ( SYSTEMCONFIG_GetStringValue(fileHandle,
                                             "FUSION_HOME_NETWORK",
                                             "UPNP_FRAG_DESC_ROOT_DIR",
                                             &len_upnp_frag_desc_root_dir,
                                             f_SSM_UPNP_frag_desc_root_dir)
                                             != SYSTEMCONFIG_STATUS_OK)
        {
            len_upnp_frag_desc_root_dir = 0U;
            SSM_UPNP_DBG_WARN(("unable to read the fragment desc root directory path from the config file" ));
        }


        (void)SYSTEMCONFIG_CloseFile(fileHandle);
    }

#ifdef SSM_UPNP_COMPONENT_ADD_STACK_TO_MEMPOOL
    /* in Fusion,    stacks are in SYSTEMUTIL */
    /* in Evolution, stacks are in these mem pools */
    /*Add stack size*/
    memory_size += SSM_UPNP_MAX_STACK_SIZE(stack_size, sysconf(_SC_THREAD_STACK_MIN));
    memory_size += MEMMAN_API_BYTE_OVERHEAD(1U);
#endif

    /* Memory for services */
    memory_size += max_services * sizeof(SSM_UPNP_Service);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(max_services);

    /* ensure null terminated */
    f_SSM_UPNP_desc_root_dir[SSM_UPNP_DESC_ROOT_DIR_LEN - 1U] = '\0';

      /* if fragment descriptor folder is present then look if the folder has any xml file and copy them to root dir */
    if ( len_upnp_frag_desc_root_dir != 0U )
    {
        struct stat sb;

        /* Check if the destination directory exists, if not create it */
        /* There is a misra warning thrown here because of usage of bitwise operator with signed interger (sb.st_mode)
              * This misra warning can be rejected as an exception
              */
        if (stat(f_SSM_UPNP_desc_root_dir, &sb) == 0 && S_ISDIR(sb.st_mode))
        {

        }
        else
        {
            SSM_UPNP_mkdir ( f_SSM_UPNP_desc_root_dir );
        }

        if ( SSM_UPNP_CopyFragDesc2RootDir( f_SSM_UPNP_frag_desc_root_dir, f_SSM_UPNP_desc_root_dir ) == SSM_UPNP_STATUS_ERROR )
        {
            SSM_UPNP_DBG_WARN(("Failed to Copy frag desc dir[%s] to root desc dir[%s]",
                            f_SSM_UPNP_frag_desc_root_dir, f_SSM_UPNP_desc_root_dir ));
        }
    }

    /* Read each XML service description file in turn and determine how man actions and state variables
    we may need to cater for. */
    XML_description_dir = opendir(f_SSM_UPNP_desc_root_dir);
    if (NULL == XML_description_dir)
    {
        SSM_UPNP_DBG_ERROR(("Unable to open XML directory '%s'", f_SSM_UPNP_desc_root_dir));
    }
    else
    {
        struct dirent * XML_dir_entry;
        SYSTEMUTIL_XML_Document_t XML_desc_doc = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
        SYSTEMUTIL_XML_NodeList_t node_list = NULL;
        uint8_t XML_desc_path[SSM_UPNP_DES_DIR_SIZE];

        do
        {
            XML_dir_entry = readdir(XML_description_dir);
            if (NULL != XML_dir_entry)
            {
                if (NULL != strstr(XML_dir_entry->d_name, ".xml"))
                {
                    /* We have an XML file, lets parse it to see what's inside... */
                    SSM_UPNP_StringCopy((char *)XML_desc_path, f_SSM_UPNP_desc_root_dir, (size_t)SSM_UPNP_DES_DIR_SIZE - 1U);
                    SSM_UPNP_StringCat((char *)XML_desc_path, "/", (size_t)SSM_UPNP_DES_DIR_SIZE);
                    SSM_UPNP_StringCat((char *)XML_desc_path, XML_dir_entry->d_name, (size_t)SSM_UPNP_DES_DIR_SIZE);

                    /*Parse service description xml file*/
                    if (SYSTEMUTIL_XML_LoadDocument(XML_desc_path, &XML_desc_doc, g_SSM_UPNP_xml_ctx) != SYSTEMUTIL_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Unable to parse XML -- '%s'", XML_desc_path));
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Checking memory needs of -- '%s'", XML_desc_path));

                        node_list = SYSTEMUTIL_XML_Document_getElementsByTagName(XML_desc_doc, (const DOMString)"action");
                        max_actions += SYSTEMUTIL_XML_NodeList_length(node_list);
                        SYSTEMUTIL_XML_NodeList_free(node_list);

                        node_list = SYSTEMUTIL_XML_Document_getElementsByTagName(XML_desc_doc, (const DOMString)"stateVariable");
                        max_state_variables += SYSTEMUTIL_XML_NodeList_length(node_list);
                        SYSTEMUTIL_XML_NodeList_free(node_list);

                        SYSTEMUTIL_XML_Document_free(XML_desc_doc);
                    }
                }
            }
        } while (NULL != XML_dir_entry);

        (void)closedir(XML_description_dir);
    }

    /* Memory for list of actions. */
    memory_size += max_actions * sizeof(SSM_UPNP_DListNode);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(max_actions);

    memory_size += max_actions * sizeof(SYSTEMUTIL_DLIST_ListNode_t);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(max_actions);

    memory_size += max_actions * sizeof(SSM_UPNP_Service_Action);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(max_actions);

    /* Memory for list of state variables. */
    memory_size += max_state_variables * sizeof(SSM_UPNP_DListNode);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(max_state_variables);

    memory_size += max_state_variables * sizeof(SYSTEMUTIL_DLIST_ListNode_t);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(max_state_variables);

    memory_size += max_state_variables * sizeof(SSM_UPNP_StateVar_Info);
    memory_size += MEMMAN_API_BYTE_OVERHEAD(max_state_variables);

    /* Extras that need to be put in the config file. */
    /* Memory to retrieve state variables as strings for sending over IPC - We can't calculate this very
    easily since we don't know how many variables we have and how long their strings will be for a particular service.*/
    /* Memory to set state variables as strings - We can't calculate this very easily since we don't know how many
    variables we have and how long their strings will be for a particular service.*/
    /* Memory to get and set state variables as strings over IPC. */


    SSM_UPNP_DBG_INFO(("Calculated DEVICE memory requirement as %d bytes",memory_size));
    SSM_UPNP_DBG_FN_EXIT(memory_size);

    return memory_size;

}

/** @brief SSM interface for setting properties to UPNP.
*/
static void SSM_UPNP_Device_DoSetDeviceStringProperty(const SSM_UPNP_DeviceEvent_Payload *p_event)
{
    SSM_UPNP_DevicePropertyType property = p_event->payload_data.upnp_string_property.property;
    uint16_t num_params = p_event->payload_data.upnp_string_property.num_params;
    SYSTEMSTRING_Handle *param = p_event->payload_data.upnp_string_property.param;
    UPNP_DevicePropertyType upnp_property = UPNP_DevicePropertyType_None;
    uint32_t i;
#ifdef ENABLE_LP64_SUPPORT
    size_t buffer_size = 0U;
#else
    uint32_t buffer_size = 0U;
#endif
    char** buffer;
    uint32_t actualLength = 0U;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Client_DoSetClientStringProperty");

    if((num_params == 0U) || (param == NULL))
    {
        SSM_UPNP_DBG_ERROR(("Invalid parameter passed num_params=%u",num_params));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        /* convert SSM property type to upnp property type */
        switch(property)
        {
            case SSM_UPNP_DevicePropertyType_ClientFilters:
                upnp_property = UPNP_DevicePropertyType_Client_filter;
                break;
            case SSM_UPNP_DevicePropertyType_ServerHeader:
                upnp_property = UPNP_DevicePropertyType_Server_header;
                break;
            default:
                SSM_UPNP_DBG_ERROR(("Invalid property type %d passed", property));
                status = SSM_UPNP_STATUS_ERROR;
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
                buffer[i] = (char*)MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle, SSM_UPNP_DEVICE_PROPERTY_MAXLEN*sizeof(char));
                if(buffer[i] == NULL)
                {
                    SSM_UPNP_DBG_ERROR(("Error allocating parameter string, size=%u",SSM_UPNP_DEVICE_PROPERTY_MAXLEN*sizeof(char)));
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
                                              SSM_UPNP_DEVICE_PROPERTY_MAXLEN,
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
                    if(UPnPSetDeviceProperty (upnp_property, (int)num_params, buffer) != UPNP_E_SUCCESS)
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

#ifdef SSM_THESE_COULD_BE_USEFUL_IN_FUTURE

/* Use printf to print out an XML doc during testing  */
void SSM_UPNP_XML_PrintfDoc(SYSTEMUTIL_XML_Document_t doc, SYSTEMUTIL_CTX_Context ctx, char *prefix_msg, ...)
{
    char prefix_str[81];
    uint8_t *xml_doc = NULL;
    va_list ap;

    va_start(ap, prefix_msg);

    xml_doc = SYSTEMUTIL_XML_DocumenttoString(doc, ctx);

    if (xml_doc != NULL)
    {
        printf("SSM_UPNP_XML_PrintfDoc() -->\n");
        vsnprintf(prefix_str, 80, prefix_msg, ap);
        printf(prefix_str);
        printf("\n%s\n", xml_doc);
        printf("SSM_UPNP_XML_PrintfDoc() <--\n");
        SYSTEMUTIL_XML_FreeDOMString(xml_doc, ctx);
    }
    va_end(ap);
}

/* Use printf to print out an XML element during testing  */
void SSM_UPNP_XML_PrintElement(SYSTEMUTIL_XML_Element_t element, char* prefix_msg, ...)
{
    char prefix_str[81];
    uint8_t *element_str = NULL;
    va_list ap;

    va_start(ap, prefix_msg);

    element_str = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t) element, g_SSM_UPNP_TEST_ctx);

    if (element_str != NULL)
    {
        printf("SSM_UPNP_XML_PrintElement() -->\n");
        vsnprintf(prefix_str, 80, prefix_msg, ap);
        printf(prefix_str);
        printf("%s\n", element_str);
        printf("SSM_UPNP_XML_PrintElement() <--\n");
        SYSTEMUTIL_XML_FreeDOMString(element_str, g_SSM_UPNP_TEST_ctx);
    }

    va_end(ap);
}

#endif

/**
 * Called from the device thread
 */
SYSTEM_STATUS SSM_UPNP_Device_Interface_Start(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Interface_Start");

    if(!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED))
    {
        SSM_UPNP_STATE_set_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED);
    }
    else
    {
        SSM_UPNP_DBG_INFO(("Incorrect state to start UPNP 0x%x", f_SSM_UPNP_Device_state));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**
 * Called from the Device thread
 */
SYSTEM_STATUS SSM_UPNP_Device_Interface_Enable(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t device_index = 0U;
    SSM_UPNP_Device *device = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Interface_Enable");

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED))
    {
        if(!SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_ENABLED))
        {
            if(g_SSM_UPNP_device_list != NULL)
            {
                for (device_index = 0U; (device_index < g_SSM_UPNP_max_rootdevice_count) && (SSM_UPNP_STATUS_OK == status); device_index++)
                {
                    /*Lock device mutex*/
                    if (SYSTEMUTIL_THR_MutexLock(&(g_SSM_UPNP_device_list[device_index].device_mutex))== SYSTEMUTIL_STATUS_OK)
                    {
                        device = &(g_SSM_UPNP_device_list[device_index]);
                        if (device->virtual_device_ready_count > 0U)
                        {
                            if (SSM_UPNP_RootDevice_Enable(true,
                                    (uint32_t)SSM_UPNP_DeviceType_LastValue,
                                    device,
                                    device->expiry_time) != SSM_UPNP_STATUS_OK)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to enable root device %s", device->device_type));
                            }
                        }

                        if (SYSTEMUTIL_THR_MutexUnlock(&(g_SSM_UPNP_device_list[device_index].device_mutex))!= SYSTEMUTIL_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex, device type %s", device->device_type));
                        }
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to lock device mutex %s", g_SSM_UPNP_device_list[device_index].device_type));
                    }
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("No device been created yet"));
            }

            if (SSM_UPNP_STATUS_OK == status)
            {
                SSM_UPNP_STATE_set_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_ENABLED);
            }
        }
        else
        {
            SSM_UPNP_DBG_WARN(("Incorrect state to enable UPNP (enabled check) 0x%x", f_SSM_UPNP_Device_state));
        }
    }
    else
    {
        SSM_UPNP_DBG_WARN(("Incorrect state to enable UPNP (started check) 0x%x", f_SSM_UPNP_Device_state));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**
 * Called from device thread
 *
 */
SYSTEM_STATUS SSM_UPNP_Device_Interface_Disable(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i = 0U, j = 0U;
    SSM_UPNP_Device *device = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Interface_Disable");

    /* Check that we are enabled */
    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_ENABLED))
    {
        /* Disabled devices */
        if (g_SSM_UPNP_device_list != NULL)
        {
            for (i = 0U; i < g_SSM_UPNP_max_rootdevice_count; i++)
            {
                /* Lock device mutex */
                if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_device_list[i].device_mutex)== SYSTEMUTIL_STATUS_OK)
                {
                    if ((device = &g_SSM_UPNP_device_list[i]) != NULL)
                    {
                        if (device->upnp_device_enable == true)
                        {
                            SSM_UPNP_DBG_INFO(("Unregister root device '%s'", device->device_type));

                            /*Unregister UPnP root device*/
                            if (SSM_UPNP_Device_UnRegister(device) != SSM_UPNP_STATUS_OK)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_WARN(("Failed to unregister UPnP device %d, device type %s", device->upnp_device_handle, device->device_type));
                            }
                            else
                            {
                                /*Reset flags*/
                                device->virtual_device_enable_count = 0U;
                                if (device->virtual_device_list != NULL)
                                {
                                    for (j = 0U; j < device->max_virtual_device_count; j++)
                                    {
                                        if (device->virtual_device_list[j] != NULL)
                                        {
                                            device->virtual_device_list[j]->device_enabled = false;
                                        }
                                    }
                                }
                                SSM_UPNP_DBG_INFO(("Successfully disabled device %s", device->device_type));
                            }
                        }
                        else
                        {
                            SSM_UPNP_DBG_INFO(("Root device %s is not enabled", device->device_type));
                        }
                    }

                    if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_device_list[i].device_mutex)!= SYSTEMUTIL_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to unlock device %s mutex", g_SSM_UPNP_device_list[i].device_type));
                    }
                }
                else
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to lock device %s mutex", g_SSM_UPNP_device_list[i].device_type));
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_INFO(("No created device"));
        }

        SSM_UPNP_STATE_clear_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_ENABLED);

    }
    else
    {
        SSM_UPNP_DBG_WARN(("Incorrect state to disable UPNP (enable check) 0x%x", f_SSM_UPNP_Device_state));
        status = SSM_UPNP_STATUS_ERROR;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**
 * Called from device Thread
 */
SYSTEM_STATUS SSM_UPNP_Device_Interface_Stop(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Interface_Stop");

    /* Make sure we are disabled */
    status = SSM_UPNP_Device_Interface_Disable();

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED))
    {
        SSM_UPNP_STATE_clear_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED);
    }
    else
    {
        SSM_UPNP_DBG_WARN(("Incorrect state to stop UPNP 0x%x", f_SSM_UPNP_Device_state));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Create a UPNP device. SSM will have a generic device which contains the services created by SSM clients.
    @param[in]   device_type Device type.
    @param[out] device_handle Pointer to the device handle.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Service registration successful.

    Reasons for failure:
     -#
     -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Create(SSM_UPNP_DeviceHdl *device_handle )
{
    /* Default to media server device for this deprecated interface */
    return SSM_UPNP_Device_CreateEx( SSM_UPNP_DeviceType_MediaServer, device_handle );

}

/** @brief Create a UPNP device. SSM will have a generic device which contains the services created by SSM clients.
    @param[in]   device_type Device type.
    @param[out] device_handle Pointer to the device handle.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Service registration successful.

    Reasons for failure:
     -#
     -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType device_type, SSM_UPNP_DeviceHdl *device_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Create_Depricated");

    if (!(  ( ((uint32_t)device_type) > ((uint32_t)SSM_UPNP_DeviceType_Undef) ) && ( ((uint32_t)device_type) < ((uint32_t)SSM_UPNP_DeviceType_LastValue) )  )   )
    {
        SSM_UPNP_DBG_WARN(("device_type out of range"));
    }
    else if (NULL == g_SSM_UPNP_device_list)
    {
        SSM_UPNP_DBG_ERROR(("device_list is NULL"));
    }
    else
    {
        status = SSM_UPNP_Device_CreateEx2(g_SSM_UPNP_device_list[((uint32_t)device_type) - 1U].device_type, device_handle);
    }

    return status;
}

/** @brief Create a UPNP device. SSM will have a generic device which contains the services created by SSM clients.
    @param[in]   device_type Device type.
    @param[out] device_handle Pointer to the device handle.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Service registration successful.

    Reasons for failure:
     -#
     -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateEx2(const char* device_type, SSM_UPNP_DeviceHdl *device_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U, j = 0U;
    SSM_UPNP_Device *device = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_CreateEx2");

    if ((NULL == device_type) || (NULL == device_handle))
    {
        SSM_UPNP_DBG_WARN(("Passed null for device_type or device_handle"));
    }
    else if(SSM_UPNP_Device_RootDevice_get( device_type, &device, &device_mutex ) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Cannot get the root device for device type %s", device_type));
    }
    /*Lock device mutex*/
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Cannot lock the device mutex"));
    }
    else
    {
        if (device->virtual_device_count == device->max_virtual_device_count)
        {
            SSM_UPNP_DBG_ERROR(("Can not create device as max virtual device count exceeded"));
        }
        else if (device->virtual_device_list == NULL)
        {
            SSM_UPNP_DBG_ERROR(("Root device virtual device list is empty"));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Creating device..."));

            /* Maintain new device in virtual device list */
            for(i = 0U; i < device->max_virtual_device_count; i++)
            {
                if (device->virtual_device_list[i]->device_handle == SSM_UPNP_DEVICE_HDL_INVALID)
                {
                    status = SSM_UPNP_STATUS_OK;

                    /* Initialisation */
                    device->virtual_device_list[i]->device_handle = f_SSM_UPNP_device_handle;
                    device->virtual_device_list[i]->device_enabled = false;
                    device->virtual_device_list[i]->device_ready = false;
                    device->virtual_device_list[i]->service_count = 0U;

                    if (device->virtual_device_list[i]->service_list != NULL)
                    {
                        for (j = 0U; j < device->max_services_per_vir_dev; j++)
                        {
                            if (device->virtual_device_list[i]->service_list[j] != NULL)
                            {
                                device->virtual_device_list[i]->service_list[j]->service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
                            }
                            else
                            {
                                SSM_UPNP_DBG_ERROR(("Service list not allocated for virtual device %x of root device type %s", i, device_type));
                                status = SSM_UPNP_STATUS_ERROR;
                                break;
                            }
                        }

                        /* Check if we got an error */
                        if(status == SSM_UPNP_STATUS_OK)
                        {
                            /* Assign next handle to this virtual device */
                            *device_handle = f_SSM_UPNP_device_handle;

                            /* Increment global device handle counter */
                            f_SSM_UPNP_device_handle++;

                            device->virtual_device_count++;
                            SSM_UPNP_DBG_INFO(("Successfully created device with handle %d", *device_handle));
                        }
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("virtual service list is null"));
                    }
                    break;
                }
            }
        }

        /* Unlock device mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Destroy a UPNP device
   @param[in] device_handle  Device handle.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Device should have been created earlier.
   @post Destroy device successful.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Destroy( SSM_UPNP_DeviceHdl device_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Destroy");

    if (SSM_UPNP_Device_Remove(device_handle, false) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_WARN(("Failed to remove device %d", device_handle));
        status = SSM_UPNP_STATUS_ERROR;
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Enable UPNP device
   @param[in]  device_handle  Device handle.
   @param[in] expiry_time    Device expiry time in seconds. SSM_UPNP_DEFAULT_EXPIRY_TIME for default timeout.
   @retval #SSM_UPNP_STATUS_OK
   @retval
   @pre  UPNP library initialised.
   @post UPNP services enabled.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Enable( SSM_UPNP_DeviceHdl device_handle, int16_t expiry_time )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device *device = NULL;
    SSM_UPNP_VirtualDevice *virtual_device = NULL;
    bool enable_all_vir_dev = false;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Enable");

    /*Get upnp root device data and virtual device index*/
    if (SSM_UPNP_Device_VirtualDevice_get(device_handle, &device, &device_mutex, &virtual_device_index) == SSM_UPNP_STATUS_OK)
    {
        /*Lock device mutex*/
        if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
        {
            virtual_device = device->virtual_device_list[virtual_device_index];

            if (virtual_device == NULL)
            {
                SSM_UPNP_DBG_ERROR(("Failed to get device %d data", device_handle));
            }
            else if (virtual_device->device_ready == true)
            {
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("Device %d is already enabled", device_handle));
            }
            else if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED) == true)
            {
                virtual_device->device_ready = true;

                /*Root device is enabled at the moment. Enable all available virtual devices on this root device*/
                if (device->upnp_device_enable == true)
                {
                    enable_all_vir_dev = true;
                }

                if (SSM_UPNP_RootDevice_Enable(enable_all_vir_dev,
                                               virtual_device_index,
                                               device,
                                               expiry_time) == SSM_UPNP_STATUS_OK)
                {
                    /*Set flag to true as device is ready to be advertised*/
                    status = SSM_UPNP_STATUS_OK;
                    device->virtual_device_ready_count++;
                    virtual_device->device_enabled = true;
                    virtual_device->device_ready = true;
                    SSM_UPNP_DBG_INFO(("Successfully enable device %d", device_handle));
                    SSM_UPNP_DBG_INFO(("virtual_device_enable_count %d", device->virtual_device_enable_count));
                    SSM_UPNP_DBG_INFO(("virtual_device_ready_count %d", device->virtual_device_ready_count));
                }
                else
                {
                    virtual_device->device_ready = false;
                    SSM_UPNP_DBG_WARN(("Failed to enable device %d", device_handle));
                }
            }
            else
            {
                SSM_UPNP_DBG_INFO(("UPnP is not initialised but device %d is ready to be advertised", device_handle));
                status = SSM_UPNP_STATUS_OK;
                virtual_device->device_ready = true;
                device->virtual_device_ready_count++;
                device->expiry_time = expiry_time;
                SSM_UPNP_DBG_INFO(("virtual_device_ready_count %d", device->virtual_device_ready_count));
            }

            /* Unlock device mutex */
            if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Failed to lock device mutex, device type %s, device handle %d", device->device_type, device_handle));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Invalid device handle %d", device_handle));
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Disable UPNP device
   @param[in]  device_handle  Device handle.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP initialised.
   @post UPNP enabled.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Disable( SSM_UPNP_DeviceHdl device_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device *device = NULL;
    SSM_UPNP_VirtualDevice *virtual_device = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Disable");

    /*Get upnp root device index and virtual device index by virtual device handle*/
    if (SSM_UPNP_Device_VirtualDevice_get(device_handle, &device, &device_mutex, &virtual_device_index) == SSM_UPNP_STATUS_OK)
    {
        /*Lock device mutext*/
        if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
        {
            /*Get virtual device information*/
            if ((virtual_device = device->virtual_device_list[virtual_device_index]) != NULL)
            {
                if (virtual_device->device_ready == true)
                {
                    /*Reset flags*/
                    virtual_device->device_ready = false;
                    device->virtual_device_ready_count--;

                    /*UPnP root device is enabled*/
                    if (device->upnp_device_enable == true)
                    {
                        /*This virtual device is actually enabled and being advertised on network*/
                        if (virtual_device->device_enabled == true)
                        {
                            if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED) == true)
                            {
                                /*If more than one virtual devices on this UPnP root device are currently enabled,
                                                    disable root device first and re-adertise it after disabling the requested virtual device*/
                                if (device->virtual_device_enable_count > 1U)
                                {
                                    if (SSM_UPNP_RootDevice_Enable(true,
                                                                   (uint32_t)SSM_UPNP_DeviceType_LastValue,
                                                                   device,
                                                                   device->expiry_time) != SSM_UPNP_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_WARN(("Failed to enable UPnP root device %s", device->device_type));
                                    }
                                    else
                                    {
                                        virtual_device->device_enabled = false;
                                        status = SSM_UPNP_STATUS_OK;
                                        SSM_UPNP_DBG_INFO(("Device %d is successfully disabled, re-advertise UPnP root device %s", device_handle, device->device_type));
                                    }
                                }
                                /*Unregister UPnP root device if only one virtual device is currently enabled*/
                                else if (SSM_UPNP_Device_UnRegister(device) != SSM_UPNP_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_WARN(("Failed to unregister device %d", device->upnp_device_handle));
                                }
                                else
                                {
                                    status = SSM_UPNP_STATUS_OK;
                                }

                                if (status == SSM_UPNP_STATUS_OK)
                                {
                                    virtual_device->device_enabled = false;
                                    device->virtual_device_enable_count = 0U;
                                    status = SSM_UPNP_STATUS_OK;
                                    SSM_UPNP_DBG_INFO(("Device %d is disabled", device_handle));
                                }
                            }
                            else
                            {
                                status = SSM_UPNP_STATUS_OK;
                                SSM_UPNP_DBG_INFO(("UPnP is not initialised"));
                            }
                        }
                        else
                        {
                            status = SSM_UPNP_STATUS_OK;
                            SSM_UPNP_DBG_INFO(("Device %d is not being advertised on the network", device_handle));
                        }
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_OK;
                        SSM_UPNP_DBG_INFO(("UPnP root device is not enabled"));
                    }
                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("Device %d is not enabled", device_handle));
                }

                /* Unlock device mutex */
                if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to get virtual device data"));
            }

        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Failed to lock device mutex, device type %s, device handle %d", device->device_type, device_handle));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Invalid device handle %d", device_handle));
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/** @brief Get Unique Device Name (UDN) from Device Type
    @param[in]  device_type  UPNP device type
    @param[out] udn Unique Device Name
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised
    @post udn retrieved
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_GetDeviceUDN(const char *device_type, char *udn)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_THR_Mutex_t *device_mutex;
    SSM_UPNP_Device *device;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_GetDeviceUDN");

    memset (udn, 0, (size_t)SSM_UPNP_DEVICE_UDN_SIZE);

    status = SSM_UPNP_Device_RootDevice_get(device_type, &device, &device_mutex);

    if (status == SSM_UPNP_STATUS_OK)
    {
        if (SYSTEMUTIL_THR_MutexLock(device_mutex)== SYSTEMUTIL_STATUS_OK)
        {
            strncpy(udn, device->UDN, SSM_UPNP_DEVICE_UDN_SIZE);
            udn[SSM_UPNP_DEVICE_UDN_SIZE - 1U] = '\0';
            if (strlen(udn) == 0U)
            {
                /* if UDN is empty string, then the device is not yet initialised, but the structure exist */
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_WARN(("Device %s is not yet initialised",device_type));
            }
            if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex, device type %s", device->device_type));
            }
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to lock device mutex %s", device_mutex));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/** @brief Retrieve the last UPNP exception. A client can call this when SSMs device API returns an error status to determine if a UPNP exception has occurred.
               Exception is cleared on return.
    @param[in]  device_handle Device handle
    @param[out] exception The exception which has occurred since las call
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre
    @post Set property value.
    Reasons for failure:
     -#
     -#
    This is a blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_GetLastUpnpException (
    SSM_UPNP_DeviceHdl device_handle,
    SYSTEM_EXCEPTION_Type *exception)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device *device = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_GetLastUpnpException");

    if(exception != NULL)
    {
        /*Get upnp root device index and virtual device index by virtual device handle*/
        if (SSM_UPNP_Device_VirtualDevice_get(device_handle, &device, &device_mutex, &virtual_device_index) == SSM_UPNP_STATUS_OK)
        {
            /*Lock device mutext*/
            if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
            {
                *exception = SSM_UPNP_UPNPErrorToSYSTEM_EXCEPTION(device->last_upnp_error);

                device->last_upnp_error = UPNP_E_SUCCESS;
                status = SSM_UPNP_STATUS_OK;

                /* Unlock device mutex */
                if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to lock device mutex, device type %s, device handle %d", device->device_type, device_handle));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid device handle %d", device_handle));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("exception is NULL", exception));
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}


/**@brief Create a UPNP service instance.
 *
 * This will use the schema of the device for the service. This method is deprecated in favour of
 * #SSM_UPNP_Device_CreateServiceEx which allows the schema of the service to be defined
 * separately to the schema of the device.
 *
   @param[in]  device_handle Device handle
   @param[in]  service_file_name File name representing the UPnP service description (with full path)
   @param[in]  service_type Service type
   @param[in]  service_version Service_version
   @param[out] service_handle Handle for the service
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised and the service type is known.
   @post Service instance created.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateService( SSM_UPNP_DeviceHdl device_handle,
                                                    const char* service_file_name,
                                                    const char* service_type,
                                                    uint8_t service_version,
                                                    SSM_UPNP_ServiceHdl *service_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    char * UPnP_device_domain = strstr(g_UPnP_Device_Schema, "-");
    if (NULL != UPnP_device_domain)
    {
        UPnP_device_domain++;

        status = SSM_UPNP_Device_CreateServiceEx( device_handle,
                                                         service_file_name,
                                                         UPnP_device_domain,
                                                         service_type,
                                                         service_version,
                                                         service_handle );
    }

    return status;
}

/**@brief Create a UPNP service instance.
   @param[in]  device_handle Device handle
   @param[in]  service_file_name File name representing the UPnP service description (with full path)
   @param[in]  service_domain Service domain
   @param[in]  service_type Service type
   @param[in]  service_version Service_version
   @param[out] service_handle Handle for the service
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised and the service type is known.
   @post Service instance created.
   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_CreateServiceEx( SSM_UPNP_DeviceHdl device_handle,
                                                      const char* service_file_name,
                                                      const char* service_domain,
                                                      const char* service_type,
                                                      uint8_t service_version,
                                                      SSM_UPNP_ServiceHdl *service_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Document_t service_desc_doc = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    uint8_t service_desc_dir[SSM_UPNP_DES_DIR_SIZE];
    char serviceId[SSM_UPNP_SERVICE_ID_SIZE];
    char serviceType[SSM_UPNP_SERVICE_TYPE_SIZE];
    SSM_UPNP_Service *current_service_node = NULL;
    uint32_t previous_service_count = 0U;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device *root_device = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_node_data = NULL;


    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_CreateServiceEx");

    /*Invalid parameters*/
    if ((service_file_name == NULL) || (service_type == NULL) || (service_handle == NULL) || (service_domain == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters on device handle %d",device_handle));
    }
    else if (strlen(service_file_name) == 0U)
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters: service_file_name is empty string"));
    }
    else if (strlen(service_type) == 0U)
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters: service_type is empty string"));
    }
    else if (service_version == 0U)
    {
        SSM_UPNP_DBG_WARN(("Invalid parameters: service version is 0"));
    }
    else if (SSM_UPNP_Device_VirtualDevice_get(device_handle, &root_device, &device_mutex, &virtual_device_index) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_WARN(("Could not get virtual device details"));
    }
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Could not lock the root device mutex"));
    }
    else
    {
        /* Start with success status */
        status = SSM_UPNP_STATUS_OK;

        /* Check if this service is already created */
        (void)snprintf(serviceId, SSM_UPNP_SERVICE_ID_SIZE, "urn:%s:serviceId:%s",
                       service_domain,
                       service_type);

        list_node = SYSTEMUTIL_DLIST_Find(root_device->service_list,
                                          serviceId,
                                          SSM_UPNP_FindListNode_ServiceById);
        if(list_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            /* This service is already created */
            SSM_UPNP_DBG_WARN(("Service '%s' is already created, service type %s, service version %d",
                                      serviceId,
                                      service_type,
                                      service_version));
            status = SSM_UPNP_STATUS_ERROR;
            /*Unlock device mutex*/
            if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Could not unlock the root device mutex"));
            }
        }
    }

    if ((status == SSM_UPNP_STATUS_OK) && (root_device != NULL))
    {
        status = SSM_UPNP_CreateListNode(sizeof(SSM_UPNP_Service), SSM_UPNP_ListNodeTypeService, &list_node_data);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            SSM_UPNP_DBG_ERROR(("Cannot create list node for service..."));
        }
        else
        {
            current_service_node = (SSM_UPNP_Service *)list_node_data->node_data;
        }

        if ((current_service_node != NULL) && (status == SSM_UPNP_STATUS_OK) && (service_file_name != NULL))
        {
            /*Construct ServiceType*/
            /* For DIAL device, the DIAL specification, mandates the service-type to be urn:<service-domain>:service:<service-type>:<version>,
               where-as for other UPnP devices, the service-type is urn:shcemas-<servicey-domain>:<service-type>:<version>*/
            if (root_device->local_device_type == SSM_UPNP_DeviceType_Dial)
            {
                (void)snprintf(serviceType, SSM_UPNP_SERVICE_TYPE_SIZE, "urn:%s:service:%s:%d",
                               service_domain,
                               service_type,
                               service_version);
            }
            else
            {
                (void)snprintf(serviceType, SSM_UPNP_SERVICE_TYPE_SIZE, "urn:schemas-%s:service:%s:%d",
                               service_domain,
                               service_type,
                               service_version);
            }

            /*Parse ServiceType*/
            SSM_UPNP_StringCopy(current_service_node->ServiceType, serviceType, (size_t)SSM_UPNP_SERVICE_TYPE_SIZE - 1U);

            /*Parse service version*/
            current_service_node->service_version = service_version;

            /*Construct serviceID*/
            (void)snprintf(serviceId, SSM_UPNP_SERVICE_ID_SIZE, "urn:%s:serviceId:%s",
                           service_domain,
                           service_type);

            SSM_UPNP_StringCopy(current_service_node->ServiceId, serviceId, (size_t)SSM_UPNP_SERVICE_ID_SIZE - 1U);

            /*Store service description file name in service data structure*/
            SSM_UPNP_StringCopy(current_service_node->serviceDesc_name, service_file_name, (size_t)SSM_UPNP_SERVICE_DESC_NAME_MAXLEN - 1U);

            current_service_node->numAction = 0U;

            /*Construct service description xml file path*/
            SSM_UPNP_StringCopy((char *)service_desc_dir, f_SSM_UPNP_desc_root_dir, (size_t)SSM_UPNP_DES_DIR_SIZE - 1U);
            SSM_UPNP_StringCat((char *)service_desc_dir, "/", (size_t)SSM_UPNP_DES_DIR_SIZE);
            SSM_UPNP_StringCat((char *)service_desc_dir, service_file_name, (size_t)SSM_UPNP_DES_DIR_SIZE);
            SSM_UPNP_DBG_INFO(("Service description dir -- %s", service_desc_dir));

            /*Parse service description xml file*/
            SSM_UPNP_DBG_INFO(("Parsing service description XML file"));
            if (SYSTEMUTIL_XML_LoadDocument(service_desc_dir, &service_desc_doc, g_SSM_UPNP_xml_ctx) == SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Service description XML is %s\n",service_desc_doc);

                /*Extract service information from service description xml doc*/
                /*Extract action related information*/
                if (SSM_UPNP_Service_ActionInfo_Extract(current_service_node,
                                                        service_desc_doc,
                                                        service_type) == SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_INFO(("Successfully extract action related information"));
                    /*Extract state variable related information*/
                    if (SSM_UPNP_Service_StateVar_Info_Extract(current_service_node,
                                                               service_desc_doc,
                                                               service_type) != SSM_UPNP_STATUS_OK)
                    {
                        status= SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_WARN(("Failed to extract state variable information from service description XML '%s'",service_desc_dir));
                    }
                    else
                    {
                        /*Successfully created the service*/
                        status = SSM_UPNP_STATUS_OK;
                        SSM_UPNP_DBG_INFO(("Successfully extract state variable information from service description XML '%s'", service_desc_dir));
                    }
                }
                else
                {
                    status= SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_WARN(("Failed to extract action information from service description XML '%s'",service_desc_dir));
                }
            }
            else
            {
                status= SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_WARN(("Failed to parse '%s' service description document",service_desc_dir));
            }

            if ((status == SSM_UPNP_STATUS_OK) && (service_handle != NULL))
            {
                /* Service has been created successfully, so pass service handle to SSM client */
                *service_handle = f_SSM_UPNP_service_handle;
                current_service_node->service_handle = f_SSM_UPNP_service_handle;

                status = SSM_UPNP_DlistNodeAppend(root_device->service_list, list_node_data);
                if (SYSTEM_STATUS_IS_OK(status))
                {
                    previous_service_count = root_device->virtual_device_list[virtual_device_index]->service_count;

                    /*Keep a copy of service handle in virtual device list*/
                    root_device->virtual_device_list[virtual_device_index]->service_list[previous_service_count]->service_handle = f_SSM_UPNP_service_handle;
                    root_device->virtual_device_list[virtual_device_index]->service_count++;

                    /* Increase service counter applied on this device */
                    root_device->service_count++;
                    f_SSM_UPNP_service_handle++;
                    SSM_UPNP_DBG_INFO(("Succeed to create service %s, service handle %d", service_type, *service_handle));
                }
            }

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                status= SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_WARN(("Failed to create service %s", service_type));
                /*Destroy the service node as service is not created successfully*/
                if (current_service_node != NULL)
                {
                    if (SSM_UPNP_DestroyListNode(list_node_data) != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_WARN(("Failed to free the node"));
                    }
                }
            }

            /* Free service description XML */
            if (service_desc_doc != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
            {
                SYSTEMUTIL_XML_Document_free(service_desc_doc);
            }
        }

        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Could not unlock the root device mutex"));
        }
    }

    if ((status != SSM_UPNP_STATUS_OK) && (service_handle != NULL))
    {
        *service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;

}

/**@brief Destroy a UPNP service instance.
   @param[in]  service_handle Service handle
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised.
   @post Service instance destroyed.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_DestroyService( SSM_UPNP_ServiceHdl service_handle )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device *device = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_Service *service_node = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_DestroyService");

    /*Check if srevice handle is valid or not*/
    if (SSM_UPNP_Service_VirtualDevice_get(service_handle,
                                           &device,
                                           &device_mutex,
                                           &virtual_device_index,
                                           &service_node) == SSM_UPNP_STATUS_OK)
    {
        /*Lock device mutext*/
        if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
        {
            /*Only destroy service when this virtual device is disabled*/
            if (device->virtual_device_list[virtual_device_index]->device_ready == true)
            {
                SSM_UPNP_DBG_ERROR(("Can not destroy service as device %d is enabled", service_handle, device->virtual_device_list[virtual_device_index]->device_handle));
            }
            else
            {
                /*Remove service from virtual service list*/
                if (SSM_UPNP_VirtualService_Remove(device, virtual_device_index, service_handle) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to remove service %d from virtual service list", service_handle));
                }
                /*Destroy service data in internal data structure*/
                else if (SSM_UPNP_Service_Remove(device, service_handle) != SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to remove service %d data", service_handle));
                }
                else
                {
                    status = SSM_UPNP_STATUS_OK;
                    SSM_UPNP_DBG_INFO(("Successfully destroyed service %d node", service_handle));
                }
            }

            /* Unlock device mutex */
            if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP device mutex"));
            }
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Invalid service 0x%x", service_handle));
    }

    service_node = service_node;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}


/**@brief Adds a synchronous callback on a service action for a particular service instance
   @param[in] service_handle Service handle
   @param[in] action_name Action name - If NULL then affects all actions
   @param[in] callback Pointer to function called when action is invoked
   @param[in] connection_handle Set if callback to be called via IPC
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised.
   @post Synchronous Action Callback added

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddSyncCallback( SSM_UPNP_ServiceHdl service_handle,
                                                                    const char * action_name,
                                                                    SSM_UPNP_Service_Action_Sync_Callback_t callback)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_ServiceAction_AddSyncCallback");

    if (SSM_UPNP_Device_ServiceAction_Addcallback( service_handle,
                                                   action_name,
                                                   callback,
                                                   NULL,
                                                   true) != SSM_UPNP_STATUS_OK)
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Failed to add sync action callback for action '%s'",action_name));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Adds a asynchronous callback on a service action for a particular service instance
   @param[in] service_handle Service handle
   @param[in] action_name Action name - If NULL then affects all actions
   @param[in] callback Pointer to function called when action is invoked
   @param[in] connection_handle Set if callback to be called via IPC
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  UPNP have been initialised.
   @post Asynchronous Action Callback added

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_AddAsyncCallback( SSM_UPNP_ServiceHdl service_handle,
                                                                     const char* action_name,
                                                                     SSM_UPNP_Service_Action_Async_Callback_t callback)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_ServiceAction_AddAsyncCallback");

    if (SSM_UPNP_Device_ServiceAction_Addcallback( service_handle,
                                                         action_name,
                                                         NULL,
                                                         callback,
                                                         false) != SSM_UPNP_STATUS_OK)
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Failed to add async action callback for action '%s'",action_name));
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}


/**@brief Asynchronous response by the client for an action request previously sent
   @param[in] service_handle Service handle
   @param[in] action_name Action name
   @param[in] action_request Action request SYSTEMUTIL XML node which was sent to the client
              earlier by SSM. SSM retains the ownership of this node.
   @param[out]action_result Action result SYSTEMUTIL XML node. Client passes back the
              node to SSM.
   @param[in] p_error_code - Error code if the action failed to complete
   @param[in] p_error_text - Error text if the action failed to complete
   @param[in] cookie       - SSM UPNP data pointer passed during the action request
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  SSM UPNP Asynchronous action has been requested
   @post Action results obtained

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_ServiceActionResults( SSM_UPNP_ServiceHdl service_handle,
                                                    const char* action_name,
                                                    SYSTEMUTIL_XML_Node_t action_request,
                                                    SYSTEMUTIL_XML_Node_t action_result,
                                                    int32_t *p_error_code,
                                                    char **p_error_text,
                                                    void* cookie )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    int error_code = SSM_UPNP_SOAP_E_ACTION_FAILED;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device *device = NULL;
    SSM_UPNP_DeviceAction *p_action = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_Service *service_node = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_ServiceActionResults");

    /*Check if service handle is valid or not*/
    if (SSM_UPNP_Service_VirtualDevice_get(service_handle,
                                           &device,
                                           &device_mutex,
                                           &virtual_device_index,
                                           &service_node) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_WARN(("Service no longer exists %d, result for action '%s'", service_handle,action_name));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else if (cookie == NULL)
    {
        SSM_UPNP_DBG_WARN(("Invalid Cookie Passed, action '%s'",action_name));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        p_action = (SSM_UPNP_DeviceAction *) cookie;

        SSM_UPNP_DBG_INFO(("action %s cookie %p", action_name, p_action->p_completion_sem));

        if (strcmp(p_action->ActionName, action_name) ==0 )
        {
            /*Parse error code/string to action request event which will be sent to UPnP*/
            if (p_error_code != NULL)
            {
                error_code = *p_error_code;
                SSM_UPNP_DBG_INFO(("Got action %s result from SSM client with error code %d", action_name, error_code));
                if (error_code != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
                {
                    if ((p_error_text != NULL) && (*p_error_text != NULL))
                    {
                        SSM_UPNP_DBG_INFO(("Parsing error text: %s to UPnP action request event", *p_error_text));
                        SSM_UPNP_StringCopy(p_action->ErrStr, *p_error_text, (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Error text is NULL"));
                        SSM_UPNP_StringCopy(p_action->ErrStr, "Action Failed", (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
                        SSM_UPNP_DBG_INFO(("Set error text as %s in UPnP action request event data structure", p_action->ErrStr));
                    }
                }
            }
            else
            {
                /*Set error code as success if no error returned by SSM Client*/
                SSM_UPNP_DBG_INFO(("Error code is NULL"));
                error_code = SSM_UPNP_SOAP_E_ACTION_SUCCESS;
                SSM_UPNP_DBG_INFO(("Got action %s result from SSM client, set error code in UPnP action request event as %d", action_name, error_code));
            }

            SSM_COMPONENT_TEST_PRINT_NODE("Action %s request XML node is %s\n",(char*)action_name,action_request);
            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Action response XML parsed back by SSM Client is %s\n",
                                               SYSTEMUTIL_XML_Node_getOwnerDocument(action_result));

            /*Action result XML is formatted*/
            SSM_UPNP_DBG_INFO(("Action '%s' result XML is formatted successfully",action_name));

            p_action->ActionResult = SYSTEMUTIL_XML_Node_getOwnerDocument(action_result);

            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Action result XML is %s\n",p_action->ActionResult);

            /*Fill error code in action request event*/
            p_action->ErrCode = error_code;
        }
        else
        {
            status = SSM_UPNP_STATUS_ERROR;
            error_code = SSM_UPNP_SOAP_E_INVALID_ACTION;
            SSM_UPNP_StringCopy(p_action->ErrStr, "Invalid action", (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
            /*Fill error code in action request event*/
            p_action->ErrCode = error_code;
            SSM_UPNP_DBG_WARN(("Invalid action '%s' xml=[%s] on service %d", action_name, p_action->ActionName,service_handle));
        }

        if (SSM_UPNP_DM_HANDLE_INVALID == p_action->dm_handle)
        {
             /* Post semaphore to indicate action request processing is completed. For failure cases, the semaphore wait will time out */
            (void)sem_post(p_action->p_completion_sem);
            SSM_UPNP_DBG_INFO(("Post UPnP Action semaphore"));
        }
        else
        {
            /* Find the DM who called this action and send them the response */
            if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyActionResults(p_action)))
            {
                SSM_UPNP_DBG_WARN(("Failed to notify action '%s' results to DM client",action_name));
            }

        }
    }

    action_request = action_request;
    action_result = action_result;
    p_error_code = p_error_code;
    p_error_text = p_error_text;
    device = device;
    device_mutex = device_mutex;
    service_node = service_node;
    virtual_device_index = virtual_device_index;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Get a list of state variables for a service instance
   @param[in]  service_handle Service handle
   @param[in]  num_variables Number of variables
   @param[in] p_names Names of State variables
   @param[out] p_values Values of State variables
   @param[in] ipc_call Flag indicates if it is an IPC call
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Service un-registration successful.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_GetStateVariablesAsStrings( SSM_UPNP_ServiceHdl  service_handle,
                                                                         size_t num_variables,
                                                                         char** p_names,
                                                                         char** p_values)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device *root_device = NULL;
    SYSTEMUTIL_THR_Mutex_t * device_mutex = NULL;
    SSM_UPNP_Service *current_service_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;
    SSM_UPNP_StateVar_Info *state_var_info = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Service_GetStateVariablesAsStrings");

    if ((p_names == NULL) || (p_values == NULL) || (service_handle == SSM_UPNP_SERVICE_HDL_INVALID))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    /*Get root device data, service data by service handle*/
    else if (SSM_UPNP_Service_VirtualDevice_get(service_handle,
                                                &root_device,
                                                &device_mutex,
                                                &virtual_device_index,
                                                &current_service_node) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to get service %d information", service_handle));
    }
    /* Lock mutex */
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        status = SSM_UPNP_STATUS_OK;
        /*Parse all state variables*/
        if (current_service_node->state_var_list != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            for (i=0U; i<num_variables; i++)
            {
                if (p_names[i] != NULL)
                {
                    list_node = SYSTEMUTIL_DLIST_Find(current_service_node->state_var_list,
                                                      p_names[i],
                                                      SSM_UPNP_FindListNode_StateVarByName);
                    if(list_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                    {
                        /* Get node data */
                        list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                        state_var_info = (SSM_UPNP_StateVar_Info *)(list_data->node_data);
                        if (state_var_info != NULL)
                        {
                            if(state_var_info->VariableStrVal != NULL)
                            {
                                SSM_UPNP_DBG_INFO(("Get state variable %s value %s", p_names[i], state_var_info->VariableStrVal));

                                SSM_UPNP_StringCopy(p_values[i], state_var_info->VariableStrVal, strlen(state_var_info->VariableStrVal));
                                SSM_UPNP_DBG_INFO(("Passing p_values[%u] %s", i, p_values[i]));
                            }
                            else
                            {
                                SSM_UPNP_DBG_ERROR(("Error in list data while searching for %s variable", p_names[i]));
                                status = SSM_UPNP_STATUS_ERROR;
                            }
                        }
                        else
                        {
                            SSM_UPNP_DBG_ERROR(("Error in list for service handle %u while searching for %s variable", service_handle,p_names[i]));
                            status = SSM_UPNP_STATUS_ERROR;
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_WARN(("Unable to find the variable %s in service handle %u", p_names[i],service_handle));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
                else
                {
                    SSM_UPNP_DBG_WARN(("Variable name %x passed as NULL", i));
                    status = SSM_UPNP_STATUS_ERROR;
                }
                if (status != SSM_UPNP_STATUS_OK)
                {
                    i = num_variables;
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("State variable list empty for service handle %u",service_handle));
            status = SSM_UPNP_STATUS_ERROR;
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Failed to lock device mutex"));
    }

    p_names = p_names;
    p_values = p_values;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Get a list of state variables for a service instance as an XML node
   @param[in]  service_handle Service handle
   @param[in]  num_variables Number of variables
   @param[in]  p_names Names of State variables
   @param[out] p_xml_nodes Values of State variables as XML nodes
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Service un-registration successful.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_GetStateVariablesAsXML( SSM_UPNP_ServiceHdl  service_handle,
                                                              size_t num_variables,
                                                              char** p_names,
                                                              SYSTEMUTIL_XML_Document_t *p_xml_nodes )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t i = 0U;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_Device*root_device = NULL;
    SSM_UPNP_Service *current_service_node = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;
    SSM_UPNP_StateVar_Info *state_var_info = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Service_GetStateVariablesAsXML");

    if ((p_names == NULL) || (service_handle == SSM_UPNP_SERVICE_HDL_INVALID) || (p_xml_nodes == NULL))
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    /*Get root device data, service data by service handle*/
    else if (SSM_UPNP_Service_VirtualDevice_get(service_handle,
                                           &root_device,
                                           &device_mutex,
                                           &virtual_device_index,
                                           &current_service_node) != SSM_UPNP_STATUS_OK)
    {

        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Failed to get service %d information", service_handle));
    }
    /* Lock mutex */
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /* Parse all state variables */
        if (current_service_node->state_var_list != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            SYSTEMUTIL_XML_Node_t node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
            for (i=0U; i<num_variables; i++)
            {
                status = SSM_UPNP_STATUS_ERROR;
                if(p_names[i] != NULL)
                {
                    list_node = SYSTEMUTIL_DLIST_Find(current_service_node->state_var_list,
                                                      p_names[i],
                                                      SSM_UPNP_FindListNode_StateVarByName);
                    if(list_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                    {
                        /* Get node data */
                        list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                        state_var_info = (SSM_UPNP_StateVar_Info *)(list_data->node_data);
                        if (state_var_info != NULL)
                        {
                            if(state_var_info->state_var_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
                            {

                                if((node = SYSTEMUTIL_XML_Node_cloneNode((SYSTEMUTIL_XML_Node_t)state_var_info->state_var_xml,
                                                                          true,
                                                                          g_SSM_UPNP_xml_ctx)) != SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                                {
                                    SSM_UPNP_DBG_INFO(("Cloned the node successfully"));
                                    p_xml_nodes[i] = (SYSTEMUTIL_XML_Document_t)node;
                                    status = SSM_UPNP_STATUS_OK;
                                }
                                else
                                {
                                    SSM_UPNP_DBG_ERROR(("Unable to clone the node"));
                                }
                            }
                            else
                            {
                                SSM_UPNP_DBG_ERROR(("Error in service handle %d list data while searching for %s variable ",service_handle, p_names[i]));
                            }
                        }
                        else
                        {
                            SSM_UPNP_DBG_ERROR(("Error in service handle %d list while searching for %s variable", p_names[i]));
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_WARN(("Unable to find the variable %s in service handle %d list", p_names[i],service_handle));
                    }
                }
                else
                {
                    SSM_UPNP_DBG_WARN(("Variable name %x passed as NULL", i));
                }
                if( status == SSM_UPNP_STATUS_ERROR )
                {
                    i = num_variables;
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("State variable list empty for service handle %d",service_handle));
            status = SSM_UPNP_STATUS_ERROR;
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Failed to lock device %u mutex", virtual_device_index));
    }

    p_names = p_names;
    p_xml_nodes = p_xml_nodes;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Set a list of state variables for a service instance
   @param[in]  service_handle Service handle
   @param[in]  num_variables Number of variables
   @param[in]  p_names Names of State variables
   @param[in]  p_values Values of State variables
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Set state variables operations successful.

   Reasons for failure:
    -#
    -#

    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_SetStateVariablesFromStrings( SSM_UPNP_ServiceHdl service_handle,
                                                                           size_t num_variables,
                                                                           const char** p_names,
                                                                           const char** p_values )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U, virtual_device_index = 0U, num_failed = 0U;
    int j;
    SSM_UPNP_Service *current_service_node = NULL;
    char *state_var_name[SSM_UPNP_STATE_VAR_MAX];
    char *state_var_value[SSM_UPNP_STATE_VAR_MAX];
    int state_var_eventing_count = 0;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_Device *root_device = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;
    SSM_UPNP_StateVar_Info *state_var_info = NULL;
    int l_upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Service_SetStateVariablesFromStrings");

    if ((num_variables == 0U) || (p_names == NULL) || (p_values == NULL) || (service_handle == SSM_UPNP_SERVICE_HDL_INVALID))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    /*Get root device data, service data by service handle*/
    else if (SSM_UPNP_Service_VirtualDevice_get(service_handle,
                                                &root_device,
                                                &device_mutex,
                                                &virtual_device_index,
                                                &current_service_node) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to get root device data"));
    }
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to lock SSM UPNP mutex"));
    }
    else
    {
        if ((*p_names != NULL) && (*p_values != NULL) && (num_variables != 0U))
        {
            if (current_service_node->state_var_list == SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
            {
                SSM_UPNP_DBG_ERROR(("State variable list empty"));
            }
            else
            {
                /*Initialise stuff here*/
                for (i=0U; i<SSM_UPNP_STATE_VAR_MAX; i++)
                {
                    state_var_name[i] = NULL;
                    state_var_value[i] = NULL;
                }

                for (i=0U; i<num_variables; i++)
                {
                    if(p_names[i] != NULL)
                    {
                        list_node = SYSTEMUTIL_DLIST_Find(current_service_node->state_var_list,
                                                          p_names[i],
                                                          SSM_UPNP_FindListNode_StateVarByName);
                        if(list_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                        {
                            /* Get node data */
                            list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            state_var_info = (SSM_UPNP_StateVar_Info *)(list_data->node_data);
                            if (state_var_info != NULL)
                            {
                                if (state_var_info->state_var_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
                                {
                                    SSM_UPNP_DBG_WARN(("Erasing the old (XML) value for %s", p_names[i]));
                                    SYSTEMUTIL_XML_Document_free(state_var_info->state_var_xml);
                                    state_var_info->state_var_xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
                                }

                                SSM_UPNP_DBG_INFO(("Found state variable from the list"));
                                status = SSM_UPNP_STATUS_OK;

                                if (p_values[i] == NULL)
                                {
                                    SSM_UPNP_DBG_INFO(("No.%d state variable value is null", i+1U));
                                    status = SSM_UPNP_STATUS_ERROR;
                                    num_failed++;
                                }

                                if (status == SSM_UPNP_STATUS_OK)
                                {
                                    /*Set state variable*/
                                    (void) SSM_UPNP_StringCopyAndAlloc(&(state_var_info->VariableStrVal), p_values[i], strlen(p_values[i]));
                                    SSM_UPNP_DBG_INFO(("Set state variable '%s' with value '%s'", state_var_info->VariableName, state_var_info->VariableStrVal));
                                    status = SSM_UPNP_STATUS_OK;

                                    /*Fill in the internal array with state variables for eventing*/
                                    if (state_var_info->sendEvents ==  true)
                                    {
                                        SSM_UPNP_DBG_INFO(("State variable '%s': sendEvents flag is true", state_var_info->VariableName));
                                        state_var_name[state_var_eventing_count] = (char *)p_names[i];
                                        state_var_value[state_var_eventing_count] = (char *)p_values[i];
                                        state_var_eventing_count++;
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("No need to send eventing message for state variable %s, counter %d", state_var_info->VariableName, state_var_eventing_count));
                                    }
                                }
                                else
                                {
                                    SSM_UPNP_DBG_WARN(("Can not set state variable '%s'", p_names[i]));
                                    num_failed++;
                                }
                            }
                            else
                            {
                                SSM_UPNP_DBG_WARN(("Invalid state variable: '%s'", p_names[i]));
                                num_failed++;
                            }
                        }
                    }
                }
            }

            /*Notify SSM clients of state variables changes*/
            if(root_device->upnp_device_enable == true)
            {
                if ((status == SSM_UPNP_STATUS_OK) && (i == num_variables) && (state_var_eventing_count > 0))
                {
                    for (j=0; j < state_var_eventing_count; j++)
                    {
                        SSM_UPNP_DBG_INFO(("About to send eventing message for state variables' %s' with value '%s'", state_var_name[j], state_var_value[j]));
                    }

                    l_upnp_status = UpnpNotify(root_device->upnp_device_handle,
                                               root_device->UDN,
                                               current_service_node->ServiceId,
                                               (const char**)state_var_name,
                                               (const char**)state_var_value,
                                               state_var_eventing_count);
                    if (l_upnp_status == UPNP_E_SUCCESS)
                    {
                        status = SSM_UPNP_STATUS_OK;
                        SSM_UPNP_DBG_MIL(("UPnP clients notified with changed state variables for this service type %s: ",
                                                 current_service_node->ServiceType));
                        for(i = 0U; i < num_variables; i++)
                        {
                            SSM_UPNP_DBG_MIL(("Variable %d: '%s'", i, p_names[i]));
                        }
                    }
                    else
                    {
                        root_device->last_upnp_error = l_upnp_status;
                        for (j = 0; j < state_var_eventing_count;j++)
                        {
                            if ((state_var_name[j] != NULL) && (state_var_value[j]))
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_WARN(("Failed to notify UPnP client that state variable '%s' is changed as new value '%s'", state_var_name[j], state_var_value[j]));
                            }
                        }
                    }

                    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyStateVariables(root_device,
                                                         (const char *)current_service_node->ServiceId,
                                                         (const char**)state_var_name,
                                                         (uint32_t)state_var_eventing_count)))
                    {
                        SSM_UPNP_DBG_WARN(("Failed to notify DM client with state variable changes"));
                    }

                }
            }

            /* Check for any errors and report back */
            if (num_failed > 0U)
            {
                SSM_UPNP_DBG_WARN(("Failed to set state variable %d out of %d", num_failed, num_variables));
                status = SSM_UPNP_STATUS_ERROR;
            }
        }

        /*Unlock device mutex*/
        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
        }
    }


    p_values = p_values;
    p_names = p_names;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Set a list of state variables for a service instance as a XML node
   @param[in] service_handle Service handle
   @param[in] num_variables Number of variables to set
   @param[in] p_names Variable names
   @param[in] p_xml_doc XML document containing variable values. SSM owns this
              node and deletes it upon sending it to the clients.
   @retval #SSM_UPNP_STATUS_OK
   @retval #SSM_UPNP_STATUS_ERROR
   @pre  Service should have been registered earlier.
   @post Set state variables operations successful.

   Reasons for failure:
    -#
    -#

   This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_Service_SetStateVariablesFromXML( SSM_UPNP_ServiceHdl service_handle,
                                                                size_t num_variables,
                                                                const char** p_names,
                                                                SYSTEMUTIL_XML_Document_t p_xml_doc )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U, virtual_device_index = 0U, num_failed = 0U, num_failed_prev = 0U;
    SSM_UPNP_Service *current_service_node = NULL;
    SYSTEMUTIL_XML_Document_t event_xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t  propertyset_node = SSM_SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Element_t property_node = SSM_SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t  cloned_node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_NodeList_t var_node_list= SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t  var_node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    bool state_var_found = false;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_Device *root_device = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;
    SSM_UPNP_StateVar_Info *state_var_info = NULL;
    int l_upnp_status = UPNP_E_SUCCESS;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Service_SetStateVariablesFromXML");

    if ( (num_variables == 0U) || (p_names == NULL) ||
         (p_xml_doc == SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE) ||
         (service_handle == SSM_UPNP_SERVICE_HDL_INVALID) )
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    /*Get root device data, service data by service handle*/
    else if (SSM_UPNP_Service_VirtualDevice_get(service_handle,
                                                &root_device,
                                                &device_mutex,
                                                &virtual_device_index,
                                                &current_service_node) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to get root device data"));
    }
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Failed to lock SSM UPNP mutex"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        for (i=0U; i<num_variables; i++)
        {
            /*Resest flag*/
            state_var_found = false;
            SSM_UPNP_DBG_INFO(("Start to set No.%d state variable", i+1U));

            if( p_names[i] != NULL )
            {
                list_node = SYSTEMUTIL_DLIST_Find(current_service_node->state_var_list,
                                                  p_names[i],
                                                  SSM_UPNP_FindListNode_StateVarByName);
                if(list_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    /* Get node data */
                    list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                    state_var_info = (SSM_UPNP_StateVar_Info *)(list_data->node_data);

                    /*Find out the state variable from service list*/
                    if (state_var_info != NULL)
                    {
                        state_var_found = true;
                        SSM_UPNP_DBG_INFO(("Found service variable from the list: '%s'", p_names[i]));
                        if (state_var_info->VariableStrVal != NULL)
                        {
                            SSM_UPNP_DBG_WARN(("Erasing the old (text) value for '%s'", p_names[i]));
                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle,
                                                         state_var_info->VariableStrVal);
                            state_var_info->VariableStrVal = NULL;
                        }

                        /*Store state variable xml in SSM service data structure*/
                        /*If the state variable has an xml doc, free it first*/
                        if (state_var_info->state_var_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
                        {
                            SYSTEMUTIL_XML_Document_free(state_var_info->state_var_xml);
                            state_var_info->state_var_xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
                        }
                        /*Create set state variable xml, maintained by SSM*/
                        SSM_UPNP_DBG_INFO(("Create XML document which will contain state variable values in service data structure"));
                        (void)SYSTEMUTIL_XML_Document_createDocument(&(state_var_info->state_var_xml), g_SSM_UPNP_xml_ctx);
                        if (state_var_info->state_var_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
                        {
                            /*Clone the xml parsed by SCM and stored it in SSM data structure*/
                            var_node_list = SYSTEMUTIL_XML_Document_getElementsByTagName(p_xml_doc, (const uint8_t *)p_names[i]);
                            if (var_node_list != SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
                            {
                                var_node = SYSTEMUTIL_XML_NodeList_item(var_node_list, 0U);
                                if (var_node != NULL)
                                {
                                    cloned_node = SYSTEMUTIL_XML_Node_cloneNode(var_node, true, g_SSM_UPNP_xml_ctx);
                                    if (cloned_node != SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                                    {
                                        SSM_COMPONENT_TEST_PRINT_NODE("%scloned node is %s\n", "", cloned_node);
                                        /*Append cloned node to the xml owned by SSM*/
                                        if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)state_var_info->state_var_xml, cloned_node) != SYSTEMUTIL_STATUS_OK)
                                        {
                                            num_failed++;
                                            SSM_UPNP_DBG_ERROR(("Failed to append child node"));
                                            SSM_COMPONENT_TEST_PRINT_NODE("%sSet state variable xml is %s\n","",(SYSTEMUTIL_XML_Node_t)state_var_info->state_var_xml);
                                        }
                                        /*Append property set node for the state varaible if the flag is true*/
                                        else if (state_var_info->sendEvents == true)
                                        {
                                            /*Create xml doc for eventing message*/
                                            if (event_xml == NULL)
                                            {
                                                SSM_UPNP_DBG_INFO(("About to create event message XML"));
                                                if (SYSTEMUTIL_XML_Document_createDocument(&event_xml, g_SSM_UPNP_xml_ctx) == SYSTEMUTIL_STATUS_OK)
                                                {
                                                    SSM_UPNP_DBG_INFO(("Building up header for eventing message"));
                                                    /*Append propertyset node*/
                                                    if (SSM_UPNP_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)event_xml,
                                                                                              &propertyset_node,
                                                                                              (const uint8_t*)"e:propertyset",
                                                                                              "http://www.w3.org/2000/xmlns/",
                                                                                              (const uint8_t*)"xmlns:e",
                                                                                              (const uint8_t*)"urn:schemas-upnp-org:event-1-0") != SSM_UPNP_STATUS_OK)
                                                    {
                                                        num_failed++;
                                                        SSM_UPNP_DBG_ERROR(("Failed to construct event xml message"));
                                                    }
                                                }
                                            }
                                            if ((event_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE) && (propertyset_node != SSM_SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE))
                                            {
                                                if (SSM_UPNP_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)propertyset_node,
                                                                                         &property_node,
                                                                                         (uint8_t*)"e:property") == SSM_UPNP_STATUS_OK)
                                                {
                                                    SSM_UPNP_DBG_INFO(("eventing message is formatted"));
                                                    SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Eventing xml is %s\n", event_xml);

                                                    /*Append state variable node to eventing xml structure*/
                                                    cloned_node = SYSTEMUTIL_XML_Node_cloneNode(cloned_node, true, g_SSM_UPNP_xml_ctx);
                                                    if (cloned_node == SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                                                    {
                                                        num_failed++;
                                                        SSM_UPNP_DBG_ERROR(("Clone node failed"));
                                                    }
                                                    else if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)property_node, cloned_node) == SYSTEMUTIL_STATUS_OK)
                                                    {
                                                        SSM_UPNP_DBG_INFO(("Appending state variable information to event message"));
                                                        SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Event message xml is: %s\n", event_xml);
                                                    }
                                                    else
                                                    {
                                                        num_failed++;
                                                        SSM_UPNP_DBG_ERROR(("failed to append cloned node"));
                                                    }

                                                }
                                            }
                                        }
                                        /*Do not need to append variable node for the state variable as the flag is false*/
                                        else
                                        {
                                            SSM_UPNP_DBG_INFO(("State variable %s: sendEvents flag is false", state_var_info->VariableName));
                                        }
                                    }
                                    else
                                    {
                                        num_failed++;
                                        SSM_UPNP_DBG_ERROR(("Failed to clone xml"));
                                    }
                                }

                                SYSTEMUTIL_XML_NodeList_free(var_node_list);
                            }
                            else
                            {
                                num_failed++;
                                SSM_UPNP_DBG_WARN(("Can not find state variable from xml"));
                            }
                        }
                    }
                    else
                    {
                        num_failed++;
                        SSM_UPNP_DBG_WARN(("State variable data not found for %s", p_names[i]));
                    }
                }
                else
                {
                    num_failed++;
                    SSM_UPNP_DBG_ERROR(("List node not found for %s", p_names[i]));
                }
            }
            else
            {
                num_failed++;
                SSM_UPNP_DBG_WARN(("Variable name %x passed as NULL", i));
            }

            /* Error case handling */
            if(num_failed != num_failed_prev)
            {
                SSM_UPNP_DBG_WARN(("Error occurred when setting state variable %s", p_names[i]));
                if (state_var_found == true)
                {
                    /* Valid state variable but failed to set the value, so we have to free XML stored in SSM */
                    if (state_var_info != NULL)
                    {
                        if (state_var_info->state_var_xml != NULL)
                        {
                            SSM_UPNP_DBG_WARN(("Failed to set state variable %s", p_names[i]));
                            SYSTEMUTIL_XML_Document_free(state_var_info->state_var_xml);
                            state_var_info->state_var_xml= NULL;
                        }
                    }
                }
            }

            /* Cache the number of errors */
            num_failed_prev = num_failed;
        }

        /* Check for any errors and report back */
        if (num_failed > 0U)
        {
            SSM_UPNP_DBG_WARN(("Failed to set state variable %d out of %d", num_failed, num_variables));
            status = SSM_UPNP_STATUS_ERROR;
        }

        SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Eventing message XML is %s\n", event_xml);

        /*Send out state variable change notification to all control points subscribed a particular service */
        if (root_device->upnp_device_enable == true)
        {
            if (event_xml != NULL)
            {
                l_upnp_status = UpnpNotifyExt(root_device->upnp_device_handle,
                                  (const char *)root_device->UDN,
                                  (const char *)current_service_node->ServiceId,
                                  event_xml);
                if (l_upnp_status == UPNP_E_SUCCESS)
                {
                    SSM_UPNP_DBG_MIL(("UPnP clients notified with changed state variables for this service type %s: ",
                                             current_service_node->ServiceType));
                    for(i = 0U; i < num_variables; i++)
                    {
                        SSM_UPNP_DBG_MIL(("Variable %d: '%s'", i, p_names[i]));
                    }
                }
                else
                {
                    SSM_UPNP_DBG_WARN(("Failed to notify UPnP client with state variable changes"));
                    root_device->last_upnp_error = l_upnp_status;
                }

                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyStateVariables(root_device,
                                                                         (const char *)current_service_node->ServiceId,
                                                                         p_names,
                                                                         (uint32_t)num_variables)))
                {
                    SSM_UPNP_DBG_WARN(("Failed to notify DM client with state variable changes"));
                }
            }
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
        }
    }

    if (p_xml_doc != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        SYSTEMUTIL_XML_Document_free(p_xml_doc);
    }
    if (event_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        SYSTEMUTIL_XML_Document_free(event_xml);
    }

    p_names = p_names;
    virtual_device_index = virtual_device_index;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/** @brief Sets (or clears) a property of a device with a given value.
    @param[in] device_handle Device handle.
    @param[in] property Property type to be set.
    @param[in] string_handle Property value. Use #SYSTEMSTRING_NULL_HANDLE to clear property.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised.
    @post Property value set.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_SetProperty(SSM_UPNP_DeviceHdl device_handle,
                                          SSM_UPNP_Device_PropertyType property,
                                          SYSTEMSTRING_Handle string_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_Device *root_device = NULL;
    uint32_t virtual_device_index = 0U;
    SYSTEMSTRING_Handle l_string_handle = SYSTEMSTRING_NULL_HANDLE;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_SetProperty");

    if (SSM_UPNP_Device_VirtualDevice_get(device_handle, &root_device, &device_mutex, &virtual_device_index) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Could not get device(handle 0x%x) details", device_handle));
    }
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Could not lock the root device mutex"));
    }
    else
    {
        /*Can not set device property if device is already enabled*/
        if (root_device->virtual_device_list[virtual_device_index]->device_enabled)
        {
            SSM_UPNP_DBG_WARN(("Device 0x%x is enabled, can not set device property", device_handle));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Set device 0x%x property 0x%x string handle 0x%x", device_handle, property, string_handle));

            switch(property)
            {
                case SSM_UPNP_Device_PropertyType_StbCapability:
                    {
                        SSM_UPNP_DevicePropertyList *l_property_list = root_device->virtual_device_list[virtual_device_index]->property_list;

                        if (string_handle == SYSTEMSTRING_NULL_HANDLE)
                        {
                            status = SSM_UPNP_STATUS_OK;
                            SSM_UPNP_DBG_INFO(("Clearing up device stbCapability List"));

                            /*Clear property if needed*/
                            if (l_property_list->stbCapabilityList != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                            {
                                if (!SYSTEM_STATUS_IS_OK(status = SSM_UPNP_DestroyList(l_property_list->stbCapabilityList)))
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to destroy device stbCapability list"));
                                }
                                else
                                {
                                    l_property_list->stbCapabilityList = NULL;
                                }
                            }
                        }
                        /*Clone system string*/
                        else if (SYSTEMSTRING_Clone(string_handle, &l_string_handle) != SYSTEMSTRING_STATUS_OK)
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to clone device property 0x%x string handle", property, string_handle));
                        }
                        else if (l_property_list->stbCapabilityList == SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                        {
                            /*Create stbCapability list*/
                            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&l_property_list->stbCapabilityList,
                                                                             g_SSM_UPNP_ctx,
                                                                             SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to create stbCapability list"));
                            }
                            else
                            {
                                status = SSM_UPNP_STATUS_OK;
                            }
                        }
                        /*More than one stbCapability*/
                        else
                        {
                            status = SSM_UPNP_STATUS_OK;
                        }

                        if ((l_property_list->stbCapabilityList != NULL) && (status != SSM_UPNP_STATUS_ERROR))
                        {
                            SSM_UPNP_DListNode * list_node = NULL;
                            SSM_UPNP_Device_Property *property_data = NULL;

                            list_node = (SSM_UPNP_DListNode *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_DListNode));
                            if (list_node != NULL)
                            {
                                property_data = (SSM_UPNP_Device_Property *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Device_Property));
                                if (property_data != NULL)
                                {
                                    list_node->node_data = (void *)property_data;
                                    list_node->node_type = SSM_UPNP_ListNodeTypeDeviceProperty;

                                    /*Set property string handle*/
                                    property_data->data_tag.string_handle = l_string_handle;
                                    property_data->property = property;

                                    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DlistNodeAppend(l_property_list->stbCapabilityList,
                                                                                      (void *) list_node)))
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Failed to append property node to the list"));

                                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, property_data);
                                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, list_node);
                                    }
                                }
                                else
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to allocate memory for property"));
                                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, list_node);
                                }
                            }
                            else
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for property list node"));
                            }

                            if (status != SSM_UPNP_STATUS_OK)
                            {
                                bool empty = false;

                                if (SYSTEMUTIL_DLIST_IsEmpty(l_property_list->stbCapabilityList, &empty) == SYSTEMUTIL_STATUS_OK)
                                {
                                    if (empty == true)
                                    {
                                        /* Destroy the list */
                                        SSM_UPNP_DBG_INFO(("Destroy the dlist"));
                                        if(SYSTEMUTIL_DLIST_Destroy(l_property_list->stbCapabilityList) != SYSTEMUTIL_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Unable to destroy the list!"));
                                        }
                                    }
                                }
                            }
                        }
                    }

                    break;

                default:
                    SSM_UPNP_DBG_WARN(("Device property type 0x%x not supported", property));
                    break;


            }
        }

        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Could not unlock the root device mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/** @brief Sets (or clears) a UPnP additional property of a device with a given value.
    @param[in] device_handle Device handle.
    @param[in] property Property type to be set.
    @param[in] string_handle Property value. Use #SYSTEMSTRING_NULL_HANDLE to clear property.
    @retval #SSM_UPNP_STATUS_OK
    @retval #SSM_UPNP_STATUS_ERROR
    @pre  SSM UPNP interface has been initialised.
    @post Property value set.
    This is a non-blocking method.
*/
SYSTEM_STATUS SSM_UPNP_Device_SetAdditionalProperty(SSM_UPNP_DeviceHdl device_handle,
                                                    SSM_UPNP_Device_AdditionalPropType property,
                                                    SYSTEMSTRING_Handle string_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_Device *root_device = NULL;
    uint32_t virtual_device_index = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_SetAdditionalProperty");

    if (SSM_UPNP_Device_VirtualDevice_get(device_handle, &root_device, &device_mutex, &virtual_device_index) != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Could not get device(handle 0x%x) details", device_handle));
    }
    else if (SYSTEMUTIL_THR_MutexLock(device_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Could not lock the root device mutex"));
    }
    else
    {
        /*Can not set device property if device is already enabled*/
        if (root_device->virtual_device_list[virtual_device_index]->device_enabled)
        {
            SSM_UPNP_DBG_WARN(("Device 0x%x is enabled, can not set device property", device_handle));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Set device 0x%x property 0x%x string handle 0x%x", device_handle, property, string_handle));

            switch(property)
            {
                case SSM_UPNP_Device_AdditionalPropType_AppUrlRespHeader:
                    {
                        SSM_UPNP_DeviceAddnlPropertyList *l_addnl_property_list = &root_device->addnl_property_list;

                        if (string_handle == SYSTEMSTRING_NULL_HANDLE)
                        {
                            status = SSM_UPNP_STATUS_OK;

                            /*Clear property if needed*/
                            if (l_addnl_property_list->appURLHeader != SYSTEMSTRING_NULL_HANDLE)
                            {
                                SSM_UPNP_DBG_INFO(("Clearing up Application URL property"));

                                if (!SYSTEM_STATUS_IS_OK(status = SYSTEMSTRING_Destroy(l_addnl_property_list->appURLHeader)))
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to destroy application URL property"));
                                }
                                else
                                {
                                    l_addnl_property_list->appURLHeader = SYSTEMSTRING_NULL_HANDLE;
                                }
                            }
                        }
                        else if (l_addnl_property_list->appURLHeader != SYSTEMSTRING_NULL_HANDLE)
                        {
                            SSM_UPNP_DBG_INFO(("Clearing existing Application-URL property before setting new one"));

                            if (!SYSTEM_STATUS_IS_OK(status = SYSTEMSTRING_Destroy(l_addnl_property_list->appURLHeader)))
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to destroy application URL property"));
                            }
                            else
                            {
                                l_addnl_property_list->appURLHeader = SYSTEMSTRING_NULL_HANDLE;
                                status = SSM_UPNP_STATUS_OK;
                            }
                        }
                        else
                        {
                            status = SSM_UPNP_STATUS_OK;
                        }

                        if ((status == SSM_UPNP_STATUS_OK) && (string_handle != SYSTEMSTRING_NULL_HANDLE))
                        {
                            /*Clone system string*/
                            if (SYSTEMSTRING_Clone(string_handle, &l_addnl_property_list->appURLHeader) != SYSTEMSTRING_STATUS_OK)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to clone device property 0x%x string handle", property, string_handle));
                            }
                            else
                            {
                                SSM_UPNP_DBG_INFO(("New Application-URL property Set successfully!"));
                                status = SSM_UPNP_STATUS_OK;
                            }
                        }
                    }

                    break;

                default:
                    SSM_UPNP_DBG_WARN(("Device property type 0x%x not supported", property));
                    break;
            }
        }

        if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Could not unlock the root device mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Get SSM upnp root device data and device mutex given the device type
   @param[in] device_type Device type
   @param[out] root_device UPNP root device data
   @param[out] device_mutex UPNP root device mutex
*/
static SYSTEM_STATUS SSM_UPNP_Device_RootDevice_get(const char * device_type,
                                                    SSM_UPNP_Device **root_device,
                                                    SYSTEMUTIL_THR_Mutex_t **device_mutex)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_RootDevice_get");

    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (g_SSM_UPNP_device_list == NULL)
        {
            SSM_UPNP_DBG_WARN(("SSM UPnP interface might not have been initialised. UPnP device list empty"));
        }
        else
        {
            uint32_t i = 0U;
            /* Iterate through the list and find the correct device */
            for (i = 0U; i < g_SSM_UPNP_max_rootdevice_count; i++)
            {
                bool found_device = false;

                if (strncmp(device_type, g_SSM_UPNP_device_list[i].x_nds_device_type, SSM_UPNP_DEVICE_TYPE_SIZE) == 0)
                {
                    SSM_UPNP_DBG_INFO(("X_NDS_Device_Type match found for root device %s", device_type));
                    found_device = true;
                }
                else if (strncmp(device_type, g_SSM_UPNP_device_list[i].device_type, SSM_UPNP_DEVICE_TYPE_SIZE) == 0)
                {
                    found_device = true;
                }
                else
                {
                    found_device = false;
                }

                if (found_device)
                {
                    *root_device        = &(g_SSM_UPNP_device_list[i]);
                    *device_mutex       = &(g_SSM_UPNP_device_list[i].device_mutex);
                    status              = SSM_UPNP_STATUS_OK;
                    SSM_UPNP_DBG_INFO(("Returning root device for device type %s", device_type));
                    break;
                }
            }
        }

        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock mutex"));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }
    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

/**@brief Get SSM upnp root device data, device mutex and virtual device index by virtual device handle
   @param[in] device_handle Virtual device handle
   @param[out] root_device UPNP root device data
   @param[out] device_mutex UPNP root device mutex
   @param[out] virtual_device_index Virtual device index in the list
*/
static SYSTEM_STATUS SSM_UPNP_Device_VirtualDevice_get( SSM_UPNP_DeviceHdl device_handle,
                                                        SSM_UPNP_Device **root_device,
                                                        SYSTEMUTIL_THR_Mutex_t **device_mutex,
                                                        uint32_t *virtual_device_index)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U, j = 0U;
    bool virtual_device_found = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_VirtualDevice_get");

    if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (g_SSM_UPNP_device_list != NULL)
        {
            for(j = 0U; j < g_SSM_UPNP_max_rootdevice_count; j++)
            {
                if (g_SSM_UPNP_device_list[j].virtual_device_list != NULL)
                {
                    for (i = 0U; i < g_SSM_UPNP_device_list[j].max_virtual_device_count; i++)
                    {
                        if (g_SSM_UPNP_device_list[j].virtual_device_list[i] != NULL)
                        {
                            if (g_SSM_UPNP_device_list[j].virtual_device_list[i]->device_handle == device_handle)
                            {
                                virtual_device_found = true;
                                SSM_UPNP_DBG_INFO(("Found virtual device %d, root device index %d", device_handle, j));

                                /*Get root device data, device mutex and virtual device index*/
                                *virtual_device_index = i;
                                *root_device = &(g_SSM_UPNP_device_list[j]);
                                *device_mutex = &(g_SSM_UPNP_device_list[j].device_mutex);

                                if ((*root_device != NULL) && (*device_mutex != NULL))
                                {
                                    status = SSM_UPNP_STATUS_OK;
                                }
                                break;
                            }
                        }
                    }
                }
                if (virtual_device_found == true)
                {
                    break;
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_WARN(("No root device been initialised yet"));
        }

        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock mutex"));
        }
    }

    virtual_device_found = virtual_device_found;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}


/*Find out this service from the list by service handle and get upnp root device information
   @param[in] service_handle Service handle
   @param[out] root_device UPNP root device data
   @param[out] device_mutex UPNP root device mutex
   @param[out] virtual_device_index Virtual device index
   @param[out] service_node Service data
*/
static SYSTEM_STATUS SSM_UPNP_Service_VirtualDevice_get( SSM_UPNP_ServiceHdl service_handle,
                                                         SSM_UPNP_Device **root_device,
                                                         SYSTEMUTIL_THR_Mutex_t **device_mutex,
                                                         uint32_t *virtual_device_index,
                                                         SSM_UPNP_Service **service_node)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t i = 0U, j = 0U, device_index = 0U;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;
    bool service_found = false;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Service_VirtualDevice_get");

    if (service_handle == SSM_UPNP_SERVICE_HDL_INVALID)
    {
        SSM_UPNP_DBG_ERROR(("Invalid service handle"));
    }
    else if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (g_SSM_UPNP_device_list != NULL)
        {
            for (device_index = 0U; device_index < g_SSM_UPNP_max_rootdevice_count; device_index++)
            {
                list_node = SYSTEMUTIL_DLIST_Find(g_SSM_UPNP_device_list[device_index].service_list,
                                                  &service_handle,
                                                  SSM_UPNP_FindListNode_ServiceByHandle);
                if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
                {
                    service_found = true;
                    SSM_UPNP_DBG_INFO(("Found service %d on %s", service_handle, g_SSM_UPNP_device_list[device_index].device_type));

                    /*Get root device data, device mutex and service information*/
                    *root_device = &(g_SSM_UPNP_device_list[device_index]);
                    *device_mutex = &(g_SSM_UPNP_device_list[device_index].device_mutex);
                    list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                    *service_node = (SSM_UPNP_Service *)list_data->node_data;

                    if ((*root_device != NULL) && (*device_mutex != NULL) && (*service_node != NULL))
                    {
                        status = SSM_UPNP_STATUS_OK;
                    }
                }
                if (service_found == true)
                {
                    break;
                }
            }
        }

        if (status == SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            /*Get virtual device index the service applied on*/
            if ((*root_device)->virtual_device_list != NULL)
            {
                for (i = 0U; i < (*root_device)->max_virtual_device_count; i++)
                {
                    if ((*root_device)->virtual_device_list[i]->service_list != NULL)
                    {
                        for (j = 0U; j < (*root_device)->max_services_per_vir_dev; j++)
                        {
                            if ((*root_device)->virtual_device_list[i]->service_list[j]->service_handle == service_handle)
                            {
                                SSM_UPNP_DBG_INFO(("Found service %d, virtual device index %d, root device index %d", service_handle, i, device_index));
                                *virtual_device_index = i;
                                status = SSM_UPNP_STATUS_OK;
                                break;
                            }
                        }
                    }
                    if (status == SSM_UPNP_STATUS_OK)
                    {
                        break;
                    }
                }
            }
        }

        if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock mutex"));
        }
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Failed to lock g_SSM_UPNP_mutex"));
    }

    service_found = service_found;

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}


/**@brief Register UPnP root device
   @param[in] device_desc_xml UPnP root device description XML doc
   @param[out] upnp_device_handle UPnP root device handle
*/
SYSTEM_STATUS SSM_UPNP_Device_Register(SYSTEMUTIL_XML_Document_t device_desc_xml, SSM_UPNP_Device * p_device)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint8_t *device_desc_buf = NULL;
    SSM_UPNP_DeviceEvent_Payload payload;
    int l_upnp_status = UPNP_E_SUCCESS;
    struct UPNP_Device_Prop *prop_arr = NULL;
    uint32_t num_props = 0;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Register");

    /*Set root directory for the web server which will be used for upnp client and device*/
    if ( f_SSM_UPNP_desc_root_dir_set == false )
    {
        /* set the value only once */
        l_upnp_status = UpnpSetWebServerRootDir(f_SSM_UPNP_desc_root_dir);
        f_SSM_UPNP_desc_root_dir_set = true;
    }
    if(l_upnp_status != UPNP_E_SUCCESS)
    {
        SSM_UPNP_DBG_ERROR(("Error specifying webserver root directory -- '%s'",
                              f_SSM_UPNP_desc_root_dir));
        p_device->last_upnp_error = l_upnp_status;
    }
    else
    {
        /*Convert XML Document to text string*/
        device_desc_buf = SYSTEMUTIL_XML_DocumenttoString(device_desc_xml, g_SSM_UPNP_xml_ctx);
        if (device_desc_buf != NULL)
        {
            SSM_UPNP_DBG_INFO(("Device description doc is %s", device_desc_buf));
#ifdef SSM_COMPONENT_TEST_PRINT
            printf("Device description XML doc is %s\n", device_desc_buf);
#endif

            status = SSM_UPNP_DEVICE_PrepareDeviceProps(p_device, &prop_arr, &num_props);
            if (status == SSM_UPNP_STATUS_OK)
            {
                SSM_UPNP_DBG_INFO(("Num device properties set: %d", num_props));

                /*Register root device with UPnP library*/
                l_upnp_status = UpnpRegisterRootDevice4(UPNPREG_BUF_DESC,
                                                             (const char*)device_desc_buf,
                                                             (size_t)strlen((const char *)device_desc_buf),
                                                             1,
                                                             SSM_UPNP_DeviceCallbackEventHandler,
                                                             &p_device->upnp_device_handle,
                                                             prop_arr, num_props,
                                                             &p_device->upnp_device_handle);
                if (l_upnp_status != UPNP_E_SUCCESS)
                {
                    p_device->last_upnp_error = l_upnp_status;
                    SSM_UPNP_DBG_ERROR(( "UpnpRegisterRootDevice4() failed: status %d", p_device->last_upnp_error));
                }
                else
                {
                    status = SSM_UPNP_STATUS_OK;
                    p_device->upnp_device_enable = true;
                    SSM_UPNP_DBG_INFO(("Successfully register UPnP device"));

                    l_upnp_status = UpnpSetMaxSubscriptionTimeOut(p_device->upnp_device_handle, f_SSM_UPNP_max_gena_sub_duration);

                    if (l_upnp_status != UPNP_E_SUCCESS)
                    {
                        /* this is not a fatal error */
                        SSM_UPNP_DBG_ERROR(( "UpnpSetMaxSubscriptionTimeOut() failed: status %d", l_upnp_status));
                    }

                    /* Notify all registered device managers about the device. */
                    payload.payload_data.dm_msg.dm_handle = SSM_UPNP_DM_HANDLE_INVALID;
                    payload.payload_data.dm_msg.p_device = p_device;
                    payload.post_on_completion = false;

                    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE)))
                    {
                        SSM_UPNP_DBG_WARN(("Failed to register device with dm clients"));
                    }
                    else
                    {
                        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_STATE)))
                        {
                        SSM_UPNP_DBG_WARN(("Failed to register device state with dm clients"));
                        }
                    }
                }

                /* Free the device properties array */
                if (prop_arr != NULL && num_props > 0)
                {
                    (void) SSM_UPNP_DEVICE_FreeDeviceProps(prop_arr,num_props);
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to prepare device specific properties"));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("device description buffer is null"));
        }
    }

    /*Free a DOM string*/
    if (device_desc_buf != NULL)
    {
        SYSTEMUTIL_XML_FreeDOMString(device_desc_buf, g_SSM_UPNP_xml_ctx);
        device_desc_buf = NULL;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief UnRegister UPnP root device
   @param[in] upnp_device_handle UPnP root device handle
*/
SYSTEM_STATUS SSM_UPNP_Device_UnRegister(SSM_UPNP_Device * p_device)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    int l_upnp_status = UPNP_E_SUCCESS;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_UnRegister");

    /*Unregister upnp device*/
    l_upnp_status = UpnpUnRegisterRootDevice(p_device->upnp_device_handle);
    if(l_upnp_status != UPNP_E_SUCCESS)
    {
        p_device->last_upnp_error = l_upnp_status;
        SSM_UPNP_DBG_ERROR(( "UpnpUnRegisterRootDevice() failed: status %d", p_device->last_upnp_error));
    }
    else
    {
        SSM_UPNP_DeviceEvent_Payload payload;

        SSM_UPNP_DBG_MIL(("Un-registered the root device %d successfully", p_device->upnp_device_handle));
        status = SSM_UPNP_STATUS_OK;

        p_device->upnp_device_handle = SSM_UPNP_HDL_INVALID;
        p_device->upnp_device_enable = false;

        /* Notify all registered device managers about the device. */
        payload.payload_data.dm_msg.dm_handle = SSM_UPNP_DM_HANDLE_INVALID;
        payload.payload_data.dm_msg.p_device = p_device;
        payload.post_on_completion = false;

        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_STATE)))
        {
            SSM_UPNP_DBG_WARN(("Failed to un-register device with dm clients"));
        }
        else
        {
            if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_PostMsgToDeviceQueue(&payload, SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_REMOVAL)))
            {
                SSM_UPNP_DBG_WARN(("Failed to un-register device with dm clients"));
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Broadcast UPnP root device advertisement
   @param[in] p_device UPnP root device
   @param[in] expiry_time Root device advertisement expiry time
*/
SYSTEM_STATUS SSM_UPNP_Device_Advertise(SSM_UPNP_Device *p_device, int16_t expiry_time, bool repeat)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_ERROR;
    int l_upnp_status = UPNP_E_SUCCESS;
    int l_expiry_time = expiry_time;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Advertise");

    if (SSM_UPNP_DEFAULT_EXPIRY_TIME == l_expiry_time)
    {
        l_expiry_time = (int) f_SSM_UPNP_DefaultExpiry;
    }

    if(repeat == true)
    {
        /*Send advertisement*/
        l_upnp_status = UpnpSendAdvertisement(p_device->upnp_device_handle, (int)l_expiry_time);
    }
    else
    {
        /*Send advertisement*/
        l_upnp_status = UpnpSendAdvertisementOnce(p_device->upnp_device_handle, (int)l_expiry_time);
    }
    if(l_upnp_status != UPNP_E_SUCCESS)
    {
        p_device->last_upnp_error = l_upnp_status;
        SSM_UPNP_DBG_WARN(( "Device %d failed to send advertisements with status %d", p_device->upnp_device_handle, l_upnp_status));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_MIL(("UPnP root device(handle %d) is advertised on the network", p_device->upnp_device_handle));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Internal function to enable upnp root device.
   @param[in] all_available_devices Flag indicates if all available virtual devices on an specific root devices are to be enabled.
   @param[in] virtual_device_index Virtual device index to be enabled.
   @param[in] root_device UPnP root device the virtual device applied on
   @param[in] expiry_time Device expiry time
*/
SYSTEM_STATUS SSM_UPNP_RootDevice_Enable(bool all_available_device,
                                         uint32_t virtual_device_index,
                                         SSM_UPNP_Device *root_device,
                                         int16_t expiry_time)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Document_t device_desc_xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    uint32_t i = 0U;
    uint32_t enabled_devices = 0U;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_RootDevice_Enable");

    for (i=0U; i<root_device->max_virtual_device_count; i++)
    {
       /* count all services on this device */
       enabled_devices += root_device->virtual_device_list[i]->service_count;
    }

    /* check if all services that are needed are enabled, before enabling the device*/
    if (root_device->expected_service_count > enabled_devices )
    {

        SSM_UPNP_DBG_MIL(("Not enabling device: num services enabled %d but expected %d",
                            enabled_devices,
                            root_device->expected_service_count));
    }
    /*Build up upnp root device description XML doc with all available virtual devices */
    else if (SSM_UPNP_DeviceDescription_Create(virtual_device_index,
                                          root_device,
                                          &device_desc_xml) != SSM_UPNP_STATUS_OK)
    {
        device_desc_xml = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
        SSM_UPNP_DBG_ERROR(("Error in creating device description doc"));
    }
    /*UPnP root device is already enabled now, disable it first*/
    else if (root_device->upnp_device_enable == true)
    {
        SSM_UPNP_DBG_INFO(("UPnP root device %s is currently enabled", root_device->device_type));
        if (SSM_UPNP_Device_UnRegister(root_device) != SSM_UPNP_STATUS_ERROR)
        {
            root_device->virtual_device_enable_count = 0U;
            status = SSM_UPNP_STATUS_OK;
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Failed to unregister upnp device"));
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
        SSM_UPNP_DBG_INFO(("Enable UPnP root device %s now", root_device->device_type));
    }

    if (status == SSM_UPNP_STATUS_OK)
    {
        /*Enable upnp root device*/
        if (SSM_UPNP_Device_Register(device_desc_xml, root_device) != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to register device as UPnP root device"));
        }
        /*Advertise root device to the network*/
        else if(SSM_UPNP_Device_Advertise(root_device, expiry_time,true) != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to send device %d advertisement, upnp root device type %s",
                                       root_device->upnp_device_handle,
                                       root_device->device_type));
            if (SSM_UPNP_Device_UnRegister(root_device) == SSM_UPNP_STATUS_ERROR)
            {
                SSM_UPNP_DBG_ERROR(( "Failed to unregister upnp root device (%s)", root_device->device_type));
            }
        }
        else
        {
            root_device->expiry_time = expiry_time;
        }

        /*Error handler*/
        if (status == SSM_UPNP_STATUS_ERROR)
        {
            /*Reset flags*/
            root_device->virtual_device_enable_count = 0U;
            if (root_device->virtual_device_list != NULL)
            {
                for (i = 0U; i < root_device->max_virtual_device_count; i++)
                {
                    if (root_device->virtual_device_list[i] != NULL)
                    {
                        root_device->virtual_device_list[i]->device_enabled = false;
                    }
                }
            }
        }

    }

    if (device_desc_xml != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
    {
        SYSTEMUTIL_XML_Document_free(device_desc_xml);
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Internal function to destroy virtual device.
   @param[in] device_handle Virtual device handle to be removed. Ignore this argument if all_virtual_devices set to true.
   @param[in] all_virtual_devices Flag indicates if all virtual devices on all root devices will be removed.
*/
SYSTEM_STATUS SSM_UPNP_Device_Remove( SSM_UPNP_DeviceHdl device_handle,
                                      bool all_virtual_devices)
{
    SYSTEM_STATUS    status = SSM_UPNP_STATUS_ERROR;
    uint32_t i= 0U, device_index = 0U, virtual_device_index = 0U;
    SSM_UPNP_Device *device = NULL;
    SYSTEMUTIL_THR_Mutex_t *device_mutex = NULL;
    SSM_UPNP_VirtualDevice *virtual_device = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Remove");

    if (all_virtual_devices == true)
    {
        SSM_UPNP_DBG_INFO(("Removing all devices"));
        status = SSM_UPNP_STATUS_OK;
    }
    /*Get UPnP root device index and virtual device index*/
    else if (SSM_UPNP_Device_VirtualDevice_get(device_handle, &device, &device_mutex, &virtual_device_index) != SSM_UPNP_STATUS_ERROR)
    {
        /*Lock device mutex*/
        if (device == NULL)
        {
            SSM_UPNP_DBG_ERROR(("device returned NULL from SSM_UPNP_Device_VirtualDevice_get"));
        }
        else if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
        {
            if ((virtual_device = device->virtual_device_list[virtual_device_index]) == NULL)
            {
                (void)SYSTEMUTIL_THR_MutexUnlock(device_mutex);
                SSM_UPNP_DBG_ERROR(("virtual device list is null, root device type %s", device->device_type));
            }
            /*Can not remove this virtual device as it is being enabled by SSM's client*/
            else if (virtual_device->device_ready == true)
            {
                (void)SYSTEMUTIL_THR_MutexUnlock(device_mutex);
                SSM_UPNP_DBG_ERROR(("Unable to remove device %d as it is enabled", device_handle));
            }
            else
            {
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("Removing device %d", device_handle));
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Failed to lock device mutex"));
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Invalid device handle %d", device_handle));
    }

    if (status == SSM_UPNP_STATUS_OK)
    {
        /*Remove an specific virtual device*/
        if ((virtual_device != NULL) && (device != NULL))
        {
            /*Disable virtual device if it is currently enabled*/
            if (virtual_device->device_enabled)
            {
                if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED))
                {
                    if (device->virtual_device_enable_count > 1U)
                    {
                        /*Re-advertise upnp root device without this virtual device information*/
                        if (SSM_UPNP_RootDevice_Enable(true,
                                                       (uint32_t)SSM_UPNP_DeviceType_LastValue,
                                                       device,
                                                       device->expiry_time) != SSM_UPNP_STATUS_ERROR)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to enable UPnP root device %s", device->device_type));
                        }
                        else
                        {
                            virtual_device->device_enabled = false;
                        }
                    }
                    /*Unregister upnp root device if it has only one virtual device*/
                    else if(SSM_UPNP_Device_UnRegister(device)!= SSM_UPNP_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to destroy device %d", device->upnp_device_handle));
                    }
                    else
                    {
                        device->virtual_device_enable_count = 0U;
                        virtual_device->device_enabled = false;
                        SSM_UPNP_DBG_INFO(("Successfully unregistered upnp root device %s", device->device_type));
                    }
                }
            }

            if (status == SSM_UPNP_STATUS_OK)
            {
                /*Removing this virtual device*/
                if (SSM_UPNP_VirtualDevice_Remove(device, virtual_device_index) == SSM_UPNP_STATUS_OK)
                {
                    SSM_UPNP_DBG_INFO(("Device %d is removed", device_handle));
                    /*Remove this root device element from list if no virtual device applied on it*/
                    if (device->virtual_device_count == 0U)
                    {
                       SSM_UPNP_DBG_INFO(("Removing upnp root device data"));
                       device->device_handle = SSM_UPNP_DEVICE_HDL_INVALID;
                       device->upnp_device_handle = SSM_UPNP_HDL_INVALID;
                       device->deviceAdv_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                       device->expiry_time = 0;
                       *device->UDN = '\0';
                       *device->device_type = '\0';
                       device->dev_ver = 0U;
                       device->upnp_device_enable = false;
                       device->virtual_device_count = 0U;
                       device->virtual_device_enable_count = 0U;
                       device->virtual_device_ready_count = 0U;
                       device->service_count = 0U;
                       if (device->addnl_property_list.appURLHeader != SYSTEMSTRING_NULL_HANDLE)
                       {
                           (void) SYSTEMSTRING_Destroy(device->addnl_property_list.appURLHeader);
                           device->addnl_property_list.appURLHeader = SYSTEMSTRING_NULL_HANDLE;
                       }
                       if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_RemoveListNodes(device->service_list)))
                       {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to remove service list nodes"));
                       }
                    }
                }
            }

            /*Unlock device mutex*/
            if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
            }
        }
        else
        {
            /*Remove all virtual devices on all UPnP root devices*/
            for (device_index = 0U; device_index < g_SSM_UPNP_max_rootdevice_count; device_index++)
            {
                if ((device = &(g_SSM_UPNP_device_list[device_index])) != NULL)
                {
                    /*Remove any virtual devices*/
                    if (g_SSM_UPNP_device_list[device_index].virtual_device_count != 0U)
                    {
                        if (SYSTEMUTIL_THR_MutexLock(&device->device_mutex) == SYSTEMUTIL_STATUS_OK)
                        {
                            if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED) == true)
                            {
                                /*Disable all upnp root devices*/
                                if (device->upnp_device_enable == true)
                                {
                                    /*Unregister UPNP root device*/
                                    if(SSM_UPNP_Device_UnRegister(device)!= SSM_UPNP_STATUS_OK)
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Failed to destroy device %d", device->upnp_device_handle));
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_INFO(("Unregistered UPnP root device %s", device->device_type));
                                        device->virtual_device_enable_count = 0U;
                                        device->virtual_device_ready_count = 0U;
                                    }
                                }
                            }
                            if( status == SSM_UPNP_STATUS_OK )
                            {
                                /*Remove all virtual devices from this root device*/
                                for (i = 0U; i < device->max_virtual_device_count; i++)
                                {
                                    if (device->virtual_device_list[i]->device_handle != SSM_UPNP_DEVICE_HDL_INVALID)
                                    {
                                        SSM_UPNP_DBG_INFO(("Removing virtual device %d", device->virtual_device_list[i]->device_handle));
                                        if (SSM_UPNP_VirtualDevice_Remove(device, i) != SSM_UPNP_STATUS_OK)
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_ERROR(("Failed to remove device %d", device->virtual_device_list[i]->device_handle));
                                            break;
                                        }
                                    }
                                }
                            }
                            if (status == SSM_UPNP_STATUS_OK)
                            {
                                /*Remove this root device element from list*/
                                SSM_UPNP_DBG_INFO(("Removing upnp root device data"));
                                device->device_handle = SSM_UPNP_DEVICE_HDL_INVALID;
                                device->upnp_device_handle = SSM_UPNP_HDL_INVALID;
                                device->deviceAdv_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
                                device->expiry_time = 0;
                                *device->UDN = '\0';
                                *device->device_type = '\0';
                                device->dev_ver = 0U;
                                device->upnp_device_enable = false;
                                device->virtual_device_count = 0U;
                                device->virtual_device_enable_count = 0U;
                                device->virtual_device_ready_count = 0U;
                                device->service_count = 0U;
                                if (device->addnl_property_list.appURLHeader != SYSTEMSTRING_NULL_HANDLE)
                                {
                                    (void) SYSTEMSTRING_Destroy(device->addnl_property_list.appURLHeader);
                                    device->addnl_property_list.appURLHeader = SYSTEMSTRING_NULL_HANDLE;
                                }
                                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_RemoveListNodes(device->service_list)))
                                {
                                     status = SSM_UPNP_STATUS_ERROR;
                                     SSM_UPNP_DBG_ERROR(("Failed to remove service list nodes"));
                                }
                            }

                            /*Unlock device mutex*/
                            if (SYSTEMUTIL_THR_MutexUnlock(&device->device_mutex) != SYSTEMUTIL_STATUS_OK)
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
                            }
                        }
                        else
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to lock device mutex"));
                        }
                    }
                }
                else
                {
                    status = SSM_UPNP_STATUS_ERROR;
                }
                if( status == SSM_UPNP_STATUS_ERROR)
                {
                    device_index = g_SSM_UPNP_max_rootdevice_count;
                }
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Remove virtual device from upnp root device
   @param[in] device UPnP root device
   @param[in] virtual_device_index Virtual device index to be removed
*/
static SYSTEM_STATUS SSM_UPNP_VirtualDevice_Remove(SSM_UPNP_Device *root_device, uint32_t virtual_device_index)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t j = 0U;
    SSM_UPNP_VirtualDevice *virtual_device = NULL;
    SSM_UPNP_ServiceHdl service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_VirtualDevice_Remove");

    virtual_device = root_device->virtual_device_list[virtual_device_index];
    if (virtual_device != NULL)
    {
        SSM_UPNP_DBG_INFO(("Removing virtual device %d, UPnP root device type %s",
                                  virtual_device->device_handle,
                                  root_device->device_type));
        /*Remove services applied on this virtual device*/
        if (virtual_device->service_list != NULL)
        {
            for (j = 0U; j < root_device->max_services_per_vir_dev; j++)
            {
                service_handle = virtual_device->service_list[j]->service_handle;
                if (service_handle != SSM_UPNP_SERVICE_HDL_INVALID)
                {
                    SSM_UPNP_DBG_INFO(("Removing service %d on device %d",
                                              service_handle,
                                              virtual_device->device_handle));

                    /*Remove service data from internal service list*/
                    if (SSM_UPNP_Service_Remove(root_device, service_handle) != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_ERROR(("Error occurred when removing service"));
                        status = SSM_UPNP_STATUS_ERROR;
                        j = root_device->max_services_per_vir_dev;
                    }
                    /*Remove service from virtual service list*/
                    else if (SSM_UPNP_VirtualService_Remove(root_device, virtual_device_index, service_handle) != SSM_UPNP_STATUS_OK)
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to invalidate virtual service %d", service_handle));
                        j = root_device->max_services_per_vir_dev;
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_OK;
                        SSM_UPNP_DBG_INFO(("Successfully removed service %d", service_handle));
                    }

                }
                else
                {
                    status = SSM_UPNP_STATUS_OK;
                }
            }
        }

        /*Free device property list*/
        if (virtual_device->property_list != NULL)
        {
            if (virtual_device->property_list->stbCapabilityList != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
            {
                SSM_UPNP_DBG_INFO(("Removing stbCapabilityList"));
                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DestroyList(virtual_device->property_list->stbCapabilityList)))
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to destroy stbCapabilityList"));
                }
            }
            virtual_device->property_list->stbCapabilityList = SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        }

        if (status == SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_INFO(("Successfully removed virtual device %d", virtual_device->device_handle));
            virtual_device->device_ready = false;
            virtual_device->device_enabled = false;
            virtual_device->device_handle = SSM_UPNP_DEVICE_HDL_INVALID;
            virtual_device->service_count = 0U;
            root_device->virtual_device_count--;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Remove service information from virtual service list
   @param[in] device UPnP root device
   @param[in] virtual_device_index Virtual device index
   @param[in] service_handle Service handle to be removed
*/
static SYSTEM_STATUS SSM_UPNP_VirtualService_Remove(SSM_UPNP_Device *device,
                                                    uint32_t virtual_device_index,
                                                    SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    uint32_t j = 0U;
    SSM_UPNP_VirtualDevice *virtual_device = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_VirtualService_Remove");

    virtual_device = device->virtual_device_list[virtual_device_index];
    if (virtual_device != NULL)
    {
        /*Find out this service in the list*/
        if (virtual_device->service_list != NULL)
        {
            for (j = 0U; j < device->max_services_per_vir_dev; j++)
            {
                /*Check service handle matches removed service*/
                if (virtual_device->service_list[j]->service_handle == service_handle)
                {
                    SSM_UPNP_DBG_INFO(("Removing service %d on device %d, device type %s", service_handle, virtual_device->device_handle, device->device_type));
                    virtual_device->service_list[j]->service_handle = SSM_UPNP_SERVICE_HDL_INVALID;
                    virtual_device->service_count--;
                    status = SSM_UPNP_STATUS_OK;
                    break;
                }
            }
        }
    }

    if (status != SSM_UPNP_STATUS_OK)
    {
        SSM_UPNP_DBG_ERROR(("Invalid service handle %d", service_handle));
    }

    device = device;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Internal function to destroy a upnp service instance.
   @param[in] root_device UPnP root device the service applied on
   @param[in] service_handle service handle
*/
static SYSTEM_STATUS SSM_UPNP_Service_Remove(SSM_UPNP_Device *root_device, SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Service_Remove");

    if (root_device != NULL)
    {
        list_node = SYSTEMUTIL_DLIST_Find(root_device->service_list,
                                          &service_handle,
                                          SSM_UPNP_FindListNode_ServiceByHandle);
        if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == list_node)
        {
            SSM_UPNP_DBG_ERROR(("Unknown service handle %d", service_handle));
        }
        else
        {
            status = SSM_UPNP_RemoveListNode(root_device->service_list, list_node);
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            root_device->service_count--;
            SSM_UPNP_DBG_INFO(("Service %d removed"));
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Failed to remove service handle %d", service_handle));
        }

    }
    else
    {
        SSM_UPNP_DBG_INFO(("No valid device"));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

/** @brief UPNP device callback event handler
    function running in the context of a UPnP thread.
   @param[in] EventType the event type
   @param[in] Event the event data (to be cast to the proper type)
   @param[in] Cookie the cookie passed back.
   @return 0, always returns 0.
*/
int SSM_UPNP_DeviceCallbackEventHandler(Upnp_EventType EventType, void *Event, void *Cookie)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_DeviceAction * p_action = NULL;
    SSM_UPNP_DeviceEvent_Payload payload;
    uint32_t l_event = 0U;
    sem_t completion_sem;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DeviceCallbackEventHandler");

    if (NULL == Event)
    {
        SSM_UPNP_DBG_ERROR(("NULL pointer passed for event"));
    }
    else
    {
        switch(EventType)
        {
            case UPNP_EVENT_SUBSCRIPTION_REQUEST:
            {
                /* For subscription requests we just pass the structure from UPNP straight through... */
                status = SSM_UPNP_STATUS_OK;

                payload.payload_data.upnp_subs = (struct Upnp_Subscription_Request *)Event;

                l_event = SSM_UPNP_DEVICE_EVENT_SUBSCRIPTION_REQUEST;
            } break;


            case UPNP_CONTROL_ACTION_REQUEST:
            {
                /* Get a message block for the action. */
                if (NULL == (p_action = (SSM_UPNP_DeviceAction *)SSM_UPNP_GetSemControlledMem(&g_SSM_UPNP_DeviceMessages)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to get memory block for action"));
                }
                else
                {
                    status = SSM_UPNP_STATUS_OK;

                    p_action->dm_handle = SSM_UPNP_DM_HANDLE_INVALID;
                    p_action->ActionName = ((struct Upnp_Action_Request *)Event)->ActionName;
                    p_action->ServiceID = ((struct Upnp_Action_Request *)Event)->ServiceID;
                    p_action->DevUDN = ((struct Upnp_Action_Request *)Event)->DevUDN;
                    p_action->ActionRequest = ((struct Upnp_Action_Request *)Event)->ActionRequest;
                    p_action->ActionResult = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
                    p_action->cookie = Cookie;

                    p_action->p_completion_sem = NULL;
                    if (-1 != sem_init(&completion_sem, 0, 0U))
                    {
                        p_action->p_completion_sem = &completion_sem;
                    }

                    payload.payload_data.action = p_action;

                    SSM_UPNP_DBG_INFO(("Making Action Request %s cookie %p",((struct Upnp_Action_Request *)Event)->ActionName,p_action->p_completion_sem));

                    l_event = SSM_UPNP_DEVICE_EVENT_ACTION_REQUEST;
                }
            } break;

            default:
                SSM_UPNP_DBG_INFO(("Unhandled UPnP device event type %d", EventType));
                break;
        }

        if (SYSTEM_STATUS_IS_OK(status))
        {
            payload.post_on_completion = true;

            status = SSM_UPNP_PostMsgToDeviceQueue(&payload, l_event);

            if (UPNP_CONTROL_ACTION_REQUEST == EventType)
            {
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                     ((struct Upnp_Action_Request *)Event)->ErrCode = SSM_UPNP_SOAP_E_ACTION_FAILED;
                     SSM_UPNP_StringCopy(((struct Upnp_Action_Request *)Event)->ErrStr, "Action Failed", (size_t)LINE_SIZE - 1U);
                }

                else
                {
                    /*Keep lint happy*/
                    if(NULL != p_action)
                    {
                        SSM_UPNP_DBG_INFO(("Pending on response to action %s",((struct Upnp_Action_Request *)Event)->ActionName));
                        (void) sem_wait(&completion_sem);
                        (void) sem_destroy(&completion_sem);

                        SSM_UPNP_DBG_INFO(("Pending complete response to action %s",((struct Upnp_Action_Request *)Event)->ActionName));

                        ((struct Upnp_Action_Request *)Event)->ErrCode = p_action->ErrCode;
                        ((struct Upnp_Action_Request *)Event)->ActionResult = p_action->ActionResult;

                        SSM_UPNP_StringCopy(((struct Upnp_Action_Request *)Event)->ErrStr, p_action->ErrStr, (size_t)LINE_SIZE - 1U);
                    }

                }

                (void)SSM_UPNP_FreeSemControlledMem(&g_SSM_UPNP_DeviceMessages, p_action);
            }

        }
    }
    /*Keep lint happy*/
    Event = Event;
    Cookie = Cookie;


    SSM_UPNP_DBG_FN_EXIT(0);
    return (0);
}

/**@brief Adds a callback on a service action for a particular service instance
   @param[in] service_handle Service handle
   @param[in] action_name Action name - If NULL then affects all actions
   @param[in] callback Pointer to function called when action is invoked
   @param[in] connection_handle Set if callback to be called via IPC
   @param[in] sync_action Ture refers sync action.
*/
static SYSTEM_STATUS SSM_UPNP_Device_ServiceAction_Addcallback( SSM_UPNP_ServiceHdl service_handle,
                                                                       const char * action_name,
                                                                       SSM_UPNP_Service_Action_Sync_Callback_t sync_callback,
                                                                       SSM_UPNP_Service_Action_Async_Callback_t async_callback,
                                                                       bool sync_action)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_Service *current_service_node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t action_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_Service_Action *action_data = NULL;
    SSM_UPNP_Device *root_device = NULL;
    SYSTEMUTIL_THR_Mutex_t * device_mutex = NULL;
    uint32_t virtual_device_index = 0U;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_ServiceAction_Addcallback");

    /*Get root device data and service data*/
    if (SSM_UPNP_Service_VirtualDevice_get(service_handle,
                                           &root_device,
                                           &device_mutex,
                                           &virtual_device_index,
                                           &current_service_node) == SSM_UPNP_STATUS_OK)
    {
        /*Lock device mutex*/
        if (SYSTEMUTIL_THR_MutexLock(device_mutex) == SYSTEMUTIL_STATUS_OK)
        {
            if(current_service_node != NULL)
            {
                SSM_UPNP_DBG_INFO(("Found service %d, action count %d", service_handle, current_service_node->numAction));
                if (current_service_node->action_list != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                {
                    /*Find out action node from the list*/
                    if (action_name != NULL)
                    {
                        action_node = SYSTEMUTIL_DLIST_Find(current_service_node->action_list,
                                                            action_name,
                                                            SSM_UPNP_FindListNode_ActionByName);
                    }
                    else
                    {
                        SSM_UPNP_DBG_INFO(("Found first action node"));
                        action_node = SYSTEMUTIL_DLIST_First(current_service_node->action_list);
                    }

                    while (action_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                    {
                        SSM_UPNP_DListNode *action_list_node = NULL;
                        status = SSM_UPNP_STATUS_ERROR;
                        action_data = NULL;

                        /*Get action data*/
                        action_list_node = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(action_node);
                        action_data = (SSM_UPNP_Service_Action *)(action_list_node->node_data);
                        if (action_data != NULL)
                        {
                            /*Parse callback*/
                            SSM_UPNP_DBG_INFO(("Got action data, action %s", action_data->ActionName));

                            if ((sync_action == true) && (action_data->action_async_callback == NULL))
                            {
                                SSM_UPNP_DBG_INFO(("Adding sync callback to action %s", action_data->ActionName));
                                action_data->action_sync_callback = sync_callback;
                                status = SSM_UPNP_STATUS_OK;
                            }
                            else if ((sync_action == false) && (action_data->action_sync_callback == NULL))
                            {
                                SSM_UPNP_DBG_INFO(("Adding async callback to action '%s'", action_data->ActionName));
                                action_data->action_async_callback = async_callback;
                                status = SSM_UPNP_STATUS_OK;
                            }
                            else
                            {
                                /*This action already got callback*/
                                SSM_UPNP_DBG_ERROR(("Action '%s' already got registered callback", action_data->ActionName));
                            }
                            if (action_name == NULL)
                            {
                                SSM_UPNP_DBG_INFO(("Finding next action node"));
                                action_node = SYSTEMUTIL_DLIST_Next(current_service_node->action_list, action_node);
                            }
                            else
                            {
                                /*Quit the loop if callback is for an specific action*/
                                break;
                            }
                        }
                        else
                        {
                            SSM_UPNP_DBG_ERROR(("Action data is null"));
                        }

                    }
                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("No actions on service %d", service_handle));
                }
            }
            /* Unlock device mutex */
            if (SYSTEMUTIL_THR_MutexUnlock(device_mutex) != SYSTEMUTIL_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Extract action related information from service description xml parsed by SSM client
   @param[in] service_node Current service node in service list
   @param[in] service_desc_doc service description xml doc
   @param[in] service_type Service type
*/
static SYSTEM_STATUS SSM_UPNP_Service_ActionInfo_Extract(SSM_UPNP_Service *service_node,
                                                         SYSTEMUTIL_XML_Document_t service_desc_doc,
                                                         const char *service_type)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_NodeList_t actionList_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t actionList = NULL;
    SYSTEMUTIL_XML_Node_t actionList_node = NULL;
    SYSTEMUTIL_XML_Node_t current_action = NULL;
    SYSTEMUTIL_XML_Node_t action_node = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    const uint8_t * action_name = NULL;
    uint32_t i,action_count = 0U;
    SSM_UPNP_Service *current_service_node = NULL;
    SSM_UPNP_Service_Action *action_data = NULL;
    SSM_UPNP_DListNode  *list_node = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Service_ActionInfo_Extract");

    if ((service_node == NULL) || (service_desc_doc == NULL) || (service_type == NULL))
    {
        SSM_UPNP_DBG_ERROR(("Invalid parameter"));
    }
    else
    {
        current_service_node = service_node;

        actionList_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(service_desc_doc, (const DOMString)"actionList");

        if (actionList_nodelist != NULL)
        {
            if (SYSTEMUTIL_XML_NodeList_length(actionList_nodelist) != 0U)
            {
                actionList_node = SYSTEMUTIL_XML_NodeList_item(actionList_nodelist, 0U);
                actionList = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)actionList_node, (const DOMString)"action");
                action_count = SYSTEMUTIL_XML_NodeList_length(actionList);
                SSM_UPNP_DBG_INFO(("%d actions applied on service: %s", action_count, service_type));
                for (i = 0U; i < action_count; i++)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    current_action = SYSTEMUTIL_XML_NodeList_item(actionList, i);
                    action_node = SYSTEMUTIL_XML_Node_getFirstChild(current_action);
                    while(action_node != NULL)
                    {
                        if (strcmp((char *)SYSTEMUTIL_XML_Node_getLocalName(action_node), (const char*)"name") == 0)
                        {
                            text_node = SYSTEMUTIL_XML_Node_getFirstChild(action_node);
                            if (SYSTEMUTIL_XML_Node_getNodeType(text_node) == eTEXT_NODE)
                            {
                                action_name = SYSTEMUTIL_XML_Node_getNodeValue(text_node);
                                if (action_name != NULL)
                                {
                                    SSM_UPNP_DBG_INFO(("Got action %s from service description xml", action_name));
                                    status = SSM_UPNP_STATUS_OK;

                                    if (current_service_node->action_list == SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                                    {
                                        /*Create action list*/
                                        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&current_service_node->action_list,
                                                                                         g_SSM_UPNP_ctx,
                                                                                         SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_ERROR(("Failed to create action list"));
                                        }
                                    }

                                    if( status != SSM_UPNP_STATUS_ERROR)
                                    {
                                        /* Create the node associated to the data */
                                        list_node = (SSM_UPNP_DListNode *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_DListNode));
                                        if (list_node != NULL)
                                        {
                                            action_data = (SSM_UPNP_Service_Action *)MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_Service_Action));
                                            if (action_data != NULL)
                                            {
                                                list_node->node_data = (void *)action_data;
                                                list_node->node_type = SSM_UPNP_ListNodeTypeAction;

                                                /*Parse action name to action data structure mentained by SSM*/
                                                SSM_UPNP_StringCopy(action_data->ActionName, (const char*)action_name, (size_t)SSM_UPNP_DEVICE_ACTION_NAME_MAXLEN - 1U);

                                                /* Initialise action data */
                                                action_data->action_async_callback = NULL;
                                                action_data->action_sync_callback = NULL;
                                                SSM_UPNP_DBG_INFO(("Maintain action name: %s in service data structure", action_data->ActionName));
                                                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DlistNodeAppend(current_service_node->action_list,
                                                                                                  (void *) list_node)))
                                                {
                                                    status = SSM_UPNP_STATUS_ERROR;
                                                    SSM_UPNP_DBG_ERROR(("Failed to append action node to the list"));
                                                }
                                                else
                                                {
                                                    current_service_node->numAction++;
                                                }
                                            }
                                            else
                                            {
                                                status = SSM_UPNP_STATUS_ERROR;
                                                SSM_UPNP_DBG_ERROR(("Failed to allocate memory for action list"));
                                            }
                                        }
                                        else
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_ERROR(("Failed to allocate memory for list node"));
                                        }
                                    }
                                }
                            }
                            break;
                        }
                        action_node = SYSTEMUTIL_XML_Node_getNextSibling(action_node);
                    }
                    if (status != SSM_UPNP_STATUS_OK)
                    {
                        SSM_UPNP_DBG_WARN(("Error happened in extracting action information"));
                        break;
                    }
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Failed to get action list"));
            }

            if (status == SSM_UPNP_STATUS_ERROR)
            {
                /* Error occured, so free action data*/
                SSM_UPNP_DBG_ERROR(("Error happened, free action list"));
                (void)SSM_UPNP_DestroyList(service_node->action_list);
                service_node->action_list = SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
                current_service_node->numAction = 0U;

                /* Free the memory we have allocated for this node */
                if (action_data != NULL)
                {
                    SSM_UPNP_DBG_INFO(("Free the action related data"));
                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, action_data);
                }

                if (list_node != NULL)
                {
                    SSM_UPNP_DBG_INFO(("Free the list node data"));
                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, list_node);
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Service: %s has no actions", service_type));
            status = SSM_UPNP_STATUS_OK;
        }
    }

    /*Free all node lists*/
    if (actionList_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(actionList_nodelist);
    }
    if (actionList != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(actionList);
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

/**@brief Extract state variable information from service description xml parsed by SSM client
   @param[in] service_node Current service node in service list
   @param[in] service_desc_doc service description xml doc
   @param[in] service_type Service type
*/
static SYSTEM_STATUS SSM_UPNP_Service_StateVar_Info_Extract(SSM_UPNP_Service *service_node,
                                           SYSTEMUTIL_XML_Document_t service_desc_doc,
                                           const char *service_type)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_NodeList_t serviceStateTable_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t stateVar_nodelist = NULL;
    SYSTEMUTIL_XML_NodeList_t stateVarElements_nodelist = NULL;
    SYSTEMUTIL_XML_Node_t serviceStateTable_node = NULL;
    SYSTEMUTIL_XML_Node_t current_stateVar_node = NULL;
    SYSTEMUTIL_XML_Node_t stateVarElement_node = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    SYSTEMUTIL_XML_Attr_t attribute_node = NULL;
    const uint8_t* textNodeValue = NULL;
    const uint8_t* sendEvents = NULL;
    uint32_t stateVar_nodeCount = 0U;
    uint32_t stateVarElements_nodeCount = 0U;
    uint32_t i = 0U, j = 0U;
    SSM_UPNP_Service *current_service_node = NULL;
    SSM_UPNP_StateVar_Info *state_var_data = NULL;
    const uint8_t *node_name = NULL;
    SSM_UPNP_DListNode *list_node = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Service_StateVar_Info_Extract");

    if ((service_node == NULL) || (service_type == NULL) || (service_desc_doc == NULL))
    {
        SSM_UPNP_DBG_WARN(("Invalid parameter"));
    }
    else
    {
        /*Get state variable information*/
        serviceStateTable_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(service_desc_doc, (const DOMString)"serviceStateTable");
        if (serviceStateTable_nodelist != NULL)
        {
            if (SYSTEMUTIL_XML_NodeList_length(serviceStateTable_nodelist) != 0U)
            {
                SSM_UPNP_DBG_INFO(("Found serviceStateTable node from service description doc"));
                serviceStateTable_node = SYSTEMUTIL_XML_NodeList_item(serviceStateTable_nodelist, 0U);
                if (serviceStateTable_node != NULL)
                {
                    stateVar_nodelist = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t)serviceStateTable_node, (const DOMString)"stateVariable");
                    if (stateVar_nodelist != NULL)
                    {
                        stateVar_nodeCount = SYSTEMUTIL_XML_NodeList_length(stateVar_nodelist);
                        SSM_UPNP_DBG_INFO(("stateVariable counter: %d", stateVar_nodeCount));
                    }
                }
                for (j = 0U; j < stateVar_nodeCount; j++)
                {
                    status = SSM_UPNP_STATUS_OK; /* The position of this statement is a bit odd
                                               up to now status has been error, on the first pass through the loop
                                               it gets set ok ( its an error if stateVar_nodeCount is 0 )
                                               on subsequent passes status will be ok at this point because on
                                               error it will exit (there used to be lots of breaks) */
                    sendEvents = NULL;
                    current_stateVar_node = SYSTEMUTIL_XML_NodeList_item(stateVar_nodelist, j);
                    if (current_stateVar_node != NULL)
                    {
                        SSM_COMPONENT_TEST_PRINT_NODE("%sState variable XML is %s\n","",SYSTEMUTIL_XML_Node_getNextSibling(current_stateVar_node));
                        SSM_UPNP_DBG_INFO(("Retriving sendEvents flag"));

                        attribute_node = SYSTEMUTIL_XML_Element_getAttributeNode((SYSTEMUTIL_XML_Element_t)current_stateVar_node,(const DOMString)"sendEvents");
                        if (attribute_node != NULL)
                        {
                            sendEvents= SYSTEMUTIL_XML_Node_getNodeValue((SYSTEMUTIL_XML_Node_t)attribute_node);
                            if (sendEvents != NULL)
                            {
                                SSM_UPNP_DBG_INFO(("Attribute node value is %s", sendEvents));
                            }
                        }
                    }
                    if (sendEvents != NULL)
                    {
                        SSM_UPNP_DBG_INFO(("Successfully retrieved sendEvents flag "));

                        /*Allocate memory for state variable*/
                        current_service_node = service_node;
                        if (current_service_node != NULL)
                        {
                            if (current_service_node->state_var_list == SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                            {
                                /* Create state variable list */
                                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&current_service_node->state_var_list,
                                                                                 g_SSM_UPNP_ctx,
                                                                                 SYSTEMUTIL_DLIST_COUNT_T_MAX)))
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to create state variable list"));
                                }
                            }

                            if( status != SSM_UPNP_STATUS_ERROR)
                            {
                                /* Create the node associated with data */
                                state_var_data = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_StateVar_Info));
                                if(state_var_data == NULL)
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to allocate memory for state variable data"));
                                }
                                else
                                {
                                    list_node = MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, sizeof(SSM_UPNP_DListNode));

                                    if(list_node == NULL)
                                    {
                                        status = SSM_UPNP_STATUS_ERROR;
                                        SSM_UPNP_DBG_ERROR(("Failed to allocate memory for list node"));
                                    }
                                    else
                                    {
                                        state_var_data->VariableStrVal = NULL;
                                        state_var_data->state_var_xml = NULL;
                                        SSM_UPNP_DBG_INFO(("Store sendEvents flag in service data structure"));
                                        if (strcmp((char *)sendEvents, "yes") == 0)
                                        {
                                            state_var_data->sendEvents = true;
                                        }
                                        else if (strcmp((char*)sendEvents, "no") == 0)
                                        {
                                            state_var_data->sendEvents = false;
                                        }
                                        else
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_WARN(("Invalid sendEvents flag"));
                                        }

                                        if( status != SSM_UPNP_STATUS_ERROR)
                                        {
                                            /* Now form the dlist node */
                                            list_node->node_data = (void *)state_var_data;
                                            list_node->node_type = SSM_UPNP_ListNodeTypeStateVar;
                                        }
                                    }
                                }
                            }

                            if( (status != SSM_UPNP_STATUS_ERROR) && /*lint*/ (state_var_data != NULL) )
                            {
                                bool name_found = false; /* name field is mandatory but can occur after other fields */
                                SSM_UPNP_DBG_INFO(("Retrieving state variable name from service description xml"));

                                /* Get the child nodes of the state variable */
                                stateVarElements_nodelist = SYSTEMUTIL_XML_Node_getChildNodes(current_stateVar_node);
                                stateVarElements_nodeCount = SYSTEMUTIL_XML_NodeList_length(stateVarElements_nodelist);
                                for (i= 0U; i < stateVarElements_nodeCount; i++)
                                {
                                    stateVarElement_node = SYSTEMUTIL_XML_NodeList_item(stateVarElements_nodelist, i);
                                    if (SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE != stateVarElement_node)
                                    {
                                        node_name = SYSTEMUTIL_XML_Node_getNodeName(stateVarElement_node);
                                        if (node_name != NULL)
                                        {
                                            if (strcmp((char *)node_name, "name") == 0)
                                            {
                                                text_node = SYSTEMUTIL_XML_Node_getFirstChild(stateVarElement_node);
                                                if (text_node != NULL)
                                                {
                                                    textNodeValue = SYSTEMUTIL_XML_Node_getNodeValue(text_node);
                                                    if (textNodeValue != NULL)
                                                    {
                                                        SSM_UPNP_DBG_INFO(("Got state variable: '%s'", textNodeValue));
                                                        name_found = true;
                                                        /*Store state variable name in the service data structure maintained by SSM*/
                                                        SSM_UPNP_StringCopy(state_var_data->VariableName, (const char*)textNodeValue, (size_t)SSM_UPNP_DEVICE_VAR_NAME_MAXLEN - 1U);
                                                        SSM_UPNP_DBG_INFO(("Stored state variable name: %s", state_var_data->VariableName));
                                                    }
                                                }
                                                else
                                                {
                                                    SSM_UPNP_DBG_WARN(("Variable name error"));
                                                }
                                            }
                                            else if (strcmp((char *)node_name, "defaultValue") == 0)
                                            {
                                                text_node = SYSTEMUTIL_XML_Node_getFirstChild(stateVarElement_node);
                                                if (text_node != NULL)
                                                {
                                                    textNodeValue = SYSTEMUTIL_XML_Node_getNodeValue(text_node);
                                                    /* A NULL value in this case means an empty string - this should be valid */

                                                    if (textNodeValue != NULL)
                                                    {
                                                        SSM_UPNP_DBG_INFO(("Got default value: %s", textNodeValue));
                                                        state_var_data->VariableStrVal =
                                                                    MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, (uint32_t)(strlen((char *)textNodeValue) + 1U));
                                                        if (state_var_data->VariableStrVal == NULL)
                                                        {
                                                            SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                                                            status = SSM_UPNP_STATUS_ERROR;
                                                        }
                                                        else
                                                        {
                                                            SSM_UPNP_StringCopy(state_var_data->VariableStrVal, (const char*)textNodeValue, strlen((char *)textNodeValue));
                                                            SSM_UPNP_DBG_INFO(("Stored state variable default value: %s", state_var_data->VariableStrVal));
                                                        }
                                                    }
                                                    else
                                                    {
                                                        SSM_UPNP_DBG_INFO(("Got empty default value"));
                                                        state_var_data->VariableStrVal =
                                                                    MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, 1U);
                                                        if (state_var_data->VariableStrVal == NULL)
                                                        {
                                                            SSM_UPNP_DBG_ERROR(("MEMMAN_API_CallocStaticP failed"));
                                                            status = SSM_UPNP_STATUS_ERROR;
                                                        }
                                                        else
                                                        {
                                                            *state_var_data->VariableStrVal = '\0';
                                                        }
                                                    }
                                                }
                                            }
                                            else
                                            {
                                                /* Empty branch */
                                            }
                                        }
                                    }
                                }
                                SYSTEMUTIL_XML_NodeList_free(stateVarElements_nodelist);
                                if( name_found == false)
                                {
                                    SSM_UPNP_DBG_WARN(("name not found"));
                                    status = SSM_UPNP_STATUS_ERROR;
                                }
                            }
                            if (SYSTEM_STATUS_IS_OK(status) && /*lint*/ (state_var_data != NULL))
                            {
                                /* Add the node to the list */
                                if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DlistNodeAppend(current_service_node->state_var_list,
                                                                                  (void *)list_node)))
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to append state variable node to the list"));
                                    if (NULL != state_var_data->VariableStrVal)
                                    {
                                        if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, state_var_data->VariableStrVal) != MEMMAN_API_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Error in freeing string memory"));
                                        }
                                    }
                                }
                                else
                                {
                                    current_service_node->numAction++;
                                }
                            }
                            else if( state_var_data != NULL )
                            {
                                if (NULL != state_var_data->VariableStrVal)
                                {
                                    if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, state_var_data->VariableStrVal) != MEMMAN_API_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_ERROR(("Error in freeing string memory"));
                                    }
                                }
                            }
                            else{ /* no else */ }
                        }
                        else
                        {
                            SSM_UPNP_DBG_ERROR(("Current service node is null"));
                            status = SSM_UPNP_STATUS_ERROR;
                        }
                    }
                    else
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to get sendEvents flag"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                    if( status == SSM_UPNP_STATUS_ERROR)
                    {
                        j = stateVar_nodeCount;
                    }
                }

                /* Error occured, so free state variable node been allocated */
                if ((status == SSM_UPNP_STATUS_ERROR ) && (current_service_node != NULL))
                {
                    /* Error occured, free state variable data*/
                    SSM_UPNP_DBG_ERROR(("Error occurred free state variable data"));
                    (void)SSM_UPNP_DestroyList(current_service_node->state_var_list);
                    service_node->state_var_list = SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

                    /* Free the memory we have allocated for this variable */
                    if (list_node != NULL)
                    {
                        SSM_UPNP_DBG_INFO(("Free the list node data"));
                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, list_node);
                    }

                    if (state_var_data != NULL)
                    {
                        SSM_UPNP_DBG_INFO(("Free the state variable data"));
                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, state_var_data);
                    }
                }
            }
        }
        else
        {
            /* No state variables contained in the service */
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("No state variable applied on service %s", service_type));
        }
    }

    /*Free xml related*/
    if (serviceStateTable_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(serviceStateTable_nodelist);
    }
    if (stateVar_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(stateVar_nodelist);
    }

    i = i;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;

}

/**@brief Append new service element to root device description xml doc
   @param[in] root_device UPnP root device data
   @param[in] device_desc UPnP root device description XML document
   @param[in] service_handle Service handle
*/
SYSTEM_STATUS SSM_UPNP_DeviceDescription_Service_Create(SSM_UPNP_Device *root_device,
                                                        SYSTEMUTIL_XML_Document_t device_desc,
                                                        SSM_UPNP_ServiceHdl service_handle)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t service_element = NULL;
    SYSTEMUTIL_XML_NodeList_t servicelist_nodelist = NULL;
    char SCPDURL[SSM_UPNP_SERVICE_SCPDURL_LEN];
    char controlURL[SSM_UPNP_URL_SIZE];
    char eventSubURL[SSM_UPNP_URL_SIZE];
    char *serviceId = NULL;
    SYSTEMUTIL_XML_Node_t servicelist = NULL;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;
    SSM_UPNP_Service *current_service_node = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DeviceDescription_Service_Create");

    if (service_handle == SSM_UPNP_SERVICE_HDL_INVALID)
    {
        status = SSM_UPNP_STATUS_OK;
    }
    else
    {
        list_node = SYSTEMUTIL_DLIST_Find(root_device->service_list,
                                          &service_handle,
                                          SSM_UPNP_FindListNode_ServiceByHandle);
        if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
        {
            list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
            current_service_node = (SSM_UPNP_Service *)list_data->node_data;
        }

    }

    if (current_service_node != NULL)
    {
        /*Find the serviceList element*/
        servicelist_nodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(device_desc, (const DOMString)"serviceList");
        if (servicelist_nodelist != NULL)
        {
            if (SYSTEMUTIL_XML_NodeList_length(servicelist_nodelist) != 0U)
            {
                servicelist = SYSTEMUTIL_XML_NodeList_item(servicelist_nodelist, 0U);
                if (servicelist != NULL)
                {
                    /*Append new service node*/
                    /* structure to be appended for a service in a device under the servicelist node is:
                    <service>
                    <serviceType>urn:schemas-upnp-org:service:ConnectionManager:2</serviceType>
                    <serviceId>urn:upnp-org:serviceId:ConnectionManager</serviceId>
                    <SCPDURL>/dms_cm.xml</SCPDURL>
                    <controlURL>/ConnectionManager</controlURL>
                    <eventSubURL>/ConnectionManager</eventSubURL>
                    </service>
                    */
                    if (SSM_UPNP_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) servicelist,
                                                             &service_element,
                                                             (uint8_t*)"service") != SSM_UPNP_STATUS_OK)
                    {
                        /* no need to clean up this node when there is an error, it was not created */
                        SSM_UPNP_DBG_ERROR(("Failed to create element service on device with name '%s' and type '%s' ",root_device->friendly_name, root_device->device_type));
                    }
                    else
                    {
                        /* new node is added to the service list, hence now part of the document */
                        /* now all new nodes can be attached to them*/
                        /* Add the service type node*/
                        if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) service_element,
                                                                     "serviceType",
                                                                     (const uint8_t*)current_service_node->ServiceType) != SSM_UPNP_STATUS_OK)
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to create element serviceType with value '%s'",current_service_node->ServiceType));
                            SSM_UPNP_DBG_ERROR(("on device with name '%s' and type '%s' ",root_device->friendly_name, root_device->device_type));

                        }
                        /*Add the service Id node*/
                        else if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) service_element,
                                                                          "serviceId",
                                                                          (const uint8_t*)current_service_node->ServiceId) != SSM_UPNP_STATUS_OK)
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to create element serviceId with value '%s'",current_service_node->ServiceId));
                            SSM_UPNP_DBG_ERROR(("on device with name '%s' and type '%s' ",root_device->friendly_name, root_device->device_type));
                        }
                        else
                        {
                            /*SCPDURL*/
                            (void)snprintf(SCPDURL, SSM_UPNP_SERVICE_SCPDURL_LEN, "/%s", current_service_node->serviceDesc_name);
                            if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) service_element,
                                                                        "SCPDURL",
                                                                        (const uint8_t*)SCPDURL) != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to create element SCPDURL with value '%s'",SCPDURL));
                                SSM_UPNP_DBG_ERROR(("on device with name '%s' and type '%s' ",root_device->friendly_name, root_device->device_type));
                            }
                            else
                            {
                                /*Retrieve serviceId of the service to be added to the device description*/
                                serviceId = strstr(current_service_node->ServiceId, "serviceId:");

                                if (serviceId != NULL)
                                {
                                    /* the control URL must be unique over all hosted devices */
                                    /* hence prefixing it with the UDN makes it unique (but removing uuid: */
                                    /* note: only 1 serviceType per device is supported */
                                    serviceId += strlen("serviceId:");
                                    (void)snprintf(controlURL, SSM_UPNP_URL_SIZE, "/%s%s", &(root_device->UDN[SSM_UPNP_UUIDSTRIPFROMUDN_INDEX]), serviceId);
                                    if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) service_element,
                                                                                "controlURL",
                                                                                (const uint8_t*)controlURL) != SSM_UPNP_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_ERROR(("Failed to create element controlURL with value '%s'",controlURL));
                                        SSM_UPNP_DBG_ERROR(("on device with name '%s' and type '%s' ",root_device->friendly_name, root_device->device_type));
                                    }
                                    else
                                    {
                                        /*Create the eventSubURL URL */
                                        /* the Event subscription URL must be unique over all hosted devices */
                                        /* hence prefixing it with the UDN makes it unique (but remove uuid:) */
                                        (void)snprintf(eventSubURL, SSM_UPNP_URL_SIZE, "/%s%s", &(root_device->UDN[SSM_UPNP_UUIDSTRIPFROMUDN_INDEX]), serviceId);
                                        if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) service_element,
                                                                                    "eventSubURL",
                                                                                    (const uint8_t*)eventSubURL) != SSM_UPNP_STATUS_OK)
                                        {
                                            SSM_UPNP_DBG_ERROR(("Failed to create element eventSubURL with value '%s'",eventSubURL));
                                            SSM_UPNP_DBG_ERROR(("on device with name '%s' and type '%s' ",root_device->friendly_name, root_device->device_type));
                                        }
                                        else
                                        {
                                            status = SSM_UPNP_STATUS_OK;
                                            SSM_UPNP_DBG_INFO(("Successfully appended new service element for '%s' '%s'",
                                                                current_service_node->ServiceType,current_service_node->serviceDesc_name));
                                            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Device description XML is %s\n", device_desc);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }


    if (servicelist_nodelist != NULL)
    {
        SYSTEMUTIL_XML_NodeList_free(servicelist_nodelist);
    }

    root_device = root_device;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}



/**@brief Create the UDN for a upnp device
   UDN will be stored in the root device itself
   UDN has structure of A0A1A2A3-A4BB-C1C2-C3C4-MMMMMMMMMMM
   where M = the mac address
   where BB = the profile (GW or IPClient side)
   Example:
                        20c386c8-4c43-4375-9c13-c4e12ccf6a3b

   @param[in,out] root_device root device structure for which the UDN should be created
*/
static void SSM_UPNP_PRIV_CreateUDN(SSM_UPNP_Device *root_device)
{
    char value[10];
    int i=0, j=0;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_PRIV_CreateUDN");

    /*Append UDN element*/
    for (j=0; j<5; j++)
    {
        value[j] = root_device->home_network_id[j];
    }
    value[5] = SSM_UPNP_PRIV_GetNDSProfile();
    for (j=6; j<10; j++)
    {
        value[j] = root_device->device_type[i];
        i++;
    }

    SSM_UPNP_DBG_INFO(("Device unique ID in string is %c%c%c%c-%c%c-%c%c-%c%c-%s",
                           value[0],
                           value[1],
                           value[2],
                           value[3],
                           value[4],
                           value[5],
                           value[6],
                           value[7],
                           value[8],
                           value[9],
                           g_SSM_UPNP_MacAddr));

    (void)snprintf( root_device->UDN, SSM_UPNP_DEVICE_UDN_SIZE, "uuid:%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%s",
                value[0],
                value[1],
                value[2],
                value[3],
                value[4],
                value[5],
                value[6],
                value[7],
                value[8],
                value[9],
                g_SSM_UPNP_MacAddr);

    SSM_UPNP_StringCat( root_device->UDN, "\0", (size_t)SSM_UPNP_DEVICE_UDN_SIZE);

    SSM_UPNP_DBG_INFO(("UUID is '%s'",root_device->UDN));
}

/**@brief returns the profile char to determine if this device is running on the GW or the IPClient side
   @param[out] the profile char as read by the configuration
*/
char SSM_UPNP_PRIV_GetNDSProfile( void )
{
    return g_SSM_UPNP_NDS_profile[0];
}


/**@brief Create UPnP device description xml doc
   @param[in] virtual_device_index Virtual device index to be enabled
   @param[in] root_device UPnP root device
   @param[out] device_desc_doc Device description XML doc
*/
static SYSTEM_STATUS SSM_UPNP_DeviceDescription_Create(uint32_t virtual_device_index,
                                                       SSM_UPNP_Device *root_device,
                                                       SYSTEMUTIL_XML_Document_t *device_desc_doc)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEMUTIL_XML_Element_t root_element;
    SYSTEMUTIL_XML_Element_t specVersion_element;
    SYSTEMUTIL_XML_Element_t device_element = NULL;
    SYSTEMUTIL_XML_Element_t serviceList_element;
    char deviceType[SSM_UPNP_DEVICE_TYPE_SIZE];
    uint32_t i = 0U, z =0U;
    uint16_t l_device_enabled_count = 0U;
    bool enable_device = false;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DeviceDescription_Create");

    if (root_device != NULL)
    {
        if (SYSTEMUTIL_XML_Document_createDocument(device_desc_doc, g_SSM_UPNP_xml_ctx)!= SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to create xml doc"));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else if (SSM_UPNP_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)(*device_desc_doc),
                                                      &root_element,
                                                      (const uint8_t*)"root",
                                                      "http://www.w3.org/2000/xmlns/",
                                                      (const uint8_t*)"xmlns",
                                                      (const uint8_t*)"urn:schemas-upnp-org:device-1-0") != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
        }
        else if (SSM_UPNP_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) root_element,
                                                    &specVersion_element,
                                                    (uint8_t*)"specVersion") != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
        }
        else if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) specVersion_element,
                                                        "major",
                                                        (const uint8_t*)"1") != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
        }
        else if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) specVersion_element,
                                                        "minor",
                                                        (const uint8_t*)"0") != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
        }
        /*Parse device related information*/
        else if (SSM_UPNP_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) root_element,
                                                    &device_element,
                                                    (uint8_t*)"device") != SSM_UPNP_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
        }
        else
        {

        SSM_UPNP_DevicePropertyType ptype;
        if((root_device->local_device_type == SSM_UPNP_DeviceType_Videoscape ) ||
          (root_device->local_device_type == SSM_UPNP_DeviceType_MediaGateway))
        {
                    ptype = SSM_UPNP_DevicePropertyType_X_Cisco_DeviceID;
                    (void)snprintf(deviceType, SSM_UPNP_DEVICE_TYPE_SIZE, "urn:%s:device:%s:%d",
                           g_Videoscape_Device_Schema,
                           root_device->device_type,
                           root_device->dev_ver);
        }
        else
        {
            ptype = SSM_UPNP_DevicePropertyType_ModelDesc;;
            (void)snprintf(deviceType, SSM_UPNP_DEVICE_TYPE_SIZE, "urn:%s:device:%s:%d",
                           g_UPnP_Device_Schema,
                           root_device->device_type,
                           root_device->dev_ver);
        }
            if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) device_element,
                                                       (const char*)"deviceType",
                                                       (const uint8_t*)deviceType) != SSM_UPNP_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to append deviceType"));
            }
            else if (root_device->x_nds_device_type[0] != '\0')
            {
                if(SSM_UPNP_XML_AppendNewChildElementNSWithText((SYSTEMUTIL_XML_Node_t) device_element,
                                                                (const uint8_t*)g_SSM_UPNP_X_NDS_Device_Type,
                                                                SSM_UPNP_NDS_NAMESPACE_URL,
                                                                (const uint8_t*)g_SSM_UPNP_Namespace_Attrib,
                                                                (const uint8_t*)g_SSM_UPNP_Namespace_URN,
                                                                (const uint8_t*)root_device->x_nds_device_type) != SSM_UPNP_STATUS_OK)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to append X_NDS_Device_Type"));
                }
            }
            else
            {
              /* no else */
            }
            if (status == SSM_UPNP_STATUS_OK)
            {
                while( ptype < SSM_UPNP_DevicePropertyType_LastValue)
                {
                    uint8_t* str = g_UPnP_Device_Property_Strings[ptype];
                    if( *str != 0U ) /* do not output if not defined */
                    {
                        if( g_UPnP_Device_Property_StringsKey[ptype][0] == ':' ) /* namespace needs appending */
                        {
                            char namespace[SSM_UPNP_NAMESPACE_MAX];
                            namespace[0] = 0;
                            (void)snprintf(namespace, SSM_UPNP_NAMESPACE_MAX,  "%s%s",
                                           g_SSM_UPNP_Namespace_prefix, g_UPnP_Device_Property_StringsKey[ptype]);
                            status = SSM_UPNP_XML_AppendNewChildElementNSWithText((SYSTEMUTIL_XML_Node_t) device_element,
                                                                                  (const uint8_t*)namespace,
                                                                                  SSM_UPNP_NDS_NAMESPACE_URL,
                                                                                  (const uint8_t*)g_SSM_UPNP_Namespace_Attrib,
                                                                                  (const uint8_t*)g_SSM_UPNP_Namespace_URN,
                                                                                  (const uint8_t*)str);
                        }
                        else
                        {
                            status = SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) device_element,
                                                                             g_UPnP_Device_Property_StringsKey[ptype],
                                                                             g_UPnP_Device_Property_Strings[ptype]);
                        }
                        if( status  != SSM_UPNP_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to append '%s'",g_UPnP_Device_Property_StringsKey[ptype]));
                            break;
                        }
                    }
                    ptype++;
                }

                if (status == SSM_UPNP_STATUS_OK)
                {
                    uint32_t device_index = 0U;
                    SSM_UPNP_DevicePropertyList *property_list = NULL;

                    while ((device_index < root_device->max_virtual_device_count) && (status != SSM_UPNP_STATUS_ERROR))
                    {
                        if ((root_device->virtual_device_list[device_index]->device_handle != SSM_UPNP_DEVICE_HDL_INVALID) &&
                            (root_device->virtual_device_list[device_index]->device_ready))
                        {
                            property_list = root_device->virtual_device_list[device_index]->property_list;

                            if (property_list->stbCapabilityList != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                            {
                                bool empty = false;
                                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(property_list->stbCapabilityList, &empty)))
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to check stbCapabilityList empty"));
                                    empty = true;
                                }

                                if (!empty)
                                {
                                    SYSTEMUTIL_DLIST_ListNode_t list_node = SYSTEMUTIL_DLIST_First(property_list->stbCapabilityList);
                                    SSM_UPNP_Device_Property *property = NULL;
                                    SSM_UPNP_DListNode * list_node_data = NULL;

                                    while((list_node != NULL) && (status != SSM_UPNP_STATUS_ERROR))
                                    {
                                        /*Get stbCapability property*/
                                        list_node_data = (SSM_UPNP_DListNode *) SYSTEMUTIL_DLIST_NodeGet(list_node);
                                        property = (SSM_UPNP_Device_Property *) list_node_data->node_data;

                                        if (property->data_tag.string_handle != SYSTEMSTRING_NULL_HANDLE)
                                        {
                                            uint8_t buffer[SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN];
                                            uint32_t bufferLength = SSM_UPNP_X_NDS_STBCAPABILITY_MAXLEN;
                                            uint32_t actualLength = 0U;

                                            if (SYSTEMSTRING_GetBytes(property->data_tag.string_handle,
                                                                      SYSTEMSTRING_ENCODING_UNCHANGED,
                                                                      bufferLength - 1U,  /* -1U to allow room for string termination in the buffer */
                                                                      &actualLength,
                                                                      buffer) != SYSTEMSTRING_STATUS_OK)
                                            {
                                                SSM_UPNP_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                                                status = SSM_UPNP_STATUS_ERROR;
                                            }
                                            else
                                            {
                                                /*Append stbCapability*/
                                                char l_namespace[SSM_UPNP_DEVICE_STB_CAPABILITY_LIST_LEN] = "";
                                                SYSTEMUTIL_XML_Element_t new_element = NULL;
                                                SYSTEMUTIL_XML_Node_t  node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
                                                SYSTEMUTIL_XML_NodeList_t node_list = SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;

                                                buffer[actualLength] = 0U;

                                                /* Terminate the string */
                                                SSM_UPNP_DBG_INFO(("Property type 0x%x, Value %s", property, buffer));

                                                (void)snprintf(l_namespace, SSM_UPNP_DEVICE_STB_CAPABILITY_LIST_LEN,  "%s%s",
                                                               g_SSM_UPNP_Namespace_prefix, SSM_UPNP_DEVICE_STB_CAPABILITY_LIST);

                                                /*Append stbCapabilityList if needed*/
                                                if ((node_list = SYSTEMUTIL_XML_Element_getElementsByTagName(root_element,
                                                                                                              (const DOMString)l_namespace)) == SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
                                                {
                                                    SSM_UPNP_DBG_INFO(("Adding device property list %s", l_namespace));
                                                    status = SSM_UPNP_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t) device_element,
                                                                                                  &new_element,
                                                                                                  (const uint8_t*)l_namespace,
                                                                                                  SSM_UPNP_NDS_NAMESPACE_URL,
                                                                                                  (const uint8_t*)g_SSM_UPNP_Namespace_Attrib,
                                                                                                  (const uint8_t*)g_SSM_UPNP_Namespace_URN);
                                                    node = (SYSTEMUTIL_XML_Node_t)new_element;

                                                }
                                                else
                                                {
                                                    node = SYSTEMUTIL_XML_NodeList_item(node_list, 0U);
                                                }

                                                if ((status != SSM_UPNP_STATUS_ERROR) && (node != SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE))
                                                {
                                                    /*Add stbCapability filed*/
                                                   SSM_UPNP_DBG_INFO(("Adding device property %s", g_SSM_UPNP_X_NDS_Device_stbCapability));
                                                   status = SSM_UPNP_XML_AppendNewChildElementNSWithText(node,
                                                                                                         (const uint8_t*)g_SSM_UPNP_X_NDS_Device_stbCapability,
                                                                                                         SSM_UPNP_NDS_NAMESPACE_URL,
                                                                                                         (const uint8_t*)g_SSM_UPNP_Namespace_Attrib,
                                                                                                         (const uint8_t*)g_SSM_UPNP_Namespace_URN,
                                                                                                         (const uint8_t*)buffer);

                                                }

                                                if (node_list != SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
                                                {
                                                    SYSTEMUTIL_XML_NodeList_free(node_list);
                                                    node_list = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                                                }
                                            }
                                        }
                                        list_node = SYSTEMUTIL_DLIST_Next(property_list->stbCapabilityList, list_node);
                                    }
                                }
                            }
                            else
                            {
                                SSM_UPNP_DBG_INFO(("No stbCapability property been set on device 0x%x", root_device->virtual_device_list[device_index]->device_handle));
                            }
                        }
                        device_index++;
                    }
                }
            }
        }

        if (status == SSM_UPNP_STATUS_OK)
        {
            SSM_UPNP_DBG_INFO(("Device related information has been appended to device description XML"));

            /* create and store the UDN in the root device*/
            SSM_UPNP_PRIV_CreateUDN(root_device);

            if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t) device_element,
                                                       (const char*)"UDN",
                                                       (const uint8_t*)root_device->UDN) != SSM_UPNP_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to append UDN"));
            }
            /*Append serviceList element*/
            else if (SSM_UPNP_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t) device_element,
                                                        &serviceList_element,
                                                        (uint8_t*)"serviceList") != SSM_UPNP_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to append serviceList"));
            }
            /*Parse service related information*/
            else
            {
                bool empty;

                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_IsEmpty(root_device->service_list, &empty)))
                {
                    SSM_UPNP_DBG_ERROR(("Failed to check service list empty"));
                    empty = true;
                }

                if (false == empty)
                {
                    /*Enable all available virtual devices*/
                    SSM_UPNP_DBG_INFO(("Enable all available virtual devices"));
                    for (i = 0U; i < root_device->max_virtual_device_count; i++)
                    {
                        enable_device = false;
                        /*Enable all ready virtual devices in case of SSM_UPNP_Enable*/
                        if (virtual_device_index == (uint32_t)SSM_UPNP_DeviceType_LastValue)
                        {
                            if (root_device->virtual_device_list[i]->device_ready == true)
                            {
                                enable_device = true;
                            }
                        }
                        /*Enable specific virtual device along with existing enabled virtual devices in case of SSM_UPNP_Device_Enable*/
                        else
                        {
                            /*Append required virtual device information to root device description doc*/
                            if (i == virtual_device_index)
                            {
                                enable_device = true;
                            }
                            /*Append virtual devices(only if it is already being enabled)*/
                            else if ((root_device->virtual_device_list[i]->device_enabled == true) &&
                                     (root_device->virtual_device_list[i]->device_ready == true))
                            {
                                enable_device = true;
                            }
                            else
                            { /* no else */
                            }
                        }

                        /*Check if this virtual device is ready to be advertised or not*/
                        if (enable_device == true)
                        {
                            for (z = 0U; z < root_device->max_services_per_vir_dev; z++)
                            {
                                /*Append service if device is enabled*/
                                if (SSM_UPNP_DeviceDescription_Service_Create(root_device,
                                                                              *device_desc_doc,
                                                                              root_device->virtual_device_list[i]->service_list[z]->service_handle) != SSM_UPNP_STATUS_OK)
                                {
                                    status = SSM_UPNP_STATUS_ERROR;
                                    SSM_UPNP_DBG_ERROR(("Failed to append new service element"));
                                    break;
                                }
                            }
                            if (status == SSM_UPNP_STATUS_OK)
                            {
                                root_device->virtual_device_list[i]->device_enabled = true;
                                l_device_enabled_count++;
                            }
                        }

                        if (status == SSM_UPNP_STATUS_ERROR)
                        {
                            SSM_UPNP_DBG_ERROR(("Error occurred. Exiting."));
                            break;
                        }
                    }

                    /*Error handling*/
                    if (status == SSM_UPNP_STATUS_ERROR)
                    {
                        SSM_UPNP_DBG_ERROR(("Error occurred, reset enabled flag"));
                        for (i = 0U; i < root_device->max_virtual_device_count; i++)
                        {
                            root_device->virtual_device_list[i]->device_enabled = false;
                        }
                    }
                    else
                    {
                        /*Get enabled virtual device count*/
                        SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Device description is %s\n", *device_desc_doc);
                        root_device->virtual_device_enable_count = l_device_enabled_count;
                        SSM_UPNP_DBG_INFO(("%d virtual devices are currently enabled", root_device->virtual_device_enable_count));
                    }
                }
                else
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("No valid service applied on the device"));
                }
            }
        }
    }
    else
    {
        status = SSM_UPNP_STATUS_ERROR;
        SSM_UPNP_DBG_ERROR(("Root device data is null!"));
    }

    /*Free XML doc if any error happened*/
    if ((status == SSM_UPNP_STATUS_ERROR) && (*device_desc_doc != SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE))
    {
        SYSTEMUTIL_XML_Document_free(*device_desc_doc);
        *device_desc_doc = SSM_SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}



/**@brief Append new child element
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t  parent_xml_node,
                                         SYSTEMUTIL_XML_Element_t *child_element,
                                         uint8_t* child_element_name)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SYSTEMUTIL_XML_Element_t new_element = NULL;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_XML_AppendNewChildElement");

    if (SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node),
                                              child_element_name,
                                              &new_element) == SYSTEMUTIL_STATUS_OK)
    {
        if (SYSTEMUTIL_XML_Node_appendChild(parent_xml_node, (SYSTEMUTIL_XML_Node_t) new_element) == SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("XML owner doc is %s\n", SYSTEMUTIL_XML_Node_getOwnerDocument(parent_xml_node));
            status = SSM_UPNP_STATUS_OK;
            *child_element =new_element;
        }
        else
        {
            SYSTEMUTIL_XML_Element_free(new_element);
        }
    }

    child_element_name = child_element_name;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/**@brief Subscription request handler.
   Handles the incoming subscription request.
   Checks if the device and service exist.
   If exists:
   accept the subscription
   create the initial event (get the values of the evented state variables)

   @param[in] sub_req_event the subscription event from the UPnP stack.
   @return SSM_UPNP_STATUS_ERROR device/service  not found
   @return SSM_UPNP_STATUS_OK subscription accepted and initial event send.
*/
static SYSTEM_STATUS SSM_UPNP_Service_Subscription_Request_Handler(struct Upnp_Subscription_Request *sub_req_event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    SSM_UPNP_Service *current_service_node= NULL;
    uint32_t device_index = 0U;
    SYSTEMUTIL_XML_Document_t property_set_xml = NULL;
    SYSTEMUTIL_XML_Element_t propertyset_node = NULL;
    SYSTEMUTIL_XML_Element_t property_node = NULL;
    bool send_event = false;
    SYSTEMUTIL_XML_Node_t  cloned_node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t  var_node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_NodeList_t state_var_list = SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;
    SSM_UPNP_StateVar_Info *state_var_info = NULL;
    int l_upnp_status = UPNP_E_SUCCESS;
    bool l_mutex_locked = false;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Service_Subscription_Request_Handler");

    /*Find the upnp root device, on which the subscription has to be made*/
    if (g_SSM_UPNP_device_list != NULL)
    {
        for (device_index = 0U; device_index < g_SSM_UPNP_max_rootdevice_count; device_index++)
        {
#ifndef SSM_COMPONENT_TEST
            /*Lock device mutex*/
            if (SYSTEMUTIL_THR_MutexLock(&(g_SSM_UPNP_device_list[device_index].device_mutex)) == SYSTEMUTIL_STATUS_OK)
            {
#endif
                if (g_SSM_UPNP_device_list[device_index].UDN != NULL)
                {
                    if (strcmp(g_SSM_UPNP_device_list[device_index].UDN, sub_req_event->UDN)== 0)
                    {
                        list_node = SYSTEMUTIL_DLIST_Find(g_SSM_UPNP_device_list[device_index].service_list,
                                                          (void *)sub_req_event->ServiceId,
                                                          SSM_UPNP_FindListNode_ServiceById);
                        if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
                        {
                            list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                            current_service_node = (SSM_UPNP_Service *)list_data->node_data;
                            SSM_UPNP_DBG_INFO(("Service found on device %s", sub_req_event->UDN));
                        }
                        /* Keep track that the mutex is locked, before we break the loop when the device is found*/
                        /* note that the service might not be found on the device so we have to keep track of this by a separated variable*/
                        l_mutex_locked = true;
                        break;
                    }
                }

#ifndef SSM_COMPONENT_TEST
                /*Unlock device mutex, this device did not receive the subscription*/
                if (SYSTEMUTIL_THR_MutexUnlock(&(g_SSM_UPNP_device_list[device_index].device_mutex)) != SYSTEMUTIL_STATUS_OK)
                {
                    status = SSM_UPNP_STATUS_ERROR;
                    SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
                }
            }
#endif
        }
    }

    /* at this point we have a device_index that does not change anymore*/
    /* create the data for EVENT with sequence number 0: the initial event */
    if (current_service_node != NULL)
    {
        if(current_service_node->state_var_list != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            /*Create property set xml which will be parsed to UPnP*/
            if (SYSTEMUTIL_XML_Document_createDocument(&property_set_xml, g_SSM_UPNP_xml_ctx) != SYSTEMUTIL_STATUS_OK)
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("Failed to create XML document"));
            }
            else
            {
                /*Append propertyset child node*/
                if (SSM_UPNP_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)property_set_xml,
                                                          &propertyset_node,
                                                          (const uint8_t*)"e:propertyset",
                                                          "http://www.w3.org/2000/xmlns/",
                                                          (const uint8_t*)"xmlns:e",
                                                          (const uint8_t*)"urn:schemas-upnp-org:event-1-0") == SSM_UPNP_STATUS_OK)
                {
                    list_node = SYSTEMUTIL_DLIST_First(current_service_node->state_var_list);

                    while(list_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                    {
                        /* Get node data */
                        list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                        if(list_data == NULL)
                        {
                            SSM_UPNP_DBG_WARN(("List element data NULL"));
                        }
                        else
                        {
                            state_var_info = (SSM_UPNP_StateVar_Info *)list_data->node_data;
                            if(state_var_info == NULL)
                            {
                                SSM_UPNP_DBG_WARN(("State variable data is NULL"));
                            }
                            else
                            {
                                /*Reset values*/
                                property_node = NULL;
                                status = SSM_UPNP_STATUS_ERROR;
                                cloned_node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
                                state_var_list = SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                                var_node = SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
                                if (state_var_info->sendEvents == true)
                                {
                                    SSM_UPNP_DBG_INFO(("sendEvents flag of state variable %s is true", state_var_info->VariableName));

                                    /*Store state variable value into local buffer*/
                                    if (state_var_info->VariableStrVal != NULL)
                                    {
                                        status = SSM_UPNP_STATUS_OK;
                                        send_event = true;
                                        SSM_UPNP_DBG_INFO(("state variable '%s' value is '%s'", state_var_info->VariableName,
                                                                  state_var_info->VariableStrVal));
                                    }
                                    else if (state_var_info->state_var_xml != NULL)
                                    {
                                        if ((state_var_list = SYSTEMUTIL_XML_Document_getElementsByTagName(state_var_info->state_var_xml,
                                                                                                           (const DOMString)state_var_info->VariableName)) != SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE)
                                        {
                                            var_node = SYSTEMUTIL_XML_NodeList_item(state_var_list, 0U);
                                            if (var_node != NULL)
                                            {
                                                /*Clone state variable xml*/
                                                cloned_node = SYSTEMUTIL_XML_Node_cloneNode((SYSTEMUTIL_XML_Node_t)var_node, true, g_SSM_UPNP_xml_ctx);
                                                if (cloned_node != NULL)
                                                {
                                                    SSM_COMPONENT_TEST_PRINT_NODE("%scloned state variable value node is %s\n","",cloned_node);
                                                    status = SSM_UPNP_STATUS_OK;
                                                    send_event = true;
                                                }
                                            }

                                            SYSTEMUTIL_XML_NodeList_free(state_var_list);
                                            state_var_list = SSM_SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
                                        }
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_ERROR(("State variable %s value has not been set, initialising on empty string", state_var_info->VariableName));
                                        status = SSM_UPNP_STATUS_OK;
                                        send_event = true;

                                        (void) SSM_UPNP_StringCopyAndAlloc( &(state_var_info->VariableStrVal),"", (size_t) 1U);
                                    }

                                    if (status != SSM_UPNP_STATUS_ERROR)
                                    {
                                        /*Append property child node*/
                                        if (SSM_UPNP_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)propertyset_node,
                                                                               &property_node,
                                                                               (uint8_t*)"e:property") == SSM_UPNP_STATUS_OK)
                                        {
                                            if (cloned_node != SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                                            {
                                                /*Append state variable xml to propertyset doc*/
                                                if (SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)property_node, cloned_node) == SYSTEMUTIL_STATUS_OK)
                                                {
                                                    SSM_UPNP_DBG_INFO(("Successfully appended child node"));
                                                    SSM_COMPONENT_TEST_PRINT_NODE("%sPropertySet xml is %s\n","",(SYSTEMUTIL_XML_Node_t)property_set_xml);
                                                }
                                                else
                                                {
                                                    status = SSM_UPNP_STATUS_ERROR;
                                                    SSM_UPNP_DBG_ERROR(("Failed to append property node"));
                                                }
                                            }
                                            /*Append state variable value to the xml doc*/
                                            else if (SSM_UPNP_XML_AppendChildElementAndText((SYSTEMUTIL_XML_Node_t)property_node,
                                                                                             state_var_info->VariableName,
                                                                                             (const uint8_t*) state_var_info->VariableStrVal) == SSM_UPNP_STATUS_OK)
                                            {
                                                status = SSM_UPNP_STATUS_OK;
                                            }
                                            else
                                            {
                                                status = SSM_UPNP_STATUS_ERROR;
                                                SSM_UPNP_DBG_ERROR(("Failed to append state variable value to property set xml"));
                                            }
                                        }
                                        else
                                        {
                                            status = SSM_UPNP_STATUS_ERROR;
                                            SSM_UPNP_DBG_ERROR(("Failed to append property node to event xml"));
                                        }

                                        if (status == SSM_UPNP_STATUS_ERROR)
                                        {
                                            if (cloned_node != SSM_SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE)
                                            {
                                                /*Error occurred, free cloned_node*/
                                                SYSTEMUTIL_XML_Node_free(cloned_node);
                                            }
                                        }
                                    }
                                    else
                                    {
                                        SSM_UPNP_DBG_ERROR(("Error occurred when formating INITIAL eventing message"));
                                    }
                                    if (status == SSM_UPNP_STATUS_ERROR)
                                    {
                                        break;
                                    }
                                }
                                else
                                {
                                    SSM_UPNP_DBG_INFO(("State variable %s: sendEvents flag is false", state_var_info->VariableName));
                                    status = SSM_UPNP_STATUS_OK;
                                }
                            }
                        }
                        list_node = SYSTEMUTIL_DLIST_Next(current_service_node->state_var_list, list_node);
                    }
                }
            }

            if (status == SSM_UPNP_STATUS_ERROR)
            {
                /*Free property notification xml doc if any error occurs*/
                SSM_UPNP_DBG_ERROR(("Error occurred in service subscription request"));
            }
            else if (send_event == true)
            {
                SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("INITIAL eventing XML is %s\n", property_set_xml);
                SSM_UPNP_DBG_INFO(("Sending eventing message to UPnP client"));
                /*Send out state variable value change notification*/
                l_upnp_status = UpnpAcceptSubscriptionExt(g_SSM_UPNP_device_list[device_index].upnp_device_handle,
                                                          (const char *)g_SSM_UPNP_device_list[device_index].UDN,
                                                          (const char *)current_service_node->ServiceId,
                                                          property_set_xml,
                                                          sub_req_event->Sid);
                if (l_upnp_status != UPNP_E_SUCCESS)
                {
                    g_SSM_UPNP_device_list[device_index].last_upnp_error = l_upnp_status;
                    SSM_UPNP_DBG_ERROR(("UpnpAcceptSubscriptionExt() failed"));
                }
                else
                {
                    status = SSM_UPNP_STATUS_OK;
                    SSM_UPNP_DBG_INFO(("Successfully sent out INITIAL event message of service %s", sub_req_event->ServiceId));
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_OK;
                SSM_UPNP_DBG_INFO(("No eventing state variable applied on this service"));
            }

            SSM_UPNP_DBG_INFO(("Post subscription Request semaphore"));
        }
    }  /* creation of initial event */

#ifndef SSM_COMPONENT_TEST
    if (l_mutex_locked == true)
    {
        /*Unlock device mutex*/
        if (SYSTEMUTIL_THR_MutexUnlock(&(g_SSM_UPNP_device_list[device_index].device_mutex)) != SYSTEMUTIL_STATUS_OK)
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
        }
     }
#endif


    /*Free the xml document*/
    if (property_set_xml != NULL)
    {
        SYSTEMUTIL_XML_Document_free(property_set_xml);
        property_set_xml = NULL;
    }
    sub_req_event = sub_req_event;
    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}


/**@brief Action request processing
*/
static void SSM_UPNP_Device_ActionRequestProcess(SSM_UPNP_DeviceAction * p_action)
{
    SSM_UPNP_Service *current_service_node = NULL;
    bool error_handler = true;
    bool sync_action_req = true;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t action_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_Service_Action *action_data = NULL;
    uint32_t device_index = 0U;
    SYSTEMUTIL_DLIST_ListNode_t list_node = SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SSM_UPNP_DListNode *list_data = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_ActionRequestProcess");

    /*action request processing*/
    if (g_SSM_UPNP_device_list != NULL)
    {
        for (device_index = 0U; device_index < g_SSM_UPNP_max_rootdevice_count; device_index++)
        {
#ifndef SSM_COMPONENT_TEST
            /*Lock device mutex */
            if (SYSTEMUTIL_THR_MutexLock(&(g_SSM_UPNP_device_list[device_index].device_mutex)) == SYSTEMUTIL_STATUS_OK)
            {
#endif
                if (strcmp(g_SSM_UPNP_device_list[device_index].UDN, p_action->DevUDN)== 0)
                {
                    list_node = SYSTEMUTIL_DLIST_Find(g_SSM_UPNP_device_list[device_index].service_list,
                                                      (void *)p_action->ServiceID,
                                                      SSM_UPNP_FindListNode_ServiceById);
                    if (SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != list_node)
                    {
                        list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(list_node);
                        current_service_node = (SSM_UPNP_Service *)list_data->node_data;
                        SSM_UPNP_DBG_INFO(("Service found"));
                    }
                    break;
                }
#ifndef SSM_COMPONENT_TEST
                /*Unlock device mutex */
                if (SYSTEMUTIL_THR_MutexUnlock(&(g_SSM_UPNP_device_list[device_index].device_mutex)) != SYSTEMUTIL_STATUS_OK)
                {
                    SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
                }
            }
#endif
        } /* for device_index */

        if (current_service_node != NULL)
        {
            if (current_service_node->action_list != SSM_SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
            {
                error_handler = false;
                /* Find action node */
                action_node = SYSTEMUTIL_DLIST_Find(current_service_node->action_list,
                                                    (const void *) p_action->ActionName,
                                                    SSM_UPNP_FindListNode_ActionByName);

                if (action_node != SSM_SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    SSM_UPNP_DBG_INFO(("Action node found"));

                    /* Get action data */
                    list_data = (SSM_UPNP_DListNode *)SYSTEMUTIL_DLIST_NodeGet(action_node);

                    if(list_data != NULL)
                    {
                        action_data = (SSM_UPNP_Service_Action *)list_data->node_data;
                        if (action_data != NULL)
                        {
                            /*Create action result doc*/

                            /*SYSTEMUTIL_XML_Document_createDocument(&(p_action->ActionResult), g_SSM_UPNP_xml_ctx);*/
                            SSM_UPNP_DBG_INFO(("Starting to process action request"));
                            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("Action request XML is %s\n",p_action->ActionRequest);
                            if (p_action->ActionRequest == NULL)
                            {
                                SSM_UPNP_DBG_INFO(("Action %s request XML is NULL", p_action->ActionName));
                            }
                            /*Action request*/
                            status = SSM_UPNP_Device_CallCallback(action_data,
                                                                         current_service_node->service_handle,
                                                                         &sync_action_req,
                                                                         p_action);
                            if (status != SSM_UPNP_STATUS_OK)
                            {
                                p_action->ErrCode = SSM_UPNP_SOAP_E_ACTION_FAILED;
                                SSM_UPNP_StringCopy(p_action->ErrStr, "Action Failed", (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
                                SSM_UPNP_DBG_INFO(("Action %s does not register callback with SSM", p_action->ActionName));
                            }
                        }
                        else
                        {
                            error_handler = true;
                            SSM_UPNP_DBG_WARN(("Failed to get action data, action name '%s'", p_action->ActionName));
                        }
                    }
                    else
                    {
                        error_handler = true;
                        SSM_UPNP_DBG_WARN(("Failed to get list node data, action name '%s'", p_action->ActionName));
                    }
                }
                else
                {
                    p_action->ErrCode = SSM_UPNP_SOAP_E_INVALID_ACTION;
                    SSM_UPNP_StringCopy(p_action->ErrStr, "Invalid action", (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
                    SSM_UPNP_DBG_WARN(("Can not found action '%s' on service '%s'", p_action->ActionName, p_action->ServiceID));
                }
            }
            else
            {
                SSM_UPNP_DBG_WARN(("No valid actions on the service, serviceId '%s'", p_action->ServiceID));
            }

#ifndef SSM_COMPONENT_TEST
            /*Unlock device mutext*/
            if (SYSTEMUTIL_THR_MutexUnlock(&(g_SSM_UPNP_device_list[device_index].device_mutex)) != SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex"));
            }
#endif
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Invalid serviceId %s", p_action->ServiceID));
        }
    }


    /* Set error code if error occured */
    if (error_handler == true)
    {
        p_action->ErrCode = SSM_UPNP_SOAP_E_ACTION_FAILED;
        SSM_UPNP_StringCopy(p_action->ErrStr, "Action Failed", (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
        SSM_UPNP_DBG_INFO(("Error in action %s request", p_action->ActionName));
    }

    /*Post sem only if action is not async request*/
    if (sync_action_req == true)
    {
        if (SSM_UPNP_DM_HANDLE_INVALID == p_action->dm_handle)
        {
             /* Post semaphore to indicate action request processing is completed. For failure cases, the semaphore wait will time out */
            (void)sem_post(p_action->p_completion_sem);
            SSM_UPNP_DBG_INFO(("Post UPnP Action semaphore"));
        }
        else
        {
            /* Find the DM who called this action and send them the response */
            if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyActionResults(p_action)))
            {
                SSM_UPNP_DBG_WARN(("Failed to notify action results to DM client"));
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(0);

}

static SYSTEM_STATUS SSM_UPNP_Device_CallCallback(const SSM_UPNP_Service_Action *action_node,
                                                         uint32_t service_handle,
                                                         bool *sync_action_req,
                                                         SSM_UPNP_DeviceAction * p_action)
{
    SYSTEMUTIL_XML_Node_t first_child_node = NULL;
    SSM_UPNP_Service_Action_Async_Callback_t async_callback = NULL;
    SSM_UPNP_Service_Action_Sync_Callback_t sync_callback = NULL;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    char *error_text;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_CallCallback");

    first_child_node = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)p_action->ActionRequest);
    if (first_child_node != NULL)
    {
        SSM_COMPONENT_TEST_PRINT_NODE("Action '%s' request XML node is: '%s'\n", p_action->ActionName, first_child_node);
    }
    else
    {
        SSM_UPNP_DBG_ERROR(("Action '%s' Request node is NULL", p_action->ActionName));
    }

    async_callback = action_node->action_async_callback;
    sync_callback = action_node->action_sync_callback;

    if ((async_callback == NULL) && (sync_callback == NULL))
    {
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        *sync_action_req = (async_callback == NULL);

        if (SYSTEMUTIL_XML_Document_createDocument(&p_action->ActionResult,
                                                   g_SSM_UPNP_xml_ctx) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to create action result xml for action '%s'",p_action->ActionName));
            status = SSM_UPNP_STATUS_ERROR;
        }
        else if (async_callback != NULL)
        {
            async_callback(service_handle,
                           p_action->ActionName,
                           first_child_node,
                           (SYSTEMUTIL_XML_Node_t)p_action->ActionResult,
                           (void *)p_action);
        }
        else
        {
            p_action->ErrCode = SSM_UPNP_SOAP_E_ACTION_SUCCESS;

            sync_callback(service_handle,
                          p_action->ActionName,
                          first_child_node,
                          (SYSTEMUTIL_XML_Node_t)p_action->ActionResult,
                          (int32_t *)&(p_action->ErrCode),
                          &error_text);

            SSM_UPNP_DBG_INFO(("Error code returned is %d", p_action->ErrCode));

            /*Parse error text to action request event if error code is set by SSM client*/
            if (p_action->ErrCode != SSM_UPNP_SOAP_E_ACTION_SUCCESS)
            {
                if (error_text == NULL)
                {
                    SSM_UPNP_DBG_INFO(("Error text returned by SSM Client is NULL"));
                    /*Parse error text to UPnP action request event*/
                    SSM_UPNP_StringCopy(p_action->ErrStr, "Action Failed", (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
                }
                else
                {
                    SSM_UPNP_DBG_INFO(("Error text returned is %s", error_text));
                    /*Parse error text to UPnP action request event*/
                    SSM_UPNP_StringCopy(p_action->ErrStr, error_text, (size_t)SSM_UPNP_DEVICE_ERR_STRING_SIZE - 1U);
                }
            }
        }

        if (*sync_action_req)
        {
            SSM_COMPONENT_TEST_PRINT_NODE("Action %s response XML node parsed back by SSM Client is %s\n", p_action->ActionName, (SYSTEMUTIL_XML_Node_t)p_action->ActionResult);
            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("response XML parsed back by SSM Client is %s\n", p_action->ActionResult);
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}


static void* SSM_UPNP_DeviceThread(void* handle)
{
    
    void*    payload = NULL;
    uint32_t i = 0U, j = 0U;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event = 0U;
    size_t payloadsize = 0U;
#else
    uint32_t event = 0U;
    uint32_t payloadsize = 0U;
#endif /*ENABLE_LP64_SUPPORT*/

    DIAG_DECLARE_FUNCTION("SSM_UPNP_Thread");

    /* Misra compliance */
    handle = handle;

    f_SSM_UPNPDeviceThread_Running = true;
    if (NULL == (payload = MEMMAN_API_AllocStaticAlignP(gpSSM_UPNP_MemoryPoolHandle, SYSTEMITC_API_MAX_PAYLOAD_SIZE, SSM_UPNP_PAYLOAD_WORD_ALIGNED)))
    {
        SSM_UPNP_DBG_ERROR(("Unable to allocate memory for payload"));
    }
    else
    {
        while (f_SSM_UPNPDeviceThread_Running == true)
        {
            /* Waiting for an event posted into the ITC queue */
            if (SYSTEMITC_API_PendEvent(fpSSM_UPNPDevice_Queue, SYSTEMITC_API_PEND_FOREVER) != SYSTEMITC_OK)
            {
                SSM_UPNP_DBG_ERROR(("Error in SYSTEMITC_API_PendEvent"));
                break;
            }

            /* Read message from queue */
            payloadsize = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            if (SYSTEMITC_API_ReadEvent(fpSSM_UPNPDevice_Queue, &event, payload, &payloadsize) != SYSTEMITC_OK)
            {
                SSM_UPNP_DBG_INFO(("Message receive failed"));
            }
            else
            {
                SSM_UPNP_DeviceEvent_Payload * p_event = payload;

                /* Now got a message, do something with it */
                SSM_UPNP_DBG_INFO(("Message received OK"));

                switch(event)
                {
                    case SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE:
                    {
                        SSM_UPNP_DBG_INFO(("SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE"));

                        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyDevice(p_event->payload_data.dm_msg.p_device,
                                                                         p_event->payload_data.dm_msg.dm_handle)))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to notify dm clients about device"));
                        }

                    } break;
                    case SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_STATE:
                    {
                        SSM_UPNP_DBG_INFO(("SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_STATE"));

                        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyDeviceState(p_event->payload_data.dm_msg.p_device,
                                                                              p_event->payload_data.dm_msg.dm_handle)))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to notify dm clients about device state"));
                        }
                    } break;
                    case SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_REMOVAL:
                    {
                        SSM_UPNP_DBG_INFO(("SSM_UPNP_DEVICE_EVENT_NOTIFY_DEVICE_STATE"));

                        if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DMNotifyDeviceRemoval(p_event->payload_data.dm_msg.p_device,
                                                                                p_event->payload_data.dm_msg.dm_handle)))
                        {
                            SSM_UPNP_DBG_ERROR(("Failed to notify dm clients about device state"));
                        }
                    } break;
                    case SSM_UPNP_DEVICE_EVENT_SUBSCRIPTION_REQUEST:
                    {
                        SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
#ifndef SSM_COMPONENT_TEST
                        /* Lock mutex */
                        if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_mutex) == SYSTEMUTIL_STATUS_OK)
                        {
#endif
                            SSM_UPNP_DBG_INFO(("UPNP_EVENT_SUBSCRIPTION_REQUEST..."));

                            SSM_UPNP_DBG_MIL(("Subscription request received: ServiceId %s, UDN %s, SID %s",
                                                 p_event->payload_data.upnp_subs->ServiceId,
                                                 p_event->payload_data.upnp_subs->UDN,
                                                 p_event->payload_data.upnp_subs->Sid));

                            /* subscription request processing */
                            if (SSM_UPNP_Service_Subscription_Request_Handler(p_event->payload_data.upnp_subs) != SSM_UPNP_STATUS_OK)
                            {
                                SSM_UPNP_DBG_WARN(("Failed to process subscription request"));
                            }
                            else
                            {
                                SSM_UPNP_DBG_MIL(("Subscription request is completed, UDN %s, ServiceId %s, SID %s",
                                                          p_event->payload_data.upnp_subs->UDN,
                                                          p_event->payload_data.upnp_subs->ServiceId,
                                                          p_event->payload_data.upnp_subs->Sid));
                                status = SSM_UPNP_STATUS_OK;
                            }
#ifndef SSM_COMPONENT_TEST
                            /* Unlock mutex */
                            if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_mutex) != SYSTEMUTIL_STATUS_OK)
                            {
                                SSM_UPNP_DBG_ERROR(("Failed to unlock SSM UPNP mutex"));
                            }
                        }
#endif
                         /* Post semaphore to indicate action request processing is completed. For failure cases, the semaphore wait will time out */
                        POST_MSG_COMPLETE(p_event, status)

                    } break;

                    case SSM_UPNP_DEVICE_EVENT_ACTION_REQUEST:
                    case SSM_UPNP_DEVICE_EVENT_DM_ACTION_REQUEST:
                    {
                        SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                        SSM_UPNP_DBG_INFO(("UPNP_EVENT_ACTION_REQUEST..."));

                        SSM_UPNP_DBG_MIL(("Action request received: DeviceUDN %s, ServiceId %s, ActionName %s",
                                             p_event->payload_data.action->DevUDN,
                                             p_event->payload_data.action->ServiceID,
                                             p_event->payload_data.action->ActionName));

                        if (p_event->payload_data.action->ActionRequest != NULL)
                        {
                            SSM_UPNP_DBG_INFO(("Action '%s'", p_event->payload_data.action->ActionName));
                        }
                        else
                        {
                            SSM_UPNP_DBG_ERROR(("Action '%s' request XML is null", p_event->payload_data.action->ActionName));
                        }

                        /*Process action request */
                        SSM_UPNP_Device_ActionRequestProcess(p_event->payload_data.action);

                        if (SSM_UPNP_DM_HANDLE_INVALID == p_event->payload_data.action->dm_handle)
                        {
                            SSM_UPNP_DBG_INFO(("Action '%s'", p_event->payload_data.action->ActionName));
                            SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT("processing is finished, action response XML is %s",p_event->payload_data.action->ActionResult);
                        }

                        POST_MSG_COMPLETE(p_event, status)

                    } break;
                    case SSM_UPNP_DEVICE_EVENT_STOP:
                    {
                        SSM_UPNP_DBG_INFO(("SSM_UPNP_DEVICE_EVENT_STOP"));

                        if (g_SSM_UPNP_device_list != NULL)
                        {
                            /* Scan through each root device */
                            for (i = 0U; i < g_SSM_UPNP_max_rootdevice_count; i++)
                            {
                                if (SYSTEMUTIL_THR_MutexLock(&g_SSM_UPNP_device_list[i].device_mutex) != SYSTEMUTIL_STATUS_OK)
                                {
                                    SSM_UPNP_DBG_ERROR(("Cannot lock device mutex"));
                                }
                                else
                                {
                                    SSM_UPNP_DBG_INFO(("Parsing the root device %d", i));

                                    /* Scan the virtual device list for this root device */
                                    if (g_SSM_UPNP_device_list[i].virtual_device_list != NULL)
                                    {
                                        for (j = 0U; j < g_SSM_UPNP_device_list[i].max_virtual_device_count; j++)
                                        {
                                            if (g_SSM_UPNP_device_list[i].virtual_device_list[j] != NULL)
                                            {
                                                if(g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list != NULL)
                                                {
                                                    SSM_UPNP_DBG_INFO(("Free service elements"));
                                                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list[0]);
                                                    SSM_UPNP_DBG_INFO(("Free the root virtual service list for a virtual device"));
                                                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[j]->service_list);
                                                }
                                                /* Free device property list */
                                                if (g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list != NULL)
                                                {
                                                    SSM_UPNP_DBG_INFO(("Free device property list"));
                                                    (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[j]->property_list);
                                                }
                                            }
                                        }
                                        SSM_UPNP_DBG_INFO(("Free virtual device instances"));
                                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list[0]);
                                        SSM_UPNP_DBG_INFO(("Free the virtual device list"));
                                        (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list[i].virtual_device_list);
                                    }

                                    if (!SYSTEM_STATUS_IS_OK(SSM_UPNP_DestroyList(g_SSM_UPNP_device_list[i].service_list)))
                                    {
                                        SSM_UPNP_DBG_ERROR(("Failed to destroy service list"));
                                    }

                                    if (SYSTEMUTIL_THR_MutexUnlock(&g_SSM_UPNP_device_list[i].device_mutex) != SYSTEMUTIL_STATUS_OK)
                                    {
                                        SSM_UPNP_DBG_ERROR(("Cannot unlock device mutex"));
                                    }
                                }
                            }
                            /* Free the device list memory */
                            SSM_UPNP_DBG_INFO(("Free the root device list"));
                            (void)MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, g_SSM_UPNP_device_list);
                            g_SSM_UPNP_device_list = NULL;
                        }

                        f_SSM_UPNPDeviceThread_Running = false;

                        /*Post semphore to indicate action request processing is completed*/
                        SSM_UPNP_DBG_INFO(("Posting SSM UPnP device stop semaphore"));
                        (void)sem_post(&f_SSM_UPNP_device_stop_sem);
                        break;
                    }

                    case SSM_UPNP_DEVICE_EVENT_INTERFACE_START:
                    {
                        SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                        status = SSM_UPNP_Device_Interface_Start();

                        POST_MSG_COMPLETE(p_event, status)
                        break;
                    }
                    case SSM_UPNP_DEVICE_EVENT_INTERFACE_ENABLE:
                    {
                        SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                        status = SSM_UPNP_Device_Interface_Enable();

                        POST_MSG_COMPLETE(p_event, status)
                        break;
                    }
                    case SSM_UPNP_DEVICE_EVENT_INTERFACE_DISABLE:
                    {
                        SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                        status = SSM_UPNP_Device_Interface_Disable();

                        POST_MSG_COMPLETE(p_event, status)
                        break;
                    }
                    case SSM_UPNP_DEVICE_EVENT_INTERFACE_STOP:
                    {
                        SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                        status = SSM_UPNP_Device_Interface_Stop();

                        POST_MSG_COMPLETE(p_event, status)
                        break;
                    }
                    case SSM_UPNP_DEVICE_EVENT_SET_DEVICE_STRING_PROPERTY:
                    {
                        SSM_UPNP_Device_DoSetDeviceStringProperty(p_event);
                        break;
                    }
                    case SSM_UPNP_DEVICE_EVENT_INTERFACE_ADVERTISE:
                    {
                        SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

                        status = SSM_UPNP_Device_Interface_Advertise();

                        POST_MSG_COMPLETE(p_event, status)
                        break;
                    }

                    default:
                        SSM_UPNP_DBG_WARN(("Unknown event"));
                        break;
                }
            }
        }
        SSM_UPNP_DBG_INFO(("About to free the payload"));

         /* free the payload */
        if (MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, payload) != MEMMAN_API_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("unable to free the payload, pool handle %d", gpSSM_UPNP_MemoryPoolHandle));
        }
    }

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
SYSTEM_STATUS SSM_UPNP_PostMsgToDeviceQueue(SSM_UPNP_DeviceEvent_Payload * p_payload, uint32_t event)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    sem_t completion_sem;
    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_PostMsgToDeviceQueue");

    p_payload->p_completion_sem = NULL;
    if (p_payload->post_on_completion == true)
    {
        if (-1 != sem_init(&completion_sem, 0, 0U))
        {
            p_payload->p_completion_sem = &completion_sem;
        }
    }
    p_payload->result = &status;

#ifdef ENABLE_LP64_SUPPORT
    if (SYSTEMITC_OK == SYSTEMITC_API_PostEvent(fpSSM_UPNPDevice_Queue,
                                                (uintptr_t)event,
                                                p_payload,
                                                sizeof(SSM_UPNP_DeviceEvent_Payload)))
#else
    if (SYSTEMITC_OK == SYSTEMITC_API_PostEvent(fpSSM_UPNPDevice_Queue,
                                                event,
                                                p_payload,
                                                sizeof(SSM_UPNP_DeviceEvent_Payload)))
#endif
    {
        if (p_payload->post_on_completion == true)
        {
            if (NULL != p_payload->p_completion_sem)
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

    /* remove reference to local variable now post is complete */
    p_payload->p_completion_sem = NULL;
    p_payload->result = NULL;

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_CopyFragDesc2RootDir( const char *src_dir, const char *dest_dir )
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    SYSTEM_STATUS copy_status = SSM_UPNP_STATUS_OK;
    DIR * Frag_XML_description_dir;
    struct dirent * XML_dir_entry;
    char src_XML_desc_path[SSM_UPNP_DES_DIR_SIZE];
    char dest_XML_desc_path[SSM_UPNP_DES_DIR_SIZE];

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_CopyFragDesc2RootDir");

    /* Find each XML service description in the folder and move it to the root folder */
    Frag_XML_description_dir = opendir(src_dir);
    if (NULL == Frag_XML_description_dir)
    {
        SSM_UPNP_DBG_ERROR(("Unable to open XML directory '%s'", dest_dir));
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        /* Find if the fragment desc. folder has any xml files */
        do
        {
            XML_dir_entry = readdir(Frag_XML_description_dir);

            if (NULL != XML_dir_entry)
            {
                /* If there is an XML file then copy the file to the root dir */
                if (NULL != strstr(XML_dir_entry->d_name, ".xml"))
                {
                    /* Form the file name of the source xml file that needs to be copied */
                    SSM_UPNP_StringCopy(src_XML_desc_path, src_dir, (size_t)SSM_UPNP_DES_DIR_SIZE - 1U);
                    SSM_UPNP_StringCat(src_XML_desc_path, "/", (size_t)SSM_UPNP_DES_DIR_SIZE);
                    SSM_UPNP_StringCat(src_XML_desc_path, XML_dir_entry->d_name, (size_t)SSM_UPNP_DES_DIR_SIZE);

                    /* Form the dest file name of the source xml file that needs to be created */
                    SSM_UPNP_StringCopy(dest_XML_desc_path, dest_dir, (size_t)SSM_UPNP_DES_DIR_SIZE - 1U);
                    SSM_UPNP_StringCat(dest_XML_desc_path, "/", (size_t)SSM_UPNP_DES_DIR_SIZE);
                    SSM_UPNP_StringCat(dest_XML_desc_path, XML_dir_entry->d_name, (size_t)SSM_UPNP_DES_DIR_SIZE);

                    SSM_UPNP_DBG_INFO(("Copy Source[%s] contents to Dest[%s]", src_XML_desc_path, dest_XML_desc_path));

                    copy_status = SSM_UPNP_CopyFile ( src_XML_desc_path, dest_XML_desc_path );

                    if ( copy_status == SSM_UPNP_STATUS_ERROR )
                    {
                        SSM_UPNP_DBG_ERROR(("Failed to Copy Source[%s] contents to Dest[%s]", src_XML_desc_path, dest_XML_desc_path));
                        status = copy_status;
                    }
                }
            }
        } while (NULL != XML_dir_entry);

        (void)closedir(Frag_XML_description_dir);
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_CopyFile( const char *source_file, const char *dest_file )
{
    int fd_srcfile = SSM_UPNP_INVALID_FD;
    int fd_destfile = SSM_UPNP_INVALID_FD;
    char buf[SSM_UPNP_BUFFER_SIZE];
    ssize_t size_read;
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;

    /* added to remove misra warning*/
    uint32_t file_write_flag = (uint32_t)O_WRONLY;
    /* added to remove misra warning*/
    uint32_t file_create_flag = (uint32_t)O_CREAT;
    /* added to remove misra warning*/
    uint32_t file_open_write_flag = (file_write_flag|file_create_flag);

    mode_t mode = ((uint32_t)S_IRUSR | (uint32_t)S_IWUSR);

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_CopyFile");

    /* get fd for source file */
    if ( (fd_srcfile = open( source_file, O_RDONLY )) == SSM_UPNP_INVALID_FD )
    {
        SSM_UPNP_DBG_ERROR(("Source[%s] open failed errno[%d]", source_file, SSM_UPNP_GETERRNO()));
        status = SSM_UPNP_STATUS_ERROR;
    }
    /* get fd for destination file */
    else if ( (fd_destfile = open ( dest_file, file_open_write_flag, mode )) == SSM_UPNP_INVALID_FD )
    {
        SSM_UPNP_DBG_ERROR(("Dest[%s] open failed errno[%d]", dest_file, SSM_UPNP_GETERRNO()));
        /* on error close the source file fd */
        (void) close(fd_srcfile);
        fd_srcfile = SSM_UPNP_INVALID_FD;
        status = SSM_UPNP_STATUS_ERROR;
    }
    else
    {
        /* read data in chunk from the source file */
        while((size_read = read ( fd_srcfile, buf, sizeof(buf))) > 0 )
        {
            char *write_ptr = buf;
            ssize_t written_size;

            do {
                /* write the data read to the dest file */
                written_size = write( fd_destfile, write_ptr, size_read );

                /* update the write ptr and reduce the size read with the data written */
                if (written_size >= 0)
                {
                    size_read -= written_size;
                    write_ptr += written_size;
                }
                else
                {
                    /* on error while write return error */
                    SSM_UPNP_DBG_ERROR(("Write of XML file [%s] failed errno[%d]", dest_file, SSM_UPNP_GETERRNO()));
                    status = SSM_UPNP_STATUS_ERROR;
                    break;
                }
              /* continue till all data read are wrttien */
            } while (size_read > 0);

            if ( status == SSM_UPNP_STATUS_ERROR )
            {
                break;
            }
        }

        if ( size_read < 0 )
        {
            status = SSM_UPNP_STATUS_ERROR;
            SSM_UPNP_DBG_ERROR(("Read of XML file [%s] failed errno[%d]", source_file, SSM_UPNP_GETERRNO()));
        }
    }

    /* close the source file handle */
    if (fd_srcfile != SSM_UPNP_INVALID_FD)
    {
        (void) close ( fd_srcfile );
    }

    /* close the destination file handle */
    if ( fd_destfile != SSM_UPNP_INVALID_FD )
    {
        (void) close ( fd_destfile );
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

SSM_PRIVATE void SSM_UPNP_mkdir(const char *dir)
{
    char tmp[SSM_UPNP_DESC_ROOT_DIR_LEN];
    char *p = NULL;
    size_t len;

    /* added to remove misra warning*/
    uint32_t dir_create_mode = (uint32_t)S_IRWXU;

    /* copy the dir path to temp */
    strncpy( tmp, dir, SSM_UPNP_DESC_ROOT_DIR_LEN - 1U);
    tmp[SSM_UPNP_DESC_ROOT_DIR_LEN - 1U] = '\0';

    /* find the path length */
    len = strlen(tmp);

    /* store the pointer to another variable */
    p = tmp;

    /* check if the first byte is the dir. separator, if so point to the next byte */
    if(tmp[0] == '/')
    {
        p = tmp + 1;
    }

    /* check if the last byte of the string is dir. separator, if so change it */
    if(tmp[len - 1] == '/')
    {
        tmp[len - 1] = 0;
    }

    /* parse through the string and create directory at each level, even when the directory is already available */
    while( *p != 0 )
    {
        if(*p == '/')
        {
            /* terminate the string to find the directory path */
            *p = 0;
            /* There will be no check for directory availability, if it is available it would just return error and
              * we continue with next dir creation in the given path */
            (void) mkdir( (const char *) tmp, dir_create_mode);
            /* Just to be sure use chmod to set the mode as required */
            (void) chmod( (const char *) tmp, dir_create_mode);
            *p = '/';
        }
        p++;
    }
    /* create the tail directory */
    (void) mkdir( (const char *) tmp, dir_create_mode);
    /* Just to be sure use chmod to set the mode as required */
    (void) chmod( (const char *) tmp, dir_create_mode);
}


void SSM_UPNP_PRIV_ResetWebDirectory( void )
{
    f_SSM_UPNP_desc_root_dir_set = false;
}


SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_DEVICE_PrepareDeviceProps (SSM_UPNP_Device *p_device, struct UPNP_Device_Prop **prop_list, uint32_t *p_num_props)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    struct UPNP_Device_Prop *prop_arr = NULL;
    uint32_t num_props = 0;
    uint32_t actualLength = 0;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DEVICE_PrepareDeviceProps");

    if (p_device->addnl_property_list.appURLHeader != SYSTEMSTRING_NULL_HANDLE)
    {
        num_props = 1;
        prop_arr = MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle, num_props*sizeof(struct UPNP_Device_Prop));
        if (prop_arr != NULL)
        {
            memset(prop_arr, 0, num_props*sizeof(struct UPNP_Device_Prop));
            prop_arr[0].string = (char**)MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle,  num_props*sizeof(char*));


            if (prop_arr[0].string != NULL)
            {
                prop_arr[0].type = UPNP_DevicePropertyType_App_url_http_resp_header;
                prop_arr[0].numParams = 1;
                prop_arr[0].string[0] = (char*)MEMMAN_API_AllocStaticP(gpSSM_UPNP_MemoryPoolHandle, SSM_UPNP_DEVICE_PROPERTY_MAXLEN*sizeof(char));
                if (prop_arr[0].string[0] != NULL)
                {
                    if (!SYSTEM_STATUS_IS_OK(SYSTEMSTRING_GetBytes(p_device->addnl_property_list.appURLHeader,
                                      SYSTEMSTRING_ENCODING_UNCHANGED,
                                      SSM_UPNP_DEVICE_PROPERTY_MAXLEN,
                                      &actualLength,
                                      (uint8_t*)prop_arr[0].string[0])))
                    {
                        SSM_UPNP_DBG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                    else
                    {
                        if (*(prop_arr[0].string[0] + actualLength) != '\0')
                        {
                            *(prop_arr[0].string[0] + actualLength) = '\0';
                        }
                        SSM_UPNP_DBG_INFO(("UPnP Property type %d, Value: [%s]", prop_arr[0].type, prop_arr[0].string[0]));
                        status = SSM_UPNP_STATUS_OK;

                        (*prop_list) = prop_arr;
                        (*p_num_props) = num_props;
                    }
                }
                else
                {
                    SSM_UPNP_DBG_ERROR(("Memory allocation failed for string buffer of size: %u",SSM_UPNP_DEVICE_PROPERTY_MAXLEN));
                    if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, prop_arr[0].string)))
                    {
                        SSM_UPNP_DBG_ERROR(("Error freeing parameter string"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                    else if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, prop_arr)))
                    {
                        SSM_UPNP_DBG_ERROR(("Error freeing parameter prop-array"));
                        status = SSM_UPNP_STATUS_ERROR;
                    }
                }
            }
            else
            {
                SSM_UPNP_DBG_ERROR(("Memory allocation failed for string buffer, num_props: %u",num_props));
                if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, prop_arr)))
                {
                    SSM_UPNP_DBG_ERROR(("Error freeing parameter prop array"));
                    status = SSM_UPNP_STATUS_ERROR;
                }
            }
        }
        else
        {
            SSM_UPNP_DBG_ERROR(("Memory allocation failed for UPNP_Device_Prop, num_props=%u",num_props));
            status = SSM_UPNP_STATUS_ERROR;
        }
    }
    else
    {
        SSM_UPNP_DBG_INFO(("No properties for this device. Returning OK"));
        status = SSM_UPNP_STATUS_OK;
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_DEVICE_FreeDeviceProps (struct UPNP_Device_Prop *prop_list, uint32_t num_props)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t l_index = 0;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_DEVICE_FreeDeviceProps");

    /* As of now only one property is handled */
    if (num_props == 1 && prop_list != NULL)
    {
        if (prop_list[0].type == UPNP_DevicePropertyType_App_url_http_resp_header)
        {
            if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, prop_list[l_index].string[0])))
            {
                SSM_UPNP_DBG_ERROR(("Error freeing parameter string"));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, prop_list[l_index].string)))
            {
                SSM_UPNP_DBG_ERROR(("Error freeing parameter string"));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else if(!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, prop_list)))
            {
                SSM_UPNP_DBG_ERROR(("Error freeing parameter prop_list"));
                status = SSM_UPNP_STATUS_ERROR;
            }
            else
            {
                status = SSM_UPNP_STATUS_OK;
            }
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}


/**
 * Called from the Device thread
 */
SYSTEM_STATUS SSM_UPNP_Device_Interface_Advertise(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_OK;
    uint32_t device_index = 0U;
    SSM_UPNP_Device *device = NULL;

    SSM_UPNP_DBG_FN_ENTRY("SSM_UPNP_Device_Interface_Advertise");

    if (SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_STARTED))
    {
        if(SSM_UPNP_STATE_get_state(&f_SSM_UPNP_Device_state, SSM_UPNP_STATE_ENABLED))
        {
            if(g_SSM_UPNP_device_list != NULL)
            {
                for (device_index = 0U; (device_index < g_SSM_UPNP_max_rootdevice_count) && (SSM_UPNP_STATUS_OK == status); device_index++)
                {
                    /*Lock device mutex*/
                    if (SYSTEMUTIL_THR_MutexLock(&(g_SSM_UPNP_device_list[device_index].device_mutex))== SYSTEMUTIL_STATUS_OK)
                    {
                        device = &(g_SSM_UPNP_device_list[device_index]);
                        SSM_UPNP_DBG_PARAM(("device->virtual_device_ready_count %d", device->virtual_device_ready_count));
                        if (device->virtual_device_ready_count > 0U)
                        {
                            if ((SSM_UPNP_Device_Advertise(device, device->expiry_time,false) != SSM_UPNP_STATUS_OK))
                            {
                                status = SSM_UPNP_STATUS_ERROR;
                                SSM_UPNP_DBG_ERROR(("Failed to Advertise root device %s", device->device_type));
                            }
                        }
                        if (SYSTEMUTIL_THR_MutexUnlock(&(g_SSM_UPNP_device_list[device_index].device_mutex))!= SYSTEMUTIL_STATUS_OK)
                        {
                            status = SSM_UPNP_STATUS_ERROR;
                            SSM_UPNP_DBG_ERROR(("Failed to unlock device mutex, device type %s", device->device_type));
                        }
                    }
                    else
                    {
                        status = SSM_UPNP_STATUS_ERROR;
                        SSM_UPNP_DBG_ERROR(("Failed to lock device mutex %s", g_SSM_UPNP_device_list[device_index].device_type));
                    }
                }
            }
            else
            {
                status = SSM_UPNP_STATUS_ERROR;
                SSM_UPNP_DBG_ERROR(("No device been created yet"));
            }
        }
        else
        {
            SSM_UPNP_DBG_WARN(("Incorrect state to Advertise UPNP (enabled check) 0x%x", f_SSM_UPNP_Device_state));
        }
    }
    else
    {
        SSM_UPNP_DBG_WARN(("Incorrect state to enable UPNP (started check) 0x%x", f_SSM_UPNP_Device_state));
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

