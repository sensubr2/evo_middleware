/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : REF Client
*  File Name        : ref_client_internal.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#ifdef IP_REF_SI_CLIENT

#include <stdio.h>
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <systemalarm.h>
#include <system_common.h>
#include <systemconfig.h>
#include <systemconfig_common.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <systemutil_json.h>
#include <http_api.h>
#include <http_api_async.h>

#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ref_client_http_comm.h"
#include "ref_client_registration.h"

SYSTEMUTIL_THR_Mutex_t g_refMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static SYSTEMUTIL_THR_Mutex_t g_ref_requestMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
MEMMAN_API_MemoryPoolHandle     *refMemPoolHandle;
SYSTEMUTIL_CTX_Context          refSysUtilCtx;
SYSTEMUTIL_HDL_ClientID_t       refClientId;
static uint32_t         refInitCounter     = 0U;
static SYSTEMUTIL_DLIST_List_t f_ref_requestList = NULL;

static void* REF_CtxMalloc(uint32_t size);
static SYSTEM_STATUS REF_CtxFree(void *ptr);
static int REF_CtxPrintMsg(char *msg);
static int REF_CtxPrintError(char *msg);
static int32_t REF_RequestListCompareRequestHdl(const void *node, const void *value);
static SYSTEM_STATUS REF_GetRequestDataInstance(REF_API_Request_Handle request_handle, REF_Request_Data_Instance **lReqDataInstance);
static SYSTEM_STATUS REF_DeleteRequestInfo(REF_Request_Data_Instance *pRefReqDataInstance);
static SYSTEM_STATUS REF_CopyCommunicationParam(REF_API_Comm_Options_t *to, const REF_API_Comm_Options_t *from);
static SYSTEM_STATUS REF_ClearCommunicationParams(uint32_t numCommOptions, REF_API_Comm_Options_t *commOptions);

#ifdef REF_MEM_DBG
void * myRefMalloc(uint32_t size, char *funcName, int lnNum )
#else
void * myRefMalloc(uint32_t size)
#endif
{
#ifdef REF_MEM_DBG
    REF_FN_ENTRY("");
#endif
    char *ptr = NULL;
    ptr = MEMMAN_API_AllocStaticP(refMemPoolHandle, size);
    if (ptr != NULL)
    {
        (void)memset(ptr, 0, (size_t)size);
    }
#ifdef REF_MEM_DBG
    REF_LOG_INFO(("memanalysis Malloc  ptr - 0x%x  size  %d funcName - %s lnNum -%d\n", ptr, size, funcName, lnNum));
#endif
    return ptr;
}

#ifdef REF_MEM_DBG

void* myRealloc(char *ptr, uint32_t newsize, char *funcName, int lnNum )
{
    REF_FN_ENTRY("");
    char *ptrNew = MEMMAN_API_ReallocStaticP(refMemPoolHandle, (ptr), (newsize));
    REF_LOG_INFO(("memanalysis Free  ptr - 0x%x  funcName - %s lnNum -%d\n", ptr, funcName,lnNum));
    REF_LOG_INFO(("memanalysis Malloc  ptr - 0x%x  size - %d funcName - %s lnNum -%d\n", ptrNew, newsize, funcName, lnNum));
    return ptrNew;
}

void myFree(char *ptr, char *funcName, int lnNum )
{
    REF_FN_ENTRY("");
    REF_LOG_INFO(("memanalysis Free  ptr - 0x%x  funcName - %s lnNum -%d\n", ptr, funcName, lnNum));
    MEMMAN_API_FreeStaticP(refMemPoolHandle, (ptr));
}

#endif

bool REF_IsInitialized(void)
{
    bool ret_val = false;

    REF_FN_ENTRY("REF_IsInitialized");

    if (SYSTEMUTIL_THR_MutexLock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock g_refMutex"));
    }
    else
    {

        if(refInitCounter > 0U)
        {
            ret_val = true;
        }
        else
        {
            ret_val = false;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    REF_FN_EXIT(ret_val);

    return ret_val;
}


void REF_IncrementInitCounter(void)
{

    REF_FN_ENTRY("REF_IncrementInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock g_refMutex"));
    }
    else
    {
        if( REF_MAX_INT > refInitCounter)
        {
            refInitCounter++;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    REF_FN_EXIT(0);
}

void REF_GetInitCounter(uint32_t *value)
{
    REF_FN_ENTRY("REF_GetInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock g_refMutex"));
    }
    else
    {
        *value = refInitCounter;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    REF_FN_EXIT(0);
}

SYSTEM_STATUS REF_DecrementInitCounter( uint32_t *value )
{

    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_DecrementInitCounter");

    if (SYSTEMUTIL_THR_MutexLock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock g_refMutex"));
    }
    else
    {
        if( refInitCounter > 0 )
        {
            refInitCounter--;
            lStatus = REF_API_STATUS_OK;
        }

        *value =  refInitCounter;

        if(SYSTEMUTIL_THR_MutexUnlock(&g_refMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to Unlock mutex"));
        }
    }

    REF_FN_EXIT(0);

    return lStatus;
}

SYSTEM_STATUS REF_MemoryPoolInit(void)
{
    uint8_t                 poolName[MEMMAN_API_MAX_POOL_NAME_LEN] = "";
    uint32_t                poolNameLen = MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t                poolSize = 0U, poolFlags = 0U;
    SYSTEMCONFIG_HANDLE     configHandle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS           status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_MemoryPoolInit");

    if (SYSTEMCONFIG_OpenFile(REF_CONFIG_FILENAME, &configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot open config file"));
    }
    else if (SYSTEMCONFIG_GetStringValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_NAME", &poolNameLen, (char *)poolName) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot read pool name"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_SIZE", &poolSize) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot read pool size"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_FLAGS", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot read pool flags"));
    }
    else if (SYSTEMCONFIG_CloseFile(configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        REF_LOG_FATAL(("Cannot close config file"));
    }
    else
    {
        status = MEMMAN_API_MemoryPoolCreateP(&refMemPoolHandle,
                                              (char *)poolName,
                                              poolFlags,
                                              NULL,
                                              poolSize,
                                              MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                              0U);
        if ((status != MEMMAN_API_STATUS_OK) && (status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            status = REF_API_STATUS_FAILED;
        }
        else
        {
            REF_LOG_INFO(("Memory pool successfully initialized poolSize = %u, refMemPoolHandle = %0x", poolSize, refMemPoolHandle));
            status = REF_API_STATUS_OK;
        }
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_MemoryPoolDestroy(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_MemoryPoolDestroy");

    if (MEMMAN_API_MemoryPoolDestroyP(refMemPoolHandle) != MEMMAN_API_STATUS_OK)
    {
        REF_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed"));
    }
    else
    {
        REF_LOG_INFO(("Memory pool successfully destroyed"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_DataStrucInit(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_DataStrucInit");

    if (SYSTEMUTIL_CTX_ContextCreate(&refSysUtilCtx,
                                     REF_CtxMalloc,
                                     REF_CtxFree,
                                     REF_CtxPrintMsg,
                                     REF_CtxPrintError) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to initialise context"));
    }
    else if (REF_ClientHandleInit() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ClientHandleInit failed"));
    }
    else if (REF_ClientListCreate() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ClientListInit failed"));
    }
    else
    {
        REF_LOG_INFO(("Data structures successfully initialized"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_DataStrucTerm(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_DataStrucTerm");

    if (REF_ClientListDestroy() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ClientListDestroy failed"));
    }
    else if (REF_ClientHandleTerm() != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_ClientHandleTerm failed"));
    }
    else if (SYSTEMUTIL_CTX_ContextDestroy(refSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed"));
    }
    else
    {
        REF_LOG_INFO(("Data structures successfully destroyed"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_HandleInit(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HandleInit");

    if(SYSTEMUTIL_HDL_Init() != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_HDL_Init failed"));
    }
    else if(SYSTEMUTIL_HDL_CreateClient(&refClientId, refSysUtilCtx) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_HDL_CreateClient failed"));
    }
    else
    {
        REF_LOG_INFO(("Handle successfully initialized"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_HandleTerm(void)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HandleTerm");

    if(SYSTEMUTIL_HDL_DestroyClient(refClientId) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_HDL_DestroyClient failed"));
    }
    else if(SYSTEMUTIL_HDL_Term() != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_HDL_Term failed"));
    }
    else
    {
        REF_LOG_INFO(("Handle successfully terminated"));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_HandleCreate(void *object, SYSTEMUTIL_HDL_Handle_t *handle)
{
    SYSTEM_STATUS               status  = REF_API_STATUS_FAILED;
    SYSTEMUTIL_HDL_Handle_t     lHandle = SYSTEMUTIL_INVALID_HANDLE;

    REF_FN_ENTRY("REF_HandleCreate");

    if(SYSTEMUTIL_HDL_Create(refClientId, object, &lHandle) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_HDL_Create failed"));
    }
    else
    {
        *handle = lHandle;
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_HandleDestroy(SYSTEMUTIL_HDL_Handle_t handle)
{
    SYSTEM_STATUS               status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HandleDestroy");

    if(SYSTEMUTIL_HDL_Destroy(handle) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_HDL_Create failed"));
    }
    else
    {
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_ListCreate(SYSTEMUTIL_DLIST_List_t *listHdl, SYSTEMUTIL_DLIST_Count_t listSize)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ListCreate");

    if (SYSTEMUTIL_DLIST_Init() != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Init failed"));
    }
    else if (SYSTEMUTIL_DLIST_Create(listHdl, refSysUtilCtx, listSize) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed"));
    }
    else
    {
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_ListDestroy(SYSTEMUTIL_DLIST_List_t listHdl)
{
    SYSTEM_STATUS   status      = REF_API_STATUS_FAILED;
    bool            listEmpty   = false;

    REF_FN_ENTRY("REF_ListDestroy");

    if (SYSTEMUTIL_DLIST_IsEmpty(listHdl, &listEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (listEmpty == true)
        {
            if (SYSTEMUTIL_DLIST_Destroy(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
            }
            else
            {
                status = REF_API_STATUS_OK;
            }
        }
        else
        {
            if (SYSTEMUTIL_DLIST_DestroyNodes(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_DestroyNodes failed"));
            }
            else if (SYSTEMUTIL_DLIST_Destroy(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
            }
            else
            {
                status = REF_API_STATUS_OK;
            }
        }
    }

    REF_FN_EXIT(status);
    return status;
}


static void* REF_CtxMalloc(uint32_t size)
{
    return REF_MALLOC(size);
}

static SYSTEM_STATUS REF_CtxFree(void *ptr)
{
    REF_FREE(ptr);
    ptr = NULL;
    return REF_API_STATUS_OK;
}

static int REF_CtxPrintMsg(char *msg)
{
    REF_FN_ENTRY("REF_ThreadPrintMsg");

    /* Stops lint complaining about const */
    msg = msg;

    REF_LOG_ERROR(("%s", msg));
    REF_FN_EXIT(0);
    return 0;
}

static int REF_CtxPrintError(char *msg)
{
    REF_FN_ENTRY("REF_ThreadPrintError");

    /* Stops lint complaining about const */
    msg = msg;

    REF_LOG_ERROR(("%s", msg));
    REF_FN_EXIT(0);
    return 0;
}

SYSTEM_STATUS REF_HandleInitFailure(REF_INIT_Failures_t initFailure)
{
    SYSTEM_STATUS   lStatus = REF_API_STATUS_OK;

    REF_FN_ENTRY("REF_HandleInitFailure");

    switch (initFailure)
    {
        case REF_COMMUNICATION_INIT_FAILURE:
            if (REF_DataStrucTerm() != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_DataStrucTerm failed"));
                lStatus = REF_API_STATUS_FAILED;
            }

        case REF_DATASTRUCTURE_INIT_FAILURE:
            if (REF_MemoryPoolDestroy() != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_MemoryPoolDestroy failed"));
                lStatus = REF_API_STATUS_FAILED;
            }

        case REF_MEMORYPOOL_INIT_FAILURE:
            if (SYSTEMLOCATOR_Term() != SYSTEMLOCATOR_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMLOCATOR_Term failed"));
                lStatus = REF_API_STATUS_FAILED;
            }

        case REF_SYSTEMLOCATOR_INIT_FAILURE:
            if (SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMSTRING_Term failed"));
                lStatus = REF_API_STATUS_FAILED;
            }

        case REF_SYSTEMSTRING_INIT_FAILURE:
            if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
            {
                REF_LOG_ERROR(("MEMMAN_API_Term failed"));
                lStatus = REF_API_STATUS_FAILED;
            }

        case REF_MEMMAN_INIT_FAILURE:
            if (DIAG_LOG_UnregisterTraceSegment(refDiagSegId) != DIAG_LOG_STATUS_SUCCESS)
            {
                REF_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed"));
                lStatus = REF_API_STATUS_FAILED;
            }

        case REF_DIAG_REGISTER_FAILURE:
            if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
            {
                REF_LOG_ERROR(("DIAG_LOG_Term failed"));
                lStatus = REF_API_STATUS_FAILED;
            }
            break;

        default:
            REF_LOG_ERROR(("Failure condition not handled"));
            lStatus = REF_API_STATUS_INVALID_PARAMETER;
            break;
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_CreateRequestHandle(REF_API_Client_Handle client_handle,
                                             REF_API_Request_Handle *request_handle)
{
    SYSTEM_STATUS                   lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance      *requestDataInstance;
    SYSTEMUTIL_DLIST_ListNode_t     lNode     = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_STATE                      previous_state = REF_STATE_INVALID;

    REF_FN_ENTRY("REF_CreateRequestHandle");

    do
    {
        requestDataInstance = (REF_Request_Data_Instance *)REF_MALLOC(sizeof(REF_Request_Data_Instance));
        if(requestDataInstance == NULL)
        {
            REF_LOG_ERROR(("REF_MALLOC failed for requestDataInstance"));
            lStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        if (NULL == f_ref_requestList)
        {
            if (REF_ListCreate(&f_ref_requestList, REF_MAX_REQUESTS) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_ListCreate failed"));
            }
        }

        REF_InitializeRequestInfo(requestDataInstance);
        requestDataInstance->clientHdl = client_handle;

        if(REF_HandleCreate(requestDataInstance, &(requestDataInstance->request_handle)) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("REF_HandleCreate failed"));
            REF_FREE(requestDataInstance);
            requestDataInstance = NULL;
            break;
        }

        if(SYSTEMUTIL_DLIST_NodeCreate(&lNode, refSysUtilCtx, requestDataInstance) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
            REF_HandleDestroy(requestDataInstance->request_handle);
            REF_FREE(requestDataInstance);
            requestDataInstance = NULL;
            break;
        }

        if(SYSTEMUTIL_DLIST_Append(f_ref_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
            REF_HandleDestroy(requestDataInstance->request_handle);
            REF_FREE(requestDataInstance);
            requestDataInstance = NULL;
            if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
            }
            break;
        }

        if(REF_API_STATUS_OK == attempt_to_state_Change(requestDataInstance->request_handle,
                                                         NULL,
                                                         REF_EVENT_CREATE,
                                                         &previous_state))
        {
#ifdef REF_REQ_RESP_DBG
            if(client_handle != 0U)/*excluding REF self queries*/
            {
                REF_LOG_MIL(("MEMDBG:CRTREQ: %0x %s", requestDataInstance->request_handle, REF_GetClientName(client_handle)));
            }
#endif

            *request_handle = requestDataInstance->request_handle;
            lStatus = REF_API_STATUS_OK;
        }
     }while(0);

    REF_FN_EXIT(lStatus);
    return lStatus;
}

static int32_t REF_RequestListCompareRequestHdl(const void *node, const void *value)
{
    int32_t                    returnVal           = 1;
    REF_API_Request_Handle    *requestHandle      = NULL;
    REF_Request_Data_Instance *lReqDataInstance   = NULL;

    REF_FN_ENTRY("REF_RequestListCompareRequestHdl");

    lReqDataInstance      = (REF_Request_Data_Instance *)node;
    requestHandle = (REF_API_Request_Handle *)value;
    if (lReqDataInstance->request_handle == *requestHandle)
    {
        returnVal = 0;
    }

    REF_FN_EXIT(returnVal);
    return returnVal;

}

static SYSTEM_STATUS REF_GetRequestDataInstance(REF_API_Request_Handle request_handle, REF_Request_Data_Instance **lReqDataInstance)
{
    SYSTEM_STATUS                   lStatus = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    REF_FN_ENTRY("REF_GetRequestDataInstance");

    if((lNode = SYSTEMUTIL_DLIST_Find(f_ref_requestList, (const void *)&request_handle, REF_RequestListCompareRequestHdl))
                              == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {

        if ((*lReqDataInstance = (REF_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            lStatus = REF_API_STATUS_OK;
        }
    }


    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_ConfigureRequest(REF_API_Request_Handle request_handle,
                                         void *configPropValue)
{
    SYSTEM_STATUS                   lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance       *refReqDataInstance;
    REF_STATE previous_state = REF_STATE_INVALID;

    REF_FN_ENTRY("REF_ConfigureRequest");

    /*Request is in progress of parsing and trying to reset the filters
      So, locking and making things to wait till response thread is done */
    if( REF_API_STATUS_OK != attempt_to_state_Change(request_handle,
                                                      NULL,
                                                      REF_EVENT_CREATE,
                                                      &previous_state))
    {
        lStatus = REF_API_STATUS_FAILED;
        REF_LOG_ERROR(("attempt_to_state_Change FAILED"));
    }
    else
    {
        if((lStatus = REF_GetRequestDataInstance(request_handle, &refReqDataInstance)) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("Node not found"));
            return lStatus;
        }

        memcpy(&(refReqDataInstance->req_config_params), configPropValue, sizeof(REF_API_Request_Config_Params_t));
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_GetReqState(REF_API_Request_Handle request_handle, REF_STATE *stateVariable)
{

    SYSTEM_STATUS                   lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance *lReqDataInstance = NULL;

    REF_FN_ENTRY("REF_GetReqState");

    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {

        if(REF_API_STATUS_OK != REF_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            REF_LOG_ERROR(("REF_GetRequestDataInstance is failed"));
        }
        else
        {
            *stateVariable = lReqDataInstance->state.stateVariable;
            lStatus = REF_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to unlock mutex"));
        }
    }
    REF_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS REF_SetReqState(REF_API_Request_Handle request_handle, REF_STATE stateVariable)
{

    SYSTEM_STATUS                   lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance *lReqDataInstance = NULL;

    REF_FN_ENTRY("REF_SetReqState");
    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {

        if(REF_API_STATUS_OK != REF_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            REF_LOG_ERROR(("REF_GetRequestDataInstance is failed"));
        }
        else
        {
            lReqDataInstance->state.stateVariable = stateVariable;
            lStatus = REF_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to unlock mutex"));
        }
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_getReqhttpSessionHdl(REF_API_Request_Handle request_handle, HTTP_API_Handle_t **phttpSessionHdl)
{
    SYSTEM_STATUS                   lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance *lReqDataInstance = NULL;

    REF_FN_ENTRY("REF_getReqhttpSessionHdl");

    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        if(REF_API_STATUS_OK != REF_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            REF_LOG_ERROR(("REF_GetRequestDataInstance is failed"));
        }
        else
        {
            *phttpSessionHdl = lReqDataInstance->httpSessionHdl;
            lStatus = REF_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to lock mutex"));
        }

    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS REF_setReqhttpSessionHdl(REF_API_Request_Handle request_handle, const void *phttpSessionHdl)
{
    SYSTEM_STATUS                   lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance *lReqDataInstance = NULL;
    HTTP_API_Handle_t *lHttpSessionHdl = NULL;

    REF_FN_ENTRY("REF_setReqhttpSessionHdl");

    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        lHttpSessionHdl = (HTTP_API_Handle_t *)phttpSessionHdl;

        if(REF_API_STATUS_OK != REF_GetRequestDataInstance(request_handle,&lReqDataInstance))
        {
            REF_LOG_ERROR(("REF_GetRequestDataInstance is failed"));
        }
        else
        {
            lReqDataInstance->httpSessionHdl = lHttpSessionHdl;
            lStatus = REF_API_STATUS_OK;
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to lock mutex"));
        }

    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_FrameHttpHostEntityHeader(uint8_t *hostHeaderValue,
                                             HTTP_API_Slist_t **headerList)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    uint32_t valueLen = 0U;
    uint32_t bufferLen = 0U;
    uint8_t *buffer = NULL;

    REF_FN_ENTRY("REF_FrameHttpHostEntityHeader");

     valueLen = ((NULL == hostHeaderValue) ? 0U :
                                             strlen((const char *)hostHeaderValue));

    if(0U != valueLen)
    {
        /* extra 6bytes for "HOST:<space>" string, 1byte for NULL */
        bufferLen = (valueLen + REF_HOST_SERVER_START_STRING_LEN + 1U);
        buffer = (uint8_t *)REF_MALLOC(bufferLen);
        if(NULL != buffer)
        {
            memset((void *)buffer, 0x0, bufferLen);
            snprintf((char *)buffer, bufferLen, "%s%s", REF_HOST_SERVER_START_STRING, hostHeaderValue);

            /** When a valid string is passed with NULL node, this function
             * creates new linked-list and returns the address of first node.
             *
             * If a valid node is passed as input, this function adds the string
             * to end of linked-list and returns the address of first node.
             */
            *headerList = HTTP_API_SlistAppend(*headerList, (const char *)buffer);

            retStatus = ((NULL != *headerList) ? REF_API_STATUS_OK : REF_API_STATUS_FAILED);

            REF_FREE(buffer);
            buffer = NULL;
        }
        else
        {
            REF_LOG_ERROR(("REF_MALLOC failed"));
            retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        REF_LOG_ERROR(("Invalid parameter passed"));
        retStatus = REF_API_STATUS_INVALID_PARAMETER;
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}

SYSTEM_STATUS REF_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string)
{
    SYSTEM_STATUS   lStatus         = REF_API_STATUS_FAILED;
    uint32_t        lBytelength     = 0U, lActualLength = 0U;
    uint8_t         *lStr           = NULL;

    REF_FN_ENTRY("REF_GetStringFromHandle");

    if (SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &lBytelength) != SYSTEMSTRING_STATUS_OK)
    {
        REF_LOG_WARN(("SYSTEMSTRING_GetByteLength failed"));
    }
    else if ((lStr = (uint8_t*)REF_MALLOC(lBytelength + 1U)) == NULL)
    {
        REF_LOG_ERROR(("REF_MALLOC failed size = %d", (lBytelength + 1U)));
    }
    else if(0U != lBytelength)
    {
        if (SYSTEMSTRING_GetBytes(hdl, SYSTEMSTRING_ENCODING_UTF8, lBytelength, &lActualLength, lStr) != SYSTEMSTRING_STATUS_OK)
        {
            REF_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
            REF_FREE(lStr);
            lStr = NULL;
        }
        else
        {
            lStatus = REF_API_STATUS_OK;
        }
    }
    else
    {
        lStatus = REF_API_STATUS_OK;
    }

    if((REF_API_STATUS_OK == lStatus) && (NULL  != lStr))
    {
        *(lStr + lActualLength) = (uint8_t)'\0';
        *string = lStr;
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_GetCommOptionHostHeaderValue(uint32_t numCommOptions,
                                                    const REF_API_Comm_Options_t *commOptions,
                                                    SYSTEMSTRING_Handle *value)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    uint32_t indx = 0U;

    REF_FN_ENTRY("REF_GetCommOptionHostHeaderValue");

    if((0U != numCommOptions) && (NULL != commOptions))
    {
        /* find the entry to host header option */
        for(indx = 0U; indx < numCommOptions; indx++)
        {
            if(REF_API_COMM_S_HTTP_REQ_HOST_HEADER == commOptions[indx].option)
            {
                if((NULL != commOptions[indx].option_value) && (0U != commOptions[indx].num_values))
                {
                    *value = commOptions[indx].option_value[0].string_value;
                    retStatus = REF_API_STATUS_OK;
                    REF_LOG_INFO(("Host entity header value system-string hndl = 0x%X", *value));
                }
                break;
            }
        }
    }
    else
    {
        retStatus = REF_API_STATUS_INVALID_PARAMETER;
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS REF_ClearCommunicationParams(uint32_t numCommOptions,
                                                       REF_API_Comm_Options_t *commOptions)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    uint32_t indx = 0U;

    REF_FN_ENTRY("REF_ClearCommunicationParams");

    if((0U != numCommOptions) && (NULL != commOptions))
    {
        for(indx = 0U; indx < numCommOptions; indx++)
        {
            if((0U != commOptions[indx].num_values) && (NULL != commOptions[indx].option_value))
            {
                /* free-ing the option values */
                switch(commOptions[indx].option)
                {
                    case REF_API_COMM_S_HTTP_REQ_HOST_HEADER:
                    {
                        /** Since we would have copied only one value during REF_CopyCommunicationParam
                         * we are freeing/destroying only first system-string value.
                         */
                        (void)SYSTEMSTRING_Destroy(commOptions[indx].option_value[0].string_value);
                        commOptions[indx].option_value[0].string_value = SYSTEMSTRING_NULL_HANDLE;
                    }
                    break;

                    default:
                    {
                        REF_LOG_ERROR(("Invalid/Un-handled communication option"));
                    }
                    break;
                }

                REF_FREE(commOptions[indx].option_value);
                commOptions[indx].option_value = NULL;
                commOptions[indx].num_values = 0U;
            }
        }

        retStatus = REF_API_STATUS_OK;
    }
    else
    {
        REF_LOG_ERROR(("Invalid parameters passed"));
        retStatus = REF_API_STATUS_INVALID_PARAMETER;
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


static SYSTEM_STATUS REF_CopyCommunicationParam(REF_API_Comm_Options_t *to,
                                                     const REF_API_Comm_Options_t *from)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    SYSTEM_STATUS status;
    uint32_t allocSize = 0U;
    REF_API_Comm_Option_value_t *tempPtr = NULL;

    REF_FN_ENTRY("REF_CopyCommunicationParam");

    if((0U != from->num_values) && (NULL != from->option_value))
    {
        allocSize = ((from->num_values) * sizeof(REF_API_Comm_Option_value_t));
        tempPtr = (REF_API_Comm_Option_value_t *)REF_MALLOC(allocSize);

        if(NULL != tempPtr)
        {
            memset((void *)tempPtr, 0x0, allocSize);

            /* copy the option values */
            switch(from->option)
            {
                case REF_API_COMM_S_HTTP_REQ_HOST_HEADER:
                {
                    /* copying only first value as this option expects single input */
                    status = SYSTEMSTRING_Clone(from->option_value[0].string_value,
                                                &(tempPtr[0].string_value));

                    if(SYSTEMSTRING_STATUS_OK != status)
                    {
                        REF_LOG_ERROR(("SYSTEMSTRING_Clone failed with status = 0x%X", status));
                        retStatus = REF_API_STATUS_FAILED;
                    }
                    else
                    {
                        retStatus = REF_API_STATUS_OK;
                    }
                }
                break;

                default:
                {
                    retStatus = REF_API_STATUS_FAILED;
                    REF_LOG_ERROR(("Invalid/Unhandled communication option set"));
                }
                break;
            }

            /* initiate clean-up in failure case */
            if(REF_API_STATUS_OK != retStatus)
            {
                REF_FREE(tempPtr);
                tempPtr = NULL;
            }
            else
            {
                to->option = from->option;
                to->num_values = from->num_values;
                to->option_value = tempPtr;
            }
        }
        else
        {
            REF_LOG_ERROR(("REF Memory allocation request failed"));
            retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        REF_LOG_ERROR(("Invalid parameters passed"));
        retStatus = REF_API_STATUS_INVALID_PARAMETER;
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS REF_SetCommunicationParams(REF_API_Request_Handle request_handle,
                                              uint32_t num_options,
                                              const REF_API_Comm_Options_t *options)
{
    REF_Request_Data_Instance *pRefReqDataInstance = NULL;
    REF_API_Comm_Options_t *tempPtr = NULL;
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    uint32_t indx = 0U;
    uint32_t allocSize = 0U;
    uint32_t numCopied = 0U;

    REF_FN_ENTRY("REF_SetCommunicationParams");

    /* get the reference to request node */
    retStatus = REF_GetRequestDataInstance(request_handle,
                                                &pRefReqDataInstance);

    if(REF_API_STATUS_OK == retStatus)
    {
        /* allocate the memory for holding the options */
        allocSize = (num_options * sizeof(REF_API_Comm_Options_t));
        tempPtr = (REF_API_Comm_Options_t *)REF_MALLOC(allocSize);

        if(NULL != tempPtr)
        {
            memset((void *)tempPtr, 0x0, allocSize);

            /* copy the options passed */
            for(indx = 0U; indx < num_options; indx++)
            {
                retStatus = REF_CopyCommunicationParam(&(tempPtr[indx]),
                                                            &(options[indx]));

                if(REF_API_STATUS_OK != retStatus)
                {
                    REF_LOG_ERROR(("REF_CopyCommunicationParam returned status = 0x%X", retStatus));
                    break;
                }
                numCopied++;    /* copied succesfully */
            }

            /* initiate clean-up incase of failure */
            if(numCopied == num_options)
            {
                pRefReqDataInstance->numCommOptions = num_options;
                pRefReqDataInstance->commOptions = tempPtr;
            }
            else
            {
                REF_ClearCommunicationParams(numCopied, tempPtr);
                REF_FREE(tempPtr);
                tempPtr = NULL;
            }
        }
        else
        {
            REF_LOG_ERROR(("REF Memory allocation request failed"));
            retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    else
    {
        REF_LOG_ERROR(("request node not found"));
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


void REF_InitializeRequestInfo(REF_Request_Data_Instance *request_data_instance)
{
    REF_FN_ENTRY("REF_InitializeRequestInfo");

    request_data_instance->req_config_params.reqId = REF_API_RETRIEVAL_TYPE_UNDEF;
    request_data_instance->req_config_params.callback = NULL;
    request_data_instance->req_config_params.user_tag = 0U;
    request_data_instance->request_handle = 0U;
    request_data_instance->httpSessionHdl = NULL;
    request_data_instance->ExtndErrorInfo = NULL;
    request_data_instance->numCommOptions = 0U;
    request_data_instance->commOptions = NULL;
    request_data_instance->state.stateVariable = REF_STATE_READY;
    request_data_instance->rootNode = NULL;

    REF_FN_EXIT(0);
    return;
}

SYSTEM_STATUS REF_UpdateRequestInfo(REF_API_Request_Handle request_handle,
                                         const REF_Request_Data_Instance *request_data_instance)
{
    SYSTEM_STATUS               lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance  *pRefReqDataInstance;

    REF_FN_ENTRY("REF_UpdateRequestInfo");

    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) == SYSTEMUTIL_STATUS_OK)
    {
        if(REF_GetRequestDataInstance(request_handle, &pRefReqDataInstance) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("Node not found"));
        }
        else
        {
            if(request_data_instance->rootNode != NULL)
            {
                pRefReqDataInstance->rootNode = request_data_instance->rootNode;
            }

            pRefReqDataInstance->httpSessionHdl = request_data_instance->httpSessionHdl;
            if(lStatus != REF_API_STATUS_MEMORY_UNAVAILABLE)
            {
                lStatus = REF_API_STATUS_OK;
            }
        }
        if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to unlock mutex"));
        }
    }
    else
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_GetRequestInfo(REF_API_Request_Handle request_handle,
                                      REF_Request_Data_Instance **request_data_info)
{
    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_GetRequestInfo");

    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }

    if((lStatus = REF_GetRequestDataInstance(request_handle, request_data_info)) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("Node not found"));
    }

    if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to unlock mutex"));
    }

    return lStatus;
}


static SYSTEM_STATUS REF_DeleteRequestInfo(REF_Request_Data_Instance *pRefReqDataInstance)
{
    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_DeleteRequestInfo");

    do
    {
        /* Free the communication options if any */
        if(NULL != pRefReqDataInstance->commOptions)
        {
            (void)REF_ClearCommunicationParams(pRefReqDataInstance->numCommOptions,
                                                    pRefReqDataInstance->commOptions);

            REF_FREE(pRefReqDataInstance->commOptions);
            pRefReqDataInstance->commOptions = NULL;
            pRefReqDataInstance->numCommOptions = 0U;
        }

        /* Free the extendedErrorInfo if any */
        if(NULL != pRefReqDataInstance->ExtndErrorInfo)
        {
            (void)REF_Free_ExtndErrorInfo(pRefReqDataInstance->ExtndErrorInfo);
            pRefReqDataInstance->ExtndErrorInfo = NULL;
        }

        if(pRefReqDataInstance->rootNode != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(pRefReqDataInstance->rootNode);
        }

        lStatus = REF_API_STATUS_OK;

    }while(0);

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_DestroyRequest(REF_API_Request_Handle request_handle)
{
    SYSTEM_STATUS               lStatus = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_Request_Data_Instance  *pRefReqDataInstance;

    REF_FN_ENTRY("REF_DestroyRequest");

    do
    {
        if(REF_Request_Perfomer_Request_Cancel(request_handle) != REF_API_STATUS_OK)
        {
            /*making it info because, during normal operation this fails all the time*/
            REF_LOG_INFO(("REF_Request_Perfomer_Request_Cancel failed"));
        }

        if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to lock mutex"));
        }

        if((lNode = SYSTEMUTIL_DLIST_Find(f_ref_requestList,
                                          (const void *)&request_handle,
                                          REF_RequestListCompareRequestHdl))
                                          == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
            break;
        }

/*TO DO Add event for state transition, DESTROY_COMPLETE*/
        if((pRefReqDataInstance = (REF_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode)) == NULL)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            break;
        }

        if(REF_DeleteRequestInfo(pRefReqDataInstance) != REF_API_STATUS_OK)
        {
            REF_LOG_WARN(("REF_DeleteRequestInfo failed"));
        }

        REF_FREE(pRefReqDataInstance);
        pRefReqDataInstance = NULL;

        if(SYSTEMUTIL_DLIST_Remove(f_ref_requestList, lNode) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_WARN(("SYSTEMUTIL_DLIST_Remove failed"));
        }

        if(SYSTEMUTIL_DLIST_NodeDestroy(lNode) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_WARN(("SYSTEMUTIL_DLIST_NodeDestroy failed"));
        }

        if(REF_HandleDestroy(request_handle) != REF_API_STATUS_OK)
        {
            REF_LOG_WARN(("REF_HandleDestroy failed"));
        }


#if REF_REQ_RESP_DBG
        if(pRefReqDataInstance->clientHdl != 0U)/*excluding REF self requests*/
        {
            REF_LOG_MIL(("MEMDBG:DELREQ: %0x %s", request_handle, REF_GetClientName(pRefReqDataInstance->clientHdl)));
        }
#endif
        lStatus = REF_API_STATUS_OK;

    }while(0);

    if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to unlock mutex"));
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

int32_t REF_RequestListCompareHttpSessionHdl(const void *node,
                                                        const void * value)
{
    int32_t returnVal = 1;
    REF_Request_Data_Instance *lReqDataInstance = NULL;
    HTTP_API_Handle_t *lHttpSessionHdl = NULL;

    REF_FN_ENTRY("REF_RequestListCompareHttpSessionHdl");

    lReqDataInstance = ((REF_Request_Data_Instance *)node);
    lHttpSessionHdl = (HTTP_API_Handle_t *) value;

    if(lReqDataInstance->httpSessionHdl == lHttpSessionHdl)
    {
        returnVal = 0;
    }

    REF_FN_EXIT(returnVal);
    return returnVal;
}

SYSTEM_STATUS REF_GetRequestHandleByHttpHandle(HTTP_API_Handle_t *httpSessionHdl,
                                                    REF_API_Request_Handle *lReqHdl)
{
    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    REF_Request_Data_Instance *lReqDataInstance = NULL;

    REF_FN_ENTRY("REF_GetRequestHandleByHttpHandle");

    httpSessionHdl = httpSessionHdl; /*FOR MISRA WARNING*/

    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        lNode = SYSTEMUTIL_DLIST_Find(f_ref_requestList,
                                      (const void *)httpSessionHdl,
                                      REF_RequestListCompareHttpSessionHdl);

        if(lNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            REF_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
        }
        else
        {
            lReqDataInstance = (REF_Request_Data_Instance *)SYSTEMUTIL_DLIST_NodeGet(lNode);
            if( lReqDataInstance == NULL)
            {
                REF_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                *lReqHdl = lReqDataInstance->request_handle;
                lStatus = REF_API_STATUS_OK;
            }
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to unlock mutex"));
        }
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS REF_ResetRequestHttpHandle(REF_API_Request_Handle request_handle,
                                                const HTTP_API_Handle_t *httpSessionHdl)
{
    SYSTEM_STATUS lStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance *lReqDataInstance = NULL;

    REF_FN_ENTRY("REF_ResetRequestHttpHandle");

    if(SYSTEMUTIL_THR_MutexLock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
    {
        REF_LOG_ERROR(("Failed to lock mutex"));
    }
    else
    {
        if(REF_GetRequestDataInstance(request_handle, &lReqDataInstance) != REF_API_STATUS_FAILED)
        {
            if(lReqDataInstance->httpSessionHdl == httpSessionHdl)
            {
                lReqDataInstance->httpSessionHdl = NULL;
                lStatus = REF_API_STATUS_OK;
            }
        }
        else
        {
            REF_LOG_INFO(("couldn't find request, looks like it got deleted "));
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ref_requestMutex) != SYSTEMUTIL_STATUS_OK)
        {
            REF_LOG_ERROR(("Failed to unlock mutex"));
        }
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_Set_ExtndInternalError(REF_Request_Data_Instance *pReqInfo,
                                              SYSTEM_STATUS refStatus)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    REF_API_Extended_Error_Response_t *extndErrInfoPtr = NULL;
    REF_API_Extnd_Error_Internal_t *intErrPtr = NULL;

    REF_FN_ENTRY(("REF_Set_ExtndInternalError"));

    do
    {
        if((NULL == pReqInfo) || (REF_API_STATUS_OK == refStatus))
        {
            retStatus = REF_API_STATUS_INVALID_PARAMETER;
            REF_LOG_ERROR(("Invalid parameters passed"));
            break;
        }

        /* free the error payload if any previous to this */
        (void)REF_Free_ExtndErrorInfo(pReqInfo->ExtndErrorInfo);

        extndErrInfoPtr = (REF_API_Extended_Error_Response_t *)REF_MALLOC(sizeof(REF_API_Extended_Error_Response_t));
        intErrPtr = (REF_API_Extnd_Error_Internal_t *)REF_MALLOC(sizeof(REF_API_Extnd_Error_Internal_t));
        if((NULL == extndErrInfoPtr) || (NULL == intErrPtr))
        {
            retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
            REF_LOG_ERROR(("REF memory allocation failed"));
            break;
        }

        intErrPtr->status = refStatus;
        extndErrInfoPtr->errorGroup = REF_API_EXTND_ERROR_GROUP_INTERNAL;
        extndErrInfoPtr->extndError.intErr = intErrPtr;
        pReqInfo->ExtndErrorInfo = extndErrInfoPtr;

        REF_LOG_INFO(("Internal error, setting error status to refStatus = 0x%X", refStatus));
        retStatus = REF_API_STATUS_OK;
    }while(0);

    if(REF_API_STATUS_OK != retStatus)
    {
        if(NULL != extndErrInfoPtr)
        {
            REF_FREE(extndErrInfoPtr);
            extndErrInfoPtr = NULL;
        }

        if(NULL != intErrPtr)
        {
            REF_FREE(intErrPtr);
            intErrPtr = NULL;
        }
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS REF_Set_ExtndComunicationError(REF_Request_Data_Instance *pReqInfo,
                                                  SYSTEM_STATUS httpStatus)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    REF_API_Extended_Error_Response_t *extndErrInfoPtr = NULL;
    REF_API_Extnd_Error_Communication_t *comErrPtr = NULL;

    REF_FN_ENTRY(("REF_Set_ExtndComunicationError"));

    do
    {
        if((NULL == pReqInfo) || (HTTP_API_E_OK == httpStatus))
        {
            retStatus = REF_API_STATUS_INVALID_PARAMETER;
            REF_LOG_ERROR(("Invalid parameters passed"));
            break;
        }

        /* free the error payload if any previous to this */
        (void)REF_Free_ExtndErrorInfo(pReqInfo->ExtndErrorInfo);

        extndErrInfoPtr = (REF_API_Extended_Error_Response_t *)REF_MALLOC(sizeof(REF_API_Extended_Error_Response_t));
        comErrPtr = (REF_API_Extnd_Error_Communication_t *)REF_MALLOC(sizeof(REF_API_Extnd_Error_Communication_t));
        if((NULL == extndErrInfoPtr) || (NULL == comErrPtr))
        {
            retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
            REF_LOG_ERROR(("REF memory allocation failed"));
            break;
        }

        comErrPtr->status = httpStatus;
        extndErrInfoPtr->errorGroup = REF_API_EXTND_ERROR_GROUP_COMMUNICATION;
        extndErrInfoPtr->extndError.comErr = comErrPtr;
        pReqInfo->ExtndErrorInfo = extndErrInfoPtr;

        REF_LOG_INFO(("Communication error, setting error status to httpStatus = 0x%X", httpStatus));
        retStatus = REF_API_STATUS_OK;
    }while(0);

    if(REF_API_STATUS_OK != retStatus)
    {
        if(NULL != extndErrInfoPtr)
        {
            REF_FREE(extndErrInfoPtr);
            extndErrInfoPtr = NULL;
        }

        if(NULL != comErrPtr)
        {
            REF_FREE(comErrPtr);
            comErrPtr = NULL;
        }
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS REF_Set_ExtndServerError(REF_Request_Data_Instance *pReqInfo,
                                            SYSTEM_STATUS httpStatus,
                                            uint32_t httpCode,
                                            REF_API_Error_Response_t *errPayload)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    REF_API_Extended_Error_Response_t *extndErrInfoPtr = NULL;
    REF_API_Extnd_Error_Server_t *serverErrPtr = NULL;
    SYSTEMSTRING_Handle *descPtr = NULL;
    uint32_t numDescriptions = 0U;
    uint32_t lIndx = 0U;

    REF_FN_ENTRY(("REF_Set_ExtndServerError"));

    do
    {
        if((NULL == pReqInfo) || (HTTP_API_E_OK == httpStatus))
        {
            retStatus = REF_API_STATUS_INVALID_PARAMETER;
            REF_LOG_ERROR(("Invalid parameters passed"));
            break;
        }

        /* free the error payload if any previous to this */
        (void)REF_Free_ExtndErrorInfo(pReqInfo->ExtndErrorInfo);

        extndErrInfoPtr = (REF_API_Extended_Error_Response_t *)REF_MALLOC(sizeof(REF_API_Extended_Error_Response_t));
        serverErrPtr = (REF_API_Extnd_Error_Server_t *)REF_MALLOC(sizeof(REF_API_Extnd_Error_Server_t));
        if((NULL == extndErrInfoPtr) || (NULL == serverErrPtr))
        {
            retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
            REF_LOG_ERROR(("REF memory allocation failed"));
            break;
        }

        extndErrInfoPtr->errorGroup = REF_API_EXTND_ERROR_GROUP_SERVER;
        extndErrInfoPtr->extndError.serverErr = serverErrPtr;

        serverErrPtr->status = httpStatus;
        serverErrPtr->httpErrorCode = httpCode;
        memset(&(serverErrPtr->errorPayload), 0x0, sizeof(REF_API_Error_Response_t));

        /* if any JSON error payload returned from server */
        if(NULL != errPayload)
        {
            serverErrPtr->errorPayload.errorId = errPayload->errorId;

            if((0U != errPayload->num_of_description) && (NULL != errPayload->description))
            {
                numDescriptions = errPayload->num_of_description;
                descPtr = (SYSTEMSTRING_Handle *)REF_MALLOC(numDescriptions * sizeof(SYSTEMSTRING_Handle));

                if(NULL != descPtr)
                {
                    memset(descPtr, 0x0, (numDescriptions * sizeof(SYSTEMSTRING_Handle)));
                    for(lIndx = 0U; lIndx < numDescriptions; lIndx++)
                    {
                        SYSTEMSTRING_Clone(errPayload->description[lIndx], &(descPtr[lIndx]));
                    }
                }
                else
                {
                    numDescriptions = 0U;
                    retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                }
            }

            serverErrPtr->errorPayload.num_of_description = numDescriptions;
            serverErrPtr->errorPayload.description = descPtr;
        }

        pReqInfo->ExtndErrorInfo = extndErrInfoPtr;
        REF_LOG_INFO(("Server error, setting error status to httpStatus = 0x%X, httpCode = %u", httpStatus, httpCode));
        retStatus = REF_API_STATUS_OK;
    }while(0);

    if(REF_API_STATUS_OK != retStatus)
    {
        if(NULL != extndErrInfoPtr)
        {
            REF_FREE(extndErrInfoPtr);
            extndErrInfoPtr = NULL;
        }

        if(NULL != serverErrPtr)
        {
            REF_FREE(serverErrPtr);
            serverErrPtr = NULL;
        }
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS REF_Free_ExtndErrorInfo(REF_API_Extended_Error_Response_t *errResp)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    SYSTEMSTRING_Handle *descPtr = NULL;
    uint32_t numDescr = 0U;
    uint32_t indx = 0U;
    void *voidPtr = NULL;

    REF_FN_ENTRY("REF_Free_ExtndErrorInfo");

    if(NULL != errResp)
    {
        switch(errResp->errorGroup)
        {
            case REF_API_EXTND_ERROR_GROUP_UNDEF:
            {
                voidPtr = NULL; /* nothing to delete */
            }
            break;

            case REF_API_EXTND_ERROR_GROUP_INTERNAL:
            {
                voidPtr = (void *)errResp->extndError.intErr;
            }
            break;

            case REF_API_EXTND_ERROR_GROUP_COMMUNICATION:
            {
                voidPtr = (void *)errResp->extndError.comErr;
            }
            break;

            case REF_API_EXTND_ERROR_GROUP_SERVER:
            {
                voidPtr = (void *)errResp->extndError.serverErr;

                numDescr = errResp->extndError.serverErr->errorPayload.num_of_description;
                descPtr = errResp->extndError.serverErr->errorPayload.description;
                if((0U != numDescr) && (NULL != descPtr))
                {
                    for(indx = 0U; indx < numDescr; indx++)
                    {
                        SYSTEMSTRING_Destroy(descPtr[indx]);
                    }

                    REF_FREE(descPtr);
                    descPtr = NULL;
                }
            }
            break;
        }

        REF_FREE(errResp);
        errResp = NULL;
        retStatus = REF_API_STATUS_OK;
    }while(0);

    if(NULL != voidPtr)
    {
        REF_FREE(voidPtr);
        voidPtr = NULL;
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}


SYSTEM_STATUS REF_Get_ExtendedErrorInfo(REF_API_Request_Handle requestHndl,
                                             REF_API_Extended_Error_Response_t *extndErrInfo)
{
    SYSTEM_STATUS retStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance *pReqInfo = NULL;
    SYSTEMSTRING_Handle *descPtr = NULL;
    uint32_t numDescriptions = 0U;
    uint32_t lIndx = 0U;
    REF_API_Extnd_Error_Internal_t *intErrPtr = NULL;
    REF_API_Extnd_Error_Communication_t *comErrPtr = NULL;
    REF_API_Extnd_Error_Server_t *serverErrPtr = NULL;

    REF_FN_ENTRY("REF_Get_ExtendedErrorInfo");

    do
    {
        if(REF_GetRequestDataInstance(requestHndl, &pReqInfo) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("Request node not found"));
            break;
        }

        if(NULL == pReqInfo->ExtndErrorInfo)
        {
            REF_LOG_ERROR(("No extended error information found"));
            extndErrInfo->errorGroup = REF_API_EXTND_ERROR_GROUP_UNDEF;
            break;
        }

        extndErrInfo->errorGroup = pReqInfo->ExtndErrorInfo->errorGroup;

        switch(extndErrInfo->errorGroup)
        {
            case REF_API_EXTND_ERROR_GROUP_INTERNAL:
            {
                intErrPtr = (REF_API_Extnd_Error_Internal_t *)REF_MALLOC(sizeof(REF_API_Extnd_Error_Internal_t));
                if(NULL != intErrPtr)
                {
                    intErrPtr->status = pReqInfo->ExtndErrorInfo->extndError.intErr->status;
                    extndErrInfo->extndError.intErr = intErrPtr;
                    retStatus = REF_API_STATUS_OK;
                }
            }
            break;

            case REF_API_EXTND_ERROR_GROUP_COMMUNICATION:
            {
                comErrPtr = (REF_API_Extnd_Error_Communication_t *)REF_MALLOC(sizeof(REF_API_Extnd_Error_Communication_t));
                if(NULL != comErrPtr)
                {
                    comErrPtr->status = pReqInfo->ExtndErrorInfo->extndError.comErr->status;
                    extndErrInfo->extndError.comErr = comErrPtr;
                    retStatus = REF_API_STATUS_OK;
                }
            }
            break;

            case REF_API_EXTND_ERROR_GROUP_SERVER:
            {
                serverErrPtr = (REF_API_Extnd_Error_Server_t *)REF_MALLOC(sizeof(REF_API_Extnd_Error_Server_t));
                if(NULL != serverErrPtr)
                {
                    serverErrPtr->status = pReqInfo->ExtndErrorInfo->extndError.serverErr->status;
                    serverErrPtr->httpErrorCode = pReqInfo->ExtndErrorInfo->extndError.serverErr->httpErrorCode;
                    serverErrPtr->errorPayload.errorId = pReqInfo->ExtndErrorInfo->extndError.serverErr->errorPayload.errorId;

                    numDescriptions = pReqInfo->ExtndErrorInfo->extndError.serverErr->errorPayload.num_of_description;
                    if(0U != numDescriptions)
                    {
                        descPtr = (SYSTEMSTRING_Handle *)REF_MALLOC(numDescriptions * sizeof(SYSTEMSTRING_Handle));
                        if(NULL != descPtr)
                        {
                            for(lIndx = 0U; lIndx < numDescriptions; lIndx++)
                            {
                                SYSTEMSTRING_Clone(pReqInfo->ExtndErrorInfo->extndError.serverErr->errorPayload.description[lIndx], &(descPtr[lIndx]));
                            }
                        }
                        else
                        {
                            /* retStatus = REF_API_STATUS_MEMORY_UNAVAILABLE; */
                            /** Commented out above line intentionally - client can makeuse of
                             * other details, even if descriptions copying is problem.
                             */
                        }
                    }
                    serverErrPtr->errorPayload.num_of_description = numDescriptions;
                    serverErrPtr->errorPayload.description = descPtr;

                    extndErrInfo->extndError.serverErr = serverErrPtr;
                    retStatus = REF_API_STATUS_OK;
                }
            }
            break;

            default:
            {
                retStatus = REF_API_STATUS_OK;
            }
            break;
        }
    }while(0);

    REF_FN_EXIT(retStatus);
    return retStatus;
}

#endif /* IP_REF_SI_CLIENT */
