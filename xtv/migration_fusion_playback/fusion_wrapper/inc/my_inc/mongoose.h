/*
Copyright (c) NDS Limited Limited 2005-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

/** @addtogroup DEPRECATED MONGOOSE API
  *  @{
  */
/**
   @par Example Code
   @par
   DEPRECATED MONGOOSE API
   THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */

#ifndef MONGOOSE_H
#define	MONGOOSE_H

#include <httpserver_api.h>

/*!
 * @brief Status OK
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
#define HTTPSERVER_STATUS_OK         HTTPSERVER_API_STATUS_OK

/*!
 * @brief Status Failure.
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
#define HTTPSERVER_STATUS_FAILURE    HTTPSERVER_API_STATUS_FAILURE

/*!
 * @typedef #mg_ctx
 * @brief Server internal context.
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
typedef void mg_ctx;

/*!
 * @typedef #mg_conn
 * @brief Server internal connection.
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
typedef void mg_conn;

/*!
 * @typedef #mg_req_info
 * @brief Struct containing request infos.
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
typedef struct mg_request_info
{
	char	*request_method;	     /*!< @brief "GET", "POST", etc	*/
	char	*uri;			           /*!< @brief Normalized URI	*/
	char	*query_string;		     /*!< @brief \0 - terminated	*/
	char	*post_data;		        /*!< @brief POST data buffer	*/
	char	*remote_user;		     /*!< @brief Authenticated user	*/
	long	remote_ip;		        /*!< @brief Client's IP address	*/
	int	remote_port;		     /*!< @brief Client's port	*/
	int	post_data_len;		     /*!< @brief POST buffer length	*/
	int	http_version_major;    /*!< @brief HTTP major version number */
	int	http_version_minor;    /*!< @brief HTTP minor version number */
	int	status_code;		     /*!< @brief HTTP status code	*/
	int	num_headers;		     /*!< @brief Number of headers	*/
	struct mg_header
	{
		char	*name;		        /*!< @brief HTTP header name	*/
		char	*value;		        /*!< @brief HTTP header value	*/
	} http_headers[64];		     /*!< @brief Maximum 64 headers	*/
}mg_req_info;


/*!
 * @brief
 *
 * @param[out] conn : a pointer to the current connection.
 * @param[out] info : a pointer to the associated request info struct
 * @param[out] user_data : a pointer to the user data
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
typedef void (*mg_callback_t)(mg_conn * conn,
      const struct mg_request_info *info,
      void *user_data);


/*!
 * @brief Initialise httpserver library
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
SYSTEM_STATUS HTTPSERVER_Init(void);

/*!
 * @brief Terminate httpserver library
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
SYSTEM_STATUS HTTPSERVER_Terminate(void);

/*!
 * @brief Does nothing.
 *
 * @retval mg_ctx : a pointer to the server context.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
mg_ctx *mg_start(void);


/*!
 * @brief Does nothing.
 *
 * @param[in] ctx : a pointer to the server context.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_stop(mg_ctx * ctx);


/*!
 * @brief Does nothing.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] option_name : The name of the option to get.
 *
 * @retval a pointer to the option value.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
const char *mg_get_option(const mg_ctx * ctx,
                          const char *option_name);


/*!
 * @brief Does nothing.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] opt_name : The name of the option to set.
 * @param[in] value : The value of the option to set.
 *
 * @retval a status.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
int mg_set_option(mg_ctx * ctx,
                  const char *opt_name,
                  const char *value);


/*!
 * @brief Does nothing.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] file_name : Name of the file to use.
 * @param[in] user_name : username to add to the file.
 * @param[in] password : password to add to the file.
 *
 * @retval a status.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
int mg_modify_passwords_file(mg_ctx *ctx,
                             const char *file_name,
                             const char *user_name,
                             const char *password);


/*!
 * @brief Register a uri callback.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] uri_regex : the uri to register.
 * @param[in] func : the function to register.
 * @param[in] user_data : the userdata to register.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_set_uri_callback(mg_ctx *ctx,
                         const char *uri_regex,
                         mg_callback_t func,
                         void *user_data);


/*!
 * @brief Does nothing.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] error_code : error code to register.
 * @param[in] func : function to register
 * @param[in] user_data : userdata to register.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_set_error_callback(mg_ctx *ctx,
                           int error_code,
                           mg_callback_t func,
                           void *user_data);


/*!
 * @brief Does nothing.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] uri_regex : the uri to register.
 * @param[in] func : function to register
 * @param[in] user_data : userdata to register.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_set_auth_callback(mg_ctx *ctx,
                          const char *uri_regex,
                          mg_callback_t func,
                          void *user_data);


/*!
 * @brief Does nothing.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] func : function to register
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_set_log_callback(mg_ctx *ctx,
                         mg_callback_t func);


/*!
 * @brief Send an API client buffer containing headers and content.
 *
 * @param[in] conn : a pointer to a connection.
 * @param[in] buf : buffer to send.
 * @param[in] len : length of the buffer to send.
 *
 * @retval a status.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
int mg_write(mg_conn * conn,
             const void *buf,
             int len);


/*!
 * @brief Send an API client buffer containing headers and content.
 *
 * @param[in] conn : a pointer to a connection.
 * @param[in] fmt : format of the buffer to send.
 *
 * @retval a status.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
LINT_ERRORS_ONLY
int mg_printf(mg_conn * conn,
              const char *fmt,
              ...);
LINT_RESTORE


/*!
 * @brief Get a http header value from its name.
 *
 * @param[in] conn : a pointer to a connection.
 * @param[in] hdr_name : name of the wanted header value.
 *
 * @retval the header value.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
const char *mg_get_header(const mg_conn * conn,
                          const char *hdr_name);


/*!
 * @brief Does nothing.
 *
 * @param[in] conn : a pointer to a connection.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_authorize(mg_conn * conn);


/*!
 * @brief Does nothing.
 *
 * @param[in] conn : a pointer to a connection.
 * @param[in] var_name : name of the var in the query string to get.
 *
 * @retval the var value.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
char *mg_get_var(const mg_conn * conn,
                 const char *var_name);


/*!
 * @brief Does nothing.
 *
 * @param[in] var : the var string to free.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_free(char *var);


/*!
 * @brief Does nothing.
 *
 * @retval the version string.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
const char *mg_version(void);


/*!
 * @brief Does nothing.
 *
 * @param[in] fp : File to use.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
void mg_show_usage_string(FILE *fp);

/*!
 * @brief Enable API client to take the management of a socket.
 *
 * @param[in] conn : a pointer to a connection.
 * @param[out] socketfd : pointer to the fd of the socket to manage.
 *
 * @retval a status.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
int mg_get_socket(mg_conn * conn,
                  int * socketfd);

/*!
 * @brief Enable API client to give back the management of a socket.
 *
 * @param[in] ctx : a pointer to the server context.
 * @param[in] socketfd : the fd socket to close.
 *
 * @retval a status.
 *
 * @par Description:
 *         THIS API IS DEPRECATED AND SHOULD NOT BE USED ANYMORE.
 */
int mg_close_socket(mg_ctx * ctx,
                    int socketfd);

/** @} */
#endif /* MONGOOSE_H */
