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
 * httpserverApiMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 25-06-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for HTTPSERVER_API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef HTTPSERVER_API_MOCK_HEADER
#define HTTPSERVER_API_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>

#include "type.h"
#include "apitype.h"

#include "system_common.h"
#include "httpserver.h"
#include "httpserver_types.h"
#include "httpserver_api.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class HttpserverApiMock : public EvoModuleMock
{
public:
    virtual ~HttpserverApiMock(){}

    /* Mock APIs for HTTPSERVER_API functions */
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_Create, (HTTPSERVER_API_PBag_t * pbag), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_Destroy, (HTTPSERVER_API_PBag_t pbag), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_UriCb, (HTTPSERVER_API_PBag_t pbag, HTTPSERVER_API_Uri_CB_t uri_callback), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_UriCb_Data, (HTTPSERVER_API_PBag_t pbag, HTTPSERVER_API_UserData_t user_data), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_Uri, (HTTPSERVER_API_PBag_t pbag, char * uri), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_IpAddr, (HTTPSERVER_API_PBag_t pbag, char * ipaddr), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_Port, (HTTPSERVER_API_PBag_t pbag, uint16_t port), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_Ssl, (HTTPSERVER_API_PBag_t pbag, bool isSSL), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_SndBufSize, (HTTPSERVER_API_PBag_t pbag, uint32_t size), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_Realm, (HTTPSERVER_API_PBag_t pbag, char * realm), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_User, (HTTPSERVER_API_PBag_t pbag, char * user), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_Passwd, (HTTPSERVER_API_PBag_t pbag, char * passwd), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_Alias, (HTTPSERVER_API_PBag_t pbag, char * alias), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_PBAG_SetParam_Path_to_Alias, (HTTPSERVER_API_PBag_t pbag, char * path_to_alias), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Register_Uri_CB, (HTTPSERVER_API_PBag_t pbag), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Unregister_Uri_CB, (HTTPSERVER_API_PBag_t pbag), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Get_Socket, (HTTPSERVER_API_Connection_t conn, int * socketfd), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Close_Socket, (HTTPSERVER_API_Connection_t conn), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Return_Socket, (HTTPSERVER_API_Connection_t conn), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_Add_Custom_Header, (HTTPSERVER_API_Connection_t conn, char * header_name, char * header_value), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_SendBody, (HTTPSERVER_API_Connection_t conn, uint8_t * body, size_t body_len, uint32_t http_status), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetMethod, (HTTPSERVER_API_Connection_t conn, char * method, size_t method_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetHeaderById, (HTTPSERVER_API_Connection_t conn, int idx, char ** header_name, size_t * header_name_len, char ** header_value, size_t * header_value_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetHeaderValue, (HTTPSERVER_API_Connection_t conn, char * header_name, char ** header_value, size_t * header_value_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetPostPayload, (HTTPSERVER_API_Connection_t conn, char ** payload, size_t * payload_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetQuery, (HTTPSERVER_API_Connection_t conn, char ** query, size_t * query_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetPath, (HTTPSERVER_API_Connection_t conn, char ** path, size_t * path_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetRawPath, (HTTPSERVER_API_Connection_t conn, char ** path, size_t * path_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetDestIpAddr, (HTTPSERVER_API_Connection_t conn, char * dst_ipaddr, size_t dst_ipaddr_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetDocRoot, (char **doc_root, size_t *doc_root_len), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTPSERVER_API_GetUri, (HTTPSERVER_API_Connection_t conn, char * uri, size_t * uri_len), ());
};

#endif /* HTTPSERVER_API_MOCK_HEADER */