/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider
*  Task/Module Name    : SP
*  File Name           : vwss_sp.c
*  Author              : Anitha S
*  Originated          : 29-Oct-2013
*
*  Description         : This file provides the interfaces for initialization/
*                           termination of service provider module
*
******************************************************************************/

/* include files */
#include <errno.h>
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "vwss_api_types.h"
#include "vwss_api.h"
#include "vws_platform.h"
#include "sqlite3.h"
#include "vwss_sp.h"
#include "device.h"
#include "xtv1_037.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "locator.h"
#include "apippm.h"
#include "vws_mem.h"
#include "vws_json.h"
#include "vwss_sp_upm.h"
#include "vwss_sp_pps.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ccs.h"
#include "vwss_sp_peripherals.h"

#include "apitype.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "content_util.h"


#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_OPEN_APP_SUPPORT
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#endif

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/* App engine */
#include "appbase.h"
#include "streamstate.h"
#include "remoteaction.h"
#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#endif

#ifdef ENABLE_REF_API_SUPPORT
#include "streamstate.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_lib.h"
#include "vwss_sp_ref_household.h"
#include "vwss_sp_ref_user_profiles.h"
#include "vwss_sp_ref_notification.h"
#include "vwss_sp_ref_config.h"
#include "vwss_sp_ref_platform.h"
#include "vwss_sp_ref_test.h"
#include "vwss_sp_middleware_api.h"
#ifdef FEATURE_PRIVATE_REF_API
#include "vwss_private_api.h"
#endif /* FEATURE_PRIVATE_REF_API */
#ifdef ENABLE_CMAF_2_0
#include "cmaf_ref_plugin.h"
#endif
#endif

#include "vwss_sp_cmaf_services.h"
#include "vwss_sp_jspa.h"
#include "vwss_diag.h"
#include "vws_cmn_cfg.h"
#ifdef ENABLE_SYNC_AND_GO
#include "vwss_transcoder.h"
#endif

#include "vwss_sp_ccs_async_resp.h"
#include "vwss_ctx_cache.h"
#include "vwss_sp_ref_ctx_cache.h"
#ifdef FEATURE_OPEN_APP_SUPPORT
#include "ppm_helper.h"
#include "vwss_sp_ref_vod_booking.h"
#endif
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
#include  "vwss_sp_ref_linear_booking.h"
#endif



#include <fcntl.h>

/* Threadpool Includes */
#include "threadpool_api.h"

#define SP_THREADPOOL_CONFIG_FILE       "thread_pool_config.cfg"
#define SP_THREADPOOL_SECTION_NAME      "SP_SYSTEMUTIL_THREAD"

SYSTEMUTIL_THR_Mutex_t f_pmutex_cmaf_service = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
//later camf service multex will be removed and app srv mutex will be used
SYSTEMUTIL_THR_Mutex_t f_pmutex_app_srv = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static PPM_API_STATUS PPMNotificationListener(PPM_API_NOTIFICATION_PAYLOAD  *payload);

/************************internal variables**********************************/
static PPM_API_CLIENT_HANDLE f_ppm_clienthandle = PPM_API_INVALID_HANDLE;
static THREADPOOL_API_POOLHANDLE f_sp_threadpool_handle = 0U;

/************************internal functions**********************************/
static SYSTEM_STATUS ProcessSPRequest(void *req_params);
static SYSTEM_STATUS SpThreadPoolInit(void);
static void *SpThreadPoolMalloc(size_t size);
static void SpThreadPoolFree(void *ptr);

static int VWSS_fifo_WriteFD=-1;
static const char f_vwss_config_filename[] = "vwss.cfg";


/******************************************************************************
 *  Function Name : PPMNotificationListener
 *****************************************************************************/
 /*!
 *  \brief          This function listens to notifications from PPM
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         PPM_API_STATUS_OK - Upon success.
 *                  PPM_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post
 *
 *****************************************************************************/
static PPM_API_STATUS PPMNotificationListener(PPM_API_NOTIFICATION_PAYLOAD  *payload)
{
    PPM_API_STATUS status = PPM_API_STATUS_OK;

    VWSS_DECLARE_FN();
    VWSS_LOG_INFO(("PPMNotificationListener recieved notification for %d",payload->type));

#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_NOTIFICATION_SERVER_SUPPORT)
    if (!SYSTEM_STATUS_IS_OK(VWSS_SP_Ref_NotifyPlannerUpdate(payload)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_NotifyPlannerUpdate Failed "));
    }
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
    VWSS_SP_REF_VOD_UpdateDownloadStatus(payload);
#endif
    /* TODO:  PPS service provider use cases for handling this notification is TBD */
    return status;
}

/******************************************************************************
 *  Function Name : SpThreadPoolInit
 *****************************************************************************/
 /*!
 *  \brief          This function listens to notifications from PPM
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS SpThreadPoolInit(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint32_t string_len = 0U;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    THREADPOOL_API_POOLPARAMS pool_params;
    THREADPOOL_ATTR_t pool_attr;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((THREADPOOL_API_Init())))
    {
        VWSS_LOG_ERROR(("THREADPOOL_API_Init() failed"));
    }
    else
    {
        do
        {
            memset(&pool_params, 0, sizeof(THREADPOOL_API_POOLPARAMS));

            memset(&pool_attr, 0, sizeof(THREADPOOL_ATTR_t));

            string_len = sizeof(pool_params.pool_name);

            /* Read config file */
            if (!SYSTEM_STATUS_IS_OK( status = SYSTEMCONFIG_Init() ))
            {
                VWSS_LOG_ERROR(("Cannot init SYSTEMCONFIG"));
                break;
            }

            if( !SYSTEM_STATUS_IS_OK( status = SYSTEMCONFIG_OpenFile( SP_THREADPOOL_CONFIG_FILE, &cfg_file_handle) ) )
            {
                VWSS_LOG_ERROR(("Cannot open config file"));
                cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
                break;
            }

            if( !SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                        SP_THREADPOOL_SECTION_NAME,
                                                                        "SP_THREAD_STACKSIZE",
                                                                        &pool_attr.stackSize)))
            {
                VWSS_LOG_ERROR(("Failed to get thread stack size flags"));
                break;
            }

            if( !SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                        SP_THREADPOOL_SECTION_NAME,
                                                                        "SP_THREAD_PRIO",
                                                                        (uint32_t *) &pool_attr.threadprio)))
            {
                VWSS_LOG_ERROR(("Failed to get thread priority flags"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_GetStringValue(  cfg_file_handle,
                                                                         SP_THREADPOOL_SECTION_NAME,
                                                                         "SP_THREAD_NAME",
                                                                         &string_len,
                                                                         pool_params.pool_name)))
            {
                VWSS_LOG_ERROR(("Failed to get thread name"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_GetIntegerValue( cfg_file_handle,
                                                                         SP_THREADPOOL_SECTION_NAME,
                                                                         "SP_JOBS_PER_THREAD",
                                                                         (uint32_t *)&pool_attr.jobsPerThread)))
            {
                VWSS_LOG_ERROR(("Failed to get jobs_per_threads value"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_GetIntegerValue(  cfg_file_handle,
                                                                          SP_THREADPOOL_SECTION_NAME,
                                                                          "SP_SENDPOOL_THREAD_NUMBER",
                                                                          (uint32_t *)&pool_attr.maxThreads)))
            {
                VWSS_LOG_ERROR(("Failed to get the number of threads"));
                break;
            }
            if( !SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_GetIntegerValue(  cfg_file_handle,
                                                                          SP_THREADPOOL_SECTION_NAME,
                                                                          "SP_MAX_TOTAL_JOBS",
                                                                          (uint32_t *)&pool_attr.maxJobsTotal)))
            {
                VWSS_LOG_ERROR(("Failed to get the max number of jobs in queue"));
                break;
            }
            if ( !SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_CloseFile( cfg_file_handle ) ) )
            {
                VWSS_LOG_ERROR(("Failed to close config file"));
                break;
            }

            pool_attr.params = THREADPOOL_ATTR_THREADPRIO |
                               THREADPOOL_ATTR_MAXTHREADS |
                               THREADPOOL_ATTR_STACKSIZE |
                               THREADPOOL_ATTR_JOBSPERTHREAD |
                               THREADPOOL_ATTR_MAXJOBSTOTAL;
            pool_params.mem_alloc = SpThreadPoolMalloc;
            pool_params.mem_free = SpThreadPoolFree;
            pool_params.pool_attr = &pool_attr;
            if (!SYSTEM_STATUS_IS_OK(status = THREADPOOL_API_CreatePool(&pool_params, &f_sp_threadpool_handle)))
            {
                VWSS_LOG_ERROR(("THREADPOOL_API_CreatePool failed"));
                break;
            }
            else
            {
                VWSS_LOG_INFO(("THREADPOOL_API_CreatePool Success"));
                status = VWSS_API_STATUS_OK;
            }
        } while (0);
    }

    VWSS_LOG_RETURN(("status=0x%08x", status));
    VWSS_LOG_FN_EXIT(status);

    return status;
}

static void *SpThreadPoolMalloc(size_t size)
{
    void *new_mem_ptr = NULL;

    VWSS_DECLARE_FN();

    if(NULL == (new_mem_ptr = VWS_alloc(size)))
    {
        VWSS_LOG_ERROR(("SpThreadPoolMalloc() Failed \n"));
    }
    else
    {
        VWSS_LOG_INFO(("SpThreadPoolMalloc() Success for [%u] bytes [%u] new_mem_ptr \n", size, new_mem_ptr));
    }

    return new_mem_ptr;
}

static void SpThreadPoolFree(void *ptr)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_free(ptr)))
    {
        VWSS_LOG_ERROR(("SpThreadPoolFree() Failed for ptr[%u]",ptr));
    }

    return ;
}

/******************************************************************************
 *  Function Name : VWSS_SP_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Service Provider Agent
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           VWSS client is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Init(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_DECLARE_FN();

    if (VWS_STATUS_OK == SpThreadPoolInit())
    {
        VWSS_LOG_ERROR(("SP thread pool init() Failed with status: 0x%08X\n",status));
        return status;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_JSPA_Init()))
    {
        VWSS_LOG_ERROR(("JSPA Init Failed!!!"));
        /* As modules are independent, failure of one does not stop other.
           Failure to initialize is handled inside the module with appropriate
           error codes.
         */
    }

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    else if (!(PPM_API_STATUS_OK == (status = PPM_API_Init()) ||
            (PPM_API_STATUS_ALREADY_INTIALIZED == status)))
    {
        VWSS_LOG_ERROR(("PPM_API_Init() Failed"));
    }
    else if (PPM_API_STATUS_OK !=
             PPM_API_RegisterClient("VWS_SP_PPS", &f_ppm_clienthandle))
    {
        VWSS_LOG_ERROR(("PPM_API_RegisterClient() Failed"));
    }
    else if (PPM_API_STATUS_OK !=
             PPM_API_RegisterNotificationListener(f_ppm_clienthandle,
                                                  PPMNotificationListener))
    {
        VWSS_LOG_ERROR(("PPM_API_RegisterNotificationListener() Failed"));
    }
#endif

    /*FIFO Creation*/
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_ConfigureFifoDevice()))
    {
        VWSS_LOG_ERROR(("VWSS_SP_ConfigureFifoDevice  Failed"));
    }

#ifdef ENABLE_SYNC_AND_GO
    if (!SYSTEM_STATUS_IS_OK(status =VWSS_TranscodingInit()))
    {
        VWSS_LOG_ERROR(("VWSS_TranscodingInit Failed"));
    }
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
    if (OK != HTTPCLIENT_API_Initialise())
    {
        VWSS_LOG_ERROR(("HTTPCLIENT_API_Initialise() Failed"));
    }
    if (!SYSTEM_STATUS_IS_OK(status =VWSS_SP_REF_VOD_Init()))
    {
        VWSS_LOG_ERROR(("VWSS_SP_REF_VOD_BookingInit Failed"));
    }
#endif

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
    if (!SYSTEM_STATUS_IS_OK(status =VWSS_SP_REF_LINEAR_BookingInit()))
    {
        VWSS_LOG_ERROR(("VWSS_SP_REF_LINEAR_BookingInit Failed"));
    }
#endif
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_InitCtxCache()))
    {
        VWSS_LOG_ERROR(("VWSS_SP_InitCtxCache  Failed"));
    }
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_REF_InitCtxCache()))
    {
        VWSS_LOG_ERROR(("VWSS_SP_REF_InitCtxCache  Failed"));
    }
    if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_MutexInit(&f_pmutex_cmaf_service, NULL, NULL)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Init failed in system mutex init !..."));
    }
    if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_MutexInit(&f_pmutex_cmaf_service, NULL, NULL)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Init failed in system mutex init !..."));
    }
    if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_MutexInit(&f_pmutex_app_srv, NULL, NULL)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Init failed in system mutex init !..."));
    }
#if defined (ENABLE_REF_API_SUPPORT) && defined(ENABLE_CMAF_2_0)
    if (!SYSTEM_STATUS_IS_OK(status = cmaf_ref_plugin_init()))
    {
        VWSS_LOG_ERROR(("cmaf_ref_plugin_init failed !"));
    }
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_SP_Term
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  terminate the Service Provider Agent
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           VWSS client is termination.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_Term(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_DECLARE_FN();

#ifdef FEATURE_VOD_DLD_SUPPORT
    VWSS_SP_REF_VOD_Term();
    HTTPCLIENT_API_Terminate();
#endif

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    if (PPM_API_STATUS_OK != PPM_API_Terminate())
    {
        VWSS_LOG_INFO(("PPM_API_Terminate() Failed"));
    }
    else if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(f_ppm_clienthandle))
    {
        VWSS_LOG_INFO(("PPM_API_UnRegisterClient() Failed"));
    }
    else
#endif
    if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_CloseFifoDevice()))
    {
        VWSS_LOG_ERROR(("CloseFifo  Failed"));
    }

/* Destroy mempool allocated for Service Provider Thread Pool */
    if (f_sp_threadpool_handle &&
        !SYSTEM_STATUS_IS_OK(THREADPOOL_API_DestroyPool(f_sp_threadpool_handle)))
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("THREADPOOL_API_DestroyPool() Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(THREADPOOL_API_Term()))
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("THREADPOOL_API_Term() Failed"));
    }

#if defined (ENABLE_REF_API_SUPPORT) && defined(ENABLE_CMAF_2_0)
    if (!SYSTEM_STATUS_IS_OK(status = cmaf_ref_plugin_term()))
    {
        VWSS_LOG_ERROR(("cmaf_ref_plugin_init failed !"));
    }
#endif

#if defined (ENABLE_REF_API_SUPPORT) && defined(FEATURE_WIFI_USB_CLIENT_SUPPORT)
    ENGAPIWifiRegisterStatusHandler(NULL);
#endif

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_SP_ExecuteRequest
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to assign the job
 *                  to thread pool
 *
 *  \param[IN]      VWSS_SP_REQUEST_PARAMS
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *
 *  \pre            None.
 *
 *  \post           Post the job to thread pool.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_ExecuteRequest(VWSS_SP_REQUEST_PARAMS *in_request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();

    THREADPOOL_API_JOB_HANDLE job_handle;

    if(VALIDATE_IN_PARAMS(in_request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is NULL"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(  f_sp_threadpool_handle,
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)ProcessSPRequest,
                                       (void *) in_request_params,
                                       NULL,
                                       &job_handle);

        status = VWSS_API_STATUS_OK;
#else
         status=ProcessSPRequest((void *)in_request_params);
#endif /* THREAD_POOL_ENABLE */
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : ProcessSPRequest
 *****************************************************************************/
 /*!
 *  \brief          This function used to redirect the query to corresponding
 *                  service.
 *
 *  \param[IN]      SP_VWSS_REQUEST_PARAMS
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
static SYSTEM_STATUS ProcessSPRequest(void *req_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_SP_REQUEST_PARAMS *params = (VWSS_SP_REQUEST_PARAMS *)req_params;
    bool delete_request = true;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("ProcessSPRequest Path - > %s \n",params->path));
    if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_UPM_CONFIG,
                strlen(VWSS_SP_REQUEST_PATH_UPM_CONFIG)) == 0)
    {
       status = VWSS_SP_UPM_ProcessRequest(params);
    }
    else if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_UPM,
                strlen(VWSS_SP_REQUEST_PATH_UPM)) == 0)
    {
         status = VWSS_SP_UPM_ProcessRequest(params);
    }

#ifdef ENABLE_REF_API_SUPPORT
    else if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_REF_CONFIG,
        strlen(VWSS_SP_REQUEST_PATH_REF_CONFIG)) == 0)
    {
        status = VWSS_SP_REF_Config_ProcessRequest(params);
    }
#ifdef ENABLE_CMAF_2_0
    else if (strncmp((char *)params->path, VWSS_SP_REF_REQUEST_PATH_APPLICATIONS,
        strlen(VWSS_SP_REF_REQUEST_PATH_APPLICATIONS)) == 0)
    {
        delete_request = false;
        status = cmaf_ref_plugin_ExecuteRequest(params);
    }
#endif
#endif

#ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
    else if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_PPS,
                     strlen(VWSS_SP_REQUEST_PATH_PPS)) == 0)
    {
        status = VWSS_SP_PPS_ProcessRequest(params);
    }
#endif
    else if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_HEP,
                     strlen(VWSS_SP_REQUEST_PATH_HEP)) == 0)
    {
        status = VWSS_SP_HEP_ProcessRequest(params);
    }
    else if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_CCS,
                strlen(VWSS_SP_REQUEST_PATH_CCS)) == 0)
    {
        status = VWSS_SP_CCS_ProcessRequest(params);
    }
    else if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_CMAF,
                strlen(VWSS_SP_REQUEST_PATH_CMAF)) == 0)
    {
        status = VWSS_SP_CMAF_SERVICES_ProcessRequest(params);
    }
    else if (IS_STARTS_WITH(params->path, VWSS_JSPA_CMD_PREFIX))
    {
        status = VWSS_SP_JSPA_ProcessRequest(params);
    }
#ifdef ENABLE_REF_API_SUPPORT
    else if (IS_STARTS_WITH(params->path, VWSS_SP_REQUEST_APPSRV_PATH))
    {
        status = VWSS_SP_APP_SRV_ProcessRequest(params);
    }
#endif
#ifdef FEATURE_CMAF
    else if (strncmp((char *)params->path, VWSS_SP_REQUEST_PATH_CMAF_1_0,
                strlen(VWSS_SP_REQUEST_PATH_CMAF_1_0)) == 0)
    {
        status = VWSS_SP_CMAF_1_0_ProcessRequest(params);
    }
#endif
#ifdef ENABLE_NOTIFICATION_SERVER_SUPPORT
    else if (IS_STARTS_WITH(params->path, VWSS_SP_REQUEST_PATH_TMS))
    {
        status = VWSS_SP_TMS_ProcessRequest(params);
    }
#endif
#ifdef ENABLE_REF_API_SUPPORT
#ifdef ENABLE_CMAF_2_0
    else if ((IS_STARTS_WITH((char*)params->path, VWSS_SP_REQUEST_PATH_DEVICES)) && (IS_CONTAINS_WITH((char*)params->path, VWSS_SP_REQUEST_PATH_PACKAGES)))
    {
        delete_request = false;
        status = cmaf_ref_plugin_ExecuteRequest(params);
    }
#endif
    else if ((IS_STARTS_WITH((char*)params->path, REF_REQ_PATH_DEVICES)) && (!IS_CONTAINS_WITH((char*)params->path, REF_REQ_PERIPHERALS)))
    {
        status = VWSS_SP_Ref_Devices_ProcessRequest(params);
    }

#if defined (FEATURE_ENABLE_REF_QUERY_BASED_COMPONENT_TESTING) || defined(ENABLE_VWS_MEMORY_PROFILING)
    else if (IS_STARTS_WITH((char*)params->path, REF_REQ_PATH_TEST))
    {
        status = VWSS_SP_Ref_Test_ProcessRequest(params);
    }
#endif
#ifdef FEATURE_PRIVATE_REF_API
    else if (IS_STARTS_WITH((char*)params->path, REF_REQ_PATH_PRIVATE))
    {
        status = VWSS_SP_Ref_Private_ProcessRequest(params);
    }
#endif /* FEATURE_PRIVATE_REF_API */
    else if((IS_STARTS_WITH((char*)params->path, REF_REQ_PATH_PLATFORM)))
    {
        status = VWSS_SP_Ref_Platform_ProcessRequest(params);
    }
#endif
    else if (IS_STARTS_WITH(params->path, VWSS_SP_REQUEST_PATH_DEVICES))
    {
        status = VWSS_SP_Peripherals_ProcessRequest(params);
    }
#ifdef ENABLE_REF_API_SUPPORT
    else if (IS_STARTS_WITH(params->path, REF_REQ_PATH_AGG_LIBRARY) &&
             !IS_STARTS_WITH(params->path, REF_REQ_PATH_AGG_LIBRARY_PLANNER) && /* planner request should be rejected */
             !IS_STARTS_WITH(params->path, REF_REQ_PATH_AGG_LIBRARY_RESOLVE_CONFLICT)) /* conflict request should be rejected */
    {
        status = VWSS_SP_REF_Booking_ProcessRequest(params);
    }
#ifdef ENABLE_UNIFIED_CONFLICT_HANDLING
    else if (IS_STARTS_WITH((char *)params->path, REF_REQ_PATH_AGG_LIBRARY_RESOLVE_CONFLICT))
    {
        /* make delete_request as false as this memory will be free inside this function.
         * Otherwise this will cause double free & illegal memory free issue */
        delete_request = false;
        status = VWSS_SP_REF_ResolveConflict_ProcessRequest(params);
    }
#endif /* ENABLE_UNIFIED_CONFLICT_HANDLING */
    else if (IS_STARTS_WITH(params->path, REF_REQ_PATH_HOUSEHOLD))
    {
        status = VWSS_SP_Ref_Household_ProcessRequest(params);
    }
    else if (IS_STARTS_WITH(params->path, VWSS_SP_REF_REQUEST_PATH_USER_PROFILES))
    {
        status = VWSS_SP_Ref_User_Profiles_ProcessRequest(params);
    }
    else if (IS_STARTS_WITH((char*)params->path, VWSS_SP_REF_REQUEST_MIDDLEWARE_API))
    {
        status = VWSS_SP_Middleware_API_ProcessRequest(params);
    }
#endif
    else
    {
        VWSS_LOG_ERROR(("Unknown Path[%s]", params->path));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
#ifdef ENABLE_REF_API_SUPPORT
        status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        VWSS_API_REF_FormAndSendHttpResponse(&(params->response_callback), params->user_data, status);
#endif
    }
#ifndef THREAD_POOL_ENABLE
    if (SYSTEM_STATUS_IS_OK(status))
#endif
    {
        if(delete_request)
        {
            if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
            {
                VWSS_LOG_ERROR(("ProcessSPRequest: VWS_free failed 0x%x", status));
            }
            else
            {
                params = NULL;
            }
        }
    }
    return status;
}


/******************************************************************************
 *  Function Name : GetPPMClientHandle
 *****************************************************************************/
 /*!
 *  \brief          This function used to get ppm client
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         PPM_API_CLIENT_HANDLE
 *
 *  \pre            PPM initialization.
 *
 *  \post           JSON Response.
 *
 *****************************************************************************/
uint32_t GetPPMClientHandle(void)
{
    return f_ppm_clienthandle;

}

#ifdef THREAD_POOL_ENABLE
uint32_t VWSS_SP_GetThreadPoolHandle(void)
{
    return f_sp_threadpool_handle;
}
#endif


SYSTEM_STATUS VWSS_SP_ConfigureFifoDevice(void)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    char vws_fifo_file_name[VWSS_MAX_FIFO_LENGTH]={0};
    SYSTEMCONFIG_HANDLE  config_handle= SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t len=VWSS_MAX_FIFO_LENGTH;
    VWSS_LOG_FN_ENTRY();


    ret_status = SYSTEMCONFIG_OpenFile(f_vwss_config_filename, &config_handle);
    if( SYSTEM_STATUS_IS_OK(ret_status))
    {
        if((SYSTEMCONFIG_GetStringValue(config_handle,"VWSS_COMMON","VWSS_FIFO_FILE_NAME",&len,vws_fifo_file_name))!= SYSTEMCONFIG_STATUS_OK)
         {
                        VWSS_LOG_ERROR(("ERROR in reading  FIFO NAME  from vwss.cfg, default to \n"));
                	ret_status = VWSS_API_STATUS_ERROR;
         }
         else
         {
    		VWSS_fifo_WriteFD = open(vws_fifo_file_name,(int)((unsigned int)O_WRONLY | (unsigned int)O_NONBLOCK));
    		if (-1 == VWSS_fifo_WriteFD)
    		{
         		ret_status = VWSS_API_STATUS_ERROR;
         		VWSS_LOG_ERROR(("Error in openoing fifo %s %d",vws_fifo_file_name,errno));
    		}
         }

         SYSTEMCONFIG_CloseFile(config_handle);

    }
    else
    {
                VWSS_LOG_ERROR(("ERROR in opening vws.cfg"));
                ret_status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT((ret_status));
    return ret_status;

}

SYSTEM_STATUS VWSS_SP_CloseFifoDevice()
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if (VWSS_fifo_WriteFD > 0)
    {
        if (0 != close((int)VWSS_fifo_WriteFD))
        {
            ret_status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("Error in closing  fifo fd %d",VWSS_fifo_WriteFD));
        }
    }

    VWSS_fifo_WriteFD=-1;
    VWSS_LOG_FN_EXIT((ret_status));
    return ret_status;
}

SYSTEM_STATUS  VWSS_SP_GetFifoconfiguration(int *WriteFD)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();
    if(VWSS_fifo_WriteFD>0)

          *WriteFD=VWSS_fifo_WriteFD;
    else
	ret_status=VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_EXIT((ret_status));
    return ret_status;

}
