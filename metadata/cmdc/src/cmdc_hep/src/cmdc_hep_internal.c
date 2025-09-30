/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include <memman_api.h>
#include <memman.h>
#include <systemutil_common.h>
#include <systemutil_ctx.h>
#include <systemconfig.h>
#include <string.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_client_registration.h"
#include "cmdc_hep_response.h"
#include "cmdc_hep_communication.h"
#include "cmdc_hep_device_config.h"

#define CMDC_HEP_CONFIG_FILENAME            "cmdc_hep.cfg"
#define MEMORY_POOL_SECTION_NAME        "MEMORY_CONFIGURATION"

/*WP1968 SKIT PDL Authentication*/
#define     CMDC_HEP_END_OF_STRING              0xFFFF


CMDC_HEP_API_Context_t g_hepContext = {SYSTEMUTIL_THR_MUTEX_INITIALIZER,0U,0U,NULL,NULL,NULL,NULL,NULL,
        CMDC_HEP_SECURITY_SCHEME_UNDEF,    
        {
            {
                (uint8_t*)"DRM_SCHEME",
                (cmdc_hep_security_scheme_t)CMDC_HEP_SECURITY_SCHEME_DRM
            }
        },
        NULL
     };

SYSTEMUTIL_HDL_ClientID_t           cmdc_hepClientId;

char *gDeviceIdTypeString[(CMDC_HEP_API_DEVICE_ID_TYPE_LAST-1)] = {
    "GATEWAY",
    "GATEWAY",
    "GATEWAY",
    "GATEWAY"
};

static void* CMDC_HEP_CtxMalloc(uint32_t size);
static SYSTEM_STATUS CMDC_HEP_CtxFree(void *ptr);
static int CMDC_HEP_CtxPrintMsg(char *msg);
static int CMDC_HEP_CtxPrintError(char *msg);

#ifdef CMDC_HEP_MEM_DBG

void * myHepRealloc(char *ptr, uint32_t newsize, char *funcName, int lnNum )
{
  CMDC_HEP_FN_ENTRY("");
  char *ptrNew = MEMMAN_API_ReallocStaticP(CMDC_HEP_API_GET_MEM_POOL_HNDL(), (ptr), (newsize));
  CMDC_HEP_LOG_ERROR(("memanalysis Free  ptr - 0x%x  funcName - %s lnNum -%d\n",ptr, funcName,lnNum));
  CMDC_HEP_LOG_ERROR(("memanalysis Malloc  ptr - 0x%x  size - %d funcName - %s lnNum -%d\n",ptrNew, newsize, funcName,lnNum));

  return ptrNew;
}


void * myHepMalloc(uint32_t size, char *funcName, int lnNum )
{
  CMDC_HEP_FN_ENTRY("");
  char *ptr = MEMMAN_API_AllocStaticP(CMDC_HEP_API_GET_MEM_POOL_HNDL(), (uint32_t)(size));
  CMDC_HEP_LOG_ERROR(("memanalysis Malloc  ptr - 0x%x  size  %d funcName - %s lnNum -%d\n",ptr,size, funcName,lnNum));

  return ptr;
}

void myHepFree(char *ptr, char *funcName, int lnNum )
{
  CMDC_HEP_FN_ENTRY("");
  CMDC_HEP_LOG_ERROR(("memanalysis Free  ptr - 0x%x  funcName - %s lnNum -%d\n",ptr, funcName,lnNum));

  MEMMAN_API_FreeStaticP(CMDC_HEP_API_GET_MEM_POOL_HNDL(), (ptr));
}

#endif

SYSTEM_STATUS CMDC_HEP_Init(void)
{

    SYSTEM_STATUS               status          = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_INIT_Failures_t    initFailure     = CMDC_HEP_INIT_FAILURE_UNDEF;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Init");

    if (CMDC_HEP_API_GET_INIT_COUNTER() == 0U)
    {
        /* Initialize Diag */
        if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
        {
            /*No log since diag init itself failed*/
        }
        else if (DIAG_LOG_RegisterTraceSegment("CMDC_HEP", (uint32_t)strlen((const char *)"CMDC_HEP"), NULL, &CMDC_HEP_API_GET_DIAG_SEG_ID()) != DIAG_LOG_STATUS_SUCCESS)
        {
            initFailure = CMDC_HEP_DIAG_REGISTER_FAILURE;
            /*No log since diag register failed*/
        }
        /* Initialize MemMan */
        else if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("MEMMAN_API_Init failed"));
            initFailure = CMDC_HEP_MEMMAN_INIT_FAILURE;
        }
        /* Initialize SystemString */
        else if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_Init failed"));
            initFailure = CMDC_HEP_SYSTEMSTRING_INIT_FAILURE;
        }
        /* Initialize SystemLocator */
        else if (SYSTEMLOCATOR_Init() != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_Init failed"));
            initFailure = CMDC_HEP_SYSTEMLOCATOR_INIT_FAILURE;
        }
        /* Initialize CMDC_HEP memory pool */
        else if (CMDC_HEP_MemoryPoolInit() != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_MemoryPoolInit failed"));
            initFailure = CMDC_HEP_MEMORYPOOL_INIT_FAILURE;
        }
        /* Initialize CMDC_HEP internal structures */
        else if (CMDC_HEP_DataStrucInit() != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_DataStrucInit failed"));
            initFailure = CMDC_HEP_DATASTRUCTURE_INIT_FAILURE;
        }
        /* Initialize HTTP */
        else if (CMDC_HEP_CommunicationInit() != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_CommunicationInit failed"));
            initFailure = CMDC_HEP_COMMUNICATION_INIT_FAILURE;
        }
        else if (CMDC_HEP_RCM_Init() != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_RCM_Init failed"));
        }
        else if (CMDC_HEP_ResponseMgr_Init()!= CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_ResponseMgr_Init failed"));
            CMDC_HEP_RCM_Terminate();
        }
        else
        {
            status = CMDC_HEP_API_STATUS_OK;
            CMDC_HEP_LOG_INFO(("Init of internal modules Success"));
        }
    }
    else
    {
        status = CMDC_HEP_API_STATUS_OK;
        CMDC_HEP_LOG_INFO(("CMDC HEP already initialised"));
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        CMDC_HEP_API_INCREMENT_INIT_COUNTER();
    }
    else
    {
        if (CMDC_HEP_HandleInitFailure(initFailure) != CMDC_HEP_API_STATUS_OK)
        {
            CMDC_HEP_LOG_ERROR(("CMDC_HEP_HandleInitFailure failed"));
            status = CMDC_HEP_API_STATUS_FAILED;
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS CMDC_HEP_MemoryPoolInit(void)
{
    uint8_t                 poolName[MEMMAN_API_MAX_POOL_NAME_LEN] = "";
    uint32_t                poolNameLen = MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t                poolSize = 0U, poolFlags = 0U;
    SYSTEMCONFIG_HANDLE     configHandle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS           status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_MemoryPoolInit");

    if (SYSTEMCONFIG_OpenFile(CMDC_HEP_CONFIG_FILENAME, &configHandle) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_FATAL(("Cannot open config file"));
    }
    else if (SYSTEMCONFIG_GetStringValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_NAME", &poolNameLen, (char *)poolName) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_FATAL(("Cannot read pool name"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_SIZE", &poolSize) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_FATAL(("Cannot read pool size"));
    }
    else if (SYSTEMCONFIG_GetIntegerValue(configHandle, MEMORY_POOL_SECTION_NAME,
            "POOL_FLAGS", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
    {
        CMDC_HEP_LOG_FATAL(("Cannot read pool flags"));
    }
    else
    {
        status = MEMMAN_API_MemoryPoolCreateP(&CMDC_HEP_API_GET_MEM_POOL_HNDL(),
                                              (char *)poolName,
                                              poolFlags,
                                              NULL,
                                              poolSize,
                                              MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                              0U);
        if ((status != MEMMAN_API_STATUS_OK) && (status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            status = CMDC_HEP_API_STATUS_FAILED;
        }
        else
        {
            CMDC_HEP_LOG_INFO(("Memory pool successfully initialized cmdc_hepMemPoolHandle = %d", CMDC_HEP_API_GET_MEM_POOL_HNDL()));
            status = CMDC_HEP_API_STATUS_OK;
        }
    }

    if(SYSTEMCONFIG_HANDLE_INVALID != configHandle)
    {
        if (SYSTEMCONFIG_CloseFile(configHandle) != SYSTEMCONFIG_STATUS_OK)
        {
            status = CMDC_HEP_API_STATUS_FAILED;
            CMDC_HEP_LOG_FATAL(("Cannot close config file"));
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_MemoryPoolDestroy(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_MemoryPoolDestroy");

    if (MEMMAN_API_MemoryPoolDestroyP(CMDC_HEP_API_GET_MEM_POOL_HNDL()) != MEMMAN_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Memory pool successfully destroyed"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_DataStrucInit(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_DataStrucInit");

    if (SYSTEMUTIL_CTX_ContextCreate(&CMDC_HEP_API_GET_SYS_UTIL_CNTX(),
                                     CMDC_HEP_CtxMalloc,
                                     CMDC_HEP_CtxFree,
                                     CMDC_HEP_CtxPrintMsg,
                                     CMDC_HEP_CtxPrintError) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("Failed to initialise context"));
    }
    else if (CMDC_HEP_ClientHandleInit() != CMDC_HEP_API_STATUS_OK)
    {
        SYSTEMUTIL_CTX_ContextDestroy(CMDC_HEP_API_GET_SYS_UTIL_CNTX());
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ClientHandleInit failed"));
    }
    else if (CMDC_HEP_ClientListCreate() != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ClientListInit failed"));
        SYSTEMUTIL_CTX_ContextDestroy(CMDC_HEP_API_GET_SYS_UTIL_CNTX());
        CMDC_HEP_HandleTerm();
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Data structures successfully initialized"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_DataStrucTerm(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_DataStrucTerm");

    if (CMDC_HEP_ClientListDestroy() != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ClientListDestroy failed"));
    }

    if (CMDC_HEP_ClientHandleTerm() != CMDC_HEP_API_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_ClientHandleTerm failed"));
    }

    if (SYSTEMUTIL_CTX_ContextDestroy(CMDC_HEP_API_GET_SYS_UTIL_CNTX()) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed"));
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_HandleInit(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleInit");

    if(SYSTEMUTIL_HDL_Init() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_HDL_Init failed"));
    }
    else if(SYSTEMUTIL_HDL_CreateClient(&cmdc_hepClientId, CMDC_HEP_API_GET_SYS_UTIL_CNTX()) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_HDL_CreateClient failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Handle successfully initialized"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_HandleTerm(void)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleTerm");

    if(SYSTEMUTIL_HDL_DestroyClient(cmdc_hepClientId) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_HDL_DestroyClient failed"));
    }
    else if(SYSTEMUTIL_HDL_Term() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_HDL_Term failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Handle successfully terminated"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_HandleCreate(void *object, SYSTEMUTIL_HDL_Handle_t *handle)
{
    SYSTEM_STATUS               status  = CMDC_HEP_API_STATUS_FAILED;
    SYSTEMUTIL_HDL_Handle_t     lHandle = SYSTEMUTIL_INVALID_HANDLE;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleCreate");

    if(SYSTEMUTIL_HDL_Create(cmdc_hepClientId, object, &lHandle) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_HDL_Create failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Handle %x successfully created", lHandle));
        *handle = lHandle;
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_HandleDestroy(SYSTEMUTIL_HDL_Handle_t handle)
{
    SYSTEM_STATUS               status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleDestroy");

    if(SYSTEMUTIL_HDL_Destroy(handle) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_HDL_Create failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("Handle %x successfully destroyed", handle));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_ListCreate(SYSTEMUTIL_DLIST_List_t *listHdl, SYSTEMUTIL_DLIST_Count_t listSize)
{
    SYSTEM_STATUS status = CMDC_HEP_API_STATUS_FAILED;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ListCreate");

    if (SYSTEMUTIL_DLIST_Init() != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Init failed"));
    }
    else if (SYSTEMUTIL_DLIST_Create(listHdl, CMDC_HEP_API_GET_SYS_UTIL_CNTX(), listSize) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed"));
    }
    else
    {
        CMDC_HEP_LOG_INFO(("List successfully created"));
        status = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_HEP_ListDestroy(SYSTEMUTIL_DLIST_List_t listHdl)
{
    SYSTEM_STATUS   status      = CMDC_HEP_API_STATUS_FAILED;
    bool            listEmpty   = false;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_ListDestroy");

    if (SYSTEMUTIL_DLIST_IsEmpty(listHdl, &listEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else
    {
        if (listEmpty == true)
        {
            CMDC_HEP_LOG_INFO(("List is empty"));
            if (SYSTEMUTIL_DLIST_Destroy(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
            }
            else
            {
                CMDC_HEP_LOG_INFO(("List successfully destroyed"));
                status = CMDC_HEP_API_STATUS_OK;
            }
        }
        else
        {
            if (SYSTEMUTIL_DLIST_DestroyNodes(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_DestroyNodes failed"));
            }
            else if (SYSTEMUTIL_DLIST_Destroy(listHdl) != SYSTEMUTIL_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed"));
            }
            else
            {
                CMDC_HEP_LOG_INFO(("List successfully destroyed"));
                status = CMDC_HEP_API_STATUS_OK;
            }
        }
    }

    CMDC_HEP_FN_EXIT(status);
    return status;
}


static void* CMDC_HEP_CtxMalloc(uint32_t size)
{
    return CMDC_HEP_MALLOC(size);
}

static SYSTEM_STATUS CMDC_HEP_CtxFree(void *ptr)
{
    CMDC_HEP_FREE(ptr);
    return CMDC_HEP_API_STATUS_OK;
}

static int CMDC_HEP_CtxPrintMsg(char *msg)
{
    CMDC_HEP_FN_ENTRY("CMDC_HEP_CtxPrintMsg");

    /* Stops lint complaining about const */
    msg = msg;

    CMDC_HEP_LOG_ERROR(("%s", msg));
    CMDC_HEP_FN_EXIT(0);
    return 0;
}

static int CMDC_HEP_CtxPrintError(char *msg)
{
    CMDC_HEP_FN_ENTRY("CMDC_HEP_CtxPrintError");

    /* Stops lint complaining about const */
    msg = msg;

    CMDC_HEP_LOG_ERROR(("%s", msg));
    CMDC_HEP_FN_EXIT(0);
    return 0;
}

SYSTEM_STATUS CMDC_HEP_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string)
{
    SYSTEM_STATUS   lStatus         = CMDC_HEP_API_STATUS_FAILED;
    uint32_t        lBytelength     = 0U, lActualLength = 0U;
    uint8_t         *lStr           = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetStringFromHandle");

    if (SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &lBytelength) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
    }
    else if (lBytelength == 0U)
    {
        CMDC_HEP_LOG_ERROR(("String is NULL"));
    }
    else if ((lStr = (uint8_t*)CMDC_HEP_MALLOC(lBytelength + 1U)) == NULL)
    {
        CMDC_HEP_LOG_ERROR(("CMDC_HEP_MALLOC failed; size = %d", (lBytelength + 1U)));
    }
    else if (SYSTEMSTRING_GetBytes(hdl, SYSTEMSTRING_ENCODING_UTF8, lBytelength, &lActualLength, lStr) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
        CMDC_HEP_FREE(lStr);
        lStr = NULL;
    }
    else
    {
        *(lStr + lActualLength) = (uint8_t)'\0';
        *string = lStr;
        lStatus = CMDC_HEP_API_STATUS_OK;
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_HEP_HandleInitFailure(CMDC_HEP_INIT_Failures_t initFailure)
{
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_OK;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_HandleInitFailure");

    switch (initFailure)
    {
        case CMDC_HEP_COMMUNICATION_INIT_FAILURE:
            if (CMDC_HEP_DataStrucTerm() != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_DataStrucTerm failed"));
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_HEP_DATASTRUCTURE_INIT_FAILURE:
            if (CMDC_HEP_MemoryPoolDestroy() != CMDC_HEP_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("CMDC_HEP_MemoryPoolDestroy failed"));
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_HEP_MEMORYPOOL_INIT_FAILURE:
            if (SYSTEMLOCATOR_Term() != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_Term failed"));
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_HEP_SYSTEMLOCATOR_INIT_FAILURE:
            if (SYSTEMSTRING_Term() != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("SYSTEMSTRING_Term failed"));
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_HEP_SYSTEMSTRING_INIT_FAILURE:
            if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
            {
                CMDC_HEP_LOG_ERROR(("MEMMAN_API_Term failed"));
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_HEP_MEMMAN_INIT_FAILURE:
            if (DIAG_LOG_UnregisterTraceSegment(CMDC_HEP_API_GET_DIAG_SEG_ID()) != DIAG_LOG_STATUS_SUCCESS)
            {
                CMDC_HEP_LOG_ERROR(("DIAG_LOG_UnregisterTraceSegment failed"));
            }
            /*lint --e{825}*/ /*lint --e{616}*/

        case CMDC_HEP_DIAG_REGISTER_FAILURE:
            if (DIAG_LOG_Term() != DIAG_LOG_STATUS_SUCCESS)
            {
            }
            break;

        default:
            CMDC_HEP_LOG_ERROR(("Failure condition not handled"));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_HEP_GetSysLocString(SYSTEMLOCATOR_Handle sysLocHandle,
                                  SYSTEMLOCATOR_Propid property_id,
                                  uint8_t *string,
                                  uint32_t strSize)
{
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_FAILED;
    uint8_t         lTempLocStr[CMDC_HEP_MAX_SYSLOC_STRING_SIZE];
    uint8_t         *lUrlEncodedStr = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetSysLocString");

    if(sysLocHandle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if(SYSTEMLOCATOR_GetStringProperty(sysLocHandle,
                                           property_id,
                                           CMDC_HEP_MAX_SYSLOC_STRING_SIZE,
                                           lTempLocStr) == SYSTEMLOCATOR_STATUS_OK)
        {
            if(strcmp((char *)lTempLocStr, ""))
            {
                if ((lUrlEncodedStr = (uint8_t *)HTTP_API_Escape((const char *)lTempLocStr, (int)strlen((char *)lTempLocStr))) == NULL)
                {
                    CMDC_HEP_LOG_ERROR(("HTTP_API_Escape failed"));
                }
                else
                {
                    (void)strncpy((char *)string, (char *)lUrlEncodedStr,(size_t)(strSize-1U));
                    string[(strSize-1U)] = (uint8_t)'\0';
                    HTTP_API_Free((char *)lUrlEncodedStr);
                    lStatus = CMDC_HEP_API_STATUS_OK;
                }
            }
            else
            {
                CMDC_HEP_LOG_ERROR(("Property string is empty"));
            }
        }
        else
        {
            CMDC_HEP_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
        }
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}


void CMDC_HEP_Reset_Security_Scheme(void)
{
    CMDC_HEP_API_SET_SECURITY_SCHEME(CMDC_HEP_SECURITY_SCHEME_UNDEF);
}

cmdc_hep_security_scheme_t CMDC_HEP_Get_Security_Scheme(const uint8_t *server_string)
{
    cmdc_hep_security_scheme_t    sec_scheme    = CMDC_HEP_SECURITY_SCHEME_UNDEF;
    uint32_t                      uiCounter     = 0U;
    securitySchemeStruct         *securitySchemeTable = CMDC_HEP_API_GET_SECURITY_SCHEME_TABLE();

    CMDC_HEP_FN_ENTRY("CMDC_HEP_Get_Security_Scheme");

    for(uiCounter = 0U; uiCounter < (uint32_t)CMDC_HEP_NUM_OF_SECURITY_SCHEME; ++uiCounter)
    {
        if(strstr((char *)server_string, (char *)securitySchemeTable[uiCounter].securitySchemeString))
        {
            sec_scheme = securitySchemeTable[uiCounter].securityScheme;
            CMDC_HEP_LOG_INFO(("Security Scheme is %s", securitySchemeTable[uiCounter].securitySchemeString));
            break;
        }
    }

    CMDC_HEP_FN_EXIT(sec_scheme);
    return sec_scheme;
}

SYSTEM_STATUS CMDC_HEP_Update_Security_Scheme_And_Server_Location(cmdc_hep_security_scheme_t sec_scheme,const uint8_t *server_loc)
{
    SYSTEM_STATUS    lStatus = CMDC_HEP_API_STATUS_FAILED;
    uint8_t          *first_char = NULL;
    
    CMDC_HEP_FN_ENTRY("CMDC_HEP_Update_Security_Scheme_And_Server_Location");
    /* Setting the security scheme */    
    CMDC_HEP_API_SET_SECURITY_SCHEME(sec_scheme);
    
    switch(sec_scheme)
    {
        case CMDC_HEP_SECURITY_SCHEME_DRM:
            CMDC_HEP_LOG_INFO(("DRM security Scheme"));
            /* Just replacing the ? mark to null character. so that server loc string would be teriminated upto ? mark */
            first_char = (uint8_t *)strchr((char *)server_loc,'?');
            if (first_char != NULL)
            {
              *first_char = 0U;
            }
            lStatus = CMDC_HEP_API_STATUS_OK;
            break;

        default :
            CMDC_HEP_LOG_ERROR(("Unknown Security Scheme"));
            break;
    }
    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS CMDC_HEP_GetStringFromDeviceIdType(uint32_t deviceIdType, uint8_t **string)
{
    SYSTEM_STATUS   lStatus = CMDC_HEP_API_STATUS_FAILED;
    uint32_t        byteLength = 0U;
    uint8_t         *lDeviceIdTypeStr = NULL;

    CMDC_HEP_FN_ENTRY("CMDC_HEP_GetStringFromDeviceIdType");

    if((deviceIdType > CMDC_HEP_API_DEVICE_ID_TYPE_UNDEF) && (deviceIdType < CMDC_HEP_API_DEVICE_ID_TYPE_LAST))
    {
        byteLength = strlen(gDeviceIdTypeString[(deviceIdType-1)]) + 1;
        lDeviceIdTypeStr = (uint8_t *)CMDC_HEP_MALLOC(byteLength);
        strcpy((char *)lDeviceIdTypeStr,gDeviceIdTypeString[(deviceIdType-1)]);
        *string = lDeviceIdTypeStr;
        lStatus = CMDC_HEP_API_STATUS_OK;
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("Unkonown device Id type"));
    }

    CMDC_HEP_FN_EXIT(lStatus);
    return lStatus;
}

uint32_t      CMDC_HEP_PtrToInt(void *inPtr)
{
    CMDC_HEP_PTR_TO_INT_CONVESION_STRUCT ptrConv = { 0U };
    ptrConv.ptr_mem = inPtr;
    return ptrConv.int_mem;
}

void          *CMDC_HEP_IntToPtr(uint32_t inUInt)
{
    CMDC_HEP_PTR_TO_INT_CONVESION_STRUCT ptrConv = { 0U };
    ptrConv.int_mem= inUInt;
    return ptrConv.ptr_mem;
}

#ifdef ENABLE_MEM_DEBUG
void* CMDC_HEP_MEMMAN_API_AllocStaticP(char * filename,uint32_t lineno, MEMMAN_API_MemoryPoolHandle * pool, uint32_t size)
{
    void *str = NULL;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_MEMMAN_API_AllocStaticP");    
    str = MEMMAN_API_AllocStaticP(pool, size);
    CMDC_HEP_LOG_INFO(("%s %d >Alloc %x %d",filename,lineno,str,size));    
    return str; 
}

void* CMDC_HEP_MEMMAN_API_ReallocStaticP(char * filename,uint32_t lineno, MEMMAN_API_MemoryPoolHandle * pool, void* ptr,uint32_t new_size)
{
    void *str = NULL;
    CMDC_HEP_FN_ENTRY("CMDC_HEP_MEMMAN_API_ReallocStaticP");        
    str = MEMMAN_API_ReallocStaticP(pool, ptr, new_size);
    CMDC_HEP_LOG_INFO(("%s %d >ReAlloc %x %d",filename,lineno,str,new_size));    
    return str; 

}

void CMDC_HEP_MEMMAN_API_FreeStaticP(char * filename,uint32_t lineno, MEMMAN_API_MemoryPoolHandle * pool, void* ptr)
{
    CMDC_HEP_FN_ENTRY("CMDC_HEP_MEMMAN_API_FreeStaticP");        
    CMDC_HEP_LOG_INFO(("%s %d >Free %x",filename,lineno,ptr));
    MEMMAN_API_FreeStaticP(pool, ptr);
}
#endif /* ENABLE_MEM_DEBUG */
