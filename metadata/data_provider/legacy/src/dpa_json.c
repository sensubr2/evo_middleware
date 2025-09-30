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

/* ANSI Includes */
#include <stdio.h>
#include <time.h>

/* System Includes */
#include "type.h"
#include "apitype.h"

/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"

/* VWS Includes */
#include "vws_json.h"
#include "vws_mem.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiofs.h"
#include "apigui.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_list.h"
#include "lpsapi_series.h"

/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_pps.h"
#include "dpa_json_pps_set.h"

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
    DP_DECLARE_FUNCTION (("NotifyErrorToApp"));
    DP_LOG_FN_ENTRY ();

    DP_LOG_ERROR(("NotifyErrorToApp Entry - reason[%s] \n", error_msg));

    request_params->response_callback(request_params->user_data, HTTP_CODE_INTERNAL_ERROR, strlen(error_msg),
        "text/plain; charset=utf-8", true, NULL, error_msg, strlen(error_msg)+1, false);

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void NotifyStatusToApp(DPA_JSON_REQUEST_PARAMS *request_params,SYSTEM_STATUS status)
{
    USHORT http_status_code=HTTP_CODE_SUCCESS;
    UBYTE msg[DPA_JSON_ERROR_STR_LEN]={0};

    DP_DECLARE_FUNCTION (("NotifyErrorToApp"));
    DP_LOG_FN_ENTRY ();

    switch(status)
    {
        case DP_API_STATUS_OK:
             http_status_code=HTTP_CODE_SUCCESS;
        break;
        case DP_API_STATUS_INTERNAL_SERVER_ERROR:
        case DP_API_STATUS_NOT_OK:
            http_status_code=HTTP_CODE_INTERNAL_ERROR;
            strcpy(msg,(const char *)"DPA internal Error");
        break;
        case DP_API_STATUS_NOT_SUPPORTED:
            http_status_code=HTTP_CODE_MANDATORY_PARAM_MISSING;
            strcpy(msg,(const char *)"DPA internal Error");
        break;
        case DP_API_STATUS_INVALID_MANDATORY_PARAMETER:
            http_status_code=HTTP_CODE_MANDATORY_PARAM_MISSING;
            strcpy(msg,(const char *)"Mandatory parameter missing");
        break;
        default:
            http_status_code=HTTP_CODE_INTERNAL_ERROR;
            strcpy(msg,(const char *)"DPA internal Error");
    }
    request_params->response_callback(request_params->user_data, http_status_code, strlen(msg),
        "text/plain; charset=utf-8", true, NULL, msg, strlen(msg)+1, false);
    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
}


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
    UBYTE pps_status_msg[DPA_JSON_ERROR_STR_LEN]={0};

    DP_DECLARE_FUNCTION (("GetMetaData"));
    DP_LOG_FN_ENTRY ();

    if(params == NULL)
    {
        DP_LOG_ERROR(("GetMetaData: Invalied Params "));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        request_params = (DPA_JSON_REQUEST_PARAMS *)params;
        if (STRCMP(request_params->method, METHOD_GET))
        {
            if (STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_SERVICE,
                        DPA_JSON_REQUEST_PATH_SERVICE_LEN))
            {
                DP_LOG_INFO1(("Request for services, calling DPA_JSON_GetServiceList()"));
                if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_GetServiceList(request_params)))
                {
                    NotifyErrorToApp(request_params,"DPA Internal Error");
                }

#ifndef THREAD_POOL_ENABLE
                if (SYSTEM_STATUS_IS_OK(status))
#endif
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                        DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                        params = NULL;
                    }
                }
            }
            else if (STRNCMP((char*)request_params->path, DPA_JSON_REQUEST_PATH_CONTENT,
                        DPA_JSON_REQUEST_PATH_CONTENT_LEN))
            {
                DP_LOG_INFO1(("Request for content, calling DPA_JSON_GetContentList()"));
                if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_GetContentList(request_params)))
                {
                    NotifyErrorToApp(request_params,"DPA Internal Error");
                }

#ifndef THREAD_POOL_ENABLE
                if (SYSTEM_STATUS_IS_OK(status))
#endif
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                        DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                        params = NULL;
                    }
                }
            }
            else if(STRNCMP((char*)request_params->path, DPA_JSON_REQUEST_PATH_PPS, DPA_JSON_REQUEST_PATH_PPS_LEN))
            {
                if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_PPSGetList(request_params)))
                {
                    NotifyErrorToApp(request_params,"DPA Internal Error");
#ifdef THREAD_POOL_ENABLE
                    /*status NOT OK - free req param, status OK -pps will free after sending response */
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                        DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                        params = NULL;
                    }
#endif
                }
            }
            else
            {
                NotifyErrorToApp(request_params,"Method Not Implemented");
#ifndef THREAD_POOL_ENABLE
                if (SYSTEM_STATUS_IS_OK(status))
#endif
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                        DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                        params = NULL;
                    }
                }
            }
        }
        else if (STRCMP(request_params->method, METHOD_POST))
        {
            if(STRNCMP((char*)request_params->path, DPA_JSON_REQUEST_PATH_PPS, DPA_JSON_REQUEST_PATH_PPS_LEN))
            {
                if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_PPSProcessPostRequest(request_params,pps_status_msg)))
                 {
                       DP_PPS_ComposeJsonError(request_params,status,pps_status_msg);
#ifdef THREAD_POOL_ENABLE
                        /*status NOT OK - free req param, status OK -pps will free after sending response */
                        if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                        {
                            DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                        }
                        else
                        {
                            params = NULL;
                        }
#endif
                  }
            }
            else
            {
                NotifyErrorToApp(request_params,"Method Not Implemented");
#ifndef THREAD_POOL_ENABLE
                if (SYSTEM_STATUS_IS_OK(status))
#endif
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                         DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                        params = NULL;
                    }
                }
            }
        }
        else if (STRCMP(request_params->method, METHOD_DELETE))
        {
            if(STRNCMP((char*)request_params->path, DPA_JSON_REQUEST_PATH_PPS, DPA_JSON_REQUEST_PATH_PPS_LEN))
            {
                if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_PPSProcessDeleteRequest(request_params,pps_status_msg)))
                {
                    DP_PPS_ComposeJsonError(request_params,status,pps_status_msg);
                    #ifdef THREAD_POOL_ENABLE
                    /*status NOT OK - free req param, status OK -pps will free after sending response */
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                        DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                        params = NULL;
                    }
                    #endif
                }
            }
            else
            {
                NotifyErrorToApp(request_params,"Method Not Implemented");
                #ifndef THREAD_POOL_ENABLE
                if (SYSTEM_STATUS_IS_OK(status))
                #endif
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                        DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                        params = NULL;
                    }
                }
            }
        }
        else
        {
            NotifyErrorToApp(request_params,"Method Not Implemented");
#ifndef THREAD_POOL_ENABLE
                if (SYSTEM_STATUS_IS_OK(status))
#endif
                {
                    if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                    {
                         DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                    }
                    else
                    {
                         params = NULL;
                    }
                }
        }
        /*send the POST/PUT/DELETE callback*/
        if(SYSTEM_STATUS_IS_OK(status))
        {
            if(STRCMP(request_params->method, METHOD_POST)||STRCMP(request_params->method, METHOD_PUT)|| STRCMP(request_params->method, METHOD_DELETE))
            {
                NotifyStatusToApp(request_params,status);
                if (!SYSTEM_STATUS_IS_OK(VWS_free(params)))
                {
                    DP_LOG_ERROR(("GetMetaData: VWS_free failed "));
                }
                else
                {
                    params = NULL;
                }
            }
        }
      }
      return status;
}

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

    DP_DECLARE_FUNCTION (("DPA_JSON_Init"));
    DP_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK((status = DPA_CFG_MemPoolInit())))
        {
            DP_LOG_FATAL(("DPA_CFG_MemPoolInit() failed with status: 0x%08X", status));
            break;
        }

        /* Initialise Threadpool Component */
        if (!SYSTEM_STATUS_IS_OK((THREADPOOL_API_Init())))
        {
            DP_LOG_FATAL(("THREADPOOL_API_Init() failed"));
            break;
        }

        /* Create threadpool specific to DP */
        if (!SYSTEM_STATUS_IS_OK((status = DPA_CFG_ThreadPoolInit())))
        {
            DP_LOG_FATAL(("DPA_CFG_ThreadPoolInit() failed with status: 0x%08X", status));
            /* Destroy Memory Pool and exit with error */
            (void) DPA_CFG_MemPoolDestroy();
            /* Some error occured, make sure to terminate Threadpool Component */
            (void) THREADPOOL_API_Term();
            break;
        }

        if (!SYSTEM_STATUS_IS_OK((status = DPA_CFG_ClientConfigInit())))
        {
            DP_LOG_ERROR(("DPA_CFG_ClientConfigInit() failed with status: 0x%08X", status));
            /* Need not to break init process, cnfiguration will be done with default values */
        }

        /* Initialise the SDBM client for DP */
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_SDB_Init()))
        {
            DP_LOG_FATAL(("DPA_JSON_SDB_Init() failed with status: 0x%08X", status));
            break;
        }
        else
        {
            DP_LOG_INFO1(("DPA_JSON_SDB_Init() Successful"));
            status = DP_API_STATUS_OK;
        }
        /* Initialise PPS, register PCDB client for DP */
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_PPS_Init()))
        {
            DP_LOG_FATAL(("DPA_JSON_PPS_Init() failed with status: 0x%08X", status));
            break;
        }
    } while(0);

    DP_LOG_FN_EXIT(status);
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

    DP_DECLARE_FUNCTION (("DPA_JSON_Term"));
    DP_LOG_FN_ENTRY();

    do
    {
        /* Destroy the existing threadpool */
        if (!SYSTEM_STATUS_IS_OK((status = THREADPOOL_API_DestroyPool(g_dp_threadpool_handle))))
        {
            DP_LOG_FATAL(("THREADPOOL_API_DestroyPool() failed with status: 0x%08X", status));
            break;
        }

        /* Terminate the threadpool component */
        if (!SYSTEM_STATUS_IS_OK((status = THREADPOOL_API_Term())))
        {
            DP_LOG_FATAL(("THREADPOOL_API_Term() failed with status: 0x%08X", status));
            break;
        }

        /* De-register the SDBM client for DP */
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_SDB_Term()))
        {
            DP_LOG_FATAL(("DPA_JSON_SDB_Term() failed with status: 0x%08X", status));
            break;
        }
        /*Uninitialize PPS and De-register PCDB client for DP */
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_PPS_Term()))
        {
            DP_LOG_FATAL(("DPA_JSON_PPS_Term() failed with status: 0x%08X", status));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK((status = DPA_CFG_MemPoolDestroy())))
        {
            DP_LOG_FATAL(("DPA_CFG_MemPoolDestroy() failed with status: 0x%08X", status));
            break;
        }
    } while(0);

    DP_LOG_FN_EXIT(status);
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
    THREADPOOL_API_JOB_HANDLE job_handle;

    DP_DECLARE_FUNCTION (("DPA_JSON_GetList"));
    DP_LOG_FN_ENTRY();

#ifdef THREAD_POOL_ENABLE
    if(!(in_request_params) ||
        !(in_request_params->response_callback) ||
        !(in_request_params->user_data))
    {
        DP_LOG_ERROR(("DPA_JSON_GetList: Invalied Params "));
    }
    else if (g_is_dp_initialized)
    {
        (void) THREADPOOL_API_AddJob(  g_dp_threadpool_handle,
                                       THREADPOOL_HIGH_PRIORITY,
                                       (THREADPOOL_JOB_FUNC)GetMetaData,
                                       (void *) in_request_params,
                                       NULL,
                                       &job_handle);
        status = DP_API_STATUS_OK;
    }
    else
    {
        DP_LOG_ERROR(("DP is not initialized "));
    }
#else
    if(in_request_params && g_is_dp_initialized)
        status = GetMetaData((void *)in_request_params);
#endif /* THREAD_POOL_ENABLE */

    DP_LOG_FN_EXIT (status);
    return status;
}

