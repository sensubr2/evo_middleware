/*
 *
 * File :        vwss_hidl_api.c
 * Description : Android_P onwards we are using HIDL for MW & APP communication.
 *               So we are using this file for processing the REF API query and receive response data
 *               for the ref query. We avoided the usal http flow and hooked the request method and
 *               response callback.
 */

/*########################## INCLUDE ######################*/
#include <sys/types.h>
#include <stdlib.h>
#include "ucos.h"
#include "vwss_api.h"
#include "vwss_common.h"
#include "vwss_diag.h"
#include "ctype.h"
#include "systemutil_json.h"
#include "vwss_conv.h"
#include "vwss_api_types.h"
#include "vws_common.h"
#include "vws_util.h"
#include "vws_mem.h"
#include "systemconfig.h"
#include <semaphore.h>
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/*########################## TYPES ########################*/

/*########################## MACROS #######################*/
#define VWSC_DEFAULT_PATHNAME ("vws.cfg")
#define VWS_HTTP_MAX_PATH_LENGTH (256)
#define MAX_BUFFER_LENGTH_64KB (64 * 1024)
#define MAX_URL_LENGTH (256)
#define VWSS_LOCAL_HOST_PORT_NUMBER (4730)
#define MULTI_PART_RESPONSE_TIMEOUT (5 * 100)
#define LOCAL_HOST_STR_LEN (25)

typedef struct _vwss_hidl_response_list{
    void * data;
    uint32_t data_size;
    struct vwss_hidl_response_list *next_data;
}vwss_hidl_response_list;

typedef struct _vwss_hidl_data {
    vwss_hidl_response_list *data_address_list;
    OS_EVENT *cb_semaphore;
    char *actual_response;
}vwss_hidl_data;

/*#################### GLOBAL VARIABLES ##################*/

/*#################### INTERNAL FUNCTIONS ##################*/
char* VWSS_API_HIDL_ProcessRestfulRequestAsync(const char* request_method,
                                                 const char* ref_URL,
                                                 const char* put_req_payload);
static void HandlePlatformResponse(void *user_data,
                                   uint32_t http_err_code,
                                   int32_t resp_payload_size,
                                   const char* content_type,
                                   bool completed,
                                   const char *additional_header,
                                   const char *resp_buffer,
                                   uint32_t resp_buffer_size,
                                   bool redirect_to_UHE);

/*########################## LOCAL VARIABLE DECLARATIONS ###################*/

/*########################## PUBLIC FUNCTIONS ###################*/

/** -------------------------------------------------------------------------------- **/
/*  @brief Process restful request asynchronously.
  This function must be called when the response is ready at the mw for the async req.
  @retval SYSTEM_STATUS error if error occurred during the request data processing
  @retval SYSTEM_STATUS OK if reqeust made successful to the MW
*/
char* VWSS_API_HIDL_ProcessRestfulRequestAsync(const char* request_method,
                                                 const char* ref_URL,
                                                 const char* put_req_payload)
{
    BOOLEAN status = TRUE;
    const char* path = NULL;
    char* actual_path = NULL;
    char* query = NULL;
    void *user_data = NULL;
    uint32_t uri_len = 0;
    uint32_t path_length = 0;
    uint32_t query_length = 0;
    uint32_t payload_length = 0;
    uint32_t port_num = 0;
    char local_host_str[LOCAL_HOST_STR_LEN] = {'\0'};
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    char http_server_section[] = "vwsc_httpserver_configuration";
    char* vws_ip = NULL;
    uint32_t vws_port = 0;
    uint32_t accept_type = 0;
    uint32_t content_type = 0;
    vwss_hidl_data *hidl_config = NULL;
    OS_EVENT *resp_cb_semaphore = {NULL};
    char *response_data = NULL;
    UBYTE sem_wait_err = 0;
    int ret_value = 0;

    VWSS_LOG_FN_ENTRY();

    if ((NULL != request_method) && (NULL != ref_URL))
    {
        hidl_config = (vwss_hidl_data*)VWS_alloc(sizeof(vwss_hidl_data));

        if (NULL != hidl_config)
        {
            VWSS_LOG_INFO(("vwss_hidl_data alloc done"));

            memset_s(hidl_config, sizeof(vwss_hidl_data), 0, sizeof(vwss_hidl_data));

            if (NULL != (resp_cb_semaphore = OSSemCreate(1)))
            {
                VWSS_LOG_INFO(("sem_init() Done"));
                hidl_config->cb_semaphore = resp_cb_semaphore;
            }
        }

        if (NULL != resp_cb_semaphore)
        {
            OSSemPend(resp_cb_semaphore, 0, &sem_wait_err);

            if (OS_NO_ERR == sem_wait_err)
            {
                SYSTEMCONFIG_OpenFile(VWSC_DEFAULT_PATHNAME, &config_handle);

                if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle, http_server_section,
                                                                           "vwsc_httpserver_portnum", &port_num))
                {
                    VWSS_LOG_ERROR(("vwsc_httpserver_portnum read failed"));
                    /*
                     * if config file open fails, 4730 is default port number configured in vwsc cfg file
                     */
                    port_num = VWSS_LOCAL_HOST_PORT_NUMBER;
                }

                if (config_handle != SYSTEMCONFIG_HANDLE_INVALID)
                {
                    (void)SYSTEMCONFIG_CloseFile(config_handle);
                }

                sprintf((char*)local_host_str, "http://localhost:%u", port_num);
                VWSS_LOG_INFO(("(local_host_str:%s) len:%d", local_host_str, strnlen_s(local_host_str, VWS_HTTP_MAX_PATH_LENGTH)));
                path = ref_URL + strnlen_s(local_host_str, VWS_HTTP_MAX_PATH_LENGTH);
                path_length = strnlen_s(path, VWS_HTTP_MAX_PATH_LENGTH);

                /* Getting actual path and query string data */
                if((query = strchr(ref_URL, '?')) != NULL)
                {
                    path_length = query - path;
                    query = query + 1;
                    query_length = strnlen_s(query, VWS_HTTP_MAX_PATH_LENGTH);
                    VWSS_LOG_INFO(("Query:%s, Query_Len:%d", query, query_length));

                    if (NULL != (actual_path = (char*)VWS_alloc(path_length + 1)))
                    {
                        VWSS_LOG_INFO(("actual_path size:%d alloc done",(path_length+1)));
                        strncpy_s(actual_path, VWS_HTTP_MAX_PATH_LENGTH, path, path_length);
                    }
                    path = actual_path;
                }

                VWSS_LOG_INFO(("request_method:[%s] path:[%s] Path_len:[%d] URL:[%s]", request_method, path, path_length, ref_URL));
                if (put_req_payload)
                {
                    payload_length = strnlen_s(put_req_payload, MAX_BUFFER_LENGTH_64KB);
                    VWSS_LOG_INFO(("put_req_payload:%s, leng:%d", put_req_payload, payload_length));
                }

                if(ref_URL)
                {
                    uri_len = strnlen_s(ref_URL, MAX_URL_LENGTH);
                }
                user_data = hidl_config;
                VWSS_LOG_INFO(("User_data at req : 0x%x", user_data));
                status = VWSS_API_processRestfulRequestAsync(vws_ip, vws_port, request_method, path, path_length,
                                                             query, query_length,put_req_payload, payload_length,
                                                             ref_URL, uri_len, HandlePlatformResponse, user_data,
                                                             accept_type, content_type );

                VWSS_LOG_INFO(("VWSS RefAPi Status:%d", status));

                if (ERR_IS_OK(strcmp_s(VWSS_REF_GRID_COMMAND_PREFIX, VWSS_REF_GRID_COMMAND_PREFIX_LEN,
                   (const char*)path, (int *)&ret_value))&& (!ret_value)){
                    OSSemPend(resp_cb_semaphore, 0, &sem_wait_err);
                }
                else {
                    OSSemPend(resp_cb_semaphore, MULTI_PART_RESPONSE_TIMEOUT, &sem_wait_err);
                }

                if (sem_wait_err == OS_NO_ERR)
                {
                    VWSS_LOG_INFO(("!!! Cb Semaphore timed out Success (err:%d)!!!", errno));
                    if (0 != OSSemPost(resp_cb_semaphore))
                    {
                        VWSS_LOG_ERROR(("sem_post() failed"));
                    }
                }
                else
                {
                    VWSS_LOG_INFO(("!!! Cb Semaphore timed out Failed (err:%d) !!!", errno));
                }

                if (actual_path)
                {
                    VWSS_LOG_INFO(("actual_path freeing..."));
                    VWS_free( actual_path );
                    actual_path = NULL;
                }

                if (NULL != resp_cb_semaphore)
                {
                    if (OS_NO_ERR == OSSemDestroy(resp_cb_semaphore))
                    {
                        VWSS_LOG_INFO(("sem_destroy() success"));
                        hidl_config->cb_semaphore = NULL;
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("sem_destroy() failed"));
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("sem_wait(f_dbs_read_access_semaphore) failed"));
                status = FALSE;
            }
        }

        if (NULL != hidl_config->actual_response)
        {
           /*
            * This actual_response address will be passed to HIDL Server for data copy and then freed by HIDL.
            */
            response_data = hidl_config->actual_response;
        }

        /*
         * List and data freed at the response callback so here freeing the hidl_config only. 
         */
        if (NULL != hidl_config)
        {
            VWSS_LOG_INFO(("hidl_config freeing"));
            VWS_free(hidl_config);
            hidl_config = NULL;
        }
    }
    else
    {
        status = FALSE;
        VWSS_LOG_ERROR(("INVALID PARAMS"));
    }

    VWSS_LOG_FN_EXIT(status);
    VWSS_LOG_INFO(("Returning String array"));
    return response_data;
}

/** @brief Callback function to send RESTful response via HTTP server
 *
 *  @param[in] user_data - connection to HTTPServer
 *  @param[in] http_err_code - HTTP status code
 *  @param[in] resp_payload_size - total size of response, 0 if unknown
 *  @param[in] content_type - MIME content type, for json, should be "application/json"
 *  @param[in] completed - true if this is last fragment (or the only fragment)
 *  @param[in] additional_header - additional header to be sent back in response
 *  @param[in] resp_buffer - response buffer or uri in case of redirect
 *  @param[in] resp_buffer_size - response buffer size or uri size in case of redirect
 *  @param[in] redirect_to_UHE - whether the request should be redirected to the cloud
 *
 *Note: in case of redirect respBuffer used to pass uri and respBufferLength to pass uri length
 */
static void HandlePlatformResponse(void *user_data,
                                   uint32_t http_err_code,
                                   int32_t resp_payload_size,
                                   const char* content_type,
                                   bool completed,
                                   const char *additional_header,
                                   const char *resp_buffer,
                                   uint32_t resp_buffer_size,
                                   bool redirect_to_UHE)
{
    vwss_hidl_data *hidl_config = (vwss_hidl_data*)user_data;
    uint32_t actual_length = 0;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("VWSS My_resp_cb size=%u redirtoUHE:%d", resp_buffer_size, redirect_to_UHE));
    VWSS_LOG_INFO(("VWSS My_resp_cb httpcode:%d, content_type:%s completed:%d UserData:0x%x", http_err_code, content_type, completed, hidl_config));
    VWSS_LOG_INFO(("Request handled, sending response (size = %d)", resp_buffer_size));

    if (0 < resp_buffer_size)
    {
        vwss_hidl_response_list *response_list = NULL;
        vwss_hidl_response_list *new_response_item = NULL;

        VWSS_LOG_INFO(("VWSS My_resp_cb buffer %s", resp_buffer));

        new_response_item = (vwss_hidl_response_list *)VWS_alloc(sizeof (vwss_hidl_response_list));
        if (NULL != new_response_item)
        {
            VWSS_LOG_INFO(("VWSS My_resp_cb vwss_hidl_response_list alloc done"));

            new_response_item->data = (char*)VWS_alloc(resp_buffer_size);
            if (NULL != new_response_item->data)
            {
                VWSS_LOG_INFO(("VWSS My_resp_cb data alloc done"));
                memcpy_s(new_response_item->data, resp_buffer_size, resp_buffer, resp_buffer_size);
            }
            new_response_item->next_data = NULL;
            new_response_item->data_size = resp_buffer_size;
        }

        /*
         * If multi part response we will get same head address from User_data,
         * so new response will be added in the list end
         */
        if (NULL != hidl_config->data_address_list)
        {
            response_list = hidl_config->data_address_list;

            while(NULL != response_list->next_data)
            {
                response_list = response_list->next_data;
            }
            response_list->next_data = new_response_item;
        }
        else
        {
            hidl_config->data_address_list = new_response_item;
        }

        if(TRUE == completed)
        {
            VWSS_LOG_INFO(("VWSS My_resp_cb Completed:%d",completed));

            response_list = hidl_config->data_address_list;

            if (NULL != response_list)
            {
                /*
                 * if multi part response case, calculating the total buffer length
                 * which is used for final single buffer allocation and same will be shared to HIDL
                 */
                while(NULL != response_list->next_data)
                {
                    actual_length += response_list->data_size;
                    response_list = response_list->next_data;
                }
                actual_length += response_list->data_size;

                VWSS_LOG_INFO(("VWSS My_resp_cb total leng:%d",actual_length));

                hidl_config->actual_response = (char *)malloc(actual_length);

                if (NULL != hidl_config->actual_response)
                {
                    VWSS_LOG_INFO(("VWSS My_resp_cb alloc done for actual_response:%d",actual_length));
                    response_list = hidl_config->data_address_list;
                    actual_length = 0;

                   /*
                    * merging the response from multi part list into a single buffer
                    */
                    while(NULL != response_list->next_data)
                    {
                        VWSS_LOG_INFO(("VWSS My_resp_cb Multi part copying.. pos[%d]", actual_length));
                        memcpy_s(&hidl_config->actual_response[actual_length], (actual_length + response_list->data_size),
                                 response_list->data,response_list->data_size);
                        actual_length += response_list->data_size;
                        response_list = response_list->next_data;
                    }
                    VWSS_LOG_INFO(("VWSS My_resp_cb data copying.. pos[%d]", actual_length));
                    memcpy_s(&hidl_config->actual_response[actual_length], (actual_length + response_list->data_size),
                             response_list->data, response_list->data_size);
                }

                /*
                 * Freeing the multi part data and list item. hidl_config will be freed in the request API.
                 */
                while (hidl_config->data_address_list->next_data != NULL)
                {
                    vwss_hidl_response_list *temp_response_item = NULL;

                    temp_response_item = hidl_config->data_address_list->next_data;
                    VWSS_LOG_INFO(("VWSS My_resp_cb freeing multi list data"));
                    if(NULL != hidl_config->data_address_list->data)
                    {
                        VWS_free( hidl_config->data_address_list->data );
                        hidl_config->data_address_list->data = NULL;
                    }
                    VWSS_LOG_INFO(("VWSS My_resp_cb freeing multi list item"));
                    VWS_free( hidl_config->data_address_list );
                    hidl_config->data_address_list = temp_response_item;
                }
                if(NULL != hidl_config->data_address_list->data)
                {
                    VWSS_LOG_INFO(("VWSS My_resp_cb freeing single data"));
                    VWS_free( hidl_config->data_address_list->data );
                    hidl_config->data_address_list->data = NULL;
                }
                VWSS_LOG_INFO(("VWSS My_resp_cb freeing single list item"));
                VWS_free( hidl_config->data_address_list );
                hidl_config->data_address_list = NULL;
            }
        }
    }

    if (completed)
    {
        if (0 != OSSemPost(hidl_config->cb_semaphore))
        {
            VWSS_LOG_ERROR(("sem_post() failed"));
        }
    }

    VWSS_LOG_INFO(("VWSS My_resp_cb Exited !!!"));
}
