/*
 * Copyright (c) NDS Limited 2005-2011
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

#include <http_sac_accessors.h>
#include <http_api_int.h>
#include <http_dbg.h>
#include <curl_http/curl_http.h>
#include <http_int.h>

/************ Access curl userdefined struct fields **************/
/* Check if the request is a POST */
SYSTEM_STATUS HTTP_SAC_RequestIsPost(HTTP_API_Handle_t *handle,
                                     uint32_t *isPost)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_request_is_post((CURL *) handle,
                                                                    isPost));
}


/* If POSTFIELD has been set, returns its value, otherwise -1 */
SYSTEM_STATUS HTTP_SAC_PostfieldGet(HTTP_API_Handle_t *handle,
                                    char **postfield)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_postfield_get((CURL *) handle,
                                                                  postfield));
}


/* Figure out how much data there is to post */
SYSTEM_STATUS HTTP_SAC_PostSizeGet(HTTP_API_Handle_t *handle,
                                   size_t *postSize)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_post_size_get((CURL *) handle,
                                                                  postSize));
}

/* Get the progress cb */
SYSTEM_STATUS HTTP_SAC_GetProgressCb(HTTP_API_Handle_t *handle,
                                     HTTP_API_ProgressCallback_t * progress_cb)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_progresscb((CURL *) handle,
                                                                   (curl_progress_callback *)progress_cb));
}

/* Get the write cb */
SYSTEM_STATUS HTTP_SAC_GetWriteCb(HTTP_API_Handle_t *handle,
                                  HTTP_API_WriteCallback_t * write_cb)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_writecb((CURL *) handle,
                                                                (curl_write_callback *)write_cb));
}

/* Get the header cb */
SYSTEM_STATUS HTTP_SAC_GetHeaderCb(HTTP_API_Handle_t *handle,
                                   HTTP_API_WriteCallback_t * header_cb)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_headercb((CURL *) handle,
                                                                 (curl_write_callback *)header_cb));
}

/* Get the read cb */
SYSTEM_STATUS HTTP_SAC_GetReadCb(HTTP_API_Handle_t *handle,
                                 HTTP_API_ReadCallback_t * read_cb)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_readcb((CURL *) handle,
                                                               (curl_read_callback *)read_cb));
}


/* Get the progress cb data */
SYSTEM_STATUS HTTP_SAC_GetProgressCbData(HTTP_API_Handle_t *handle,
                                         uint32_t * progress_cb_data)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_progresscb_data((CURL *) handle,
                                                                        progress_cb_data));
}

/* Get the write cb data */
SYSTEM_STATUS HTTP_SAC_GetWriteCbData(HTTP_API_Handle_t *handle,
                                      uint32_t * write_cb_data)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_writecb_data((CURL *) handle,
                                                                     write_cb_data));
}

/* Get the read cb data */
SYSTEM_STATUS HTTP_SAC_GetReadCbData(HTTP_API_Handle_t *handle,
                                     uint32_t * read_cb_data)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_readcb_data((CURL *) handle,
                                                                    read_cb_data));
}

/* Get the header cb data */
SYSTEM_STATUS HTTP_SAC_GetHeaderCbData(HTTP_API_Handle_t *handle,
                                       uint32_t * header_cb_data)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_headercb_data((CURL *) handle,
                                                                      header_cb_data));
}

/* Get Infile size */
SYSTEM_STATUS HTTP_SAC_GetInfileSize(HTTP_API_Handle_t *handle,
                                     long * infilesize)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_infilesize((CURL *)handle,
                                                                   infilesize));
}

/* Get upload flag */
SYSTEM_STATUS HTTP_SAC_GetFlag_Upload(HTTP_API_Handle_t *handle,
                                      bool * upload_flag)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_UploadFlag((CURL *) handle,
                                                                   upload_flag));
}

/* Get nobody flag */
SYSTEM_STATUS HTTP_SAC_GetFlag_NoBody(HTTP_API_Handle_t *handle,
                                      bool * nobody_flag)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_NobodyFlag((CURL *) handle,
                                                                   nobody_flag));
}

/* Get delete flag */
SYSTEM_STATUS HTTP_SAC_GetFlag_Delete(HTTP_API_Handle_t *handle,
                                      bool * delete_flag)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_DeleteFlag((CURL *) handle,
                                                                   delete_flag));
}


/* Get uri */
SYSTEM_STATUS HTTP_SAC_GetUri(HTTP_API_Handle_t *handle,
                              char ** uri)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_uri((CURL *)handle,
                                                            uri));
}

/* Get port to use */
SYSTEM_STATUS HTTP_SAC_GetPort(HTTP_API_Handle_t *handle,
                               uint16_t * port)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_port((CURL *)handle,
                                                             (uint16_t *)port));
}

/* Get no progress flag */
SYSTEM_STATUS HTTP_SAC_GetFlag_NoProgress(HTTP_API_Handle_t *handle,
                                          bool * noprogress)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_NoProgressFlag((CURL *) handle,
                                                                       noprogress));
}

/* Get headers */
SYSTEM_STATUS HTTP_SAC_GetHttpHeaders(HTTP_API_Handle_t *handle,
                                      HTTP_API_Slist_t ** http_headers)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_headers((CURL *) handle,
                                                                (struct curl_slist **)((void *)http_headers)));
}

/* Get Method */
SYSTEM_STATUS HTTP_SAC_GetMethod(HTTP_API_Handle_t *handle,
                                 HTTP_Method_t * method)
{
    return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_method((CURL *)handle,
                                                               (uint32_t *)method));
}

/***********************************************************************/
