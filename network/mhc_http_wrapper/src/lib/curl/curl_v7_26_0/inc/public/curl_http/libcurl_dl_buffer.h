#ifndef _LIBCURL_DL_BUFFER_H_
#define _LIBCURL_DL_BUFFER_H_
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

#include <systemutil_thread.h>
#include <systemutil_ctx.h>
#include <curl/curl.h>
#include <upset/time_int.h>

/********************* Enums *******************************************/


/********************* Structures **************************************/
struct SessionHandle;
struct SingleRequest;
struct connectdata;

/********************** Externs ******************************************/

/********************** Defines ******************************************/
#define MIN(a,b) (((a)<(b))?(a):(b))
#define _32kB 32768

/**************************** Functions declarations ***********************/
void Curl_http_dl_buffer_chunk_process(struct SessionHandle * data,
                                       struct SingleRequest * k,
                                       struct connectdata   * conn,
                                       char                 * datap,
                                       size_t                 piece,
                                       CURLcode             * result);

void Curl_http_dl_buffer_chunk_writecb_notif(struct SessionHandle * data,
                                             struct SingleRequest * k,
                                             struct connectdata   * conn,
                                             CURLcode             * result);

void Curl_http_dl_buffer_get_buffersize(struct SessionHandle * data,
                                        struct SingleRequest * k,
                                        int                  * buffersize);

void Curl_http_dl_buffer_calculate_values(struct SessionHandle * data,
                                          struct SingleRequest * k,
                                          size_t * buffersize,
                                          size_t * bytestoread);

void Curl_http_dl_buffer_processing(struct SessionHandle * data,
                                    struct SingleRequest * k,
                                    ssize_t                nread);

void Curl_http_dl_buffer_writecb_notif(struct SessionHandle * data,
                                       struct SingleRequest * k,
                                       struct connectdata   * conn,
                                       ssize_t                nread,
                                       CURLcode             * result);

void Curl_http_dl_buffer_writecb_notif2(struct SessionHandle * data,
                                        struct connectdata   * conn);

CURLcode Curl_http_dl_buffer_writecb_notif3(struct SessionHandle * data,
                                            struct connectdata   * conn);

void Curl_http_dl_buffer_get_buffersize(struct SessionHandle * data,
                                        struct SingleRequest * k,
                                        int                  * buffersize);

#endif /* _LIBCURL_HTTP_H_ */
