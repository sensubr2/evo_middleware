/*
Copyright (c) NDS Limited 2008

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef SSM_SUITE_TEST_SP_H_
#define SSM_SUITE_TEST_SP_H_

#include "ssm_upnp_device.h"

#ifndef SSM_UPNP_CONFIG_FILENAME
extern char* g_test_ssm_upnp_cfg;
#define SSM_UPNP_CONFIG_FILENAME    g_test_ssm_upnp_cfg
#endif

#define SSM_UPNP_TEST_SERVICE_COUNT 2U
#define SSM_UPNP_TEST_ACTION_MAX 3U
#define SSM_UPNP_TEST_ACTION_RESPONSE_SIZE 92U
#define SSM_UPNP_TEST_URL_SIZE 200U
#define SSM_UPNP_TEST_DEVICE_EXPIRE_TIME_PLUS (SSM_UPNP_TEST_DEVICE_EXPIRE_TIME+3U)
#define SSM_UPNP_TEST_DEVICE_EXPIRE_TIME_MINUS (SSM_UPNP_TEST_DEVICE_EXPIRE_TIME-3U)
#define SSM_UPNP_TEST_DEVICE_TIMEOUT_TIME       (SSM_UPNP_TEST_SERVER_EXPIRES_TIME+2) /* msearch response send + margin in code */
#define SSM_UPNP_TEST_ACTION_RESPONSE_TIME      6 /* embedded in code on test switch */
#define SSM_UPNP_TEST_SERVICE_MAX_COUNT 256U
#define SSM_UPNP_TEST_DEVICE_COUNT 2U
#define SSM_UPNP_TEST_MAC_ADDR_LEN 13U
#define SSM_UPNP_TEST_NETWORK_IP_ADDR_LEN 16U
#define SSM_UPNP_TEST_VIRTUAL_CLIENT_HDL_ALL (0xFFFFFFFEU)
#define SSM_UPNP_TEST_DEVICE_SCHEMA_LEN      32U
#define SSM_UPNP_TEST_HOMENETWORK_ID_LEN             16U
#define SSM_UPNP_TEST_DEVICE_UDN_SIZE              42U
#define SSM_UPNP_TEST_DEVICE_ACTION_NAME_MAXLEN 64U
#define SSM_UPNP_TEST_SERVICE_DESC_NAME_MAXLEN    256U
#define SSM_UPNP_TEST_SERVICE_DESC_URL_LEN        (512U)
#define SSM_UPNP_TEST_SERVICE_TYPE_SIZE      150U


/** @brief Defines the name for the key for the pool name */
#define SSM_UPNP_TEST_MEMORY_POOL_SECTION_POOL_NAME_KEY    "POOL_NAME_TEST_UPNP"

/** @brief Defines the name for the key for the pool size */
#define SSM_UPNP_TEST_MEMORY_POOL_SECTION_POOL_SIZE_KEY    "POOL_SIZE_TEST_UPNP"

/** @brief Defines the name for the key for the pool flags */
#define SSM_UPNP_TEST_MEMORY_POOL_SECTION_POOL_FLAGS_KEY   "POOL_FLAGS_TEST_UPNP"

#define SSM_UPNP_TEST_LISTENER_INVALID_VALUE   (0xFFFFFFFFU)
#define SSM_UPNP_TEST_LISTENER_TAG_1                  (100U)
#define SSM_UPNP_TEST_LISTENER_TAG_2                  (200U)


#define SSM_UPNP_TEST_LISTENER_MAX                (10U)
#define SSM_UPNP_TEST_ACTION_ARG_NAME_MAXLEN 256U
#define SSM_UPNP_TEST_ACTION_ARG_VALUE_MAXLEN 256U
#define SSM_UPNP_TEST_ERROR_STRING_MAXLEN 256U
#define SSM_UPNP_TEST_DEVICE_UDN_MAXLEN 256U
#define SSM_UPNP_TEST_DEVICE_TYPE_SIZE 256U
#define SSM_UPNP_TEST_DEVICE_VAR_NAME_MAXLEN 256U
#define SSM_UPNP_TEST_DEVICE_VAR_NAME_MAXLEN 256U
#define SSM_UPNP_TEST_DEVICE_VAR_VALUE_MAXLEN 256U
#define SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN 65U

/*Prototype for actions*/
typedef void (*ssm_upnp_test_action) (SSM_UPNP_ServiceHdl service_handle, const char *action_name, SYSTEMUTIL_XML_Node_t action_request, SYSTEMUTIL_XML_Node_t action_result, int32_t *errorcode, char **errorString);

/*Services information on the sample device*/
typedef struct SSM_UPNP_TEST_Service_Action_Tag
{
    uint32_t service_handle;
    char service_type[SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN];
    char ActionNames[SSM_UPNP_TEST_ACTION_ARG_NAME_MAXLEN];
    ssm_upnp_test_action Action;
} SSM_UPNP_TEST_Service_Action;

/** @brief Structure to hold the service information
 */
typedef struct SSM_Test_ClientServiceStruct_Tag
{
    SSM_UPNP_ClientHdl client_handle;
    char device_udn[SSM_UPNP_TEST_DEVICE_UDN_MAXLEN];                     /*!< @brief Unique device name */
    char service_type[SSM_UPNP_TEST_SERVICE_TYPE_MAXLEN];                   /*!< @brief Service type */
    SSM_UPNP_ServiceHdl service_handle;         /*!< @brief Service handle */
    SYSTEMUTIL_XML_Document_t xml;         /*!< @brief Service xml */
    uint32_t xml_count;                    /*!< @brief Service xml count */

} SSM_Test_ClientServiceStruct;

typedef enum
{
    TEST_START_UPNP,
    TEST_STOP_UPNP,
    TEST_UPNP_START_STOP_CALLBACK
} SSM_UPNP_START_STOP_TEST_TYPE;

typedef enum
{
    TEST_ENABLE_UPNP,
    TEST_DISABLE_UPNP,
} SSM_UPNP_ENABLE_DISABLE_TEST_TYPE;

typedef enum
{
    TEST_MSEARCH_SEND,
    TEST_MSEARCH_RESCAN,
    TEST_MSEARCH_CB_COUNT,
    TEST_MSEARCH_NUM_MONITOR_SERVICES
} SSM_UPNP_MSEARCH_EVENT_TYPE;


extern char * g_device_domain;
extern char g_SSM_UPNP_TEST_ip[];
extern uint8_t g_ssm_test_mac_address[6];
extern SSM_UPNP_DeviceHdl g_SSM_UPNP_TEST_dev_handle;
extern int16_t g_test_adv_expire;
extern SYSTEMUTIL_CTX_Context g_SSM_UPNP_TEST_ctx;
extern char g_MediaServer_type[SSM_UPNP_TEST_DEVICE_TYPE_SIZE];

extern uint32_t g_SSM_UPNP_TEST_UDNs_index;
extern char * g_SSM_UPNP_TEST_UDNs[];

int SSM_test_suite_UPNP_Init(void);
int SSM_test_suite_UPNP_Cleanup(void);


/**
 * @brief SSM_UPNP_TEST_Init
**/
void SSM_UPNP_TEST_Init(void);
/**
 * @brief SSM_UPNP_TEST_Term
**/
void SSM_UPNP_TEST_Term(void);
/**
 * @brief SSM_UPNP_TEST_Start_Stop
**/
void SSM_UPNP_TEST_Start_Stop(void);
/**
 * @brief SSM_UPNP_TEST_Enable_Disable
**/
void SSM_UPNP_TEST_Enable_Disable(void);

void SSM_UPNP_TEST_Client_Interface(void);

void SSM_UPNP_TEST_Client_Sharing(void);

void SSM_UPNP_TEST_Client_SubscribeExFailure(void);

void SSM_UPNP_TEST_Client_Subscribe2ndFailure(void);

void SSM_UPNP_TEST_Client_SubscribeAutorenewFailure(void);

void SSM_UPNP_TEST_Device_Client_Interface(void);

void SSM_UPNP_TEST_Client_EmbeddedDevice(void);

void SSM_UPNP_TEST_Client_VendorDevice(void);

void SSM_UPNP_TEST_StressAsyncDownload(void);


/**
 * @brief SSM UPNP Device interface test: Sync action test
 **/
void SSM_UPNP_TEST_Device_SyncAction(void);
/**
 * @brief SSM UPNP Device interface test: Async action test
 **/
void SSM_UPNP_TEST_Device_AsyncAction(void);
/**
 * @brief SSM UPNP Device interface test: Enable device although it is not ready yet
 **/
void SSM_UPNP_TEST_Device_NotReady(void);
/**
 * @brief SSM UPNP Device interface test: Network loss and resume
 **/
void SSM_UPNP_TEST_Device_NetworkLoss(void);
/**
 * @brief SSM UPNP Device interface test: Multiple services test
 **/
void SSM_UPNP_TEST_Device_MultiServices(void);

void SSM_UPNP_TEST_Device_Sharing(void);

/**
 * @brief SSM UPNP Device interface test: Multiple UPnP root device
 **/
void SSM_UPNP_TEST_Device_MultiRootDevice(void);

void SSM_UPNP_TEST_DM_Interface(void);
void SSM_UPNP_TEST_Coverage(void);

CU_ErrorCode SSM_test_suite_UPNP_coverage_add(void);
CU_ErrorCode SSM_test_suite_UPNP_add(void);

/*Build up action request xml document*/
SYSTEM_STATUS SSM_UPNP_TEST_ActionResult_Create( const char *action_name,
                                       const char *arg_name,
                                       const char *arg_value,
                                       const uint8_t *service_type,
                                       SYSTEMUTIL_XML_Node_t action_result);

SYSTEM_STATUS SSM_UPNP_TEST_Action_ErrorResponse_Create( SYSTEMUTIL_XML_Node_t action_result,
                                                         int32_t error_code,
                                                         const char *error_text);

void SSM_UPNP_TEST_Device_Action_Poweron( SSM_UPNP_ServiceHdl service_handle,
                                         const char *action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_result,
                                         int32_t *errorcode,
                                         char **errorString);

void SSM_UPNP_TEST_RootDevice_SetProperty(void);

void SSM_UPNP_TEST_RootDevice_SetMultipleProperty(void);

/*Clean up service information maintained in internal data structure for testing*/
void SSM_UPNP_TEST_Data_CleanUp(void);

/* test for stopping the upnp stack within a device request */
void SSM_UPNP_TEST_Stop_Mid_Async_Action(void);
/* test for stopping the upnp stack within a client request */
void SSM_UPNP_TEST_Client_Stop_Mid_Async_action(void);

void SSM_UPNP_TEST_Alive_Tests(void);

void set_test_for_X_Config_Manifest(uint32_t new_value);

void SSM_UPNP_TEST_SetFusionGatewayTest(bool test);

void SSM_UPNP_TEST_Big(void);
void SSM_UPNP_TEST_MonitorServiceEx(void);

void SSM_UPNP_TEST_upnp_start_WaitingSemaphore(SSM_UPNP_START_STOP_TEST_TYPE start_stop_cb);
void SSM_UPNP_TEST_upnp_enable_WaitingSemaphore(SSM_UPNP_ENABLE_DISABLE_TEST_TYPE enable_disable_cb);

/**@brief Append new child element and text node
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name
   @param[in] text
*/
SYSTEM_STATUS SSM_UPNP_TEST_XML_AppendChildElementAndText(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                       const char* child_element_name,
                                       const uint8_t* text);

/**@brief Append new child element with namespace
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_TEST_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name);



/**@brief Append new child element with namespace
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[in] namespaceURI namespace URI
   @param[in] attribute_name name of the attribute to be created
   @param[in] attribute_value attribute value
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_TEST_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    SYSTEMUTIL_XML_Element_t *child_element,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value);


/** @brief This function returns an SSM pool name and its size
  * @param[out] name SSM_UPNP pool name read from the config file (can be NULL)
  * @param[in] name_key Memory pool name key in config file
  * @param[in] size_key Memory pool size key in config file
  * @param[in] flags_key Memory pool flags key in config file
  * @param[in] maxNameLength maximum length for the SSM pool name
  * @param[out] size SSM pool size in byte
  * @param[out] flags Memory pool flags
  * @return SSM_UPNP_STATUS_OK or SSM_UPNP_STATUS_ERROR
  */
SYSTEM_STATUS SSM_UPNP_TEST_ReadMemoryPoolConfiguration(const char *filename,
                                              char *name,
                                              const char* name_key,
                                              const char* size_key,
                                              const char* flags_key,
                                              uint32_t maxNameLength,
                                              uint32_t* size,
                                              uint32_t* flags);

/** @brief Copy source string to target string.*/
void SSM_UPNP_TEST_StringCopy(char * str_dst,
                           const char * str_src,
                           size_t n);

#endif /* SSM_SUITE_TEST_SP_H_ */
