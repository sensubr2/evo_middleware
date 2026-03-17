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
 * ConvivaCCLMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 15-03-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L1 Test cases
 *        for Conviva Client Library (CCL) APIs. It uses Unique class object to 
 *        handle C to CPP call transition.
 */

#include "ConvivaCCLMock.h"

extern "C"
{

void ccl_settings_create(ccl_settings_t *settings)
{
    GetInstance<ConvivaCCLMock>().ccl_settings_create(settings);
}

void ccl_settings_destroy(ccl_settings_t *settings)
{
    GetInstance<ConvivaCCLMock>().ccl_settings_destroy(settings);
}

int ccl_init(const char *customer_key, const ccl_platform_t *platform_interface, const ccl_settings_t *settings)
{
    return GetInstance<ConvivaCCLMock>().ccl_init(customer_key, platform_interface, settings);
}

void ccl_cleanup(void)
{
    GetInstance<ConvivaCCLMock>().ccl_cleanup();
}

ccl_session_t *ccl_session_create(ccl_content_info_t *content_info)
{
    return GetInstance<ConvivaCCLMock>().ccl_session_create(content_info);
}

ccl_session_t *ccl_ad_session_create(ccl_session_t *content_session, ccl_content_info_t *ad_content_info)
{
    return GetInstance<ConvivaCCLMock>().ccl_ad_session_create(content_session, ad_content_info);
}

int ccl_session_destroy(ccl_session_t *session)
{
    return GetInstance<ConvivaCCLMock>().ccl_session_destroy(session);
}

} /* extern "C" */
