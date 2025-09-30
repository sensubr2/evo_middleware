/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DUPM(Device User Profile Manager)
*  File Name         : dupm_int.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#define DUPM_MAX_NUM_LISTENER_CBS                     (5)
#define DUPM_SYNC_MODE_REQUEST                        (0x01)
#define DUPM_ASYNC_MODE_REQUEST                       (0x02)
#define DUPM_ASYNC_MODE_FORCED_SERVER_REQUEST         (0x04)
#define DUPM_SERVER_NAME_MAX_LEN                      (256)
#define DUPM_CONFIG_FILE                              "dupm.cfg"
#define DUPM_MAX_HOST_HEADER_LENGTH                   (64)
#define DUPM_DEFAULT_TRIGGER_CACHE_TIMER_VALUE        (1000)       // in milli seconds
#define DUPM_DEFAULT_RETRY_TIMER_VALUE                (1000)       // in milli seconds
#define DUPM_DEFAULT_POLLING_TIMER_VALUE              (1000)       // in milli seconds
#define DUPM_SSL_CERTIFICATE_PATH_LENGTH              (32)
#define DUPM_SSL_CIPHER_LIST_LENGTH                   (32)
#define HOST_HEADER_PREFIX                            "HOST: "
#define HOST_HEADER_PREFIX_LEN                        (6)
#define DUPM_SSL_VERSION_INVALID                      (-1)

typedef struct DUPM_CLIENT_REQUEST_NODE
{
    DUPM_API_HANDLE request_handle;
    DUPM_API_OPERATION_TYPE operation_type;
    DUPM_API_ResponseListenerCb client_res_cb;
    uint32_t num_of_prop_requested;
    uint32_t num_of_prop_received;
    DUPM_API_PROPERTY_INFO *property_request;
    UBYTE prop_req_mode;
}DUPM_CLIENT_REQUEST_NODE;

#ifndef _DO_NOT_USE_MEMMAN_
extern MEMMAN_API_MemoryPoolHandle *f_dupm_memory_pool;
#define DUPMC_MALLOC(size)           MEMMAN_API_AllocStaticP(f_dupm_memory_pool, (uint32_t)(size))
#define DUPMC_FREE(ptr)              MEMMAN_API_FreeStaticP(f_dupm_memory_pool, (ptr))
#define DUPMC_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(f_dupm_memory_pool, (ptr), (newsize))
#else
#define DUPMC_MALLOC(size)           malloc(size)
#define DUPMC_FREE(ptr)              free(ptr)
#endif

#define CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,level_value)    \
if(SYSTEM_STATUS_IS_OK(status))                                                \
    (init_level = level_value);                                                \
else                                                                           \
    break;                                                                     \

#define CHECK_STATUS_AND_UPDATE_LEVEL(status,init_level,level_value)    \
if(status == OK)                                                        \
    (init_level = level_value);                                         \
else                                                                    \
    break;                                                              \


/*!
* @brief Http Request Node
*/
typedef struct dupmc_property_info
{
    DUPM_API_PROPERTY_INFO property_info;
    HTTP_API_Handle_t *http_session_hdl;
}DUPMC_PROPERTY_INFO;


typedef struct dupmc_http_request_node
{
    DUPM_API_HANDLE request_handle;
    DUPM_API_OPERATION_TYPE operation_type;
    DUPM_API_ResponseListenerCb response_callback;
    uint32_t num_of_prop_requested;
    uint32_t num_of_prop_received;
    DUPMC_PROPERTY_INFO *property_info;
}DUPMC_HTTP_REQUEST_NODE;

/*!
* @brief Http Response Node
*/
typedef struct dupm_http_response
{
    uint8_t *response_buffer;
    uint32_t buffer_size;
    HTTP_API_Handle_t  *http_session_hdl;
}DUPMC_HTTP_RESPONSE;

typedef struct
{
    uint8_t             *responseBuffer;
    uint32_t             bufferSize;
}DUPMC_HTTP_RESPONSE_CHUNK;

typedef struct
{
    SYSTEMUTIL_DLIST_List_t chunkList;  /* List to hold Cmdc_HttoResponseChunk_t nodes */
    uint32_t totalResponseSize;         /* Total size of the response (sum of all chunks)   */
    HTTP_API_Handle_t *httpSessionHdl;  /* Used to identify the request */
    DUPM_API_PROPERTY property;
}DUPMC_HTTP_RESPONSE_NODE;

typedef struct dupmc_http_async_response
{
    HTTP_API_ASYNC_Event_t     event;
    SYSTEM_STATUS              status;
    HTTP_API_Handle_t          *httpSessionHdl;
    DUPM_API_HANDLE            request_handle;
}DUPMC_HTTP_ASYNC_RESPONSE;

typedef enum
{
    DUPM_HOUSEHOLD_ID,
    DUPM_MAX_PROV_ID
}DUPM_PROV_ID_TYPE;


typedef enum
{
    DUPM_PROV_INFO_VER_UNDEF,
    DUPM_PROV_INFO_VER_V1,
    DUPM_PROV_INFO_VER_V2,                 /* With this version the provision info is going to contain HouseHold ID only,*/
                                           /* the specific query will be used for fetchgin the same*/
    DUPM_PROV_INFO_VER_MAX
}DUPM_PROV_INFO_VERSION;

typedef struct
{
    uint8_t HouseHoldID[DUPM_MAX_HOUSEHOLD_ID_LEN];
}DUPM_PROVISIONING_INFO;

STATUS DUPMNetworkCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);

SYSTEM_STATUS DUPM_AddPropertyRequest(DUPM_API_PROPERTY_REQUEST *request,DUPM_API_ResponseListenerCb Clbk,
                                      DUPM_API_HANDLE *request_handle,UBYTE prop_req_mode);

UBYTE GetPropertyRequestMode(DUPM_API_PROPERTY prop,DUPM_API_OPERATION_FLAG operation_flag);

STATUS IsNetworkConnected(void);

void DUPM_SetProvisioningID(DUPM_PROV_ID_TYPE prov_id_type,void *value);

STATUS DUPM_GetProvisioningIDs(DUPM_PROV_ID_TYPE prov_id_type,void *value,ULONG max_buffer_len);

void FreeRequestNodeMemory(DUPM_CLIENT_REQUEST_NODE *request_node);

void HandlePropertyResponse(DUPM_CLIENT_REQUEST_NODE *request_node,SYSTEMUTIL_DLIST_ListNode_t node);

STATUS DUPMC_SetUPMServerAddress(PL_DUPM_TASK_MSG *msg);

void NotifyPropertyInfoChange(DUPM_API_PROPERTY_INFO *prop_info,DUPM_API_PropertyListenerCb specific_listener);

int32_t DUPM_MatchResponseWithRequestNode(const void *node,const void * value);

#ifdef ENABLE_DUPMC

void DUPM_SetSecurityMode(ULONG security_mode);

ULONG DUPM_GetSecurityMode(void);

void DUPM_SetPollingEnabled(BOOLEAN polling_enabled);

BOOLEAN DUPM_GetPollingEnabled(void);

void DUPM_SetPollingTimerInterval(ULONG polling_timer_interval);

ULONG DUPM_GetPollingTimerInterval(void);

void DUPM_SetRetryTimerInterval(ULONG retry_timer_interval);

ULONG DUPM_GetRetryTimerInterval(void);

void DUPM_SetTriggerCacheTimerInterval(ULONG trigger_cache_timer_interval);

void DUPM_SetSSLCertPath(UBYTE* ssl_certificate_path);

UBYTE *DUPM_GetSSLCertPath(void);

void DUPM_SetSSLCipherList(UBYTE* ssl_cipher_list);

UBYTE *DUPM_GetSSLCipherList(void);

void DUPM_SetSSLVersion(uint32_t ssl_version);

uint32_t DUPM_GetSSLVersion(void);

ULONG DUPM_GetTriggerCacheTimerInterval(void);

void DUPM_SetProvInfoType(DUPM_API_PROVISION_INFO_TYPE prov_info_type);

DUPM_API_PROVISION_INFO_TYPE DUPM_GetProvInfoType(void);

void DUPM_SetProvInfoVersion(USHORT prov_info_version);

USHORT DUPM_GetProvInfoVersion(void);

void DUPM_SetHostHeader(UBYTE* host_header);

UBYTE * DUPM_GetHostHeader(void);


#endif /* ENABLE_DUPMC */