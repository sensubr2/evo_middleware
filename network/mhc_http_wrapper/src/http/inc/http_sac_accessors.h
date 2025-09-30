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

#ifndef _HTTP_SAC_ACCESSORS_H_
#define _HTTP_SAC_ACCESSORS_H_


#include <string.h>
#include <stdbool.h>
#include <http_api.h>

typedef enum _HTTP_Method_t
{
  HTTPREQ_NONE, /* first in list */
  HTTPREQ_GET,
  HTTPREQ_POST,
  HTTPREQ_POST_FORM, /* we make a difference internally */
  HTTPREQ_PUT,
  HTTPREQ_HEAD,
  HTTPREQ_CUSTOM,
  HTTPREQ_LAST /* last in list */

} HTTP_Method_t;

/* Access to userdefined struct fields */
SYSTEM_STATUS HTTP_SAC_RequestIsPost(HTTP_API_Handle_t *handle,
                                     uint32_t *isPost);

SYSTEM_STATUS HTTP_SAC_PostfieldGet(HTTP_API_Handle_t *handle,
                                    char **postfield);

SYSTEM_STATUS HTTP_SAC_PostSizeGet(HTTP_API_Handle_t *handle,
                                   size_t *postSize);

SYSTEM_STATUS HTTP_SAC_GetProgressCb(HTTP_API_Handle_t *handle,
                                     HTTP_API_ProgressCallback_t * progress_cb);

SYSTEM_STATUS HTTP_SAC_GetWriteCb(HTTP_API_Handle_t *handle,
                                  HTTP_API_WriteCallback_t * write_cb);

SYSTEM_STATUS HTTP_SAC_GetReadCb(HTTP_API_Handle_t *handle,
                                 HTTP_API_ReadCallback_t * read_cb);

SYSTEM_STATUS HTTP_SAC_GetHeaderCb(HTTP_API_Handle_t *handle,
                                   HTTP_API_WriteCallback_t * header_cb);

SYSTEM_STATUS HTTP_SAC_GetProgressCbData(HTTP_API_Handle_t *handle,
                                         uint32_t * progress_cb_data);

SYSTEM_STATUS HTTP_SAC_GetWriteCbData(HTTP_API_Handle_t *handle,
                                      uint32_t * write_cb_data);

SYSTEM_STATUS HTTP_SAC_GetReadCbData(HTTP_API_Handle_t *handle,
                                     uint32_t * read_cb_data);

SYSTEM_STATUS HTTP_SAC_GetHeaderCbData(HTTP_API_Handle_t *handle,
                                       uint32_t * header_cb_data);

SYSTEM_STATUS HTTP_SAC_GetInfileSize(HTTP_API_Handle_t *handle,
                                     long * infilesize);

SYSTEM_STATUS HTTP_SAC_GetFlag_Upload(HTTP_API_Handle_t *handle,
                                      bool * upload_flag);

SYSTEM_STATUS HTTP_SAC_GetFlag_NoBody(HTTP_API_Handle_t *handle,
                                      bool * nobody_flag);

SYSTEM_STATUS HTTP_SAC_GetFlag_Delete(HTTP_API_Handle_t *handle,
                                      bool * delete_flag);

SYSTEM_STATUS HTTP_SAC_GetUri(HTTP_API_Handle_t *handle,
                              char ** uri);

SYSTEM_STATUS HTTP_SAC_GetPort(HTTP_API_Handle_t *handle,
                               uint16_t * port);

SYSTEM_STATUS HTTP_SAC_GetFlag_NoProgress(HTTP_API_Handle_t *handle,
                                          bool * noprogress);

SYSTEM_STATUS HTTP_SAC_GetHttpHeaders(HTTP_API_Handle_t *handle,
                                      HTTP_API_Slist_t ** http_headers);

SYSTEM_STATUS HTTP_SAC_GetMethod(HTTP_API_Handle_t *handle,
                                 HTTP_Method_t * method);


#endif /* _HTTP_SAC_ACCESSORS_H_*/
