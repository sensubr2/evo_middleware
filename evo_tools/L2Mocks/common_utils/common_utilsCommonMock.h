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
 * common_utilsCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock class header file for GTest L2 Test cases
 * for HTTP client API. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef COMMON_UTILS_MOCK_HEADER
#define COMMON_UTILS_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

/* To add the Header included in the original HTTP client API file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"
#include "apitype.h"

#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#include "list.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class common_utilsCommonMock
 * @brief Mock class for all public APIs in HTTP client
 */
class common_utilsCommonMock : public EvoModuleMock
{
public:
    virtual ~common_utilsCommonMock(){}

    /* Mock APIs for HTTP Client */
    MOCK_METHOD(STATUS, HTTPCLIENT_API_Initialise, (), ());
    MOCK_METHOD(STATUS, HTTPCLIENT_API_SendAsyncRequest, (UBYTE *url, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB, void *write_cb, void *header_cb, HTTP_REQUEST_METHOD requestMethod, ULONG user_data, HTTP_OPTION_VALUES *req_header_options, const USHORT req_header_options_len, HTTP_API_Handle_t **session_handle), ());

    /* Mock APIs for List Operations */
    MOCK_METHOD(List, List_New, (), ());
    MOCK_METHOD(void, List_Delete, (List list), ());
    MOCK_METHOD(ULONG, List_GetNumberOfItems, (List list), ());
    MOCK_METHOD(void*, List_GetDataAtIndex, (List list, ULONG index), ());
    MOCK_METHOD(void*, List_GetNext, (List list), ());
};

#endif /* COMMON_UTILS_MOCK_HEADER */
