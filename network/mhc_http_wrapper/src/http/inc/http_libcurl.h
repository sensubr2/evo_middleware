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

#ifndef _HTTP_LIBCURL_H_
#define _HTTP_LIBCURL_H_


#include <string.h>
#include <stdbool.h>
#include <system_common.h>
#include <http_api.h>
#include <curl/curl.h>

SYSTEM_STATUS HTTP_GetSecurityMode(HTTP_API_Handle_t *handle,
                                   uint32_t * security_mode);

SYSTEM_STATUS HTTP_SetSecurityMode(HTTP_API_Handle_t *handle,
                                   uint32_t  security_mode);

SYSTEM_STATUS HTTP_GetFlag_IsSacSessionValid(HTTP_API_Handle_t *handle,
                                             bool * isSACSessionValid);

SYSTEM_STATUS HTTP_SetFlag_IsSacSessionValid(HTTP_API_Handle_t *handle,
                                             bool isSACSessionValid);

#if 0 /* Exclude from code as it is not used for now */
SYSTEM_STATUS HTTP_Get_UrlPath(HTTP_API_Handle_t *handle,
                               char ** url_path);
#endif

SYSTEM_STATUS HTTP_Set_UrlPath(HTTP_API_Handle_t *handle,
                               char * url_path);

#if 0 /* Exclude from code as it is not used for now */
SYSTEM_STATUS HTTP_Get_Dl_Buffer(HTTP_API_Handle_t *handle,
                                 char ** dl_buffer);
#endif

SYSTEM_STATUS HTTP_Set_Dl_Buffer(HTTP_API_Handle_t *handle,
                                 char * dl_buffer);

#if 0 /* Exclude from code as it is not used for now */
SYSTEM_STATUS HTTP_Get_Dl_BufferSize(HTTP_API_Handle_t *handle,
                                     long * dl_buffersize);
#endif

SYSTEM_STATUS HTTP_Set_Dl_BufferSize(HTTP_API_Handle_t *handle,
                                     long dl_buffersize);

SYSTEM_STATUS HTTP_Get_Body_Buffer(HTTP_API_Handle_t *handle,
                                 char ** body_buffer);

SYSTEM_STATUS HTTP_Get_Body_Buffer_Size(HTTP_API_Handle_t *handle,
                                     size_t *body_buffer_size);

SYSTEM_STATUS HTTP_Set_Body_Buffer(HTTP_API_Handle_t *handle,
                                 char * body_buffer);


SYSTEM_STATUS HTTP_Set_Body_Buffer_Size(HTTP_API_Handle_t *handle,
                                     size_t body_buffer_size);

#if 0 /* Exclude from code as it is not used for now */
SYSTEM_STATUS HTTP_Get_Tcpkeepalive(HTTP_API_Handle_t *handle,
                                    bool * tcpkeepalive);
#endif

SYSTEM_STATUS HTTP_Set_Tcpkeepalive(HTTP_API_Handle_t *handle,
                                    bool tcpkeepalive);

#ifndef HTTP_CURL_SGW
SYSTEM_STATUS HTTP_Get_Maxfilesize_ClientValue(HTTP_API_Handle_t *handle,
                                               curl_off_t * maxfilesize_clientvalue);
#endif

SYSTEM_STATUS HTTP_Set_Maxfilesize_ClientValue(HTTP_API_Handle_t *handle,
                                               curl_off_t maxfilesize_clientvalue);

SYSTEM_STATUS HTTP_Get_Default_Headers_Info(HTTP_API_Handle_t *handle,
                                            char ** private_data_dflt_hdr_info);

SYSTEM_STATUS HTTP_Set_Default_Headers_Info(HTTP_API_Handle_t *handle,
                                            char * private_data_dflt_hdr_info);

SYSTEM_STATUS HTTP_Get_Is_WriteCb_Triggered_Flag(HTTP_API_Handle_t *handle,
                                                 int * is_fwrite_triggered);

SYSTEM_STATUS HTTP_Set_Is_WriteCb_Triggered_Flag(HTTP_API_Handle_t *handle,
                                                 int is_fwrite_triggered);


#endif /* _HTTP_LIBCURL_H_*/
