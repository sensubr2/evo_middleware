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
 * ppmCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for apippm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef PPM_MOCK_HEADER
#define PPM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"

#include "apippm.h"
#include "ppm_helper.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class PPM_apippmMock
 * @brief Mock class for all public APIs in apippm.h
 */
class ppmCommonMock : public EvoModuleMock
{
public:
    virtual ~ppmCommonMock(){}

    // Mock APIs for apippm.h public functions
    MOCK_METHOD(PPM_API_STATUS, PPM_Init, (), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_Init, (), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_Terminate, (), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_RegisterClient, (const char *client_name, PPM_API_CLIENT_HANDLE *client_handle), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_UnRegisterClient, (PPM_API_CLIENT_HANDLE client_handle), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_CreateRequest, (PPM_API_CLIENT_HANDLE client_handle, PPM_API_REQUEST_OPERATION_TYPE request_operation_type, PPM_API_REQUEST_HANDLE *request_handle), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_SetParameters, (PPM_API_REQUEST_HANDLE request_handle, uint32_t no_of_params, PPM_API_PARAMETER *params), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_ExecuteRequest, (PPM_API_REQUEST_HANDLE request_handle, PPM_API_USER_TAG user_tag, PPM_API_EXECUTION_RESPONSE_LISTENER exe_listener), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_DestroyRequest, (PPM_API_REQUEST_HANDLE request_handle), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_RegisterNotificationListener, (PPM_API_CLIENT_HANDLE client_handle, PPM_API_NOTIFICATION_LISTENER ppm_listener), ());
    MOCK_METHOD(PPM_API_STATUS, PPM_API_PostExtEvent, (uint32_t event, const void *payload, uint32_t pl_length), ());
	// Mock API for PPM_HELPER_Execute
    MOCK_METHOD(PPM_API_STATUS, PPM_HELPER_Execute, (PPM_HELPER_PARAMS *ppm_helper_params, PPM_API_REQUEST_HANDLE *request_handle), ());
	
};

#endif /* PPM_MOCK_HEADER */