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

ccl_content_info_t *ccl_content_info_create(void)
{
    return GetInstance<ConvivaCCLMock>().ccl_content_info_create();
}

void ccl_content_info_destroy(ccl_content_info_t *metadata)
{
    GetInstance<ConvivaCCLMock>().ccl_content_info_destroy(metadata);
}

ccl_dictionary_t *ccl_dictionary_create(void)
{
    return GetInstance<ConvivaCCLMock>().ccl_dictionary_create();
}

void ccl_dictionary_destroy(ccl_dictionary_t *dictionary)
{
    GetInstance<ConvivaCCLMock>().ccl_dictionary_destroy(dictionary);
}

int ccl_dictionary_put(ccl_dictionary_t *dictionary, const char *key, const char *value)
{
    return GetInstance<ConvivaCCLMock>().ccl_dictionary_put(dictionary, key, value);
}

int ccl_session_player_attach(ccl_session_t *session, const ccl_player_t *player, void *player_data)
{
    return GetInstance<ConvivaCCLMock>().ccl_session_player_attach(session, player, player_data);
}

int ccl_session_player_detach(ccl_session_t *session)
{
    return GetInstance<ConvivaCCLMock>().ccl_session_player_detach(session);
}

int ccl_session_send_event(ccl_session_t *session, const char *name, ccl_dictionary_t *attributes)
{
    return GetInstance<ConvivaCCLMock>().ccl_session_send_event(session, name, attributes);
}

int ccl_session_report_error(ccl_session_t *session, const char *error_message, int is_fatal)
{
    return GetInstance<ConvivaCCLMock>().ccl_session_report_error(session, error_message, is_fatal);
}

void ccl_session_update_content_info(ccl_session_t *session, const ccl_content_info_t *content_info)
{
    GetInstance<ConvivaCCLMock>().ccl_session_update_content_info(session, content_info);
}

int cat_start_tracker(char* app_name, char* user_id)
{
    return GetInstance<ConvivaCCLMock>().cat_start_tracker(app_name, user_id);
}

int cat_track_application_error(cat_app_error_info_t* error_info)
{
    return GetInstance<ConvivaCCLMock>().cat_track_application_error(error_info);
}

int cat_set_application_info(cat_app_info_t* app_info)
{
    return GetInstance<ConvivaCCLMock>().cat_set_application_info(app_info);
}

int cat_stop_tracker(void)
{
    return GetInstance<ConvivaCCLMock>().cat_stop_tracker();
}

} /* extern "C" */
