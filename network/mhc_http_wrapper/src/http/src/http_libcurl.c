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

#include <http_libcurl.h>
#include <http_api_int.h>
#include <http_dbg.h>
#include <curl_http/libcurl_http.h>
#include <curl_http/curl_http.h> 
#include <http_int.h>

/*
 * This file is aimed to replace the http_sac_accessors file.
 */

/* Get the security mode */
SYSTEM_STATUS HTTP_GetSecurityMode(HTTP_API_Handle_t *handle,
                                   uint32_t * security_mode)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_security_mode((CURL *)handle,
                                                                     security_mode));
}

/* Set the security mode */
SYSTEM_STATUS HTTP_SetSecurityMode(HTTP_API_Handle_t *handle,
                                   uint32_t  security_mode)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_security_mode((CURL *)handle,
                                                                     security_mode));
}

/* Get isSACSessionValid flag */
SYSTEM_STATUS HTTP_GetFlag_IsSacSessionValid(HTTP_API_Handle_t *handle,
                                             bool * isSACSessionValid)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_flag_isSACSessionValid((CURL *)handle,
                                                                              isSACSessionValid));
}

/* Set isSACSessionValid flag  */
SYSTEM_STATUS HTTP_SetFlag_IsSacSessionValid(HTTP_API_Handle_t *handle,
                                             bool isSACSessionValid)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_flag_isSACSessionValid((CURL *)handle,
                                                                              isSACSessionValid));
}

#if 0  /* Exclude from code as it is not used for now */
/* Get url path pointer */
SYSTEM_STATUS HTTP_Get_UrlPath(HTTP_API_Handle_t *handle,
                               char ** url_path)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_url_path((CURL *)handle,
                                                                url_path));
}
#endif

/* Set url path pointer  */
SYSTEM_STATUS HTTP_Set_UrlPath(HTTP_API_Handle_t *handle,
                               char * url_path)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_url_path((CURL *)handle,
                                                                url_path));
}

#if 0 /* Exclude from code as it is not used for now */
SYSTEM_STATUS HTTP_Get_Dl_Buffer(HTTP_API_Handle_t *handle,
                                 char ** dl_buffer)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_dl_buffer((CURL *)handle,
                                                                 dl_buffer));
}
#endif

SYSTEM_STATUS HTTP_Set_Dl_Buffer(HTTP_API_Handle_t *handle,
                                 char * dl_buffer)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_dl_buffer((CURL *)handle,
                                                                 dl_buffer));
}

#if 0 /* Exclude from code as it is not used for now */
SYSTEM_STATUS HTTP_Get_Dl_BufferSize(HTTP_API_Handle_t *handle,
                                     long * dl_buffersize)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_dl_buffersize((CURL *)handle,
                                                                     dl_buffersize));
}
#endif

SYSTEM_STATUS HTTP_Set_Dl_BufferSize(HTTP_API_Handle_t *handle,
                                     long dl_buffersize)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_dl_buffersize((CURL *)handle,
                                                                     dl_buffersize));
}

SYSTEM_STATUS HTTP_Set_Body_Buffer(HTTP_API_Handle_t *handle,
                                 char * body_buffer)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_body_buffer((CURL *)handle, body_buffer));
}

SYSTEM_STATUS HTTP_Get_Body_Buffer(HTTP_API_Handle_t *handle,
                                 char ** body_buffer)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_body_buffer((CURL *)handle, body_buffer));
}

SYSTEM_STATUS HTTP_Set_Body_Buffer_Size(HTTP_API_Handle_t *handle,
                                     size_t body_buffer_size)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_body_buffer_size((CURL *)handle, body_buffer_size));
}

SYSTEM_STATUS HTTP_Get_Body_Buffer_Size(HTTP_API_Handle_t *handle,
                                     size_t *body_buffer_size)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_body_buffer_size((CURL *)handle, body_buffer_size));
}

#if 0 /* Exclude from code as it is not used for now */
SYSTEM_STATUS HTTP_Get_Tcpkeepalive(HTTP_API_Handle_t *handle,
                                    bool * tcpkeepalive)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_tcpkeepalive((CURL *)handle,
                                                                    tcpkeepalive));
}
#endif

SYSTEM_STATUS HTTP_Set_Tcpkeepalive(HTTP_API_Handle_t *handle,
                                    bool tcpkeepalive)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_tcpkeepalive((CURL *)handle,
                                                                    tcpkeepalive));
}

#ifndef HTTP_CURL_SGW
SYSTEM_STATUS HTTP_Get_Maxfilesize_ClientValue(HTTP_API_Handle_t *handle,
                                               curl_off_t * maxfilesize_clientvalue)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_maxfilesize_clientvalue((CURL *)handle,
                                                                               maxfilesize_clientvalue));
}
#endif

SYSTEM_STATUS HTTP_Set_Maxfilesize_ClientValue(HTTP_API_Handle_t *handle,
                                               curl_off_t maxfilesize_clientvalue)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_maxfilesize_clientvalue((CURL *)handle,
                                                                               maxfilesize_clientvalue));
}

SYSTEM_STATUS HTTP_Get_Default_Headers_Info(HTTP_API_Handle_t *handle,
                                            char ** private_data_dflt_hdr_info)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_default_headers_info((CURL *)handle,
                                                                            private_data_dflt_hdr_info));
}

SYSTEM_STATUS HTTP_Set_Default_Headers_Info(HTTP_API_Handle_t *handle,
                                            char * private_data_dflt_hdr_info)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_default_headers_info((CURL *)handle,
                                                                            private_data_dflt_hdr_info));
}

/*Not used for now*/

#if 0
SYSTEM_STATUS HTTP_Get_Is_WriteCb_Triggered_Flag(HTTP_API_Handle_t *handle,
                                                 int * is_fwrite_triggered)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_get_is_fwrite_triggered_flag((CURL *)handle,
                                                                                is_fwrite_triggered));

}
#endif

SYSTEM_STATUS HTTP_Set_Is_WriteCb_Triggered_Flag(HTTP_API_Handle_t *handle,
                                                 int is_fwrite_triggered)
{
   return ConvErrorCodeLib2HTTP((uint8_t)curl_http_set_is_fwrite_triggered_flag((CURL *)handle,
                                                                                is_fwrite_triggered));
}
