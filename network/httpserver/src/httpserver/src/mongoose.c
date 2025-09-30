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

/*
 * Mongoose backward compatibility api implementation.
 * This pseudo api is deprecated and should not be used anymore.
 */

#include <httpserver_api.h>
#include <httpserver_common.h>
#include <lighttpd_httpserver.h>
#include <mongoose.h>
#include <stdarg.h>

typedef struct __Mongoose_user_data_t
{
        mg_callback_t func;
        void *user_data;
}Mongoose_user_data_t;

/* static functions declarations */
static void Lighttpd_Fake_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                 HTTPSERVER_API_CB_STATUS_t cb_status,
                                 HTTPSERVER_API_UserData_t user_data);
static int Lighttpd_Mongoose_Fill_Reqinfo_Struct(connection * conn);
static void Mongoose_uri_cb(HTTPSERVER_API_Connection_t conn,
                            HTTPSERVER_API_CB_STATUS_t cb_status,
                            HTTPSERVER_API_UserData_t user_data);
static int mg_vsnprintf(mg_conn *conn,
                        char *buf,
                        size_t buflen,
                        const char *fmt,
                        va_list ap);
/**/

SYSTEM_STATUS HTTPSERVER_Init(void)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Init"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    ret_status = HTTPSERVER_API_Init();

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate(void)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Terminate"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    ret_status = HTTPSERVER_API_Term();

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*
 * Start the web server.
 * This must be the first function called by the application.
 * It creates a serving thread, and returns a context structure that
 * can be used to alter the configuration, and stop the server.
 */
mg_ctx *mg_start(void)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_start"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
    return (mg_ctx *)((void *)g_httpserver_srv);
}


/*
 * Stop the web server.
 * Must be called last, when an application wants to stop the web server and
 * release all associated resources. This function blocks until all Mongoose
 * threads are stopped. Context pointer becomes invalid.
 */
void mg_stop(mg_ctx * ctx)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_stop"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}


/*
 * Return current value of a particular option.
 */
const char *mg_get_option(const mg_ctx * ctx,
                          const char *option_name)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_get_option"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;
    (void)option_name;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
    return NULL;
}


/*
 * Set a value for a particular option.
 * Mongoose makes an internal copy of the option value string, which must be
 * valid nul-terminated ASCII or UTF-8 string. It is safe to change any option
 * at any time. The order of setting various options is also irrelevant with
 * one exception: if "ports" option contains SSL listening ports, a "ssl_cert"
 * option must be set BEFORE the "ports" option.
 * Return value:
 * -1 if option is unknown
 * 0  if mg_set_option() failed
 * 1  if mg_set_option() succeeded
 */
int mg_set_option(mg_ctx * ctx,
                  const char *opt_name,
                  const char *value)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_set_option"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;
    (void)opt_name;
    (void)value;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(1);
    return 1;
}


/*
 * Add, edit or delete the entry in the passwords file.
 * This function allows an application to manipulate .htpasswd files on the
 * fly by adding, deleting and changing user records. This is one of the two
 * ways of implementing authentication on the server side. For another,
 * cookie-based way please refer to the examples/authentication.c in the
 * source tree.
 * If password is not NULL, entry is added (or modified if already exists).
 * If password is NULL, entry is deleted. Return:
 * 1 on success
 * 0 on error
 */
int mg_modify_passwords_file(mg_ctx *ctx,
                             const char *file_name,
                             const char *user_name,
                             const char *password)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_modify_passwords_file"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;
    (void)file_name;
    (void)user_name;
    (void)password;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(1);
    return 1;
}


/*
 * Register URI handler.
 * It is possible to handle many URIs if using * in the uri_regex, which
 * matches zero or more characters. user_data pointer will be passed to the
 * handler as a third parameter. If func is NULL, then the previously installed
 * handler for this uri_regex is removed.
 */
void mg_set_uri_callback(mg_ctx *ctx,
                         const char *uri_regex,
                         mg_callback_t func,
                         void *user_data)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    HTTPSERVER_API_PBag_t pbag_ref = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    HTTPSERVER_API_PBag_t pbag_found = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    Mongoose_user_data_t * mongoose_data = NULL;
    SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_set_uri_callback"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)l_status;
    (void)ctx;

    /* register */
    if(NULL != func)
    {
        mongoose_data = HTTPSERVER_CTX_malloc(sizeof(Mongoose_user_data_t));
        if(NULL != mongoose_data)
        {
            mongoose_data->func = func;
            mongoose_data->user_data = user_data;

            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_Create(&pbag))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
            }
            else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
            {
                HTTPSERVER_DIAG_LOG_ERROR(("pbag was not created"));
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                                                         "0.0.0.0"))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                                                       80U))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                                                                      false))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                                                      (char *)uri_regex))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                                                        Mongoose_uri_cb))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag,
                                                                                             (void *)mongoose_data))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data failed  (status : %#x)",l_status));
            }
            else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_Register_Uri_CB(pbag))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
            }
            else
            {
                /* Misra */
            }
        }
    }
    /* Unregister */
    else
    {
        if(NULL != uri_regex)
        {
            /* Find a pbag matching 0.0.0.0:80 with uri_regex*/
            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_Create(&pbag_ref))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
            }
            else
            {
                if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag_ref,
                                                                                       (HTTPSERVER_API_Uri_CB_t)Lighttpd_Fake_Uri_CB))))
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
                }
                else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag_ref,
                                                                                          (char *)uri_regex))))
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
                }
                else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag_ref,
                                                                                             "0.0.0.0"))))
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
                }
                else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag_ref,
                                                                                           80U))))
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
                }
                /* Now look in the pbag dlist to find a matching triplet */
                else
                {
                    lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_pbag,
                                                  (const void *)((HTTPSERVER_PBag_t *)pbag_ref),
                                                  (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) HTTPSERVER_SU_DLIST_CB);
                    if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == lnode)
                    {
                        HTTPSERVER_DIAG_LOG_ERROR(("Cannot find pbag"));
                    }
                    else
                    {
                        /* A matching pbag has been found */
                        pbag_found = (HTTPSERVER_API_PBag_t)SYSTEMUTIL_DLIST_NodeGet(lnode);
                    }

                    /* Destroy the pbag */
                    l_status = HTTPSERVER_API_PBAG_Destroy(pbag_ref);
#if defined(DEBUG) || defined(RELEASE_DBG)
                    if(!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
                    }
#endif
                }

                l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag_found);
#if defined(DEBUG) || defined(RELEASE_DBG)
                if(!SYSTEM_STATUS_IS_OK(l_status))
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
                }
#endif

                l_status = HTTPSERVER_API_PBAG_Destroy(pbag_found);
#if defined(DEBUG) || defined(RELEASE_DBG)
                if(!SYSTEM_STATUS_IS_OK(l_status))
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
                }
#endif
            }
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}


/*
 * Register HTTP error handler.
 * An application may use that function if it wants to customize the error
 * page that user gets on the browser (for example, 404 File Not Found message).
 * It is possible to specify a error handler for all errors by passing 0 as
 * error_code. That '0' error handler must be set last, if more specific error
 * handlers are also used. The actual error code value can be taken from
 * the request info structure that is passed to the callback.
 */
void mg_set_error_callback(mg_ctx *ctx,
                           int error_code,
                           mg_callback_t func,
                           void *user_data)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_set_error_callback"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;
    (void)error_code;
    (void)func;
    (void)user_data;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}


/*
 * Register authorization handler.
 * This function provides a mechanism to implement custom authorization,
 * for example cookie based (look at examples/authorization.c).
 * The callback function must analyze the request, and make its own judgement
 * on wether it should be authorized or not. After the decision is made, a
 * callback must call mg_authorize() if the request is authorized.
 */
void mg_set_auth_callback(mg_ctx *ctx,
                          const char *uri_regex,
                          mg_callback_t func,
                          void *user_data)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_set_auth_callback"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;
    (void)uri_regex;
    (void)func;
    (void)user_data;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}


/*
 * Register log handler.
 * By default, Mongoose logs all error messages to stderr. If "error_log"
 * option is specified, the errors are written in the specified file. However,
 * if an application registers its own log handler, Mongoose will not log
 * anything but call the handler function, passing an error message as
 * "user_data" callback argument.
 */
void mg_set_log_callback(mg_ctx *ctx,
                         mg_callback_t func)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_set_log_callback"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;
    (void)func;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}

/*
 * Send data to the browser.
 * Return number of bytes sent. If the number of bytes sent is less then
 * requested or equals to -1, network error occured, usually meaning the
 * remote side has closed the connection.
 */
int mg_write(mg_conn * conn,
             const void *buf,
             int len)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    int ret = -1;
    char * ptr1 = NULL;
    char * ptr2 = NULL;
    const char * ptr_buf = NULL;
    const char * ptr_header = NULL;
    const char * ptr_status = NULL;
    char http_status_str[4U];     /* http code is xxx */
    char * header_name = NULL;
    char * header_value = NULL;
    int tmp_count = 0;
    uint32_t buf_size = (uint32_t)len;
    uint32_t header_size = 0U;
    uint32_t http_status = 200U;
    data_string * ds = NULL;
    HTTPSERVER_Connection_t * conn_private = (HTTPSERVER_Connection_t *)((void *)conn);
    HTTPSERVER_API_Connection_t conn_public = (HTTPSERVER_API_Connection_t)conn_private;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_write"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)l_status;

    if(NULL != conn)
    {
        conn_private->response_headers = array_init();

        /* Check if there is a http header in the buffer */
        ptr_buf = strstr((const char *)buf,"\r\n\r\n");
        if(NULL != ptr_buf)
        {
            ptr_buf++;  /* skip \r */
            ptr_buf++;  /* skip \n */
            ptr_buf++;  /* skip \r */
            ptr_buf++;  /* skip \n */

            /* Get content length */
            ptr1 = (char *)buf;
            while(ptr1 != ptr_buf)
            {
                header_size++;
                ptr1++;
            }

            buf_size = (uint32_t)((uint32_t)len - header_size);

            /* Get the http status */
            (void)memset(http_status_str,0,4U);
            ptr_status = strstr((const char *)buf," ");
            if(NULL != ptr_status)
            {
                ptr_status++;    /* skip blank space */

                /* Copy the status code*/
                (void)strncat(http_status_str,ptr_status,3U);

                /* Get numerical value */
                http_status = (uint32_t)atoi((const char *)http_status_str);
                HTTPSERVER_DIAG_LOG_INFO(("http_status : %u",http_status));
            }

            /* Skip the first http header and parse the remaining ones */
            ptr_header = strstr((const char *)buf,"\r\n");
            if(NULL != ptr_header)
            {
                ptr_header++;  /* skip \r */
                ptr_header++;  /* skip \n */

                header_name = HTTPSERVER_CTX_malloc(256U);
                if(NULL == header_name)
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
                    ret = -1;
                }
                else if(NULL == (header_value = HTTPSERVER_CTX_malloc(256U)))
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
                    (void)HTTPSERVER_CTX_free(header_name);
                    header_name = NULL;
                    ret = -1;
                }
                else
                {
                    ptr1 = (char *)ptr_header;
                    while(ptr1 != ptr2)
                    {
                        tmp_count = 0;
                        (void)memset(header_name,0,256U);
                        (void)memset(header_value,0,256U);

                        ptr2 = strstr(ptr1, ":");
                        if(NULL != ptr2)
                        {
                            /* Copy the content of the found header in a temp buffer */
                            while(ptr1 != ptr2)
                            {
                                if((int)255U > tmp_count)
                                {
                                    (void)strncat(header_name,ptr1,1U);
                                    tmp_count++;
                                }
                                else
                                {
                                    break;
                                }

                                ptr1++;
                            }

                            tmp_count = 0;
                        }
                        else
                        {
                            break;
                        }

                        ptr1++; /* skip : */
                        ptr1++; /* skip blank space */

                        ptr2 = strstr(ptr1, "\r\n");
                        if(NULL != ptr2)
                        {
                            /* Copy the content of the found header in a temp buffer */
                            while(ptr1 != ptr2)
                            {
                                if(255 > tmp_count)
                                {
                                    (void)strncat(header_value,ptr1,1U);
                                    tmp_count++;
                                }
                                else
                                {
                                    break;
                                }

                                ptr1++;
                            }

                            tmp_count = 0;
                        }
                        else
                        {
                            break;
                        }

                        ptr1 = ptr2;
                        ptr1++; /* jump \r */
                        ptr1++; /* jump \n */

                        HTTPSERVER_DIAG_LOG_INFO(("header_name : %s",header_name));
                        HTTPSERVER_DIAG_LOG_INFO(("header_value : %s",header_value));


                        /* Save the header data */
                        ds = data_string_init();
                        (void)buffer_copy_string_len(ds->key, header_name,strlen(header_name));
                        (void)buffer_copy_string_len(ds->value, header_value,strlen(header_value));
                        (void)array_insert_unique(conn_private->response_headers, (data_unset *)((void *)ds));

                        /* Add the header */
                        if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_Add_Custom_Header(conn_public,
                                                                                             (char *)(ds->key->ptr),
                                                                                             (char *)(ds->value->ptr)))))
                        {
                            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_Add_Custom_Header failed  (status : %#x)",l_status));
                            ret = -1;
                        }
                        else
                        {
                            ret = 0;
                        }
                    }

                    if(NULL != header_name)
                    {
                       (void)HTTPSERVER_CTX_free(header_name);
                       header_name = NULL;
                    }

                    if(NULL != header_value)
                    {
                       (void)HTTPSERVER_CTX_free(header_value);
                       header_value = NULL;
                    }
                }
            }
        }
        else
        {
            ptr_buf = (char *)buf;
        }

        /* Copy the buffer in httpserver pool, so that it is available for async sending */
        if(NULL != conn_private->write_buffer)
        {
            HTTPSERVER_DIAG_LOG_ERROR(("error : write buffer should be NULL"));
            ret = -1;
        }
        else
        {
            conn_private->write_buffer_len = (size_t)buf_size;
            if(0U != conn_private->write_buffer_len)
            {
                conn_private->write_buffer = HTTPSERVER_CTX_malloc((uint32_t)conn_private->write_buffer_len);

                if(NULL == conn_private->write_buffer)
                {
                    HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
                    ret = -1;
                }
                else
                {
                    (void)memset(conn_private->write_buffer,0,(size_t)(conn_private->write_buffer_len));
                    (void)strncpy(conn_private->write_buffer,ptr_buf,conn_private->write_buffer_len);

                    HTTPSERVER_DIAG_LOG_INFO(("conn_private->write_buffer : %.100s",conn_private->write_buffer));
                }
            }

            if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_SendBody(conn_public,
                                                                        (uint8_t *)conn_private->write_buffer,
                                                                        (size_t)conn_private->write_buffer_len,
                                                                        http_status))))
            {
                HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
                ret = -1;
            }
            else
            {
                ret = 0;
            }
        }
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret);
    return ret;
}


/*
 * Send data to the browser using printf() semantics.
 * Works exactly like mg_write(), but allows to do message formatting.
 * Note that mg_printf() uses internal buffer of size MAX_REQUEST_SIZE
 * (8 Kb by default) as temporary message storage for formatting. Do not
 * print data that is bigger than that, otherwise it will be truncated.
 * Return number of bytes sent.
 */
LINT_ERRORS_ONLY
int mg_printf(mg_conn * conn,
              const char *fmt,
              ...)
LINT_RESTORE
{
    va_list  ap;
    char  *buf = NULL;
    int   len;
    int ret = 0;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_printf"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    if(NULL != conn)
    {
        /* Allocate buffer */
        buf = HTTPSERVER_CTX_malloc((uint32_t)(1024U*sizeof(char)));
        if(NULL == buf)
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_malloc failed !!!"));
        }
        else
        {
            (void)memset(buf, 0, (size_t)(1024U*sizeof(char)));

            LINT_ERRORS_ONLY
            va_start(ap, fmt);
            len = mg_vsnprintf(conn, buf, 1024 * sizeof(char), fmt, ap);
            va_end(ap);
            LINT_RESTORE

            ret = mg_write(conn, buf, len);

            (void)HTTPSERVER_CTX_free (buf);
        }
    }

    return ret;
}


/*
 * Get the value of particular HTTP header.
 * This is a helper function. It traverses request_info->http_headers array,
 * and if the header is present in the array, returns its value. If it is
 * not present, NULL is returned.
 */
const char *mg_get_header(const mg_conn * conn,
                          const char *hdr_name)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    const char * ret = NULL;
    HTTPSERVER_API_Connection_t conn_int = (HTTPSERVER_API_Connection_t)((void *)conn);
    char * header_value = NULL;
    size_t header_value_len = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_get_header"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)l_status;

    if(NULL != conn)
    {
        l_status = HTTPSERVER_API_GetHeaderValue(conn_int,
                                                 (char *)hdr_name,
                                                 &header_value,
                                                 &header_value_len);
#if defined(DEBUG) || defined(RELEASE_DBG)
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderValue failed  (status : %#x)",l_status));
        }
#endif

        ret = header_value;
    }

    HTTPSERVER_DIAG_LOG_FN_EXIT(ret);
    return ret;
}


/*
 * Authorize the request.
 * See the documentation for mg_set_auth_callback() function.
 */
void mg_authorize(mg_conn * conn)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_authorize"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)conn;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}


/*
 * Get a value of particular form variable.
 * Both query string (whatever comes after '?' in the URL) and a POST buffer
 * are scanned. If a variable is specified in both query string and POST
 * buffer, POST buffer wins. Return value:
 * NULL      if the variable is not found
 * non-NULL  if found. NOTE: this returned value is dynamically allocated
 *      and is subject to mg_free() when no longer needed. It is
 *      an application's responsibility to mg_free() the variable.
 */
char *mg_get_var(const mg_conn * conn,
                 const char *var_name)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_get_var"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)conn;
    (void)var_name;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
    return NULL;
}


/*
 * Free up memory returned by mg_get_var().
 */
void mg_free(char *var)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_free"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)var;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}


/*
 * Return Mongoose version.
 */
const char *mg_version(void)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_version"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
    return NULL;
}


/*
 * Print command line usage string.
 */
void mg_show_usage_string(FILE *fp)
{
    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_show_usage_string"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)fp;

    HTTPSERVER_DIAG_LOG_ERROR(("This API does not do anything"));

    HTTPSERVER_DIAG_LOG_FN_EXIT(0);
}

/*
 * Give the socket of the connection to the client.
 * After that the client should not call any other API
 * than mg_close_socket(), for the connection.
 */
int mg_get_socket(mg_conn * conn,
                  int * socketfd)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    int ret = -1;
    HTTPSERVER_API_Connection_t conn_int = (HTTPSERVER_API_Connection_t)((void *)conn);

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_get_socket"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)l_status;

    if(!SYSTEM_STATUS_IS_OK((l_status =  HTTPSERVER_API_Get_Socket(conn_int,
                                                                   socketfd))))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_Get_Socket failed  (status : %#x)",l_status));
        ret = -1;
    }
    else
    {
        ret = 0;
    }

    return ret;
}

/*
 * This API closes the socket of the connection.
 */
int mg_close_socket(mg_ctx * ctx,
                    int socketfd)
{
    int ret = -1;
    int count = 0;
    HTTPSERVER_API_Connection_t conn_int = HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE;
    server * lighttpd_srv = NULL;
    connections * lighttpd_conns = NULL;
    connection * lighttpd_conn = NULL;
    HTTPSERVER_Connection_t * httpserver_conn = NULL;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("mg_close_socket"));
    HTTPSERVER_DIAG_LOG_WARN(("THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE."));

    (void)ctx;
    (void)l_status;

    if(NULL != ctx)
    {
        lighttpd_srv = (server *)g_httpserver_srv->lighttpd_srv;
        lighttpd_conns = (connections *)lighttpd_srv->conns;

        /* Look in internal server connection list if an fd is matching */
        count = 0;
        while((0U < lighttpd_conns->used) &&
                (count != (int)lighttpd_conns->size))
        {
            if(NULL != lighttpd_conns->ptr[count])
            {
                if(socketfd == lighttpd_conns->ptr[count]->fd)
                {
                    lighttpd_conn = lighttpd_conns->ptr[count];
                    httpserver_conn = lighttpd_conn->httpserver_conn;
                    conn_int = (HTTPSERVER_API_Connection_t)httpserver_conn;
                    break;
                }
            }
            count++;
        }

        if(!SYSTEM_STATUS_IS_OK((l_status =  HTTPSERVER_API_Close_Socket(conn_int))))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_Close_Socket failed  (status : %#x)",l_status));
            ret = -1;
        }
        else
        {
            ret = 0;
        }
    }

    return ret;
}

static void Mongoose_uri_cb(HTTPSERVER_API_Connection_t conn,
                            HTTPSERVER_API_CB_STATUS_t cb_status,
                            HTTPSERVER_API_UserData_t user_data)
{
    Mongoose_user_data_t * mongoose_data = (Mongoose_user_data_t *)user_data;
    mg_conn * mongoose_conn = (mg_conn *)conn;
    HTTPSERVER_Connection_t * private_conn = (HTTPSERVER_Connection_t *)conn;
    connection * lighttpd_conn = (connection *)private_conn->lighttpd_conn;

    HTTPSERVER_DIAG_LOG_FN_ENTRY(("Mongoose_uri_cb"));

    if(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED == cb_status)
    {
        (void)Lighttpd_Mongoose_Fill_Reqinfo_Struct(lighttpd_conn);

        (void)mongoose_data->func(mongoose_conn,
                                  &private_conn->mg_reqinfo,
                                  mongoose_data->user_data);
    }
    else if(HTTPSERVER_API_CB_STATUS_RESPONSE_SENT == cb_status)
    {
        (void)HTTPSERVER_CTX_free(private_conn->write_buffer);
        private_conn->write_buffer = NULL;
        private_conn->write_buffer_len = 0U;

        (void)HTTPSERVER_CTX_free(private_conn->mg_reqinfo.request_method);
        (void)memset(&private_conn->mg_reqinfo,0,sizeof(mg_req_info));

        (void)array_free(private_conn->response_headers);
    }
    else
    {
        /* Misra */
    }
}

static void Lighttpd_Fake_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                 HTTPSERVER_API_CB_STATUS_t cb_status,
                                 HTTPSERVER_API_UserData_t user_data)
{
    conn = conn;
    user_data = user_data;
}

static int Lighttpd_Mongoose_Fill_Reqinfo_Struct(connection * conn)
{
    int ret = 0;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_Connection_t * private_conn = (HTTPSERVER_Connection_t *)conn->httpserver_conn;
    HTTPSERVER_API_Connection_t public_conn = (HTTPSERVER_API_Connection_t)private_conn;
    mg_req_info * mongoose_reqinfo = &private_conn->mg_reqinfo;
    size_t method_len = 16U;
    size_t query_len = 0U;

    HTTPSERVER_DIAG_LOG_FN_ENTRY("Lighttpd_Mongoose_Fill_Reqinfo_Struct");

    (void)l_status;
    (void)conn;

    mongoose_reqinfo->request_method = HTTPSERVER_CTX_malloc((uint32_t)method_len);
    if(NULL != mongoose_reqinfo->request_method)
    {
        l_status = HTTPSERVER_API_GetMethod(public_conn,
                                            mongoose_reqinfo->request_method,
                                            method_len);
#if defined(DEBUG) || defined(RELEASE_DBG)
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_API_GetMethod failed, status : %#x",l_status));
        }
#endif

        l_status = HTTPSERVER_API_GetQuery(public_conn,
                                           &mongoose_reqinfo->query_string,
                                           &query_len);
#if defined(DEBUG) || defined(RELEASE_DBG)
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_DIAG_LOG_WARN(("HTTPSERVER_API_GetQuery failed, status : %#x",l_status));
        }
#endif

        l_status = HTTPSERVER_API_GetPostPayload(public_conn,
                                                 &mongoose_reqinfo->post_data,
                                                 (size_t *)&mongoose_reqinfo->post_data_len);
#if defined(DEBUG) || defined(RELEASE_DBG)
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_DIAG_LOG_WARN(("HTTPSERVER_API_GetPostPayload failed, status : %#x",l_status));
        }
#endif

        mongoose_reqinfo->http_version_major = 1;
        if(HTTP_VERSION_1_1 == conn->request.http_version)
        {
            mongoose_reqinfo->http_version_minor = 1;
        }
        else
        {
            mongoose_reqinfo->http_version_minor = 0;
        }

        mongoose_reqinfo->status_code = 0;
        mongoose_reqinfo->remote_ip = (int)(conn->dst_addr.ipv4.sin_addr.s_addr);
        mongoose_reqinfo->remote_port = (int)(conn->dst_addr.ipv4.sin_port);
        mongoose_reqinfo->uri = conn->uri.path->ptr;
        mongoose_reqinfo->remote_user = NULL;

        mongoose_reqinfo->num_headers = (int)conn->request.headers->used;
    }

    return ret;
}

static int mg_vsnprintf(mg_conn *conn,
                        char *buf,
                        size_t buflen,
                        const char *fmt,
                        va_list ap)
{
    int n = -1;

    (void)conn;

    if (buflen == 0U)
    {
        return (0);
    }

    n = vsnprintf(buf, buflen, fmt, ap);

    if (n < 0)
    {
        n = 0;
    }
    else if (n >= (int) buflen)
    {
        n = (int) buflen - 1;
    }
    else
    {
        /* Misra */
    }
    buf[n] = '\0';

    return (n);
}
