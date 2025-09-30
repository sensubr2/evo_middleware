#ifndef _LIBCURL_HTTP_H_
#define _LIBCURL_HTTP_H_
/*
    Copyright (c) NDS Limited 2012

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* This file is aimed to contain declarations and definitions used for extra dev in libcurl */

#include <stdbool.h>
#include <systemutil_thread.h>
#include <systemutil_ctx.h>
#include <curl/curl.h>

/********************* Enums *******************************************/


/********************* Structures **************************************/
struct CookieInfo;
struct connectdata;
struct Curl_addrinfo;
struct Curl_easy;
struct SingleRequest;
struct connectdata;
struct curl_slist;

 /* Aimed to contain extra structs and vars */
struct Curl_http_session_ext
{
      /* SAC feature */
      uint32_t security_mode;         /* NDS: Secure Authentication Channel option */
      bool isSacSessionValid;         /* NDS: Is the SAC session valid ? if yes, set to true otherwise, set to false */
      char *path;                     /* NDS: when using SAC the original path of the URL is stored here. Used to get the cookie list. */
      int last_sac_error;             /* NDS: last error reported whilst establishing SAC */

      /* DL Buffer feature */
      char *dl_buffer;                /* NDS: download buffer to use. */
      long dl_buffer_size;            /* NDS: download buffer size. */
      int is_fwrite_triggered;                             /* Flag to trigger write callback at each processing loop, even if the reception buffer is not full */
      SYSTEMUTIL_THR_Mutex_t is_fwrite_triggered_mutex;    /* Mutex to protect concurrent access to the var is_fwrite_triggered */

      char *body_buffer;           /* NDS: body buffer */
      size_t body_buffer_size;       /* NDS: body buffer size */

      /* TCP Keep Alive feature */
      bool tcpkeepalive;              /* enable tcp keepalive */

      /* Protection against Range data attack */
      curl_off_t max_filesize_clientvalue; /* Maximum file size to download set internally */

      /* Default headers */
      char *private_data_dflt_hdr_info; /* Private data */

      /* authentication response */
      char *authentication_response;    /* the authentication response returned when the authentication is HTTP_API_AUTH_NDS_DIGEST */
};

/********************** Externs ******************************************/
/* SystemUtil context for HTTP */
extern SYSTEMUTIL_CTX_Context gHTTP_SUCtx;

extern void qsort(void *aa,
                  size_t n,
                  size_t es,
                  int (*cmp)(const void *, const void *));

/**************************** Functions declarations ***********************/
int Curl_http_Init_Curl_http_session_ext(struct Curl_http_session_ext * curl_sess_ext);

int Curl_http_Term_Curl_http_session_ext(struct Curl_http_session_ext * curl_sess_ext);

void Curl_cookie_cleanup_cookies(struct CookieInfo *);

void Curl_cookie_cleanup_expired_cookies(struct CookieInfo *);

void Curl_clean_cookie_info(struct CookieInfo *c);

CURLcode Curl_http_set_sockopt_tcpkeepalive(struct Curl_easy *data,
                                            curl_socket_t sockfd);

void Curl_http_set_curlmaxbytestoread(int rc,
                                      int rc_cmp,
                                      curl_socket_t sockfd,
                                      int * max_bytes_to_read);

void Curl_http_update_cainfo_list(struct Curl_addrinfo  *ca,
                                  struct Curl_addrinfo **cafirst_g,
                                  struct Curl_addrinfo **calast_g);

void Curl_http_allocate_dl_upl_buffers(struct Curl_easy * data,
                                       CURLcode             * res);

void Curl_http_parse_time(int     mdaynum,
                          int     monnum,
                          int     hournum,
                          int     minnum,
                          int     secnum,
                          int     yearnum,
                          time_t *output);

void Curl_http_patch_expired_cookies(struct Curl_easy *data);

int curl_slist_remove_last(struct curl_slist *list);

#if !defined(NO_NDS_SPECIFIC) && defined(NO_VARIADIC_MACROS)
void Curl_nullf(struct Curl_easy * session, const char *fmt, ...);
#endif

/*
 * Get and Set customs vars.
 */
 CURLcode curl_http_get_proxy(CURL *handle,
                             char *proxy,
                             uint32_t *proxy_len,
                             long *proxy_port);

CURLcode curl_http_get_security_mode(CURL * handle,
                                     uint32_t *security_mode);

CURLcode curl_http_set_security_mode(CURL * handle,
                                     uint32_t security_mode);

CURLcode curl_http_get_flag_isSACSessionValid(CURL * handle,
                                              bool * isSACSessionValid);

CURLcode curl_http_set_flag_isSACSessionValid(CURL * handle,
                                              bool isSACSessionValid);

CURLcode curl_http_get_last_sac_error(const CURL * handle,
                                      int *last_sac_error);

CURLcode curl_http_set_last_sac_error(CURL * handle,
                                      int last_sac_error);

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_url_path(CURL  * handle,
                                char ** url_path);
#endif

CURLcode curl_http_set_url_path(CURL * handle,
                                char * url_path);

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_dl_buffer(CURL  * handle,
                                 char ** dl_buffer);
#endif

CURLcode curl_http_set_dl_buffer(CURL * handle,
                                 char * dl_buffer);

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_dl_buffersize(CURL  * handle,
                                     long * dl_buffersize);
#endif

CURLcode curl_http_set_dl_buffersize(CURL * handle,
                                     long dl_buffersize);

CURLcode curl_http_set_body_buffer(CURL * handle,
                                 char * body_buffer);

CURLcode curl_http_set_body_buffer_size(CURL * handle,
                                     size_t body_buffer_size);

CURLcode curl_http_get_body_buffer(CURL * handle,
                                 char ** body_buffer);

CURLcode curl_http_get_body_buffer_size(CURL * handle,
                                     size_t *body_buffer_size);

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_tcpkeepalive(CURL  * handle,
                                    bool  * tcpkeepalive);
#endif

CURLcode curl_http_set_tcpkeepalive(CURL * handle,
                                    bool tcpkeepalive);

#ifndef HTTP_CURL_SGW
CURLcode curl_http_get_maxfilesize_clientvalue(CURL * handle,
                                               curl_off_t * maxfilesize_clientvalue);
#endif

CURLcode curl_http_set_maxfilesize_clientvalue(CURL * handle,
                                               curl_off_t maxfilesize_clientvalue);

CURLcode curl_http_get_default_headers_info(CURL  * handle,
                                            char ** private_data_dflt_hdr_info);

CURLcode curl_http_set_default_headers_info(CURL * handle,
                                            char * private_data_dflt_hdr_info);

CURLcode curl_http_get_is_fwrite_triggered_flag(CURL  * handle,
                                                int   * is_fwrite_triggered);

CURLcode curl_http_set_is_fwrite_triggered_flag(CURL * handle,
                                                int    is_fwrite_triggered);

#endif /* _LIBCURL_HTTP_H_ */
