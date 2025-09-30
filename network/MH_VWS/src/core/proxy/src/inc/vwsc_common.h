/*
  Copyright (c) Cisco Systems, Inc. 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

 Scope: Common part for Videoscape Web Service
 ======

History
========

+------------+-------------+------------------------------------------------------+
|   Author   |   Date      |  Comments                                            |
+------------+-------------+------------------------------------------------------+
| Y. CHEN    | 14/02/2013  | CQ xxxxxx : Creation                                 |
+------------+-------------+------------------------------------------------------+


*/

#ifndef _VWSC_COMMON_H_
#define _VWSC_COMMON_H_

#include <dirent.h>
#include <sys/types.h>
#include <regex.h>
#include "memman_api.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "vws_common.h"
#include "vwsc_api.h"
#include "diag_log.h"
#include "httpserver_api.h"
#include "http_api.h"
#include "http_api_async.h"
#include "vwsc_util.h"
#ifdef ENABLE_CLOUD_LOGGING
#include "cloud_logger_client.h"
#endif

#if defined (ENABLE_CMAF_LOGS) || defined (IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS || IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG */

EXTERN_C_BEGIN

/* Max length of the path */
#define VWSC_MAX_PATH_LEN            (512U)

#define VWSC_MAX_SORT_STRING_LEN     (40u)   /**< Maximum length of a sort string including a single NULL termination character */
#define VWSC_MAX_METHOD_LEN          (16u)

typedef struct VWSC_ServiceList VWSC_ServiceList_t;

#define VWSC_REST_API_DESTINATION_INVALID   0
#define VWSC_REST_API_DESTINATION_PLATFORM  1
#define VWSC_REST_API_DESTINATION_UHE_CMDC  2
#define VWSC_REST_API_DESTINATION_UHE_PPS   3
#define VWSC_REST_API_DESTINATION_UHE_UPM   4
#define VWSC_REST_API_DESTINATION_UHE_HEP   5
#define VWSC_REST_API_DESTINATION_UHE_SGW   6
#define VWSC_REST_API_DESTINATION_UHE_BCCM  7
#define VWSC_REST_API_DESTINATION_UHE_CTAP  8
#define VWSC_REST_API_DESTINATION_UHE_DCTAP 9
#define VWSC_REST_API_DESTINATION_GATEWAY 10
#define VWSC_REST_API_DESTINATION_UHE_CSDS  11
#define VWSC_REST_API_DESTINATION_UHE_VGEMULTIDRM  12
#define VWSC_REST_API_DESTINATION_PROVISIONING  13
/* This is added as new destination to bypass session guard and directly contacting CTAP running on PC.
   With this pc_ctap config refered from vws.cfg to read ip, port of PC running CTAP and all
   the end points of /ctap are pointed to this new destination when the flag pc_ctap_server_use_pc_ctap
   is set to TRUE in config file.
   Note: The existing flow of VWSC_REST_API_DESTINATION_UHE_CTAP remains via session guard and
   communication of microservices like lps or softwaredownload is undisturbed. Also by changing the
   value of pc_ctap_server_use_pc_ctap to FALSE in vws.cfg the same image can be used to point
   to dev instance without having to rebuild.*/
#define VWSC_REST_API_DESTINATION_UHE_PC_CTAP  14

#define VWSC_MAX_REST_PATH_LENGTH    160
#define VWS_MAX_REST_HOST_LENGTH     30
#define VWSC_MAX_CONFIG_PARAM_LENGTH 80
#define VWS_CURL_TRANSFER_INACTIVE_TIMEOUT 10
#define VWS_CURL_TRANSFER_INACTIVE_SPEED 1

#define HTTP_STATUS_TIME_OUT_0 0


/** @brief Definition of RESTful API */
typedef struct
{
  char             command[VWSC_MAX_REST_PATH_LENGTH];
  char             query[VWSC_MAX_REST_PATH_LENGTH];
  BOOLEAN          is_connectivity_check_req;
  int32_t          destination;
  int32_t          alternate_dest;
  regex_t          regex_cmd;
  regex_t          regex_query;
} VWSC_REST_API_t;

/** @brief Definition of API Path */
typedef struct
{
  char             uri_path[VWSC_MAX_REST_PATH_LENGTH];
  char             host[VWS_MAX_REST_HOST_LENGTH];
  uint32_t          port;
} VWSC_API_PATH_t;

#define CACHE_BLOCK_LIST_MAX  (10U)
#define MAX_WHITELIST_URL     (10U)

#define VWS_URL_MAX_LENGTH  128

/** @brief Definition of Block LIST URI */
typedef struct
{
    char             host[VWS_MAX_REST_HOST_LENGTH];
} VWSC_BLOCK_LIST_URI_t;

/** @brief Definition of WHITELIST URI */
typedef struct
{
    char             whitelist_url[VWS_MAX_URI_LEN];
}VWSC_WHITELIST_URL_t;



/** @brief VWSC internal context  */
typedef struct
{
  char                              httpserver_ipaddr[16];          /** @brief HTTP server IP address */
  uint32_t                          httpserver_portnum;             /** @brief HTTP server port number */
  char                              base_uri[100];                  /** @brief VWSC RESTful URI */

  bool                              https_server_enable;            /** @brief HTTPS server enable */
  bool                              uhe_provisioning_enable;        /** @brief UHE servers provisioning enable */
  bool                              gw_provisioning_enable;         /** @brief GW provisioning enable */
  char                              https_server_ipaddr[16];        /** @brief HTTPS server IP address */
  uint32_t                          https_server_portnum;           /** @brief HTTPS server port number */
  char                              https_server_realm[100];        /** @brief HTTPS server Realm */
  char                              https_server_user[100];         /** @brief HTTPS server Username */
  char                              https_server_passwd[100];       /** @brief HTTPS server Password */

  char                              sgwserver_ipaddr[80];           /** @brief SGW server IP address */
  uint32_t                          sgwserver_portnum;              /** @brief SGW server port number */
  char                              sgw_security_scheme[25];        /** @brief SGW  security scheme */

  VWSC_SERVER_t                     uhe_servers[VWSC_SERVER_LASTVALUE]; /** @brief Connection information for UHE servers */
  VWSC_SERVER_t                    *uhe_servers_instance_list[VWSC_SERVER_LASTVALUE];       /** @brief List of csds server details in vws.cfg file */
  uint32_t                          uhe_servers_instance_list_count[VWSC_SERVER_LASTVALUE]; /** @brief Number os csds servers listed in vws.cfg file */

  DIAG_LOG_uiSegmentId_t            vwscSegmentId;                  /** @brief VWSC Segment ID */
  DIAG_LOG_uiSegmentId_t            vwscMemSegmentId;               /** @brief VWSC memory logging Segment ID */
  DIAG_LOG_uiSegmentId_t            vwscLockSegmentId;              /** @brief VWSC lock logging Segment ID */
  SYSTEMUTIL_CTX_Context            systemUtilContext;              /** @brief System Util context */
  MEMMAN_API_MemoryPoolHandle      *vwscMemPool;                    /** @brief VWSC pool memory handle */
  SYSTEMUTIL_THR_Thread_t           threadHandle;                   /** @brief Handle of the thread */

  HTTP_API_ASYNC_Handle_t          *httpQueueHandle;                /** @brief Handle of HTTP asynchronous request queue */

  bool                              isThreadAlive;                  /** @brief Indicates that the thread is alive */
  SYSTEMITC_API_QUEUE               msgQueue;                       /** @brief ITC Message queue */
  uint8_t       mem_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];        /** @brief the name of mem pool */
  uint32_t                          mem_pool_size;                  /** @brief size of mem pool */
  uint32_t                          mem_pool_flag;                  /** @brief flag of mem pool */
  uint32_t                          nb_max_elem;                    /** @brief the max num of elements in a Dlist */
  uint32_t                          http_async_thread_priority;     /** @brief http  async thread priority of VWS*/

  HTTPSERVER_API_PBag_t             pbag;                           /** @brief PBAG for HTTP server */

  VWSC_ServiceList_t                *services;                      /** @brief list of service from platform */

  int32_t                           numApiPaths;                    /** @brief number of HTTP paths supported */
  VWSC_API_PATH_t                   *apiPaths;                      /** @brief array of API paths */

  int32_t                           numRestAPI;                     /** @brief number of RESTful API supported */
  VWSC_REST_API_t                   *restAPIs;                      /** @brief array of RESTful API definitions */

  char                              sourceId[80];                   /** @brief for Source-ID HTTP header */

  uint32_t                          cacheBlockListNum;              /** @brief length of BCCM cache block list */
  VWSC_BLOCK_LIST_URI_t             cacheBlockList[CACHE_BLOCK_LIST_MAX]; /** @brief BCCM cache block list */
  uint32_t                          numOfWhitelistURL;
  VWSC_WHITELIST_URL_t              whitelistURLs[MAX_WHITELIST_URL];     /** @brief urls which can be passed to NWM */
} VWSC_API_Ctxt_t;


/** @brief VWSC event type */
typedef enum
{
   VWSC_IS_ALIVE_EVENT                                    = 0U,
   VWSC_HTTPSERVER_REQUEST_RECEIVED_EVENT                 = 1U,
   VWSC_HTTPSERVER_RESPONSE_SENT_EVENT                    = 2U,
   VWSC_PROVISIONING_UPDATE_EVENT                         = 3U,
   VWSC_HTTPSERVER_REDIRECT_REQUEST_EVENT                 = 4U,
   VWSC_HTTPSERVER_CLOSE_CONNECTION                       = 5U,

} VWSC_EVENTS;

/** @brief Redirect info Data payload Structure */
typedef struct VWSC_Redirct_Data
{
    char method[VWSC_MAX_METHOD_LEN];
    char uri[VWS_MAX_URI_LEN];
    uint32_t uriLength;
} VWSC_Redirect_Data_t;

/** @breif close connection data payload Structure */
typedef struct VWSC_CloseConnection_Data
{
  uint32_t request_id;
  bool nwm_disconnect;
} VWSC_CloseConnection_Data;

/** @brief Data payload Structure */
typedef struct
{
    HTTPSERVER_API_Connection_t httpserver_connection;
    VWSC_Redirect_Data_t redirectData;
    VWSC_CloseConnection_Data close_connection_data;
} VWSC_Msg_Data_t ;


/** @brief VWSC Message Structure */
typedef struct
{
   uint32_t eventType;    /** event or request for action **/
   VWSC_Msg_Data_t  data;  /** data  **/

} VWSC_Msg_Event_t;

extern VWSC_API_Ctxt_t  VWSC_API_Ctxt;          /** @brief VWSC Internal Context */

extern SYSTEMUTIL_THR_Mutex_t  VWSC_Sem_lock;  /** @brief Semaphore used to prevent concurrent access */
extern SYSTEMUTIL_THR_Mutex_t  VWSC_Sem_Planner_lock;  /** @brief Semaphore used to prevent concurrent access */
extern pthread_mutex_t  VWSC_Sem_List_lock ; /** @brief Semaphore used to prevent concurrent list access*/

/*########################## MACROS #######################*/
#define VWSC_DIAG_LOG_FN_ENTRY(msg) DIAG_DECLARE_FUNCTION(msg); do {DIAG_LOG_FN_ENTRY(VWSC_API_Ctxt.vwscSegmentId);}while(0)
#define VWSC_DIAG_LOG_PARAMS(msg)   do { DIAG_LOG_PARAMS(VWSC_API_Ctxt.vwscSegmentId, msg) ;}while(0)
#define VWSC_DIAG_LOG_RETURN(msg)   do { DIAG_LOG_RETURN(VWSC_API_Ctxt.vwscSegmentId, msg) ;}while(0)
#define VWSC_DIAG_LOG_FN_EXIT(msg)  do { DIAG_LOG_FN_EXIT(VWSC_API_Ctxt.vwscSegmentId,msg) ;}while(0)
#define VWSC_DIAG_LOG_EVENT(msg)    do { DIAG_LOG_EVENT(VWSC_API_Ctxt.vwscSegmentId,  msg) ;}while(0)
#define VWSC_DIAG_LOG_INFO(msg)     do { DIAG_LOG_INFO(VWSC_API_Ctxt.vwscSegmentId,   msg) ;}while(0)
#define VWSC_DIAG_LOG_WARN(msg)     do { DIAG_LOG_WARN(VWSC_API_Ctxt.vwscSegmentId,   msg) ;}while(0)
#define VWSC_DIAG_LOG_ERROR(msg)    do { DIAG_LOG_ERROR(VWSC_API_Ctxt.vwscSegmentId,  msg) ;}while(0)
#define VWSC_DIAG_LOG_FATAL(msg)    do { DIAG_LOG_FATAL(VWSC_API_Ctxt.vwscSegmentId,  msg) ;}while(0)
#define VWSC_DIAG_LOG_MIL(msg)      do { DIAG_LOG_MIL(VWSC_API_Ctxt.vwscSegmentId,  msg) ;}while(0)

#define VWSC_ASSERT(a) do { DIAG_LOG_ASSERT(VWSC_API_Ctxt.vwscSegmentId, (a)) ;}while(0)
#define VWSC_ASSERT_EQUAL(a, b) do { DIAG_LOG_ASSERT_EQUAL(VWSC_API_Ctxt.vwscSegmentId, (a), (b)) ;}while(0)
#define VWSC_ASSERT_NOT_EQUAL(a, b) do { DIAG_LOG_ASSERT_NOT_EQUAL(VWSC_API_Ctxt.vwscSegmentId, (a), (b)) ;}while(0)

#define VWSC_DIAG_MEM_LOG_FN_ENTRY(msg) DIAG_DECLARE_FUNCTION(msg); do {DIAG_LOG_FN_ENTRY(VWSC_API_Ctxt.vwscMemSegmentId);}while(0)
#define VWSC_DIAG_MEM_LOG_PARAMS(msg)   do { DIAG_LOG_PARAMS(VWSC_API_Ctxt.vwscMemSegmentId, msg) ;}while(0)
#define VWSC_DIAG_MEM_LOG_RETURN(msg)   do { DIAG_LOG_RETURN(VWSC_API_Ctxt.vwscMemSegmentId, msg) ;}while(0)
#define VWSC_DIAG_MEM_LOG_FN_EXIT(msg)  do { DIAG_LOG_FN_EXIT(VWSC_API_Ctxt.vwscMemSegmentId,msg) ;}while(0)
#define VWSC_DIAG_MEM_LOG_EVENT(msg)    do { DIAG_LOG_EVENT(VWSC_API_Ctxt.vwscMemSegmentId,  msg) ;}while(0)
#define VWSC_DIAG_MEM_LOG_INFO(msg)     do { DIAG_LOG_INFO(VWSC_API_Ctxt.vwscMemSegmentId,   msg) ;}while(0)
#define VWSC_DIAG_MEM_LOG_WARN(msg)     do { DIAG_LOG_WARN(VWSC_API_Ctxt.vwscMemSegmentId,   msg) ;}while(0)
#define VWSC_DIAG_MEM_LOG_ERROR(msg)    do { DIAG_LOG_ERROR(VWSC_API_Ctxt.vwscMemSegmentId,  msg) ;}while(0)
#define VWSC_DIAG_MEM_LOG_FATAL(msg)    do { DIAG_LOG_FATAL(VWSC_API_Ctxt.vwscMemSegmentId,  msg) ;}while(0)

#define VWSC_GET_HTTPSERVER_IPADDR()             (VWSC_API_Ctxt.httpserver_ipaddr)            /** @brief HTTP server IP address */
#define VWSC_GET_HTTPSERVER_PORTNUM()            (VWSC_API_Ctxt.httpserver_portnum)           /** @brief HTTP server port number */
#define VWSC_GET_BASE_URI()                      (VWSC_API_Ctxt.base_uri)                     /** @brief VWSC base RESTful URI */

#define VWSC_GET_SGWSERVER_IPADDR()              (VWSC_API_Ctxt.sgwserver_ipaddr)            /** @brief SGW server IP address */
#define VWSC_GET_SGWSERVER_PORTNUM()             (VWSC_API_Ctxt.sgwserver_portnum)           /** @brief SGW server port number */
#define VWSC_GET_SGW_SECURITY_SCHEME()           (VWSC_API_Ctxt.sgw_security_scheme)          /** @brief SGW security scheme */

#define VWSC_GET_HTTPS_SERVER_ENABLE()           (VWSC_API_Ctxt.https_server_enable)          /** @brief HTTPS server enable */
#define VWSC_GET_UHE_PROVISIONING_ENABLE()       (VWSC_API_Ctxt.uhe_provisioning_enable)      /** @brief UHE servers PROVISIONING enable */
#define VWSC_GET_GW_PROVISIONING_ENABLE()        (VWSC_API_Ctxt.gw_provisioning_enable)       /** @brief GW PROVISIONING enable */
#define VWSC_GET_HTTPS_SERVER_IPADDR()           (VWSC_API_Ctxt.https_server_ipaddr)          /** @brief HTTPS server IP address */
#define VWSC_GET_HTTPS_SERVER_PORTNUM()          (VWSC_API_Ctxt.https_server_portnum)         /** @brief HTTPS server port number */
#define VWSC_GET_HTTPS_SERVER_REALM()            (VWSC_API_Ctxt.https_server_realm)           /** @brief HTTPS server Realm */
#define VWSC_GET_HTTPS_SERVER_USER()             (VWSC_API_Ctxt.https_server_user)            /** @brief HTTPS server Username */
#define VWSC_GET_HTTPS_SERVER_PASSWD()           (VWSC_API_Ctxt.https_server_passwd)          /** @brief HTTPS server Password */

#define VWSC_GET_UHE_SERVER(type)                (&VWSC_API_Ctxt.uhe_servers[type])           /** @brief structure with UHE server details */
#define VWSC_GET_UHE_SERVERS_INSTANCE_LIST(type)         (VWSC_API_Ctxt.uhe_servers_instance_list[type])             /** @brief UHE Servers list from config */
#define VWSC_SET_UHE_SERVERS_INSTANCE_LIST(type,v)       (VWSC_API_Ctxt.uhe_servers_instance_list[type] = (v))       /** @brief UHE Servers list from config */
#define VWSC_GET_UHE_SERVERS_INSTANCE_LIST_COUNT(type)   (VWSC_API_Ctxt.uhe_servers_instance_list_count[type])       /** @brief CSDS Server list count*/
#define VWSC_SET_UHE_SERVERS_INSTANCE_LIST_COUNT(type,v) (VWSC_API_Ctxt.uhe_servers_instance_list_count[type] = (v)) /** @brief CSDS Server list count*/

#define VWSC_GET_DIAG_SEG_ID()                   (VWSC_API_Ctxt.vwscSegmentId)                 /** @brief DIAG segment Id */
#define VWSC_GET_DIAG_MEM_SEG_ID()               (VWSC_API_Ctxt.vwscMemSegmentId)              /** @brief DIAG memory segment Id */
#define VWSC_GET_DIAG_LOCK_SEG_ID()              (VWSC_API_Ctxt.vwscLockSegmentId)             /** @brief DIAG lock segment Id */
#define VWSC_GET_SYSTEMUTIL_CONTEXT()            (VWSC_API_Ctxt.systemUtilContext)            /** @brief System Util context */
#define VWSC_GET_POOL_ID()                       (VWSC_API_Ctxt.vwscMemPool)                   /** @brief VWSC Pool Id */
#define VWSC_GET_THREAD_HDL()                    (VWSC_API_Ctxt.threadHandle)                 /** @brief VWSC thread handle */
#define VWSC_GET_IS_THREAD_ALIVE()               (VWSC_API_Ctxt.isThreadAlive)                /** @brief Indicates that the thread is alive */
#define VWSC_SET_THREAD_ALIVE(v)                 (VWSC_API_Ctxt.isThreadAlive = (v))
#define VWSC_GET_MSG_QUEUE()                     (VWSC_API_Ctxt.msgQueue)                     /** @brief ITC Message queue */

#define VWSC_GET_MEM_POOL_NAME()                 (VWSC_API_Ctxt.mem_pool_name)                /** @brief name of mem pool */
#define VWSC_GET_MEM_POOL_SIZE()                 (VWSC_API_Ctxt.mem_pool_size)                /** @brief size of mem pool */
#define VWSC_GET_MEM_POOL_FLAG()                 (VWSC_API_Ctxt.mem_pool_flag)                /** @brief mem pool flag */

#define VWSC_GET_HTTPSERVER_PBAG()               (VWSC_API_Ctxt.pbag)                         /** @brief PBAG for HTTP server */
#define VWSC_GET_HTTP_QUEUE_HANDLE()             (VWSC_API_Ctxt.httpQueueHandle)              /** @brief Get HTTP asynchronous queue handle */
#define VWSC_SET_HTTP_QUEUE_HANDLE(v)            (VWSC_API_Ctxt.httpQueueHandle = (v))        /** @brief Set HTTP asynchronous queue handle */

#define VWSC_GET_SERVICES()                      (VWSC_API_Ctxt.services)                     /** @brief Get Service List */
#define VWSC_SET_SERVICES(v)                     (VWSC_API_Ctxt.services = (v))               /** @brief Set Service List */

#define VWSC_GET_NUM_API_PATHS()                  (VWSC_API_Ctxt.numApiPaths)                   /** @brief Get number of restful API */
#define VWSC_SET_NUM_API_PATHS(v)                 (VWSC_API_Ctxt.numApiPaths = (v))             /** @brief Set number of restful API */

#define VWSC_GET_API_PATHS_Array()                (VWSC_API_Ctxt.apiPaths)                     /** @brief Get array of restful API */
#define VWSC_SET_API_PATHS_Array(v)               (VWSC_API_Ctxt.apiPaths = (v))               /** @brief Set array of restful API */

#define VWSC_GET_NUM_REST_API()                  (VWSC_API_Ctxt.numRestAPI)                   /** @brief Get number of restful API */
#define VWSC_SET_NUM_REST_API(v)                 (VWSC_API_Ctxt.numRestAPI = (v))             /** @brief Set number of restful API */

#define VWSC_GET_REST_API_Array()                (VWSC_API_Ctxt.restAPIs)                     /** @brief Get array of restful API */
#define VWSC_SET_REST_API_Array(v)               (VWSC_API_Ctxt.restAPIs = (v))               /** @brief Set array of restful API */

#define VWSC_GET_BLOCK_LIST_NUM()                (VWSC_API_Ctxt.cacheBlockListNum)            /** @brief Get length of BCCM cache block list */
#define VWSC_GET_BLOCK_LIST_Array(v)             (VWSC_API_Ctxt.cacheBlockList[v])            /** @brief Set array entry of BCCM cache block list */
#define VWSC_GET_NUMBER_OF_WHITELIST_URL()       (VWSC_API_Ctxt.numOfWhitelistURL)            /** @brief Get length of Whitelist URLs */
#define VWSC_GET_WHITELIST_URLS(v)               (VWSC_API_Ctxt.whitelistURLs[v])             /** @brief URLs which can be passed to NWM*/

/* Lock */
#define VWSC_LOCK()      ((void)SYSTEMUTIL_THR_MutexLock(&VWSC_Sem_lock))
#define VWSC_UNLOCK()    ((void)SYSTEMUTIL_THR_MutexUnlock(&VWSC_Sem_lock))

/* HTTP Async thread priority */
#define VWSC_GET_HTTP_ASYNC_THREAD_PRIORITY()       (VWSC_API_Ctxt.http_async_thread_priority)
#define VWSC_SET_HTTP_ASYNC_THREAD_PRIORITY(v)      (VWSC_API_Ctxt.http_async_thread_priority = (v))

/** @brief Name of the VWSC Config file */
#define VWSC_DEFAULT_PATHNAME             ("vws.cfg")
#define VWSC_DEFAULT_STORE_PATHNAME       ("/mnt/flash/vws.cfg")
#define VWSC_DEFAULT_STORE_VERSION        ("00.00.00")
#define VWSC_SERVER_CONFIG_STRING         "server_configuration"

#define my_snprintf(buf, size, offset, ...) {if (offset < size) { offset += snprintf(buf+offset, size-offset, __VA_ARGS__); } }


#ifdef IVP_VWS_DEBUG_WITH_PRINTF
#define VWSC_DIAG_LOG_PARAMS(msg)   do { printf ("[VWSC]: :: %s:%s():%d: %d PARAMS: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_RETURN(msg)   do { printf ("[VWSC]: :: %s:%s():%d: %d RETURN: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_EVENT(msg)    do { printf ("[VWSC]: :: %s:%s():%d: %d FN_EXIT: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_INFO(msg)     do { printf ("[VWSC]: :: %s:%s():%d: %d INFO: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_WARN(msg)     do { printf ("[VWSC]: :: %s:%s():%d: %d WARN: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_ERROR(msg)    do { printf ("[VWSC]: :: %s:%s():%d: %d ERROR: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_FATAL(msg)    do { printf ("[VWSC]: :: %s:%s():%d: %d FATAL: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_MIL(msg)      do { printf ("[VWSC]: :: %s:%s():%d: %d MIL: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#ifdef IVP_VWS_DEBUG_ENTEXIT
#define VWSC_DIAG_LOG_FN_ENTRY(msg) DIAG_DECLARE_FUNCTION(__func__); do { printf ("[VWSC]: :: %s:%s():%d: %d ENTRY: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#define VWSC_DIAG_LOG_FN_EXIT(msg)  do { printf ("[VWSC]: :: %s:%s():%d: %d FN_EXIT: ",__FILE__,__FUNCTION__,__LINE__, VWSC_API_Ctxt.vwscSegmentId);printf msg; printf("\n"); } while (0)
#endif
#endif

#ifdef IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF
#define VWSC_DIAG_LOG_MIL(msg)      printf ("%u [V_MIL] %s():%d ",OSTimeGet(),__FUNCTION__,__LINE__); printf msg; printf("\n"); fflush(stdout);
#endif /* IVP_VWS_MILESTONE_DEBUG_WITH_PRINTF */

#if defined (ENABLE_CMAF_LOGS) || defined (IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG)
#define syslog_msg(fmt, args...)    syslog(LOG_INFO, "%u [V_MIL] %s():%d " fmt, OSTimeGet(),__FUNCTION__,__LINE__, ## args)
#ifdef ENABLE_CLOUD_LOGGING
#define VWSC_DIAG_LOG_MIL(msg)      if(CloudloggerClient_isLoggingEnabled()) {syslog_msg msg;}
#else
#define VWSC_DIAG_LOG_MIL(msg)      syslog_msg msg;
#endif /* ENABLE_CLOUD_LOGGING */
#endif /* ENABLE_CMAF_LOGS || IVP_VWS_MILESTONE_DEBUG_WITH_SYSLOG */

EXTERN_C_END

#endif   /* _VWSC_COMMON_H_ */
