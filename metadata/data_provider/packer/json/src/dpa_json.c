/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP API
*  File Name           : dpa_json.c
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the interfaces for initialization/
*                           termination of vwss client in data provider module
*
******************************************************************************/

/* includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemutil_common.h"
#include "sqlite3.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "vwss_api.h"
#include "dp_api.h"

#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "locator.h"
#include "vws_json.h"
#include "pvr_db.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_pps.h"
#include "dpa_json_util.h"
#include "dpa_json_upm.h"
#include "dpa_json_internal.h"
#include "db_client_api.h"
#ifdef ENABLE_REF_API_SUPPORT
/* LPS includes */
#include "lpsapi_common.h"
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"
#include "dpa_json_ref_user_profiles.h"
#include "dpa_json_ref_channels.h"
#include "dpa_json_ref_content_instances.h"
#include "dpa_json_ref_grid.h"
#include "dpa_json_ref_content.h"
#include "dpa_json_ref_categories.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_ref_ibsi_qc.h"
#include "dpa_json_ref_ibsi_qc_task.h"
#endif
#ifdef ENABLE_INFINITE_UX_SUPPORT
#include "dpa_json_mw_booking_info.h"
#ifdef ENABLE_IBSI_SUPPORT
#include "dpa_json_mw_channels.h"
#endif
#include "dpa_json_mw_connected_blocked.h"
#endif

#ifdef ENABLE_EPG_ADS_SUPPORT
#include "dpa_json_ref_ads.h"
#endif /*ENABLE_EPG_ADS_SUPPORT*/
#endif


#include "db_log.h"
#include "vws_mem.h"
#include "memman.h"

/* Threadpool Includes */
#include "threadpool_api.h"


/* Diag log segment id shared across DP */
DIAG_LOG_uiSegmentId_t  g_dp_diag_segment_id = DIAG_LOG_INVALID_SEGMENTID;
DPA_CONFIG_PARAMS dpa_config_params = {0};
#ifdef ENABLE_REF_API_SUPPORT
REF_DPA_CONFIG_PARAMS g_ref_dpa_config_params = {0};
#endif
/************************internal macros**********************************/

/*Macro to enable Thread pool code */
#define THREAD_POOL_ENABLE

#define CHK_FOR_NULL_AND_COPY(dest,src,size) \
{\
    if(src && dest) \
    { \
        strncpy(dest,src,size); \
        dest[size] = '\0'; \
    } \
}

/************************internal variables**********************************/
static MEMMAN_API_MemoryPoolHandle*  f_json_mem_pool = NULL;
static THREADPOOL_API_POOLHANDLE f_dp_threadpool_handle = 0U;

/************************internal functions**********************************/
static SYSTEM_STATUS GetMetaData(void *params);
static SYSTEM_STATUS CreateMemPool(void);
static SYSTEM_STATUS DestroyMemPool(void);
static void NotifyErrorToApp(DPA_JSON_REQUEST_PARAMS *request_params, char *error_msg);
static void PrepareServiceStaticQueries(void);
static SYSTEM_STATUS ReadDataProviderConfigValues(void);

static SYSTEM_STATUS DpThreadPoolInit(void);
static void *DpThreadPoolMalloc(size_t size);
static void DpThreadPoolFree(void *ptr);


#ifdef ENABLE_VWS_MEMORY_PROFILING
static void DPA_JSON_Memory_PrintStats(MEMMAN_API_MemoryPoolHandle *pool);

static void DPA_JSON_Memory_PrintStats(MEMMAN_API_MemoryPoolHandle *pool)
{
    uint32_t mem_value1 = 0;
    uint32_t mem_value2 = 0;
    uint32_t mem_value3 = 0;
    uint32_t mem_value4 = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_Memory_PrintStats"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    mem_value1 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoPoolFreeSize);
    mem_value2 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoPoolTotalSize);
    mem_value3 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoBlockHeaderSize);
    mem_value4 = MEMMAN_API_GetMemorySizeP(pool, MEMMAN_API_MemInfoMaxAllocatedSize);

    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("DPA Memory Stats: Free:%u, Total:%u, Head:%u, Allocated:%u",
        mem_value1, mem_value2, mem_value3, mem_value4));
}
#endif

/******************************************************************************
 *  Function Name : DPA_JSON_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the start the vwss
 *                  client by Data provider
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           VWSS client is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_Init(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_Init"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!SYSTEM_STATUS_IS_OK(status = DIAG_LOG_Init()))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DIAG_LOG_Init() failed with status: 0x%08X\n",status));

        /* This statement is to avoid empty block in case of release mode */
        status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = DIAG_LOG_RegisterTraceSegment(
                                                    (const char *)DPA_COMP_NAME,
                                                    (ULONG)strlen((const char *)DPA_COMP_NAME),
                                                    NULL,
                                                    &g_dp_diag_segment_id)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DIAG_LOG_RegisterTraceSegment() failed with status: 0x%08X\n",
                                                                status) );

        /* This statement is to avoid empty block in case of release mode */
        status = DP_API_STATUS_NOT_OK;
    }
    else if (DP_API_STATUS_NOT_OK == (status = CreateMemPool()))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("CreateMemPool() Failed with status: 0x%08X\n",status));
    }
    else if (DP_API_STATUS_NOT_OK == (status = DpThreadPoolInit()))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DP thread pool init() Failed with status: 0x%08X\n",status));
    }
    else if (DP_API_STATUS_OK != (status = ReadDataProviderConfigValues()))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("ReadDataProviderConfigValues() Failed."));
    }
    else if (DP_API_STATUS_NOT_OK == (status = DPA_JSON_RegisterWithEMD()))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DPA_JSON_RegisterWithEMD() Failed with status: 0x%08X\n",status));
    }
    else if (DP_API_STATUS_NOT_OK == (status = DPA_JSON_DB_Init()))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DPA_JSON_DB_Init() Failed with status: 0x%08X\n",status));
    }
#ifdef ENABLE_REF_API_SUPPORT
    else if (DP_API_STATUS_NOT_OK == (status = DPA_JSON_REF_RegisterWithEMD()))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DPA_JSON_REF_RegisterWithEMD() Failed with status: 0x%08X\n",status));
    }
#endif
#ifdef ENABLE_IBSI_SUPPORT
    else if (DP_API_STATUS_NOT_OK == (status = DP_IBSI_TaskInit()))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DP_IBSI_TaskInit() Failed with status: 0x%08X\n",status));
    }
#endif
    else
    {
#ifdef ENABLE_REF_API_SUPPORT
        if (DP_API_STATUS_OK != DPA_JSON_REF_PrepareStaticQueries())
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DPA_JSON_REF_PrepareStaticQueries() Failed.\n"));
        }
        #ifdef ENABLE_IBSI_SUPPORT
        if (DP_API_STATUS_OK != DPA_JSON_REF_IBSI_Init())
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DPA_JSON_REF_IBSI_Init() Failed.\n"));
        }
        #endif
#else
        PrepareServiceStaticQueries();
#endif
        status = DP_API_STATUS_OK;
    }

    if(status != DP_API_STATUS_OK)
    {
        DPA_JSON_Term();
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_Term
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the VWSS client to
 *                  termination by the Data Provider.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           VWSS client is termination.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_Term(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_Term"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DP_API_STATUS_NOT_OK == DestroyMemPool())
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("DestroyMemPool() Failed"));
    }
    /* Destroy mempool allocated for Data Provider Thread Pool */
    else if (f_dp_threadpool_handle &&
        !SYSTEM_STATUS_IS_OK(THREADPOOL_API_DestroyPool(f_dp_threadpool_handle)))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("THREADPOOL_API_DestroyPool() Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(THREADPOOL_API_Term()))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("THREADPOOL_API_Term() Failed"));
    }
    else if (DP_API_STATUS_NOT_OK == DPA_JSON_DB_Term())
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("DPA_JSON_DB_Term() Failed"));
    }
    else if (DP_API_STATUS_NOT_OK == DPA_JSON_DeRegisterWithEMD())
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("DPA_JSON_DeRegisterWithEMD() Failed"));
    }
#ifdef ENABLE_REF_API_SUPPORT
    else if (DP_API_STATUS_NOT_OK == (status = DPA_JSON_REF_DeRegisterWithEMD()))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("DPA_JSON_REF_DeRegisterWithEMD() Failed with status: 0x%08X\n",status));
    }
#endif
    else
    {
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);

    return status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_GetList
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to assign the job
 *                  to thread pool
 *
 *  \param[IN]      DPA_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Post the job to thread pool.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetList(DPA_JSON_REQUEST_PARAMS *in_request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION (("DPA_VWSS_GetList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    THREADPOOL_API_JOB_HANDLE job_handle;

#ifdef THREAD_POOL_ENABLE

    if(!(in_request_params) ||
        !(in_request_params->response_callback) ||
        !(in_request_params->user_data))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_GetList: Invalied Params "));
    }
    else
    {
        /* No need to call THREADPOOL_API_RemoveJob as job is removed explictly once task is completed */
        (void) THREADPOOL_API_AddJob(  f_dp_threadpool_handle,
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)GetMetaData,
                                       (void *) in_request_params,
                                       NULL,
                                       &job_handle);

        status = DP_API_STATUS_OK;
    }
#else
    if(in_request_params)
        status = GetMetaData((void *)in_request_params);
#endif /* THREAD_POOL_ENABLE */

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_Malloc
 *****************************************************************************/
 /*!
 *  \brief          This function used alloc memory from memory pool
 *
 *  \param[IN]      size of memory needed
 *
 *  \param[OUT]     None
 *
 *  \return         allocated pointer
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/
#ifdef ENABLE_VWS_MEMORY_PROFILING
void * DPA_JSON_Malloc_Debug(const char *file, const char *func, long line, ULONG size)
#else
void * DPA_JSON_Malloc(ULONG size)
#endif
{
    void * new_memory = NULL;

    DIAG_DECLARE_FUNCTION (("DPA_JSON_Malloc"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

#ifdef ENABLE_VWS_MEMORY_PROFILING
    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("MEMORY_PROFILE: DPA_JSON_Malloc(%d) Called from File[%d]:%s, Funct:%s",
        size, line, file, func));
    DPA_JSON_Memory_PrintStats(f_json_mem_pool);
#endif

    if(NULL == (new_memory = MEMMAN_API_AllocStaticP(
                                f_json_mem_pool, (uint32_t)size)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("FATAL !!!! Malloc FAILED for %d Bytes",size));
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("Malloc for %d Bytes, Pointer: 0x%x",size, new_memory));
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, DP_API_STATUS_OK);
    return new_memory;
}

/******************************************************************************
 *  Function Name : DPA_JSON_Free
 *****************************************************************************/
 /*!
 *  \brief          This function used to free the allocated memory from the
 *                  memory pool
 *
 *  \param[IN]      allocated pointer
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
#ifdef ENABLE_VWS_MEMORY_PROFILING
SYSTEM_STATUS DPA_JSON_Free_Debug(const char *file, const char *func, long line, void *ptr)
#else
SYSTEM_STATUS DPA_JSON_Free(void *ptr)
#endif
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("DPA_Free"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

#ifdef ENABLE_VWS_MEMORY_PROFILING
    DIAG_LOG_INFO(g_dp_diag_segment_id,
        ("MEMORY_PROFILE: DPA_JSON_Free(%p) Called from File[%d]:%s, Funct:%s",
        ptr?ptr:0, line, file, func));
#endif

    if(ptr != NULL)
    {
        if (!SYSTEM_STATUS_IS_OK( MEMMAN_API_FreeStaticP(f_json_mem_pool,
             ptr)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("MEMMAN_API_FreeStaticP failed "
                "with return_status 0x%08X", status));
            status = DP_API_STATUS_NOT_OK;
        }
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("Free for pointer: 0x%x Status: 0x%08X",
        ptr, status));

#ifdef ENABLE_VWS_MEMORY_PROFILING
    DPA_JSON_Memory_PrintStats(f_json_mem_pool);
#endif

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_RCE_SUPPORT
/******************************************************************************
 *  Function Name : DPA_JSON_FrameUri
 *****************************************************************************/
 /*!
 *  \brief          This function frames external Uri for the local resources.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE.
 *
 *  \param[IN]      p_content_id,pointer to content id.
 *
 *  \param[IN]      p_uri ,pointer to local Uri.
 *
 *  \param[OUT]     p_external_uri,formed external Uri
 *
 *  \param[IN_OUT]  p_external_uri_len,pointer to length of external uri buffer.
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_FrameUri (DPA_JSON_URI_TYPE uri_type, UBYTE *p_content_id, UBYTE *p_uri,
                                 UBYTE *p_external_uri, USHORT *p_external_uri_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;

    DIAG_DECLARE_FUNCTION (("DPA_JSON_FrameUri"));
    DIAG_LOG_FN_ENTRY (g_dp_diag_segment_id);

    if ((p_uri != NULL) && (p_external_uri != NULL) &&
        (p_external_uri_len != NULL) && (*p_external_uri_len != 0) && (p_content_id != NULL))
    {
        if ((uri_type > DPA_JSON_URI_TYPE_PPS_START) && (uri_type < DPA_JSON_URI_TYPE_PPS_END))
        {
            status = DPA_JSON_FramePPSUri(uri_type,p_content_id, p_uri,
                                          p_external_uri, p_external_uri_len);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" invalid uri_type [%d]",uri_type));
        }
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_ExtractUri
 *****************************************************************************/
 /*!
 *  \brief          This function extracts local Uri of resources from its external Uri.
 *
 *  \param[IN]      uri_type is of type DPA_JSON_URI_TYPE
 *
 *  \param[IN]      p_external_uri,contains json uri.
 *
 *  \param[IN_OUT]  p_uri_len ,pointer to length of local uri buffer.
 *
 *  \param[OUT]     p_uri,local Uri of a resource.
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExtractUri (DPA_JSON_URI_TYPE uri_type, UBYTE *p_external_uri,
                                   UBYTE *p_uri, UBYTE *p_uri_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;

    DIAG_DECLARE_FUNCTION (("DPA_JSON_ExtractUri"));
    DIAG_LOG_FN_ENTRY (g_dp_diag_segment_id);

    if ((p_uri != NULL) && (p_external_uri != NULL) && (p_uri_len != NULL))
    {
        if ((uri_type > DPA_JSON_URI_TYPE_PPS_START) && (uri_type < DPA_JSON_URI_TYPE_PPS_END))
        {
            status = DPA_JSON_ExtractPPSUri(uri_type, p_external_uri, p_uri, p_uri_len);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(" invalid uri_type [%d]",uri_type));
        }
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}
#endif

#ifdef ENABLE_REF_API_SUPPORT
/******************************************************************************
 *  Function Name : DPA_JSON_GetRefConfigParams
 *****************************************************************************/
 /*!
 *  \brief          This function used to get config params struct.
 *
 *  \param[IN]      void
 *
 *  \param[OUT]     None
 *
 *  \return         REF_DPA_CONFIG_PARAMS
 *
 *  \pre            config reading.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/

void * DPA_JSON_GetRefConfigParams(void)
{
    return (void *)&g_ref_dpa_config_params;
}

#endif

/******************************************************************************
 *  Function Name : GetMetaData
 *****************************************************************************/
 /*!
 *  \brief          This function used to redirect the query to corresponding
 *                  service.
 *
 *  \param[IN]      DPA_VWSS_REQUEST_PARAMS
 *
 *  \param[OUT]     None
 *
 *  \return         None
 *
 *  \pre            None.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
static SYSTEM_STATUS GetMetaData(void *params)
{
    DPA_JSON_REQUEST_PARAMS *request_params = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
#ifdef ENABLE_REF_API_SUPPORT
    int ret_value = 0;
#endif

    DIAG_DECLARE_FUNCTION (("GetMetaData"));
    DIAG_LOG_FN_ENTRY (g_dp_diag_segment_id);

    if(params == NULL)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("GetMetaData: Invalied Params "));
        return DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        request_params = (DPA_JSON_REQUEST_PARAMS *)params;
#ifdef ENABLE_REF_API_SUPPORT
        if (request_params->method_code == HTTP_GET)
#else
        if (STRCMP(request_params->method, METHOD_GET))
#endif
        {
            if (STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_SERVICE,
                                DPA_JSON_REQUEST_PATH_SERVICE_LEN))
            {
                status = DPA_JSON_GetServiceList(request_params);
            }
            else if (STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_UPM,
                                DPA_JSON_REQUEST_PATH_UPM_LEN))
            {
                status = DPA_JSON_GetUPMList(request_params);
            }
            else if (STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_PPS,
                                DPA_JSON_REQUEST_PATH_PPS_LEN))
            {
/* As part of Evo12(PPM) user story- GW booking through VWS, PPVR is not mandated so to
 * avoid linker error, FD added for calling 'DPA_JSON_GetPPSList'
 */
#ifdef FEATURE_PPVR_SUPPORT
                 status = DPA_JSON_GetPPSList(request_params);
#endif
            }
            else if (STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_CONTENT,
                                DPA_JSON_REQUEST_PATH_CONTENT_LEN))
            {
                 status = DPA_JSON_GetContentList(request_params);
            }
            else if (STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_RECOMMEND,
                                DPA_JSON_REQUEST_PATH_RECOMMEND_LEN))
            {
                status = DPA_JSON_GetRecommendList(request_params);
            }
#ifdef ENABLE_REF_API_SUPPORT
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_PLANNER,
                HTTP_REQUEST_PATH_LENGTH, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_REF_PLANNER_LEN, &ret_value))&& (!ret_value))
            {
                status = DPA_JSON_GetRefPlannerList(request_params);
            }
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_USER_PROFILES,
                HTTP_REQUEST_PATH_LENGTH, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_REF_USER_PROFILES_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_GetRefUserProfiles(request_params);
            }
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_CHANNELS,
                HTTP_REQUEST_PATH_LENGTH, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_REF_CHANNELS_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_REF_GetChannelsList(request_params);
            }
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_CONTENT_INSTANCES,
                HTTP_REQUEST_PATH_LENGTH, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_REF_CONTENT_INSTANCES_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_REF_GetContentInstances(request_params);
            }
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_CATEGORIES,
                HTTP_REQUEST_PATH_LENGTH, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_REF_CATEGORIES_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_REF_GetCatgoriesList(request_params);
            }
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_GRID,
                HTTP_REQUEST_PATH_LENGTH, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_REF_GRID_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_REF_GetGRIDContent(request_params);
            }
#ifdef ENABLE_IBSI_SUPPORT
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_REF_AGG_CONTENT,
                HTTP_REQUEST_PATH_LENGTH, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_REF_AGG_CONTENT_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_REF_GetContent(request_params);
            }
#endif

#ifdef ENABLE_EPG_ADS_SUPPORT
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_EPG_ADS,
                DPA_JSON_REQUEST_PATH_EPG_ADS_LEN, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_EPG_ADS_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_REF_ADS_GetInfo(request_params);
            }
#endif /*ENABLE_EPG_ADS_SUPPORT*/
#ifdef ENABLE_INFINITE_UX_SUPPORT
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_MHC_BOOK_INFO,
                DPA_JSON_REQUEST_PATH_MHC_BOOK_INFO_LEN, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_MHC_BOOK_INFO_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_GetBookingInfo(request_params);
            }
#ifdef ENABLE_IBSI_SUPPORT
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_MW_CHANNELS,
                DPA_JSON_REQUEST_PATH_MW_CHANNELS_LEN, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_MW_CHANNELS_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_MiddlewareApi_GetChannelsList(request_params);
            }
            else if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_MW_EVENTS_INFO,
                DPA_JSON_REQUEST_PATH_MW_EVENTS_INFO_LEN, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_MW_EVENTS_INFO_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_MiddlewareApi_GetEvents(request_params);
            }
#endif /* ENABLE_IBSI_SUPPORT */
#endif /* ENABLE_INFINITE_UX_SUPPORT */
#endif
            else
            {
                NotifyErrorToApp(request_params,"Method Not Implemented");
            }
        }
#ifdef ENABLE_REF_API_SUPPORT
        else if(request_params->method_code == HTTP_POST)
        {
#ifdef ENABLE_INFINITE_UX_SUPPORT
            if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_MW_BOOKING_INFO_LIST,
                DPA_JSON_REQUEST_PATH_MW_BOOKING_INFO_LIST_LEN, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_MW_BOOKING_INFO_LIST_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_MiddlewareApi_GetBookingsInfoList(request_params);
            }
            else
            {
                NotifyErrorToApp(request_params,"Method Not Implemented");
            }
#endif /* ENABLE_INFINITE_UX_SUPPORT */
        }
#endif /* ENABLE_REF_API_SUPPORT */
#ifdef ENABLE_REF_API_SUPPORT
        else if(request_params->method_code == HTTP_PUT)
        {
#ifdef ENABLE_INFINITE_UX_SUPPORT
            if (ERR_IS_OK(strncmp_s(DPA_JSON_REQUEST_PATH_MW_CONNECTED_LOCKED,
                DPA_JSON_REQUEST_PATH_MW_CONNECTED_LOCKED_LEN, (const char*)request_params->path,
                DPA_JSON_REQUEST_PATH_MW_CONNECTED_LOCKED_LEN, &ret_value)) && (!ret_value))
            {
                status = DPA_JSON_MiddlewareApi_PutConnectedBlockedChannels(request_params);
            }
            else
            {
                NotifyErrorToApp(request_params,"Method Not Implemented");
            }
#endif /* ENABLE_INFINITE_UX_SUPPORT */
        }
#endif /* ENABLE_REF_API_SUPPORT */

    }

    if(!SYSTEM_STATUS_IS_OK(status) && (status != DP_API_STATUS_SUCCESS_NO_DATA))
    {
        NotifyErrorToApp(request_params,"DPA Internal Error");
    }

#ifndef THREAD_POOL_ENABLE
    if (SYSTEM_STATUS_IS_OK(status))
#endif
    {
        if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("GetMetaData: VWS_free failed 0x%x", status));
        }
        else
        {
            params = NULL;
        }
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : CreateMemPool
 *****************************************************************************/
 /*!
 *  \brief          This function used to create the memory pool
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
static SYSTEM_STATUS CreateMemPool(void)
{
    UBYTE pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t pool_name_len = MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t pool_size = 0u;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS ret = SYSTEMUTIL_STATUS_OK;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION (("CreateMemPool"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


    /* Read config file */
    ret = SYSTEMCONFIG_Init();
    if (!SYSTEM_STATUS_IS_OK( ret ))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Cannot init SYSTEMCONFIG: %#x", ret));
    }
    else if( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_OpenFile( CONFIG_FILE, &cfg_file_handle) ) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Cannot open config file"));
        cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetStringValue( cfg_file_handle,
              "MEMORY_CONFIGURATION",
              "POOL_NAME",
              &pool_name_len,
              (char *)pool_name ) ) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get memory configuration pool name"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
              "MEMORY_CONFIGURATION",
              "POOL_SIZE",
              &pool_size ) ) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get memory configuration pool size"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to close config file"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_Init() ) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to init memman api"));
    }
    else if ( !SYSTEM_STATUS_IS_OK( MEMMAN_API_MemoryPoolCreateFixedSizeP( &f_json_mem_pool,
               (char *)&pool_name[0],
               NULL,
               pool_size ) ) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to init memory pool size[%d]", pool_size));
    }
    else
    {
#ifdef ENABLE_VWS_MEMORY_PROFILING
        DPA_JSON_Memory_PrintStats(f_json_mem_pool);
#endif
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Created heap pool"));
        status = DP_API_STATUS_OK;
    }

    /*if an error happened in the sequence */
    if(status == DP_API_STATUS_NOT_OK)
    {
        (void) MEMMAN_API_MemoryPoolDestroyP(f_json_mem_pool);
        (void) MEMMAN_API_Term();
        if(cfg_file_handle != SYSTEMCONFIG_HANDLE_INVALID)
        {
            (void)SYSTEMCONFIG_CloseFile( cfg_file_handle);
        }
        (void) SYSTEMCONFIG_Term();
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : DestroyMemPool
 *****************************************************************************/
 /*!
 *  \brief          This function used to destroy the memory pool
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
static SYSTEM_STATUS DestroyMemPool(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION (("DestroyMemPool"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if( MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(f_json_mem_pool) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Cannot destroy the memory pool"));
    }
    else if( MEMMAN_API_STATUS_OK != MEMMAN_API_Term() )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Cannot open config file"));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS DpThreadPoolInit(void)
{
    SYSTEM_STATUS ret = DP_API_STATUS_NOT_OK;
    uint32_t string_len = 0U;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    THREADPOOL_API_POOLPARAMS pool_params = {{0}};
    THREADPOOL_ATTR_t pool_attr = {0};

    DIAG_DECLARE_FUNCTION (("DpThreadPoolInit"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Initialise Threadpool Component */
    if (!SYSTEM_STATUS_IS_OK((THREADPOOL_API_Init())))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("THREADPOOL_API_Init() failed"));
    }
    else
    {
        do
        {
            memset(&pool_params, 0, sizeof(THREADPOOL_API_POOLPARAMS));

            memset(&pool_attr, 0, sizeof(THREADPOOL_ATTR_t));

            string_len = sizeof(pool_params.pool_name);

            /* Read config file */
            if (!SYSTEM_STATUS_IS_OK( ret = SYSTEMCONFIG_Init() ))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Cannot init SYSTEMCONFIG"));
                break;
            }

            if( !SYSTEM_STATUS_IS_OK( ret = SYSTEMCONFIG_OpenFile( DP_THREADPOOL_CONFIG_FILE, &cfg_file_handle) ) )
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Cannot open config file"));
                cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
                break;
            }

            if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                        DP_THREADPOOL_SECTION_NAME,
                                                                        "DP_THREAD_STACKSIZE",
                                                                        &pool_attr.stackSize)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get thread stack size flags"));
                break;
            }

            if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                        DP_THREADPOOL_SECTION_NAME,
                                                                        "DP_THREAD_PRIO",
                                                                        (uint32_t *) &pool_attr.threadprio)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get thread priority flags"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetStringValue(  cfg_file_handle,
                                                                         DP_THREADPOOL_SECTION_NAME,
                                                                         "DP_THREAD_NAME",
                                                                         &string_len,
                                                                         pool_params.pool_name)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get thread name"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                                         DP_THREADPOOL_SECTION_NAME,
                                                                         "DP_JOBS_PER_THREAD",
                                                                         (uint32_t *)&pool_attr.jobsPerThread)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get jobs_per_threads value"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue(  cfg_file_handle,
                                                                          DP_THREADPOOL_SECTION_NAME,
                                                                          "DP_SENDPOOL_THREAD_NUMBER",
                                                                          (uint32_t *)&pool_attr.maxThreads)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get the number of threads"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_GetIntegerValue(  cfg_file_handle,
                                                                          DP_THREADPOOL_SECTION_NAME,
                                                                          "DP_MAX_TOTAL_JOBS",
                                                                          (uint32_t *)&pool_attr.maxJobsTotal)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get the max number of jobs in queue"));
                break;
            }
            if ( !SYSTEM_STATUS_IS_OK(ret = SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to close config file"));
                break;
            }

            pool_attr.params = THREADPOOL_ATTR_THREADPRIO |
                               THREADPOOL_ATTR_MAXTHREADS |
                               THREADPOOL_ATTR_STACKSIZE |
                               THREADPOOL_ATTR_JOBSPERTHREAD |
                               THREADPOOL_ATTR_MAXJOBSTOTAL;
            pool_params.mem_alloc = DpThreadPoolMalloc;
            pool_params.mem_free = DpThreadPoolFree;
            pool_params.pool_attr = &pool_attr;
            if (!SYSTEM_STATUS_IS_OK(ret = THREADPOOL_API_CreatePool(&pool_params, &f_dp_threadpool_handle)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("THREADPOOL_API_CreatePool failed"));
                break;
            }
            else
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,("THREADPOOL_API_CreatePool Success"));
                ret = DP_API_STATUS_OK;
            }
        } while (0);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ret);
    return ret;
}

static void *DpThreadPoolMalloc(size_t size)
{
    DIAG_DECLARE_FUNCTION (("DpThreadPoolMalloc"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    return DPA_JSON_Malloc(size);
}

static void DpThreadPoolFree(void *ptr)
{
    DIAG_DECLARE_FUNCTION (("DpThreadPoolFree"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DPA_JSON_Free(ptr);

    return;
}

uint32_t DPA_JSON_GetThreadPoolHandle(void)
{
    return f_dp_threadpool_handle;
}

/******************************************************************************
 *  Function Name : NotifyErrorToApp
 *****************************************************************************/
 /*!
 *  \brief          This function used to notify application about occured error
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *****************************************************************************/
static void NotifyErrorToApp(DPA_JSON_REQUEST_PARAMS *request_params, char *error_msg)
{
    request_params->response_callback(request_params->user_data, HTTP_CODE_INTERNAL_ERROR, strlen(error_msg),
        "text/plain; charset=utf-8", true, NULL, error_msg, strlen(error_msg)+1, false);

}

/******************************************************************************
 *  Function Name : NotifyErrorToApp
 *****************************************************************************/
 /*!
 *  \brief             This function used to prepare service static queries
 *
 *  \param[IN]......void
 *
 *  \param[OUT]   void
 *
 *
 *****************************************************************************/
static void PrepareServiceStaticQueries(void)
{
    /* Prepare service Queries */
    DPA_JSON_PrepareServiceQueries();

    /* Prepare service Common Queries */
    DPA_JSON_PrepareCommonQueries();

    /* Prepare Content Static Queries */
    DPA_JSON_PrepareContentQueries();

    return ;
}

static SYSTEM_STATUS ReadDataProviderConfigValues(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t get_dpa_config_params = 0;
#ifdef ENABLE_REF_API_SUPPORT
    uint32_t get_ref_dpa_config_params = 0;
#endif

    DIAG_DECLARE_FUNCTION (("ReadDataProviderConfigValues"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    memset((void *)&dpa_config_params, 0, sizeof(DPA_CONFIG_PARAMS));

    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_Init()))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Cannot init SYSTEMCONFIG."));
    }
    else if(!SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_OpenFile( DPA_CONFIG_FILE, &cfg_file_handle)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Cannot open config file : [%s]\n", DPA_CONFIG_FILE));
        cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else if (!SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
              "DPA_DB", "NO_OF_PREPARE_STMT_SETS",
              &get_dpa_config_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to get NO_OF_PREPARE_STMT_SETS"));
    }
#ifdef ENABLE_REF_API_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
          "DPA_DB", "NO_OF_REF_PREPARE_STMT_SETS",
          &get_ref_dpa_config_params)))
    {
        get_ref_dpa_config_params = REF_MAX_PREPARE_STATEMENT_SETS;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Failed to get NO_OF_REF_PREPARE_STMT_SETS. using max value [%d]",REF_MAX_PREPARE_STATEMENT_SETS));
    }
#endif
    else if (!SYSTEM_STATUS_IS_OK( SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to close config file"));
    }
    else
    {
        dpa_config_params.max_prepare_statement_sets = (USHORT) get_dpa_config_params;
        DIAG_LOG_INFO(g_dp_diag_segment_id,("ReadDataProviderConfigValues : NO_OF_PREPARE_STMT_SETS[%d]",
            dpa_config_params.max_prepare_statement_sets));

        if (dpa_config_params.max_prepare_statement_sets <= MAX_PREPARE_STATEMENT_SETS)
        {
            status = DP_API_STATUS_OK;
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Error cofig NO_OF_PREPARE_STMT_SETS value should not be greater than [%d] ", MAX_PREPARE_STATEMENT_SETS));
        }
#ifdef ENABLE_REF_API_SUPPORT
        g_ref_dpa_config_params.ref_max_prepare_statement_sets = (USHORT) get_ref_dpa_config_params;
        if (g_ref_dpa_config_params.ref_max_prepare_statement_sets <= REF_MAX_PREPARE_STATEMENT_SETS)
        {
            status = DP_API_STATUS_OK;
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("NO_OF_REF_PREPARE_STMT_SETS configured[%d] max allowed[%d], using value[%d]. Please correct config file.",
                get_ref_dpa_config_params, REF_MAX_PREPARE_STATEMENT_SETS, REF_MAX_PREPARE_STATEMENT_SETS));
            get_ref_dpa_config_params = REF_MAX_PREPARE_STATEMENT_SETS;
        }
#endif
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

