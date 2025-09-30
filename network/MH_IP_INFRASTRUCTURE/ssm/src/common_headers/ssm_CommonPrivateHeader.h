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

    Description:
    Private macros, structs and functions for SSM only.

*************************************************************************/

#ifndef SSM_COMMPN_PRIVATE_HEADER_H
#define SSM_COMMPN_PRIVATE_HEADER_H


#include <stdint.h>
#include <stdbool.h>
#include "system_common.h"
#include "systemutil_handle.h"
#include "systemutil_dlist.h"

/** @defgroup SSM_PrivateDefinitions SSM Private Definitions.
    This module defines the implementation of the System Service Manager
  */

/** @defgroup SSM_RecordManagement SSM Record Management
  * @ingroup SSM_PrivateDefinitions
    This module contains definitions and interfaces private to the SSM component
  */

/** @ Brief Error Code definitions for SSM System Status */

/** @addtogroup SSM_RecordManagement
  * The following component interface belongs to group SSM_GROUP and is private to the SSM code
  *  @{
  */

/** @addtogroup SSM_CommonDefinitions
  * The following component interface belongs to group SSM_GROUP as described in the system architecture document
  *  @{
  */

#define SSM_COMMON_ID 1U

/** @brief deinition of the SSM version number that is passed to IPC
  */
#define SSM_IPC_VERSION 1U

/** @brief deinition of the SSM component name used in IPC communications
  */
#define SSM_COMPONENT_NAME "SSM"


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

/******************************************************************************/
/***************************** POOL DEFINES ***********************************/
/******************************************************************************/

/** @brief Defines the configuration filename */
#ifdef SSM_COMPONENT_TEST
    extern char* g_test_ssm_cfg;
    #define SSM_CONFIG_FILENAME    g_test_ssm_cfg
#else
    #define SSM_CONFIG_FILENAME    "ssm.cfg"
#endif

/** @brief Defines the name for the configuration section in the config file */
#define SSM_MEMORY_POOL_SECTION_NAME                    "MEMORY_CONFIGURATION"

/** @brief Defines the maximum lenght for the pool name */
#define SSM_MEMORY_POOL_MAX_POOL_NAME_LENGTH            64U

/** @brief Defines the name for the key for the pool name */
#define SSM_SERVER_MEMORY_POOL_SECTION_POOL_NAME_KEY    "POOL_NAME_SERVER"

/** @brief Defines the name for the key for the pool size */
#define SSM_SERVER_MEMORY_POOL_SECTION_POOL_SIZE_KEY    "POOL_SIZE_SERVER"

/** @brief Defines the name for the key for the pool flags */
#define SSM_SERVER_MEMORY_POOL_SECTION_POOL_FLAGS_KEY   "POOL_FLAGS_SERVER"

/** @brief Defines the name for the key for the pool name */
#define SSM_CLIENT_MEMORY_POOL_SECTION_POOL_NAME_KEY    "POOL_NAME_CLIENT"

/** @brief Defines the name for the key for the pool size */
#define SSM_CLIENT_MEMORY_POOL_SECTION_POOL_SIZE_KEY    "POOL_SIZE_CLIENT"

/** @brief Defines the name for the key for the pool flags */
#define SSM_CLIENT_MEMORY_POOL_SECTION_POOL_FLAGS_KEY   "POOL_FLAGS_CLIENT"

#define SSM_SHM_FILE_SIZE_KEY                           "SSM_SHM_FILE_SIZE"


/******************************************************************************/
/******************************************************************************/
/******************************************************************************/


#define TLV_HEADER_LENGTH 4U

/** @brief Definition of length of TLV type field */
#define SSM_TLV_TYPE_FIELD_SIZE 2U /* 2 bytes */

/** @brief Definition of length of TLV length field */
#define SSM_TLV_LENGTH_FIELD_SIZE 2U /* 2 bytes */

/* SSM message definition
 *
 * 0              8               16                              31
 * ================================================================
 * | Message Type | Version       | Message Length                |
 * ================================================================
 * ================================================================
 * | Data                                                         |
 * |                                                              |
 * | ...                                                          |
 * |                                                              |
 * ================================================================
 */
/** @brief definition for size of message header */
#define SSM_MESSAGE_HEADER_LENGTH 4U

/** @brief Number of elements within each search result record */
#define SSM_SEARCH_RECORD_STRUCT_NUM_DYNAMIC_ELEMENTS 3U /* MUST CHANGE THIS if add an element to the above struct */

/** @brief Size of system record handle */
#define SSM_SYSTEM_RECORD_HANDLE_SIZE (sizeof(uint32_t)) /* MUST CHANGE THIS if handle record handle type is changed */

#define SSM_SYSTEM_RECORD_TLV_SIZE (SSM_SYSTEM_RECORD_HANDLE_SIZE + TLV_HEADER_LENGTH )

#define SEARCH_HANDLE_SIZE (SSM_SEARCH_HANDLE_SIZE + TLV_HEADER_LENGTH)

#define SSM_INVALID_HDL_CLIENTID 0U

/** @brief length of device type, no version information included*/
#define SSM_UPNP_CLIENT_DEVICE_TYPE_MAXLEN 65U

/** @brief Client id for SSM handle creation */
extern SYSTEMUTIL_HDL_ClientID_t   g_SSM_client_id;


/** @brief enumerated type definition for the list of supported SSM message types
*/
typedef enum
{
    SSM_ILLEGAL_MESSAGE_TYPE = 0,
    SSM_REQUEST_SERVER_HANDLE,
    SSM_SERVER_HANDLE_DATA,
    SSM_COMPONENT_RECORD_UPDATE,
    SSM_SEARCH,
    SSM_SEARCH_RESULT,
    SSM_COMPONENT_RECORD_DELETE,
    SSM_RUNLEVEL_INITIALISE,
    SSM_RUNLEVEL_PREPARE,
    SSM_RUNLEVEL_ACTIVE,
    SSM_RUNLEVEL_PVR,
    SSM_RUNLEVEL_STANDBY,
    SSM_RUNLEVEL_SHUTDOWN,
    SSM_MAX_MESSAGE_TYPES
} SSM_MESSAGE_TYPE;

/** @brief enumerated type definition for the list of supported SSM TLV message types
*/
typedef enum
{
    SSM_TLV_ILLEGAL_TYPE = 0,
    SSM_TLV_COMPONENT_RECORD_DATA,
    SSM_TLV_COMPONENT_RECORD_NAME_DATA,
    SSM_TLV_COMPONENT_IPC_ADDRESS_DATA,
    SSM_TLV_COMPONENT_PRIVATE_DATA,
    SSM_TLV_COMPONENT_PRIVATE_DATA_LENGTH,
    SSM_TLV_COMPONENT_RECORD_HANDLE,
    SSM_TLV_SEARCH_HANDLE,
    SSM_TLV_SEARCH_CRITERIA_HANDLE,
    SSM_TLV_SYSTEM_RECORD_HANDLE,
    SSM_TLV_SEARCH_RESULT_NUMBER_RECORDS,
    SSM_TLV_SEARCH_RESULT_RECORD,
    SSM_TLV_SERVER_HANDLE_DATA,
    SSM_TLV_MAX_MESSAGE_TYPES
} SSM_TLV_MESSAGE_TYPE;


/** @brief Handle to a component record object. */
typedef uint32_t SSM_ComponentRecord_Hdl;

#define SSM_RECORD_HANDLE_SIZE (sizeof(SSM_ComponentRecord_Hdl))

/** @brief Handle to a search object. */
typedef uint32_t SSM_Search_Hdl;

/** @brief Size of SSM_Search_Hdl
 *  MUST CHANGE if datatype of SSM_Search_Hdl changes
 */
#define SSM_SEARCH_HANDLE_SIZE (sizeof(SSM_Search_Hdl))

/** @brief Type used for Server Handle storage */
typedef uint16_t SERVER_HANDLE_TYPE;

#define SERVER_HANDLE_SIZE (sizeof(SERVER_HANDLE_TYPE))


/** @brief Handle to a search criteria object. */
typedef uint32_t SSM_SearchCriteria_Hdl;

/** @brief Size of SSM_SearchCriteria_Hdl
 *  MUST CHANGE if datatype of SSM_SearchCriteria_Hdl changes
 */
#define SSM_SEARCH_CRITERIA_HANDLE_SIZE (sizeof(uint32_t))

/** @brief Represents the running state of a component. */
typedef enum SSM_StateTag
{
	SSM_StateUNDEF = 0, /**< Undefined state */
	SSM_StateStarting, /**< This component is starting up */
	SSM_StateRunning, /**< his component is started and ready */
	SSM_StateShuttingDown, /**< This component is shutting down */
	SSM_StateLastValue /**< Last value */
} SSM_State;

/** @brief structure used to hold the SSM Client search criteria records
*/
typedef struct SSM_Client_SearchCriteria
{
    uint32_t        SSM_SearchCriteriaHandle; /**< Handle used to identify search criteria ( Struct address) */
    uint8_t *       SSM_NamePtr;              /**< Name ptr */
    uint16_t        SSM_NameLength;           /**< Length of name */
    bool            SSM_SearchOnName;         /**< if TRUE search for matching name in records */
} SSM_SEARCH_CRITERIA_STRUCT;

/** @brief structure used to hold the SSM Search Result records returned
*/
typedef struct SSM_SearchResultRecord
{
    uint32_t        SSM_SystemRecordHandle; /**< Search result System Record Handle */
    uint16_t        SSM_RecordNameLength;   /**< Length of component name string */
    uint8_t*        SSM_RecordNamePtr;      /**< Pointer to storage location for name of component */
    uint16_t        SSM_IPCAddrLength;      /**< Length of IPC address string */
    uint8_t*        SSM_IpcAddrPtr;         /**< Pointer to storage location for IPC address of component */
    uint16_t        SSM_PrivateDataLength;  /**< Length of private data */
    uint8_t*        SSM_PrivateDataPtr;     /**< Pointer to storage location ofprivate data assoc with component */
} SSM_SEARCH_RECORD_STRUCT;

#define SSM_UPNP_SERVICE_ID_SIZE 90U
#define SSM_UPNP_DEVICE_TYPE_SIZE           128U
#define SSM_UPNP_SERVICE_DESC_NAME_MAXLEN   256U
/** @brief Device description document URL*/
#define SSM_UPNP_DEVICE_DESC_URL_MAXLEN     180U
#define SSM_UPNP_DEVICE_UDN_SIZE            42U
#define SSM_UPNP_DEVICE_FRIENDLYNAME_LEN    64U
/** @brief Length of the service description URL */
#define SSM_UPNP_SERVICE_DESC_URL_LEN       256U
#define SSM_UPNP_SERVICE_TYPE_SIZE          150U
/** @brief Length of the service description URL */
#define SSM_UPNP_SERVICE_DESC_URL_LEN       256U
#define SSM_UPNP_HOMENETWORK_ID_LEN         16U
/** @brief Length of schema string. */
#define SSM_UPNP_DEVICE_VAR_NAME_MAXLEN 32U
/* Max size of service XML */
#define SSM_UPNP_MAX_SERVICE_XML_SIZE       51200U

/** @brief Description document type */
typedef enum SSM_UPNP_DescType_Tag
{
    SSM_UPNP_DescTypeUndefined = 0,
    SSM_UPNP_DescTypeDevice,
    SSM_UPNP_DescTypeService,
    SSM_UPNP_DescType_LastValue
}SSM_UPNP_DescType;

#define SSM_UPNP_SHM_CTOS     "/ssm_upnp_shm_ctos"
#define SSM_UPNP_SHM_STOC     "/ssm_upnp_shm_stoc"
#define SSM_UPNP_SHM_CTOS_SEM "/ssm_upnp_shm_ctos_sem"


/** @brief Initialise diagnostics for the ssm common
  */
SYSTEM_STATUS SSM_COMMON_DiagInit(void);

/** @brief Terminate diagnostics for the ssm common
  */
SYSTEM_STATUS SSM_COMMON_DiagTerm(void);


/** @brief This function returns an SSM pool name and its size
  * @param[out] name SSM pool name read from the config file (can be NULL)
  * @param[in] name_key Memory pool name key in config file
  * @param[in] size_key Memory pool size key in config file
  * @param[in] flags_key Memory pool flags key in config file
  * @param[in] maxNameLength maximum length for the SSM pool name
  * @param[out] size SSM pool size in byte
  * @param[out] flags Memory pool flags
  * @return SSM_API_STATUS_OK or SSM_STATUS_ERROR
  */
SYSTEM_STATUS SSM_ReadMemoryPoolConfiguration(const char *filename,
                                              char *name,
                                              const char* name_key,
                                              const char* size_key,
                                              const char* flags_key,
                                              uint32_t maxNameLength,
                                              uint32_t* size,
                                              uint32_t* flags);

/** @brief Append the source string to destination sting. The maximal lengh of
  * the target string must be provided to eliminate the risk of memory
  * overridden. The str_dst will end with '\0'.
  *
  * @param[in/out] str_dst          Destination string appended
  * @param[in]     str_src          Source string to be copied
  * @param[in]     str_dest_max_len Number of bytes of memory allocated to str_dst
  */
void SSM_COMMON_StringCat(char * str_dst, const char * str_src, size_t str_dest_max_len);

/** @brief Copy source string to target string. Target string is always be null-terminated
  * Caller needs to make sure target string has the capacity of n characters, i.e. n should
  * not more than target_string_max_length - 1U.
  *
  * @param[in/out] str_dst Destination string to be replaced
  * @param[in]str_src Source string to be copied
  * @param[in]n Number of bytes to be copied
  */
void SSM_COMMON_StringCopy(char * str_dst,
                           const char * str_src,
                           size_t n);


#endif /* SSM_COMMPN_PRIVATE_HEADER_H */
