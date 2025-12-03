

/*****************************************************************************
 * *  Copyright (c) 2020  : SYNAMEDIA
 * *
 * *  P R O P R I E T A R Y        C O N F I D E N T I A L
 * *
 * *  The copyright of this document is vested in SYNAMEDIA Limited without
 * *  whose prior written permission its contents must not be published,adapted
 * *  or reproduced in any form or disclosed or issued to any third party.
 * ******************************************************************************
 * *
 * *  Task/Module Name    :  iris-mpl-http-wrapper
 * *  File Name           :  iris-mpl-http-wrapper.c
 * *
 * *  Description         : Wrapper Interface for open source Http lib
 * *                      :
 * ******************************************************************************/

#include <string.h>
#include "http_api_async.h"
#include "iris-mpl-http-wrapper.h"
#include "iris-mpl-http-wrapper-impl.h"
#include "iris-impl-util-log.h"
#include "iris-impl-common.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
/*Uncomment below macro to enable Http curl debus*/
//#define ENABLE_HTTP_CURL_VERBOSE

/*@brief IRIS MPL SysInfo diag id for logs*/
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_http_IMPL_logging_id

#define IRIS_MPL_HTTP_SEGMENT_NAME                     "MPL_HTTP"

#define IRIS_MPL_HTTP_THREAD_UCOS_PRIORITY_247                  247
#define IRIS_MPL_HTTP_THREAD_UCOS_PRIORITY_141                  141
#define IRIS_MPL_HTTP_THREAD_UCOS_PRIORITY_149                  149

#define IRIS_MPL_HTTP_THREAD_SERVICES_DLD_POSIX_PRIORITY        5
#define IRIS_MPL_HTTP_THREAD_AD_DECISION_POSIX_PRIORITY         49
#define IRIS_MPL_HTTP_THREAD_AD_REPORTING_POSIX_PRIORITY        46

/*@brief To check if the IRIS_MPL-HTTP is initialized*/
#define IRIS_MPL_HTTP_WRAPPER_IS_READY()        ((f_IRIS_MPL_HTTP_init_ref_count > 0) ? true : false)

/*@brief macro to get the request method string*/
#define IRIS_MPL_HTTP_WRAPPER_METHOD_STR(r_method)           ((r_method == IRIS_MPL_HTTP_OPT_NOBODY) ? "HEAD" :\
                                                         (r_method == IRIS_MPL_HTTP_OPT_HTTPGET) ? "GET" :\
                                                         (r_method == IRIS_MPL_HTTP_OPT_POST) ? "POST" :\
                                                         (r_method == IRIS_MPL_HTTP_OPT_HTTPPOST) ? "PUT" :\
                                                         (r_method == IRIS_MPL_HTTP_OPT_UPLOAD) ? "UPLOAD" : "NONE")


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/*****************************************************************************
 *  Local variables
 *****************************************************************************/

/*@brief reference count to avoid multiple Init and Term from IRIS_MPL HTTP Wrapper Clients*/
static uint32_t f_IRIS_MPL_HTTP_init_ref_count = 0U;

/*Mutex lock for IRIS_MPL HTTP Wrapper*/
static SYSTEMUTIL_THR_Mutex_t f_IRIS_MPL_HTTP_mutex_lock = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/*Queue handle for async request*/
static HTTP_API_ASYNC_Handle_t *f_iris_mpl_http_queue_handle = NULL;

/*@brief IRIS MPL http diag id for logs*/
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_http_IMPL_logging_id;

/*****************************************************************************
 *  Function Name : iris_http_SetOptions
 ****************************************************************************/
static SYSTEM_STATUS iris_http_SetOptions(HTTP_API_Handle_t *session_handle, IRIS_MPL_HTTP_REQ_INFO *http_req_info)
{
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;
    HTTP_API_Option_t httpc_method;
    uint32_t idx;
    HTTP_API_Option_t httpc_option;
    uint32_t number_of_generic_options;
    IRIS_MPL_HTTP_OPTION_VALUES generic_options [] = {
                                                {HTTP_API_OPT_URL, (void*)http_req_info->url},
                                                {HTTP_API_OPT_ERRORBUFFER, (void*)http_req_info->error_buffer},
#ifdef ENABLE_HTTP_CURL_VERBOSE
                                                {HTTP_API_OPT_VERBOSE, (void*)1},
#endif
                                                {HTTP_API_OPT_SECURITY_MODE, (void*)HTTP_API_SECURITY_MODE_CLEAR_SCHEME}
                                            };
    
    IRIS_LOG_FN_ENTRY("iris_http_SetOptions");

    /*Convert Request Method*/
    httpc_method = (HTTP_API_Option_t)http_req_info->req_method;

    /*Set the request method type*/
    IRIS_LOG_INFO(("Setting request method[%u] handle[0x%x]..", httpc_method, session_handle));
    http_status = HTTP_API_Setopt(session_handle, httpc_method, 1);
    IRIS_CHECK_STATUS_AB(http_status, "Failed to set request method[%u] handle[0x%x]..!!", httpc_method, session_handle);

    IRIS_CHECK_XERR_COND_MSG((http_req_info->url != NULL), "Invalid URL Address..!!");

#ifdef IRIS_HTTP_USE_SSL
    if ( (IS_IRIS_STR_EQ(http_req_info->url, IRIS_HTTPS_PREFIX_LOWER_CASE)) ||
            (IS_IRIS_STR_EQ(http_req_info->url, IRIS_HTTPS_PREFIX_LOWER_CASE)))
    {
        /*Set the valid curl ssl version for https url request support */
        IRIS_LOG_INFO(("Setting http option[HTTP_API_OPT_SSLVERSION] Version[HTTP_API_SSLVERSION_TLSv1_2].."));
        http_status = HTTP_API_Setopt(session_handle, HTTP_API_OPT_SSLVERSION,HTTP_API_SSLVERSION_TLSv1_2);
        IRIS_CHECK_STATUS_AB(http_status, "Failed to set option[%u] handle[0x%x]..!!", httpc_option, session_handle);

        IRIS_LOG_INFO(("Setting http option[HTTP_API_OPT_SSL_VERIFYHOST] value[0].."));
        http_status = HTTP_API_Setopt(session_handle, HTTP_API_OPT_SSL_VERIFYHOST,0);
        IRIS_CHECK_STATUS_AB(http_status, "Failed to set option[%u] handle[0x%x]..!!", httpc_option, session_handle);

        IRIS_LOG_INFO(("Setting http option[HTTP_API_OPT_SSL_VERIFYPEER] value[0].."));
        http_status = HTTP_API_Setopt(session_handle, HTTP_API_OPT_SSL_VERIFYPEER,0);
        IRIS_CHECK_STATUS_AB(http_status, "Failed to set option[%u] handle[0x%x]..!!", httpc_option, session_handle);
    }
#endif /* IRIS_HTTP_USE_SSL */
    /*Set user options*/
    IRIS_LOG_INFO(("Total number of user options[%u] handle[0x%x]", http_req_info->num_of_options, session_handle));
    for(idx = 0U; idx < http_req_info->num_of_options; idx++)
    {
        /*Convert http option*/
        httpc_option = (HTTP_API_Option_t)http_req_info->option_values[idx].http_option;

        if(httpc_option != HTTP_API_OPT_NONE)
        {
            IRIS_LOG_INFO(("Setting http option[%u] handle[0x%x]..", httpc_option, session_handle));
            http_status = HTTP_API_Setopt(session_handle, httpc_option, http_req_info->option_values[idx].option_value);
            IRIS_CHECK_STATUS_AB(http_status, "Failed to set option[%u] handle[0x%x]..!!", httpc_option, session_handle);
        }
    }

    /*Set Generic Options*/
    number_of_generic_options = sizeof(generic_options)/sizeof(IRIS_MPL_HTTP_OPTION_VALUES);
    IRIS_LOG_INFO(("Total number of generic options[%u] handle[0x%x]", number_of_generic_options, session_handle));
    for(idx = 0U; idx < number_of_generic_options; idx++)
    {
        if(generic_options[idx].http_option != IRIS_MPL_HTTP_OPT_NONE)
        {
            IRIS_LOG_INFO(("Setting http option[%u] handle[0x%x]..", generic_options[idx].http_option, session_handle));
            http_status = HTTP_API_Setopt(session_handle, generic_options[idx].http_option, generic_options[idx].option_value);
            IRIS_CHECK_STATUS_AB(http_status, "Failed to set option[%u] handle[0x%x]..!!", generic_options[idx].http_option, session_handle);
        }
    }

    /*Finally set the status to OK*/
    http_status = HTTP_API_E_OK;

EXIT_POINT:
    IRIS_LOG_FN_EXIT(http_status);
    return http_status;
}

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : IRIS_MPL_HTTP_WRAPPER_Init
 *****************************************************************************/
 /*!
 *  \brief      brief Initializes the MPL HTTP wrapper interface.
 *              All clients should call this before any further HTTP wrapper calls
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/

IRIS_IMPL_STATUS IRIS_MPL_HTTP_WRAPPER_Init (void)
{

    IRIS_IMPL_STATUS iris_status = IRIS_IMPL_STATUS_FAILED;
    SYSTEM_STATUS http_status = HTTP_API_E_FAILED_INIT;
    uint32_t maxReqNb = 0U;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_WRAPPER_Init");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Initialize only if it was not initialized before*/
    if(f_IRIS_MPL_HTTP_init_ref_count == 0U)
    {

        iris_status = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(IRIS_MPL_HTTP_SEGMENT_NAME,
                                                                    (uint32_t)strlen(IRIS_MPL_HTTP_SEGMENT_NAME),
                                                                    &g_IRIS_http_IMPL_logging_id);
        IRIS_CHECK_STATUS_AB(iris_status,
                "IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) FAILED, status:0X%X",
                IRIS_MPL_HTTP_SEGMENT_NAME, iris_status);

        /*Initialize HTTP Client*/
        IRIS_LOG_INFO(("Initializing HTTP Client.."));
        http_status = HTTP_API_Init();
        IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_IMPL_STATUS_FAILED, "HTTP_API_Init Failed..!!");

        /*Initialize HTTP Async Client*/
        IRIS_LOG_INFO(("Initializing HTTP Async.."));
        http_status = HTTP_API_ASYNC_Init();
        IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_IMPL_STATUS_FAILED, "HTTP_API_ASYNC_Init Failed..!!");

        /* Create queue handle*/
        IRIS_LOG_INFO(("Creating HTTP Async Queue.."));
        f_iris_mpl_http_queue_handle = HTTP_API_ASYNC_CreateQueue(IRIS_MPL_HTTP_THREAD_UCOS_PRIORITY_247, &maxReqNb);
        IRIS_CHECK_STATUS_E_SET_AB(((f_iris_mpl_http_queue_handle != NULL) && (maxReqNb > 0U)), iris_status, IRIS_IMPL_STATUS_INTERNAL_ERROR, "Failed to create Async Queue..!!");
        IRIS_LOG_MIL(("HTTP Async Queue Created[0x%x] maxReqNb[%u]", f_iris_mpl_http_queue_handle, maxReqNb));

        f_IRIS_MPL_HTTP_init_ref_count++;
        iris_status = IRIS_IMPL_STATUS_OK;
        IRIS_LOG_MIL(("Initialized ref_count[%d]",f_IRIS_MPL_HTTP_init_ref_count));
    }
    else
    {
        /*Increment Init reference count to avoid multiple Init and Term from HTTP Clients*/
        f_IRIS_MPL_HTTP_init_ref_count++;
        iris_status = IRIS_IMPL_STATUS_OK;
        IRIS_LOG_WARN(("Already Initialized ref_count[%u]..!!", f_IRIS_MPL_HTTP_init_ref_count));
    }

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_status);
    return iris_status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_HTTP_WRAPPER_Term
 *****************************************************************************/
 /*!
 *  \brief      brief Terminates the MPL HTTP wrapper interface.
 *              No other HTTP wrapper calls is allowed after this call.
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/

IRIS_IMPL_STATUS IRIS_MPL_HTTP_WRAPPER_Term (void)
{
    IRIS_IMPL_STATUS iris_status = IRIS_IMPL_STATUS_FAILED;
    SYSTEM_STATUS http_status = HTTP_API_E_FAILED_INIT;
    bool is_error = false;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_WRAPPER_Term");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Check is it initialized before*/
    IRIS_CHECK_XERR_COND_MSG((IRIS_MPL_HTTP_WRAPPER_IS_READY()), "HTTP is not yet initialized..!!");

    if(f_IRIS_MPL_HTTP_init_ref_count > 0)
    {
        /*Terminate only if Init reference count is one*/
        if(f_IRIS_MPL_HTTP_init_ref_count == 1U)
        {
            /*Destroy Queue handle*/
            if(f_iris_mpl_http_queue_handle != NULL)
            {
                IRIS_LOG_INFO(("Destroying HTTP Async Queue[0x%x]..", f_iris_mpl_http_queue_handle));
                if(!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(f_iris_mpl_http_queue_handle)))
                {
                    is_error = true;
                    IRIS_LOG_ERROR(("HTTP_API_ASYNC_DestroyQueue Failed..!!"));
                }
                else
                {
                    f_iris_mpl_http_queue_handle = NULL;
                }
            }

            /*Terminate HTTP Async Client*/
            IRIS_LOG_INFO(("Terminating HTTP Client.."));
            http_status = HTTP_API_ASYNC_Term();
            IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_IMPL_STATUS_INTERNAL_ERROR, "HTTP_API_ASYNC_Term Failed..!!");

            /*Terminate HTTP Client*/
            IRIS_LOG_INFO(("Terminating HTTP Async.."));
            http_status = HTTP_API_Term();
            IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_IMPL_STATUS_INTERNAL_ERROR, "HTTP_API_Term Failed..!!");

            iris_status = IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_http_IMPL_logging_id);
            IRIS_CHECK_STATUS_AB(iris_status,
                    "IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(%s) FAILED, status:0X%X",
                    IRIS_MPL_HTTP_SEGMENT_NAME, iris_status);

            f_IRIS_MPL_HTTP_init_ref_count = 0U;
            iris_status = IRIS_IMPL_STATUS_OK;
            IRIS_LOG_MIL(("Terminated ref_count[%d]",f_IRIS_MPL_HTTP_init_ref_count));
        }
        else
        {
            /*Decrement Init reference count to avoid multiple Init and Term from HTTP Clients*/
            f_IRIS_MPL_HTTP_init_ref_count--;

            iris_status = IRIS_IMPL_STATUS_OK;
            IRIS_LOG_WARN(("Term Pending ref_count[%d]",f_IRIS_MPL_HTTP_init_ref_count));
        }
    }
    else
    {
        IRIS_LOG_ERROR(("HTTP MPL not initialized yet, count[%d]..!!",f_IRIS_MPL_HTTP_init_ref_count));
        iris_status = IRIS_IMPL_STATUS_FAILED;
    }
EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_status);
    return iris_status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_SessionCreate
 ****************************************************************************/
 /*!
 *  \brief          Creates a session handle and initializes it with default values
 *                  A new session handle is created. It must be released at one time
 *                  using the IRIS_MPL_HTTP_SessionDestroy() function.
 *                  The returned handle can be used for more than one transfer.
 *
 *  \param[in]      void
 *
 *  \return         NULL    the creation has failed
 *                  !NULL   a new handle
 *
 *****************************************************************************/

IRIS_MPL_HTTP_Handle_t* IRIS_MPL_HTTP_SessionCreate(void)
{
    IRIS_MPL_HTTP_Handle_t* http_session_hdl = NULL;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_SessionCreate");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_XERR_COND_MSG((IRIS_MPL_HTTP_WRAPPER_IS_READY()), "HTTP is not yet initialized..!!");

    /*Create HTTP Session*/
    IRIS_LOG_INFO(("Creating HTTP Session.."));
    http_session_hdl = HTTP_API_SessionCreate();
    IRIS_CHECK_XERR_COND_MSG((http_session_hdl != NULL), "Failed to create HTTP Session..!!");
    IRIS_LOG_INFO(("HTTP Session created, handle[0x%x]", http_session_hdl));

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(http_session_hdl);
    return http_session_hdl;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_SessionDestroy
 ****************************************************************************/
 /*!
 *  \brief          Releases a session handle
 *                  This function must be the last function to call for an HTTP session.
 *                  It is the counter part of the IRIS_MPL_HTTP_SessionCreate() function and must be
 *                  called with the same handle as input that IRIS_MPL_HTTP_SessionCreate() has
 *                  returned. If an invalid handle is passed, it is silently ignored.
 *                  This will effectively close all connections this handle has used and
 *                  possibly has kept open until now. Don't call this function if you
 *                  intend to transfer more files.
 *                  When you've called this, you can safely remove all the strings you've
 *                  previously told the HTTP component to use, as it won't use them anymore now.
 *
 *  \param[in]      handle  a session handle allocated by IRIS_MPL_HTTP_SessionCreate()
 *
 *  \return         void
 *
 *****************************************************************************/

void IRIS_MPL_HTTP_SessionDestroy(IRIS_MPL_HTTP_Handle_t *http_session_hdl)
{
    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_XERR_COND_MSG((IRIS_MPL_HTTP_WRAPPER_IS_READY()), "HTTP is not yet initialized..!!");

    /*Verify HTTP handle is valid*/
    IRIS_CHECK_XERR_COND_MSG((http_session_hdl != NULL), "Invalid HTTP Session handle..!!");

    /*Destroy HTTP Session*/
    IRIS_LOG_INFO(("Destroying HTTP Session[0x%x]..", http_session_hdl));
    HTTP_API_SessionDestroy(http_session_hdl);

    /*Verify HTTP handle is valid*/
    IRIS_CHECK_XERR_COND_MSG((http_session_hdl != NULL), "Invalid HTTP Session handle..!!");

EXIT_POINT:
    return;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_GetResponseCode
 ****************************************************************************/
 /*!
 *  \brief          Get the response code
 *
 *  \param[in]      handle  a session handle allocated by IRIS_MPL_HTTP_SessionCreate()
 *  \param[out]     response_code Status of an HTTP request. The first digit of the 
                    code classifies the type of response:
 *
 *  \return         #IRIS_MPL_HTTP_E_OK                      The transfer was successful
 *                  #IRIS_MPL_HTTP_E_INTERNAL_ERROR          Internal error
 *                  #IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT   Function was given a bad argument
 *
 *****************************************************************************/

IRIS_MPL_HTTP_STATUS IRIS_MPL_HTTP_GetResponseCode(IRIS_MPL_HTTP_Handle_t * handle, unsigned long int *response_code)
{
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;
 
    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_STATUS_E_SET_AB((IRIS_MPL_HTTP_WRAPPER_IS_READY()), iris_status, IRIS_MPL_HTTP_E_FAILED_INIT, "HTTP is not yet initialized..!!");

    /*Verify the parameters*/
    IRIS_CHECK_XERR_COND_MSG(((handle != NULL) && (response_code != NULL)), "Invalid Parameters..!!");

    /*Get HTTP Response Code*/
    http_status = HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, response_code);
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "Failed to get HTTP Response code, handle[0x%x]..!!", handle);
    IRIS_LOG_MIL(("HTTP Response Code : handle[0x%x] code[%d]", handle, *response_code));

    /*Set the status to OK*/
    iris_status = IRIS_MPL_HTTP_E_OK;

EXIT_POINT:
    return iris_status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_PerformSyncRequest
 ****************************************************************************/
 /*!
 *  \brief          Performs the actual HTTP transfer in synchrounous way. Client will be blocked.
 *                  This function is called after the init and all the IRIS_MPL_HTTP_Setopt()
 *                  calls are made, and will perform the transfer as described in
 *                  the options. It must be called with the same handle as input as
 *                  the IRIS_MPL_HTTP_SessionCreate() call returned.\n
 *                  The client must never call this function simultaneously
 *                  from two places using the same handle. Let the function return
 *                  first before invoking it another time. If the client wants
 *                  parallel transfers, it uses several handles.
 *
 *  \param[in]      handle  a session handle allocated by IRIS_MPL_HTTP_SessionCreate()
 *  \param[in]      http_req_info http request info
 *  \param[out]     http_req_code http request code
 *
 *  \return         error code IRIS_MPL_HTTP_STATUS values.
 *
 *****************************************************************************/
IRIS_MPL_HTTP_STATUS IRIS_MPL_HTTP_PerformSyncRequest(IRIS_MPL_HTTP_Handle_t** http_session_hdl,
                                                IRIS_MPL_HTTP_REQ_INFO *http_req_info,
                                                int* http_req_code)
{
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;
    IRIS_MPL_HTTP_STATUS iris_http_status = IRIS_MPL_HTTP_E_INTERNAL_ERROR;
    HTTP_API_Handle_t *session_handle = (HTTP_API_Handle_t*)*http_session_hdl;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_PerformSyncRequest");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Check is it initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((IRIS_MPL_HTTP_WRAPPER_IS_READY()), iris_http_status, IRIS_MPL_HTTP_E_FAILED_INIT, "HTTP is not yet initialized..!!");

    /*Verify the parameters*/
    IRIS_CHECK_XERR_COND_MSG(((http_req_info != NULL) && (http_req_code != NULL)), "Invalid Parametrs..!!");
    IRIS_CHECK_XERR_COND_MSG((session_handle != NULL), "Invalid HTTP session handle..!!");
    IRIS_CHECK_XERR_COND_MSG((http_req_info->url != NULL), "Invalid URL Address..!!");

    /*Set HTTP Options*/
    IRIS_LOG_MIL(("Performing HTTP Request : [SYNC] handle[0x%x] method[%s]", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method)));
    IRIS_LOG_MIL(("Request URL:%s", http_req_info->url));
    http_status = iris_http_SetOptions(session_handle, http_req_info);
    IRIS_CHECK_STATUS_AB(http_status, "Failed to set http options, handle[0x%x] method[%s]..!!", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method));

    http_status = HTTP_API_Setopt(session_handle, IRIS_MPL_HTTP_OPT_FAILONERROR, (void*)1);
    IRIS_CHECK_STATUS_AB(http_status, "Failed to set Fail on error handle[0x%x]..!!", session_handle);

    /*Perform HTTP Request*/
    http_status = HTTP_API_Perform(session_handle);
    IRIS_CHECK_STATUS_AB(http_status, "HTTP Request Failed : [SYNC] handle[0x%x] method[%s] Reason[%s]..!!", session_handle,
                                                                                                            IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method),
                                                                                                            http_req_info->error_buffer);

   /*Get HTTP Response Code*/
     if(SYSTEM_STATUS_IS_OK(HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, http_req_code)))
     {
         IRIS_LOG_MIL(("HTTP Response Code : handle[0x%x] code[%d]", session_handle, *http_req_code));
     }
     else
     {
         IRIS_LOG_ERROR(("Failed to get HTTP Response code, handle[0x%x]..!!", session_handle));
     }

    /*Set the Http Api status*/
    iris_http_status = (IRIS_MPL_HTTP_STATUS)IRIS_SYSTEM_STATUS_GET_STATUS(http_status);

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_http_status);
    return iris_http_status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_SendAsyncRequest
 ****************************************************************************/
 /*!
 *  \brief          Performs the actual HTTP transfer in an asynchronous way
 *
 *  \param[in]      http_req_info http request info
 *  \param[in]      http_async_cb Notification CB to be called when an event arrives
 *  \param[in]      user_data     User data to be passed to the notification CB
 *
 *  \return         #IRIS_MPL_HTTP_E_OK                      The session handler was successfully inserted in the download queue
 *                  #IRIS_MPL_HTTP_E_INTERNAL_ERROR          Internal error: the session handler is not inserted in the download queue
 *                  #IRIS_MPL_HTTP_E_OUT_OF_MEMORY           Out of memory
 *
 *  \warning        The session handle @p sessionHandle should no more be used after calling this function until the end of the http transert associated to it.
 *                  The user will be notifyed when this happens with @ref IRIS_MPL_HTTP_ASYNC_NotificationCB_t.
 *
 *****************************************************************************/

IRIS_MPL_HTTP_STATUS IRIS_MPL_HTTP_SendAsyncRequest(IRIS_MPL_HTTP_Handle_t** http_session_hdl,
                                              IRIS_MPL_HTTP_REQ_INFO *http_req_info,
                                              IRIS_MPL_HTTP_ASYNC_NotificationCB_t http_async_cb,
                                              void* user_data)
{
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;
    HTTP_API_Handle_t *session_handle = (HTTP_API_Handle_t*)*http_session_hdl;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_SendAsyncRequest");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_STATUS_E_SET_AB((IRIS_MPL_HTTP_WRAPPER_IS_READY()), iris_status, IRIS_MPL_HTTP_E_FAILED_INIT, "HTTP is not yet initialized..!!");

    /*Verify the parameters*/
    IRIS_CHECK_XERR_COND_MSG((http_req_info != NULL), "Invalid http req info..!!");
    IRIS_CHECK_XERR_COND_MSG((session_handle != NULL), "Invalid HTTP session handle..!!");
    IRIS_CHECK_XERR_COND_MSG((http_req_info->url != NULL), "Invalid URL Address..!!");
    IRIS_CHECK_XERR_COND_MSG(((http_async_cb != NULL) && (user_data != NULL)), "Invalid Async Callback Data..!!");
    IRIS_CHECK_XERR_COND_MSG((f_iris_mpl_http_queue_handle != NULL), "Invalid HTTP Async queue handle..!!");

    /*Set HTTP Options*/
    IRIS_LOG_MIL(("Performing HTTP Request : [ASYNC] handle[0x%x] method[%s]", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method)));
    IRIS_LOG_MIL(("Request URL:%s", http_req_info->url));
    http_status = iris_http_SetOptions(session_handle, http_req_info);
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "Failed to set http options, handle[0x%x] method[%s]..!!", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method));

    http_status = HTTP_API_Setopt(session_handle, IRIS_MPL_HTTP_OPT_FAILONERROR, (void*)0);
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "Failed to set Fail on error handle[0x%x]..!!", session_handle);

    /*Perform HTTP Async Request*/
    http_status = HTTP_API_ASYNC_Perform(f_iris_mpl_http_queue_handle,
                                    session_handle,
                                    (HTTP_API_ASYNC_NotificationCB_t)http_async_cb,
                                    user_data);
    IRIS_CHECK_STATUS_E_SET_AB((HTTP_API_E_OUT_OF_MEMORY!=http_status), iris_status, IRIS_MPL_HTTP_E_OUT_OF_MEMORY, "HTTP Request Failed : out of memory..!!");
    IRIS_CHECK_STATUS_E_SET_AB((HTTP_API_ASYNC_E_NO_MORE_CONNECTIONS!=http_status), iris_status, IRIS_MPL_HTTP_E_NO_MORE_CONNECTIONS, "HTTP Request Failed :.Maximum number of paralell downloads has been reached!!");
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "HTTP Request Failed : [ASYNC] handle[0x%x] method[%s]..!!", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method));


    /*Set the status to OK*/
    iris_status = IRIS_MPL_HTTP_E_OK;

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_status);
    return iris_status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_CancelAsyncRequest
 ****************************************************************************/
 /*!
 *  \brief          Cancel the HTTP transfer associated to the given @p sessionHandle.
 *
 *  \param[in]      sessionHandle  a session handle
 *
 *  \return         #IRIS_MPL_HTTP_E_OK                      The transfer was successfully cancelled or already finished
 *                  #IRIS_MPL_HTTP_E_INTERNAL_ERROR          Internal error
 *
 *  \pre            IRIS_MPL_HTTP_SendAsyncRequest() must have been called before.
 *
 *  \post           post The event @ref IRIS_MPL_HTTP_ASYNC_EVENT_DOWNLOAD_CANCELED will occurs.
 *
 *
 *****************************************************************************/

IRIS_MPL_HTTP_STATUS IRIS_MPL_HTTP_CancelAsyncRequest(IRIS_MPL_HTTP_Handle_t *sessionHandle)
{
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_CancelAsyncRequest");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_STATUS_E_SET_AB((IRIS_MPL_HTTP_WRAPPER_IS_READY()), iris_status, IRIS_MPL_HTTP_E_FAILED_INIT, "HTTP is not yet initialized..!!");

    /*Verify the parameters*/
    IRIS_CHECK_XERR_COND_MSG(((sessionHandle != NULL) && (f_iris_mpl_http_queue_handle != NULL)), "Invalid Parameters..!!");

    /*Cancel Downloading*/
    IRIS_LOG_MIL(("Performing HTTP Cancel Request : handle[0x%x]", sessionHandle));
    http_status = HTTP_API_ASYNC_CancelDownload(f_iris_mpl_http_queue_handle, sessionHandle);
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "HTTP Async Cancel Failed : handle[0x%x]..!!", sessionHandle);

    /*Set the status to OK*/
    iris_status = IRIS_MPL_HTTP_E_OK;

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_status);
    return iris_status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_SlistAppend
 ****************************************************************************/
 /*!
 * \brief          Appends a specified string to a linked list of strings
 *
 * @param[in]  list    the list to which appending the new string
 * @param[in]  string  the string to append

 *
 * @retval     NULL    if anything went wrong (unable to allocate memory for example)
 * @retval     pointer  the new list pointer after the append has taken place
 *
 * @see
 *  HTTP_API_SlistAppend()

 *****************************************************************************/
IRIS_MPL_HTTP_API_Slist_t *IRIS_MPL_HTTP_SlistAppend(struct IRIS_MPL_HTTP_API_Slist *list, const char *string)
{
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;
    IRIS_MPL_HTTP_API_Slist_t *slist=NULL;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_SlistAppend");

    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_STATUS_E_SET_AB((IRIS_MPL_HTTP_WRAPPER_IS_READY()), iris_status, IRIS_MPL_HTTP_E_FAILED_INIT, "HTTP is not yet initialized..!!");

    slist = (IRIS_MPL_HTTP_API_Slist_t *)HTTP_API_SlistAppend((HTTP_API_Slist_t *)list,string);

EXIT_POINT:

    IRIS_LOG_FN_EXIT(iris_status);
    return slist;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_SlistFreeAll
 ****************************************************************************/
 /*!
 * \brief          Removes all traces of a previously built HTTP_API_Slist linked list
 *
 * @param[in]  list  the list to free
 *
 *  HTTP_API_SlistFreeAll  () removes all traces of a previously built
 *  HTTP_API_Slist linked list.
 *****************************************************************************/
void IRIS_MPL_HTTP_SlistFreeAll(struct IRIS_MPL_HTTP_API_Slist *list)
{
    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_SlistFreeAll");

    HTTP_API_SlistFreeAll((HTTP_API_Slist_t *)list);

    IRIS_LOG_FN_EXIT(0);
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_SendAsyncRequest
 ****************************************************************************/
 /*!
 *  \brief          Performs the actual HTTP transfer in an asynchronous way by using unique HTTP queue handle
 *
 *  \param[in]      http_queue_handle - Queue handle
 *  \param[in]      http_session_hdl - Session handle
 *  \param[in]      http_req_info http request info
 *  \param[in]      http_async_cb Notification CB to be called when an event arrives
 *  \param[in]      user_data     User data to be passed to the notification CB
 *
 *  \return         #IRIS_MPL_HTTP_E_OK                      The session handler was successfully inserted in the download queue
 *                  #IRIS_MPL_HTTP_E_INTERNAL_ERROR          Internal error: the session handler is not inserted in the download queue
 *                  #IRIS_MPL_HTTP_E_OUT_OF_MEMORY           Out of memory
 *
 *  \warning        The session handle @p sessionHandle should no more be used after calling this function until the end of the http transert associated to it.
 *                  The user will be notifyed when this happens with @ref IRIS_MPL_HTTP_ASYNC_NotificationCB_t.
 *
 *****************************************************************************/
IRIS_MPL_HTTP_STATUS IRIS_MPL_HTTP_SendAsyncRequestByQueueHandle(IRIS_MPL_HTTP_QUEUE_Handle_t* http_queue_handle,
                                                                              IRIS_MPL_HTTP_Handle_t** http_session_hdl,
                                                                              IRIS_MPL_HTTP_REQ_INFO *http_req_info,
                                                                              IRIS_MPL_HTTP_ASYNC_NotificationCB_t http_async_cb,
                                                                              void* user_data)
{
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;
    HTTP_API_Handle_t *session_handle = (HTTP_API_Handle_t*)*http_session_hdl;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_SendAsyncRequest");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_STATUS_E_SET_AB((IRIS_MPL_HTTP_WRAPPER_IS_READY()), iris_status, IRIS_MPL_HTTP_E_FAILED_INIT, "HTTP is not yet initialized..!!");

    /*Verify the parameters*/
    IRIS_CHECK_XERR_COND_MSG((http_req_info != NULL), "Invalid http req info..!!");
    IRIS_CHECK_XERR_COND_MSG((session_handle != NULL), "Invalid HTTP session handle..!!");
    IRIS_CHECK_XERR_COND_MSG((http_req_info->url != NULL), "Invalid URL Address..!!");
    IRIS_CHECK_XERR_COND_MSG(((http_async_cb != NULL) && (user_data != NULL)), "Invalid Async Callback Data..!!");
    IRIS_CHECK_XERR_COND_MSG((http_queue_handle != NULL), "Invalid HTTP Async queue handle..!!");

    /*Set HTTP Options*/
    IRIS_LOG_MIL(("Performing HTTP Request : [ASYNC] handle[0x%x] method[%s]\n", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method)));
    IRIS_LOG_MIL(("Request URL:%s\n", http_req_info->url));
    http_status = iris_http_SetOptions(session_handle, http_req_info);
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "Failed to set http options, handle[0x%x] method[%s]..!!", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method));

    http_status = HTTP_API_Setopt(session_handle, IRIS_MPL_HTTP_OPT_FAILONERROR, (void*)0);
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "Failed to set Fail on error handle[0x%x]..!!", session_handle);

    /*Perform HTTP Async Request*/
    http_status = HTTP_API_ASYNC_Perform(http_queue_handle,
                                    session_handle,
                                    (HTTP_API_ASYNC_NotificationCB_t)http_async_cb,
                                    user_data);
    IRIS_CHECK_STATUS_E_SET_AB((HTTP_API_E_OUT_OF_MEMORY!=http_status), iris_status, IRIS_MPL_HTTP_E_OUT_OF_MEMORY, "HTTP Request Failed : out of memory..!!");
    IRIS_CHECK_STATUS_E_SET_AB((HTTP_API_ASYNC_E_NO_MORE_CONNECTIONS!=http_status), iris_status, IRIS_MPL_HTTP_E_NO_MORE_CONNECTIONS, "HTTP Request Failed :.Maximum number of paralell downloads has been reached!!");
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "HTTP Request Failed : [ASYNC] handle[0x%x] method[%s]..!!", session_handle, IRIS_MPL_HTTP_WRAPPER_METHOD_STR(http_req_info->req_method));


    /*Set the status to OK*/
    iris_status = IRIS_MPL_HTTP_E_OK;

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_status);

    return iris_status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_CancelAsyncRequestByQueueHandle
 ****************************************************************************/
 /*!
 *  \brief          Cancel the HTTP transfer associated to the given @p sessionHandle.& queue handle
 *
 *  \param[in]      http_queue_handle  Queue handle
 *  \param[in]      sessionHandle  a session handle
 *
 *  \return         #IRIS_MPL_HTTP_E_OK                      The transfer was successfully cancelled or already finished
 *                  #IRIS_MPL_HTTP_E_INTERNAL_ERROR          Internal error
 *
 *  \pre            IRIS_MPL_HTTP_SendAsyncRequest() must have been called before.
 *
 *  \post           post The event @ref IRIS_MPL_HTTP_ASYNC_EVENT_DOWNLOAD_CANCELED will occurs.
 *
 *
 *****************************************************************************/
IRIS_MPL_HTTP_STATUS IRIS_MPL_HTTP_CancelAsyncRequestByQueueHandle(IRIS_MPL_HTTP_QUEUE_Handle_t* http_queue_handle,
                                                                                    IRIS_MPL_HTTP_Handle_t *sessionHandle)
{
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_CancelAsyncRequest");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    /*Check if HTTP is initialized, else exit*/
    IRIS_CHECK_STATUS_E_SET_AB((IRIS_MPL_HTTP_WRAPPER_IS_READY()), iris_status, IRIS_MPL_HTTP_E_FAILED_INIT, "HTTP is not yet initialized..!!");

    /*Verify the parameters*/
    IRIS_CHECK_XERR_COND_MSG(((sessionHandle != NULL) && (f_iris_mpl_http_queue_handle != NULL)), "Invalid Parameters..!!");

    /*Cancel Downloading*/
    IRIS_LOG_MIL(("Performing HTTP Cancel Request : handle[0x%x]", sessionHandle));
    http_status = HTTP_API_ASYNC_CancelDownload(http_queue_handle, sessionHandle);
    IRIS_CHECK_STATUS_E_SET_AB(http_status, iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "HTTP Async Cancel Failed : handle[0x%x]..!!", sessionHandle);

    /*Set the status to OK*/
    iris_status = IRIS_MPL_HTTP_E_OK;

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_status);
    return iris_status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_CreateQueue
 ****************************************************************************/
 /*!
 *  \brief          Create the separate HTTP queue with the unique priority
 *
 *  \param[in]      priority  Thread priority
 *  \param[in]      maxReqNb  Number of simultaneous download support
 *
 *  \return         #IRIS_MPL_HTTP_E_OK
 *                  #IRIS_MPL_HTTP_E_INTERNAL_ERROR          Internal error
*
 *****************************************************************************/
IRIS_MPL_HTTP_QUEUE_Handle_t* IRIS_MPL_HTTP_CreateQueue(uint32_t priority, uint32_t *maxReqNb)
{
    HTTP_API_ASYNC_Handle_t *i_iris_mpl_http_queue_handle = NULL;
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;
    uint32_t i_priority = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_HTTP_CreateQueue");

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    if(priority == IRIS_MPL_HTTP_THREAD_AD_DECISION_POSIX_PRIORITY)
    {
        i_priority = IRIS_MPL_HTTP_THREAD_UCOS_PRIORITY_141;
    }
    else if(priority == IRIS_MPL_HTTP_THREAD_AD_REPORTING_POSIX_PRIORITY)
    {
        i_priority = IRIS_MPL_HTTP_THREAD_UCOS_PRIORITY_149;
    }
    else
    {
        i_priority = IRIS_MPL_HTTP_THREAD_UCOS_PRIORITY_247;
    }

    /* Create queue handle*/
    IRIS_LOG_MIL(("Creating HTTP Async Queue.. for priority [%d,%d]",priority,i_priority));
    i_iris_mpl_http_queue_handle = HTTP_API_ASYNC_CreateQueue(i_priority, maxReqNb);
    IRIS_CHECK_STATUS_E_SET_AB(((i_iris_mpl_http_queue_handle != NULL) && (*maxReqNb > 0U)), iris_status, IRIS_MPL_HTTP_E_INTERNAL_ERROR, "Failed to create Async Queue..!!");
    IRIS_LOG_MIL(("HTTP Async Queue Created[0x%x] maxReqNb[%u]priority[%d]i_priority[%d]", i_iris_mpl_http_queue_handle, *maxReqNb,priority,i_priority));

EXIT_POINT:
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);
    IRIS_LOG_FN_EXIT(iris_status);

    return(i_iris_mpl_http_queue_handle);
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_IsInitialized
 ****************************************************************************/
 /*!
 *  \brief          Get IRIS MPL HTTP layer initalization status
 *
 *  \param[in]      None
 *
 *  \return         TRUE /FALSE
*
 *****************************************************************************/
bool IRIS_MPL_HTTP_IsInitialized(void)
{
    return (((f_IRIS_MPL_HTTP_init_ref_count > 0) ? true : false));
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_HTTP_DestroyQueue
 ****************************************************************************/
 /*!
 *  \brief          Destroy the separate HTTP queue,whiuch is created with the unique priority
 *
 *  \param[in]      http_queue_handle  Queue handle
 *
 *  \return         #IRIS_MPL_HTTP_E_OK
 *                  #IRIS_MPL_HTTP_E_INTERNAL_ERROR          Internal error
*
 *****************************************************************************/
IRIS_MPL_HTTP_STATUS IRIS_MPL_HTTP_DestroyQueue(IRIS_MPL_HTTP_QUEUE_Handle_t *http_queue_handle)
{
    IRIS_MPL_HTTP_STATUS iris_status = IRIS_MPL_HTTP_E_BAD_FUNCTION_ARGUMENT;

    (void)SYSTEMUTIL_THR_MutexLock(&f_IRIS_MPL_HTTP_mutex_lock);

    if(http_queue_handle != NULL)
    {
        if(!SYSTEM_STATUS_IS_OK(HTTP_API_ASYNC_DestroyQueue(http_queue_handle)))
        {
            IRIS_LOG_ERROR(("HTTP_API_ASYNC_DestroyQueue Failed..!!"));
            iris_status = IRIS_MPL_HTTP_E_INTERNAL_ERROR;
        }
        else
        {
            /*Set the status to OK*/
            iris_status = IRIS_MPL_HTTP_E_OK;
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&f_IRIS_MPL_HTTP_mutex_lock);

    return(iris_status);
}
