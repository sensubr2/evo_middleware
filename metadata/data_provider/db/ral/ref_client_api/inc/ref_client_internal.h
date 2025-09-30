/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : CORE
*  Task/Module Name     : RAL
*  File Name            : ref_client_internal.h
*  Author               : Logeshkumar D
*  Originated           : 07/02/2017
*
*  Description          :
*
******************************************************************************/

#ifndef _REF_CLIENT_INTERNAL_H_
#define _REF_CLIENT_INTERNAL_H_

extern SYSTEMUTIL_CTX_Context       refSysUtilCtx;
extern MEMMAN_API_MemoryPoolHandle     *refMemPoolHandle;

#define REF_CONFIG_FILENAME                    "ref_client.cfg"
#define MEMORY_POOL_SECTION_NAME                "MEMORY_CONFIGURATION"
#define REF_RESPONSE_SECTION_NAME              "REF_RESPONSE"
#define REF_RESPONSE_HTTP_TIMEOUT_CFG_STR      "REF_HTTP_RESPONSE_TIMEOUT"
#define REF_RESPONSE_HTTP_HOST_HEADER_CFG_STR  "HTTP_HOST_ENTITY_HEADER_VALUE"

#define REF_HOST_SERVER_START_STRING           "Host: "
#define REF_HOST_SERVER_START_STRING_LEN       6

/* Uncomment below line to enable printf debug logs for REF_API's */
//#define REF_PRINTF_SUPPORT 1
#ifndef REF_PRINTF_SUPPORT
#define REF_FN_ENTRY(msg)  DIAG_DECLARE_FUNCTION(msg); \
                            DIAG_LOG_FN_ENTRY(refDiagSegId)
#define REF_FN_EXIT(msg)   DIAG_LOG_FN_EXIT(refDiagSegId, (msg))
#define REF_LOG_ERROR(msg) DIAG_LOG_ERROR(refDiagSegId, msg)
#define REF_LOG_FATAL(msg) DIAG_LOG_FATAL(refDiagSegId,(msg))
#define REF_LOG_INFO(msg)  DIAG_LOG_INFO(refDiagSegId, msg)
#define REF_LOG_WARN(msg)  DIAG_LOG_WARN(refDiagSegId, msg)
#define REF_LOG_MIL(msg)   DIAG_LOG_MIL(refDiagSegId, msg)
#else
#include <stdio.h>
#define REF_FN_ENTRY(msg)  printf("%s >> %s >> Line : %d >> ",__FILE__, __FUNCTION__, __LINE__);printf(msg);printf(" - Enter\n");
#define REF_FN_EXIT(msg)   printf("%s >> %s >> Line : %d >> ",__FILE__, __FUNCTION__, __LINE__);printf("Status [%s]",(msg==REF_API_STATUS_OK)?"SUCESS":"FAILURE");printf(" - Exit\n");
#define REF_LOG_ERROR(msg) printf("%s >> %s >> Line : %d >> ",__FILE__, __FUNCTION__, __LINE__);printf msg;printf("\n");
#define REF_LOG_FATAL(msg) printf("%s >> %s >> Line : %d >> ",__FILE__, __FUNCTION__, __LINE__);printf msg;printf("\n");
#define REF_LOG_INFO(msg)  printf("%s >> %s >> Line : %d >> ",__FILE__, __FUNCTION__, __LINE__);printf msg;printf("\n");
#define REF_LOG_WARN(msg)  printf("%s >> %s >> Line : %d >> ",__FILE__, __FUNCTION__, __LINE__);printf msg;printf("\n");
#define REF_LOG_MIL(msg)   printf("%s >> %s >> Line : %d >> ",__FILE__, __FUNCTION__, __LINE__);printf msg;printf("\n");
#endif

#define REF_MAX_INT  0xFFFFFFFF
#define REF_MAX_REQUESTS 100U

typedef enum
{
    REF_CLIENT_VERSION_UNDEF,
    REF_CLIENT_VERSION_v1,
    REF_CLIENT_VERSION_v2,
    REF_CLIENT_VERSION_LAST
} ref_Client_Version;

typedef enum
{
    REF_INIT_FAILURE_UNDEF,
    REF_DIAG_REGISTER_FAILURE,
    REF_MEMMAN_INIT_FAILURE,
    REF_SYSTEMSTRING_INIT_FAILURE,
    REF_SYSTEMLOCATOR_INIT_FAILURE,
    REF_MEMORYPOOL_INIT_FAILURE,
    REF_DATASTRUCTURE_INIT_FAILURE,
    REF_COMMUNICATION_INIT_FAILURE,
    REF_INIT_FAILURE_LAST
}REF_INIT_Failures_t;

/*!
 * @brief
  Grouping of errors that can occur in REF-C module
 */
typedef enum
{
    REF_API_EXTND_ERROR_GROUP_UNDEF = 0,
    REF_API_EXTND_ERROR_GROUP_INTERNAL,        /*!< @brief For errors occured internal to REF-C */
    REF_API_EXTND_ERROR_GROUP_COMMUNICATION,   /*!< @brief For errors occured relatd to HTTP Communication */
    REF_API_EXTND_ERROR_GROUP_SERVER           /*!< @brief For errors thrown by REF-Server */
}REF_API_Extnd_Error_Group;


/*!
 * @brief
  Struct containing detailed information about errors falling under ERROR_GROUP_INTERNAL
 */
typedef struct
{
    SYSTEM_STATUS status;   /*!< @brief holds REF-C error status if error occured internal to REF-C */
}REF_API_Extnd_Error_Internal_t;


/*!
 * @brief
  Struct containing detailed information about errors falling under ERROR_GROUP_COMMUNICATION
 */
typedef struct
{
    SYSTEM_STATUS status;   /*!< @brief holds HTTP-C error status if error occured during HTTP communication */
}REF_API_Extnd_Error_Communication_t;


/*!
 * @brief
  Struct containing detailed information about errors falling under ERROR_GROUP_SERVER
 */
typedef struct
{
    SYSTEM_STATUS status;   /*!< @brief holds HTTP-C error status if REF server throws an error */
    uint32_t httpErrorCode; /*!< @brief HTTP response code returned in HTTP response-line header */
    REF_API_Error_Response_t errorPayload; /*!< @brief has meaning only if HTTP error payload is returned in JSON form */
}REF_API_Extnd_Error_Server_t;


/*!
 * @brief
  Extended error response structure, and this is maintained per REF request
 */
typedef struct
{
    REF_API_Extnd_Error_Group errorGroup;  /*!< @brief Error group that a particular error falls-into */

    /*!
     * @brief
      extndError error response union, any one type of error is there at one time
     */
    union
    {
        REF_API_Extnd_Error_Internal_t *intErr; /*!< @brief Struct detailing info on internal group errors */
        REF_API_Extnd_Error_Communication_t *comErr;    /*!< @brief Struct detailing info on HTTP com errors */
        REF_API_Extnd_Error_Server_t *serverErr;    /*!< @brief Struct detailing info on server returned errors */
    }extndError;
}REF_API_Extended_Error_Response_t;

/*!
* @brief
* List of HTTP communication options
*/
typedef enum
{
    REF_API_COMM_S_HTTP_REQ_HOST_HEADER      /*!< @brief value of HOST entity header in HTTP GET/POST requests */
}REF_API_COMM_OPTIONS;


/*!
* @brief
* Union containing each datatype, for supplying value for each option.
*/
typedef union
{
    uint32_t int_value;     /*!< @brief Supply this if option expects integer input */
    SYSTEMSTRING_Handle string_value;   /*!< @brief Supply this if option expects string input */
}REF_API_Comm_Option_value_t;

/*!
* @brief
* Info about options related to REF-HTTP communication
*/
typedef struct
{
   REF_API_COMM_OPTIONS option;    /*!< @brief Option to configure/override */
   uint32_t num_values;             /*!< @brief number of option values */
   REF_API_Comm_Option_value_t *option_value;/*!< @brief value for the option */

}REF_API_Comm_Options_t;

typedef struct ref_request_data_instance
{
    REF_API_Client_Handle             clientHdl;               /*!< @brief - Client handle assoicated with the request */
    REF_API_Request_Config_Params_t   req_config_params;       /*!< @brief - Request config params for a specific request */
    REF_API_Request_Handle            request_handle;          /*!< @brief - Request handle corresponding to a request */
    HTTP_API_Handle_t                  *httpSessionHdl;         /*!< @brief - HTTP session handle associated to the request - for sending the request and receiving the response */
    REF_API_Extended_Error_Response_t *ExtndErrorInfo;         /*!< @brief - Holds detailed error information in-case of error while servicing the request */
    uint32_t                            numCommOptions;         /*!< @brief - Number of communication options - total elements in commOptions struct */
    REF_API_Comm_Options_t             *commOptions;           /*!< @brief - Holds HTTP communication related settings information */
    REF_STATEMACHINE                   state;                  /*!< @brief - Holds detailed state information while servicing the request */
    void                                *rootNode;              /*!< @brief - the root node of request payload. */
}REF_Request_Data_Instance;

/*enable this to print all allocs and frees */
/*#define REF_MEM_DBG */
#ifdef REF_MEM_DBG/*Enable this macro for memory leak debugging */

void * myRealloc(char *ptr, uint32_t newsize, char *funcName, int lnNum );
void * myRefMalloc(uint32_t size, char *funcName, int lnNum );
void myFree(char *ptr, char *funcName, int lnNum );

#define REF_MALLOC(size)           myRefMalloc(size, __FUNCTION__, __LINE__)
#define REF_FREE(ptr)              myFree(ptr, __FUNCTION__,__LINE__)
#define REF_REALLOC(ptr, newsize)  myRealloc(ptr, newsize, __FUNCTION__, __LINE__);

#else

void * myRefMalloc(uint32_t size);

#define REF_MALLOC(size) myRefMalloc(size)
#define REF_FREE(ptr)              (void)MEMMAN_API_FreeStaticP(refMemPoolHandle, (ptr))
#define REF_REALLOC(ptr, newsize)  MEMMAN_API_ReallocStaticP(refMemPoolHandle, (ptr), (newsize))

#endif


bool          REF_IsInitialized(void);
void          REF_IncrementInitCounter(void);
SYSTEM_STATUS REF_DecrementInitCounter( uint32_t *value );
void          REF_GetInitCounter(uint32_t *value);
SYSTEM_STATUS REF_MemoryPoolInit(void);
SYSTEM_STATUS REF_MemoryPoolDestroy(void);
SYSTEM_STATUS REF_DataStrucInit(void);
SYSTEM_STATUS REF_DataStrucTerm(void);
SYSTEM_STATUS REF_HandleInit(void);
SYSTEM_STATUS REF_HandleTerm(void);
SYSTEM_STATUS REF_HandleCreate(void *object, SYSTEMUTIL_HDL_Handle_t *handle);
SYSTEM_STATUS REF_HandleDestroy(SYSTEMUTIL_HDL_Handle_t handle);
SYSTEM_STATUS REF_ListCreate(SYSTEMUTIL_DLIST_List_t *listHdl, SYSTEMUTIL_DLIST_Count_t listSize);
SYSTEM_STATUS REF_ListDestroy(SYSTEMUTIL_DLIST_List_t listHdl);
SYSTEM_STATUS REF_HandleInitFailure(REF_INIT_Failures_t initFailure);
SYSTEM_STATUS REF_CreateRequestHandle(REF_API_Client_Handle client_handle, REF_API_Request_Handle *request_handle);
SYSTEM_STATUS REF_ConfigureRequest(REF_API_Request_Handle request_handle, void *configPropValue);
SYSTEM_STATUS REF_DestroyRequest(REF_API_Request_Handle request_handle);
SYSTEM_STATUS REF_GetRequestInfo(REF_API_Request_Handle request_handle, REF_Request_Data_Instance **request_data_info);
SYSTEM_STATUS REF_GetReqState(REF_API_Request_Handle request_handle, REF_STATE *stateVariable);
SYSTEM_STATUS REF_SetReqState(REF_API_Request_Handle request_handle, REF_STATE stateVariable);
SYSTEM_STATUS REF_getReqhttpSessionHdl(REF_API_Request_Handle request_handle, HTTP_API_Handle_t **phttpSessionHdl);
SYSTEM_STATUS REF_setReqhttpSessionHdl(REF_API_Request_Handle request_handle, const void *phttpSessionHdl);
void REF_InitializeRequestInfo(REF_Request_Data_Instance *request_data_instance);
SYSTEM_STATUS REF_UpdateRequestInfo(REF_API_Request_Handle request_handle, const REF_Request_Data_Instance *request_data_instance);
SYSTEM_STATUS REF_GetRequestInfo(REF_API_Request_Handle request_handle, REF_Request_Data_Instance **request_data_info);
SYSTEM_STATUS REF_FrameHttpHostEntityHeader(uint8_t *hostHeaderValue, HTTP_API_Slist_t **headerList);
SYSTEM_STATUS REF_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string);
SYSTEM_STATUS REF_GetCommOptionHostHeaderValue(uint32_t numCommOptions, const REF_API_Comm_Options_t *commOptions, SYSTEMSTRING_Handle *value);
SYSTEM_STATUS REF_SetCommunicationParams(REF_API_Request_Handle request_handle, uint32_t num_options, const REF_API_Comm_Options_t *options);
SYSTEM_STATUS REF_GetRequestHandleByHttpHandle(HTTP_API_Handle_t *httpSessionHdl, REF_API_Request_Handle *lReqHdl);
SYSTEM_STATUS REF_ResetRequestHttpHandle(REF_API_Request_Handle request_handle, const HTTP_API_Handle_t *httpSessionHdl);
SYSTEM_STATUS REF_Set_ExtndInternalError(REF_Request_Data_Instance *pReqInfo, SYSTEM_STATUS refStatus);
SYSTEM_STATUS REF_Set_ExtndComunicationError(REF_Request_Data_Instance *pReqInfo, SYSTEM_STATUS httpStatus);
SYSTEM_STATUS REF_Set_ExtndServerError(REF_Request_Data_Instance *pReqInfo, SYSTEM_STATUS httpStatus, uint32_t httpCode, REF_API_Error_Response_t *errPayload);
SYSTEM_STATUS REF_Free_ExtndErrorInfo(REF_API_Extended_Error_Response_t *errResp);
SYSTEM_STATUS REF_Get_ExtendedErrorInfo(REF_API_Request_Handle requestHndl, REF_API_Extended_Error_Response_t *extndErrInfo);
int32_t REF_RequestListCompareHttpSessionHdl(const void *node, const void * value);

#endif /* _REF_CLIENT_INTERNAL_H_ */
