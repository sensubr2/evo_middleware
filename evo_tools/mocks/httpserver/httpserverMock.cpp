/*
 * Copyright (c) Synamedia Limited 2025
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * httpserverApiMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 25-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for HTTPSERVER_API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#include "httpserverApiMock.h"

extern "C" {

/* Mock Function Implementation */
SYSTEM_STATUS HTTPSERVER_API_Init(void)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Init());
}

SYSTEM_STATUS HTTPSERVER_API_Term(void)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Term());
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_Create(HTTPSERVER_API_PBag_t * pbag)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_Create(pbag));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBag_t pbag)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_Destroy(pbag));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBag_t pbag,
                                                 HTTPSERVER_API_Uri_CB_t uri_callback)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_UriCb(pbag, uri_callback));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_UriCb_Data(HTTPSERVER_API_PBag_t pbag,
                                                      HTTPSERVER_API_UserData_t user_data)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag, user_data));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBag_t pbag,
                                               char * uri)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_Uri(pbag, uri));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBag_t pbag,
                                                  char * ipaddr)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag, ipaddr));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBag_t pbag,
                                                uint16_t port)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_Port(pbag, port));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Ssl(HTTPSERVER_API_PBag_t pbag,
                                               bool isSSL)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_Ssl(pbag, isSSL));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_SndBufSize(HTTPSERVER_API_PBag_t pbag,
                                                      uint32_t size)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_SndBufSize(pbag, size));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Realm(HTTPSERVER_API_PBag_t pbag,
                                                 char * realm)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_Realm(pbag, realm));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_User(HTTPSERVER_API_PBag_t pbag,
                                                char * user)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_User(pbag, user));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Passwd(HTTPSERVER_API_PBag_t pbag,
                                                  char * passwd)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_Passwd(pbag, passwd));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Alias(HTTPSERVER_API_PBag_t pbag,
                                                 char * alias)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_Alias(pbag, alias));
}

SYSTEM_STATUS HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(HTTPSERVER_API_PBag_t pbag,
                                                         char * path_to_alias)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag, path_to_alias));
}

SYSTEM_STATUS HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Register_Uri_CB(pbag));
}

SYSTEM_STATUS HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBag_t pbag)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Unregister_Uri_CB(pbag));
}

SYSTEM_STATUS HTTPSERVER_API_Get_Socket(HTTPSERVER_API_Connection_t conn,
                                        int * socketfd)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Get_Socket(conn, socketfd));
}

SYSTEM_STATUS HTTPSERVER_API_Close_Socket(HTTPSERVER_API_Connection_t conn)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Close_Socket(conn));
}

SYSTEM_STATUS HTTPSERVER_API_Return_Socket(HTTPSERVER_API_Connection_t conn)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Return_Socket(conn));
}

SYSTEM_STATUS HTTPSERVER_API_Add_Custom_Header(HTTPSERVER_API_Connection_t conn,
                                               char * header_name,
                                               char * header_value)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_Add_Custom_Header(conn, header_name, header_value));
}

SYSTEM_STATUS HTTPSERVER_API_SendBody(HTTPSERVER_API_Connection_t conn,
                                      uint8_t * body,
                                      size_t body_len,
                                      uint32_t http_status)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_SendBody(conn, body, body_len, http_status));
}

SYSTEM_STATUS HTTPSERVER_API_GetMethod(HTTPSERVER_API_Connection_t conn,
                                       char * method,
                                       size_t method_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetMethod(conn, method, method_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetHeaderById(HTTPSERVER_API_Connection_t conn,
                                           int idx,
                                           char ** header_name,
                                           size_t * header_name_len,
                                           char ** header_value,
                                           size_t * header_value_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetHeaderById(conn, idx, header_name, header_name_len, header_value, header_value_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetHeaderValue(HTTPSERVER_API_Connection_t conn,
                                            char * header_name,
                                            char ** header_value,
                                            size_t * header_value_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetHeaderValue(conn, header_name, header_value, header_value_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetPostPayload(HTTPSERVER_API_Connection_t conn,
                                            char ** payload,
                                            size_t * payload_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetPostPayload(conn, payload, payload_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetQuery(HTTPSERVER_API_Connection_t conn,
                                      char ** query,
                                      size_t * query_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetQuery(conn, query, query_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetPath(HTTPSERVER_API_Connection_t conn,
                                     char ** path,
                                     size_t * path_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetPath(conn, path, path_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetRawPath(HTTPSERVER_API_Connection_t conn,
                                        char ** path,
                                        size_t * path_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetRawPath(conn, path, path_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_Connection_t conn,
                                           char * dst_ipaddr,
                                           size_t dst_ipaddr_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetDestIpAddr(conn, dst_ipaddr, dst_ipaddr_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetDocRoot(char **doc_root, size_t *doc_root_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetDocRoot(doc_root, doc_root_len));
}

SYSTEM_STATUS HTTPSERVER_API_GetUri(HTTPSERVER_API_Connection_t conn,
                                    char * uri,
                                    size_t * uri_len)
{
    return (GetInstance<HttpserverApiMock>().HTTPSERVER_API_GetUri(conn, uri, uri_len));
}

} /* extern "C" */