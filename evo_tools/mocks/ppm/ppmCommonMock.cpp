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
 * ppmCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for apippm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "ppmCommonMock.h"

extern "C" {

/* Mock Function Implementation */
PPM_API_STATUS PPM_Init(void)
{
    return (GetInstance<ppmCommonMock>().PPM_Init());
}
PPM_API_STATUS PPM_API_Init(void)
{
    return (GetInstance<ppmCommonMock>().PPM_API_Init());
}
PPM_API_STATUS PPM_API_Terminate(void)
{
    return (GetInstance<ppmCommonMock>().PPM_API_Terminate());
}
PPM_API_STATUS PPM_API_RegisterClient(const char *client_name, PPM_API_CLIENT_HANDLE *client_handle)
{
    return (GetInstance<ppmCommonMock>().PPM_API_RegisterClient(client_name, client_handle));
}
PPM_API_STATUS PPM_API_UnRegisterClient(PPM_API_CLIENT_HANDLE client_handle)
{
    return (GetInstance<ppmCommonMock>().PPM_API_UnRegisterClient(client_handle));
}
PPM_API_STATUS PPM_API_CreateRequest(PPM_API_CLIENT_HANDLE client_handle, PPM_API_REQUEST_OPERATION_TYPE request_operation_type, PPM_API_REQUEST_HANDLE *request_handle)
{
    return (GetInstance<ppmCommonMock>().PPM_API_CreateRequest(client_handle, request_operation_type, request_handle));
}
PPM_API_STATUS PPM_API_SetParameters(PPM_API_REQUEST_HANDLE request_handle, uint32_t no_of_params, PPM_API_PARAMETER *params)
{
    return (GetInstance<ppmCommonMock>().PPM_API_SetParameters(request_handle, no_of_params, params));
}
PPM_API_STATUS PPM_API_ExecuteRequest(PPM_API_REQUEST_HANDLE request_handle, PPM_API_USER_TAG user_tag, PPM_API_EXECUTION_RESPONSE_LISTENER exe_listener)
{
    return (GetInstance<ppmCommonMock>().PPM_API_ExecuteRequest(request_handle, user_tag, exe_listener));
}
PPM_API_STATUS PPM_API_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    return (GetInstance<ppmCommonMock>().PPM_API_DestroyRequest(request_handle));
}
PPM_API_STATUS PPM_API_RegisterNotificationListener(PPM_API_CLIENT_HANDLE client_handle, PPM_API_NOTIFICATION_LISTENER ppm_listener)
{
    return (GetInstance<ppmCommonMock>().PPM_API_RegisterNotificationListener(client_handle, ppm_listener));
}
PPM_API_STATUS PPM_API_PostExtEvent(uint32_t event, const void *payload, uint32_t pl_length)
{
    return (GetInstance<ppmCommonMock>().PPM_API_PostExtEvent(event, payload, pl_length));
}

PPM_API_STATUS PPM_HELPER_Execute(PPM_HELPER_PARAMS *ppm_helper_params, PPM_API_REQUEST_HANDLE *request_handle)
{
    return (GetInstance<PPM_ppm_helperMock>().PPM_HELPER_Execute(ppm_helper_params, request_handle));
}

}

