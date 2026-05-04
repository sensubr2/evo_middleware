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
 * common_utilsCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
 * for HTTP client API. It uses Unique class object to handle C to CPP call transition.
 */

#include "common_utilsCommonMock.h"

extern "C" {

/* Mock Function Implementation for HTTP Client APIs */
STATUS HTTPCLIENT_API_Initialise()
{
    return (GetInstance<common_utilsCommonMock>().HTTPCLIENT_API_Initialise());
}

STATUS HTTPCLIENT_API_SendAsyncRequest(UBYTE *url, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB, void *write_cb, void *header_cb, HTTP_REQUEST_METHOD requestMethod, ULONG user_data, HTTP_OPTION_VALUES *req_header_options, const USHORT req_header_options_len, HTTP_API_Handle_t **session_handle)
{
    return (GetInstance<common_utilsCommonMock>().HTTPCLIENT_API_SendAsyncRequest(url, httpAsyncCB, write_cb, header_cb, requestMethod, user_data, req_header_options, req_header_options_len, session_handle));
}

/* Mock Function Implementation for List Operations */
List List_New()
{
    return (GetInstance<common_utilsCommonMock>().List_New());
}

void List_Delete(List list)
{
    GetInstance<common_utilsCommonMock>().List_Delete(list);
}

ULONG List_GetNumberOfItems(List list)
{
    return (GetInstance<common_utilsCommonMock>().List_GetNumberOfItems(list));
}

void* List_GetDataAtIndex(List list, ULONG index)
{
    return (GetInstance<common_utilsCommonMock>().List_GetDataAtIndex(list, index));
}

void* List_GetNext(List list)
{
    return (GetInstance<common_utilsCommonMock>().List_GetNext(list));
}

}
