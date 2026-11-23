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
 * mhc_http_wrapperCommonMock.h
 * ============================
 *
 * @Author - GitHub CoPilot
 * @Created date - 25-06-2025
 *
 * @brief This file contains the Mock class header file GTest L1 Test cases
    for HTTP_API external calls. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef MHC_HTTP_WRAPPER_MOCK_HEADER
#define MHC_HTTP_WRAPPER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include <map>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <sys/types.h>
#include <stdint.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "http_api.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "http_api.h"
#include "http_api_async.h"
#include "curl/curl.h"
#ifdef __cplusplus
}
#endif

#include <string>

using namespace ::testing;

class mhc_http_wrapperMock : public EvoModuleMock
{
public:
    virtual ~mhc_http_wrapperMock(){}

    /*
     * Test-only async response support. The C API is variadic, so the wrapper
     * preserves the write callback/data options for deterministic L2 transport
     * responses without replacing the component callback path.
     */
    void CaptureWriteCallback(HTTP_API_Handle_t *handle,
                              HTTP_API_WriteCallback_t callback);
    void CaptureSetoptValue(HTTP_API_Handle_t *handle,
                            HTTP_API_Option_t option,
                            void *value);
    size_t WriteResponseBody(HTTP_API_Handle_t *handle, const char *body);
    void SetResponseCode(HTTP_API_Handle_t *handle, ULONG response_code);
    void CopyResponseCode(HTTP_API_Handle_t *handle,
                          ULONG *response_code) const;
    void ForgetResponseSession(HTTP_API_Handle_t *handle);
    std::string PostBody(HTTP_API_Handle_t *handle) const;

    /* Mock APIs for HTTP_API functions */
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_Term, (), ());
    MOCK_METHOD(HTTP_API_Handle_t*, HTTP_API_SessionCreate, (), ());
    MOCK_METHOD(void, HTTP_API_SessionDestroy, (HTTP_API_Handle_t * handle), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_Setopt, (HTTP_API_Handle_t * handle, HTTP_API_Option_t option), ());
    MOCK_METHOD(void, HTTP_API_Reset, (HTTP_API_Handle_t * handle), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_GetInfo, (HTTP_API_Handle_t * handle, HTTP_API_Info_t info), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_Perform, (HTTP_API_Handle_t * handle), ());
    MOCK_METHOD(char*, HTTP_API_Escape, (const char *url, int length), ());
    MOCK_METHOD(char*, HTTP_API_Unescape, (const char *url, int length), ());
    MOCK_METHOD(void, HTTP_API_Free, (char *ptr), ());
    MOCK_METHOD(time_t, HTTP_API_GetDate, (const char *dateString, const time_t * tnow), ());
    MOCK_METHOD(const char*, HTTP_API_Strerror, (SYSTEM_STATUS errorNum), ());
    MOCK_METHOD(HTTP_API_Slist_t*, HTTP_API_SlistAppend, (struct HTTP_API_Slist *list, const char *string), ());
    MOCK_METHOD(void, HTTP_API_SlistFreeAll, (struct HTTP_API_Slist *list), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_DefaultHeadersSet, (HTTP_API_Handle_t * handle), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_DefaultHeadersUnset, (HTTP_API_Handle_t * handle), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_TriggerWriteCallback, (HTTP_API_Handle_t * handle, int trigger_value), ());
    MOCK_METHOD(void, HTTP_API_FormFree, (struct HTTP_API_Httppost *http_post), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_SessionResume, (HTTP_API_Handle_t *handle), ());
	MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_Init, (), ());
    MOCK_METHOD(HTTP_API_ASYNC_Handle_t*, HTTP_API_ASYNC_CreateQueue, (uint32_t priority, uint32_t *maxDlNb), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_Perform, (HTTP_API_ASYNC_Handle_t *queueHandle, HTTP_API_Handle_t *sessionHandle, HTTP_API_ASYNC_NotificationCB_t httpAsyncCB, void *userData), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_CancelDownload, (HTTP_API_ASYNC_Handle_t *queueHandle, HTTP_API_Handle_t *sessionHandle), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_DestroyQueue, (HTTP_API_ASYNC_Handle_t *queueHandle), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_ResetQueue, (HTTP_API_ASYNC_Handle_t *queueHandle), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_Setopt, (HTTP_API_Handle_t * queue, HTTP_API_ASYNC_Option_t option), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_SetQueueActiveState, (HTTP_API_ASYNC_Handle_t *queueHandle, int state), ());
    MOCK_METHOD(SYSTEM_STATUS, HTTP_API_ASYNC_Set_Inactivity_Timeout, (HTTP_API_ASYNC_Handle_t *queueHandle, uint32_t inactivity_timer_value), ());
    
    /* Mock APIs for CURL library functions */
    MOCK_METHOD(curl_version_info_data*, curl_version_info, (CURLversion), ());

private:
    struct HTTP_API_TestResponse
    {
        HTTP_API_WriteCallback_t write_callback = NULL;
        void *write_data = NULL;
        std::string post_body;
        ULONG response_code = 0;
        bool response_code_set = false;
    };

    std::map<HTTP_API_Handle_t *, HTTP_API_TestResponse> test_responses_;
};

#endif /* MHC_HTTP_WRAPPER_MOCK_HEADER */