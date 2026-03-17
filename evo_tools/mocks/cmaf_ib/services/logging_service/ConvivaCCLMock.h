/*
 * Copyright (c) Synamedia Limited 2026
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
 * ConvivaCCLMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 15-03-2026
 *
 * @brief This file contains the Mock Class header file for GTest L1 Test cases
 *        for Conviva Client Library (CCL) interfaces. It uses Unique class object 
 *        to handle C to CPP call transition.
 */

#ifndef CONVIVA_CCL_MOCK_HEADER
#define CONVIVA_CCL_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "ccl.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class ConvivaCCLMock : public EvoModuleMock
{
public:
    virtual ~ConvivaCCLMock(){}

    /* Mock API for Conviva CCL library functions */
    MOCK_METHOD(void, ccl_settings_create, (ccl_settings_t *settings), ());
    MOCK_METHOD(void, ccl_settings_destroy, (ccl_settings_t *settings), ());
    MOCK_METHOD(int, ccl_init, (const char *customer_key, const ccl_platform_t *platform_interface, const ccl_settings_t *settings), ());
    MOCK_METHOD(void, ccl_cleanup, (), ());
    MOCK_METHOD(ccl_session_t *, ccl_session_create, (ccl_content_info_t *content_info), ());
    MOCK_METHOD(ccl_session_t *, ccl_ad_session_create, (ccl_session_t *content_session, ccl_content_info_t *ad_content_info), ());
    MOCK_METHOD(int, ccl_session_destroy, (ccl_session_t *session), ());
};

#endif /* CONVIVA_CCL_MOCK_HEADER */
