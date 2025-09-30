#ifndef _LIBCURL_PDL_H_
#define _LIBCURL_PDL_H_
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
struct Curl_easy;
struct SingleRequest;
struct connectdata;


/********************** Externs ******************************************/

/**************************** Functions declarations ***********************/
CURLcode Curl_http_process_pdl(struct Curl_easy *data,
                               struct SingleRequest *k,
                               struct connectdata * conn);

#if defined(HTTP_CURL_SGW)
void Curl_http_process_pdlauthstage(struct Curl_easy *data,
                                            struct connectdata * conn);

void Curl_http_update_pdlauthstage(struct Curl_easy *data,
                                   uint32_t              http_code_pdl);

const char * str_pdlauthstage(uint32_t stage);

/* this is for creating digest header output with NDS algorithm */
CURLcode Curl_output_NDS_digest(struct connectdata *conn,
                                unsigned char *request,
                                unsigned char *uripath);
#endif /* defined(HTTP_CURL_SGW) */

#endif /* _LIBCURL_HTTP_H_ */
