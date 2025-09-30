#ifndef _CURL_HTTP_H_
#define _CURL_HTTP_H_

/*
 * Copyright (c) NDS Limited 2009
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */
/**********************************************************************/

struct connectdata;

#if defined(HTTP_CURL_SGW)
extern int32_t gHTTP_PDL_AuthType;
typedef enum _HTTP_PDL_AuthType
{
   HTTP_PDL_AUTH_TYPE_UNDEFINED = 0,
   HTTP_PDL_AUTH_TYPE_BSKYB = 1,
   HTTP_PDL_AUTH_TYPE_SKIT = 2,
   HTTP_PDL_AUTH_TYPE_LAST_VALUE
} HTTP_PDL_AuthType_t;
#endif

/* Curl functions accessing private curl session */


/* If a list of custom headers has been set, returns it, otherwise NULL */
struct curl_slist * curl_http_custom_headers_get(CURL *);


/* If a list of default headers has been set, returns it, otherwise NULL */
void * curl_http_default_headers_info_get(CURL *);


/* Get the mutex protecting the HTTP handle from UserDefined structure. */
void * curl_http_mutex_get(CURL * handle);

/* Check if the request is a POST */
CURLcode curl_http_request_is_post(CURL * , uint32_t *);

CURLcode curl_http_get_port(CURL * handle,
                            uint16_t * port);

/* If POSTFIELD has been set, returns its value, otherwise -1 */
CURLcode curl_http_postfield_get(CURL *, char **);


/* Figure out how much data there is to post */
CURLcode curl_http_post_size_get(CURL *, ssize_t *);


/* If a list of custom headers has been set, returns it, otherwise NULL */
struct curl_slist * curl_http_headerlist_get(CURL *);


/* Removes last node from non empty linked list and returns 0; returns -1 if list is empty */
int curl_slist_remove_last(struct curl_slist *);

/* Return multi handle to which easy handle is associated */
CURLM *curl_http_get_multi(CURL * );

CURLcode curl_http_get_progresscb(CURL * handle,
                                  curl_progress_callback * progress_cb);

CURLcode curl_http_get_writecb(CURL * handle,
                               curl_write_callback * write_cb);

CURLcode curl_http_get_readcb(CURL * handle,
                              curl_read_callback * read_cb);

CURLcode curl_http_get_headercb(CURL * handle,
                                curl_write_callback * header_cb);

CURLcode curl_http_get_uri(CURL * handle,
                           char ** uri);
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
CURLcode curl_http_get_progresscb_data(CURL * handle,
                                       uintptr_t * progress_cb_data);
#else
CURLcode curl_http_get_progresscb_data(CURL * handle,
                                       uint32_t * progress_cb_data);
#endif /* ENABLE_LP64_SUPPORT */
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
CURLcode curl_http_get_headercb_data(CURL * handle,
                                     uintptr_t * header_cb_data);
#else
CURLcode curl_http_get_headercb_data(CURL * handle,
                                     uint32_t * header_cb_data);
#endif /* ENABLE_LP64_SUPPORT */
#ifdef ENABLE_LP64_SUPPORT
CURLcode curl_http_get_writecb_data(CURL * handle,
                                    uintptr_t * write_cb_data);
#else
CURLcode curl_http_get_writecb_data(CURL * handle,
                                    uint32_t * write_cb_data);
#endif /* ENABLE_LP64_SUPPORT */
#ifdef ENABLE_LP64_SUPPORT
CURLcode curl_http_get_readcb_data(CURL * handle,
                                   uintptr_t * read_cb_data);
#else
CURLcode curl_http_get_readcb_data(CURL * handle,
                                   uint32_t * read_cb_data);
#endif /* ENABLE_LP64_SUPPORT */

CURLcode curl_http_get_infilesize(CURL * handle,
                                  long * infilesize);

CURLcode curl_http_get_UploadFlag(CURL * handle,
                                  bool * upload_flag);

CURLcode curl_http_get_NobodyFlag(CURL * handle,
                                  bool * nobody_flag);

CURLcode curl_http_get_DeleteFlag(CURL * handle,
                                  bool * delete_flag);

CURLcode curl_http_get_NoProgressFlag(CURL * handle,
                                      bool * noprogress);

CURLcode curl_http_get_headers(CURL * handle,
                               struct curl_slist ** headers);

#if 0 /* Exclude from code as it is not used for now */
CURLcode curl_http_get_maxfilesize(CURL * handle,
                                   curl_off_t * maxfilesize);
#endif

#ifndef HTTP_CURL_SGW
int curl_http_parse_range(char * range,
                          curl_off_t * maxfilesize);
#endif

CURLcode curl_http_get_method(CURL * handle,
                              uint32_t * method);

CURLcode NDS_curl_rtsp_reply(struct connectdata *conn, bool is_announce);

#endif /* _CURL_HTTP_H_ */
