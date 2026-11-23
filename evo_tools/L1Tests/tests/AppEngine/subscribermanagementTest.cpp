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
 * ================================
 * subscribermanagementTest.cpp
 * ================================
 *
 * @brief L1 tests for subscription renewal and network-status APIs in
 *        engine/AppEngine/code/subscribermanagement.c.
 */

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "mocks/subscribermanagementMock.h"

namespace {

using ::testing::_;
using ::testing::DoAll;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::SetArgPointee;
using ::testing::StrEq;

const char *ConfigStringValue(const char *key)
{
    if (std::strcmp(key, "subscrmgmt_server_scheme") == 0)
    {
        return "https";
    }
    if (std::strcmp(key, "subscrmgmt_server_name") == 0)
    {
        return "renewal.test";
    }
    if (std::strcmp(key, "RENEWAL_SSL_CERTIFICATE_PATH") == 0)
    {
        return "/etc/test-ca";
    }
    if (std::strcmp(key, "RENEWAL_SSL_CERTIFICATE_INFO") == 0)
    {
        return "/etc/test-info";
    }
    if (std::strcmp(key, "login_authority_path") == 0)
    {
        return "/renewal/auth";
    }
    if (std::strcmp(key, "login_authority_username") == 0)
    {
        return "a b&c";
    }
    if (std::strcmp(key, "login_authority_password") == 0)
    {
        return "p+q=r";
    }
    if (std::strcmp(key, "renewal_activation_code_path") == 0)
    {
        return "/renewal/code";
    }
    if (std::strcmp(key, "network_status_path") == 0)
    {
        return "/network/report";
    }
    return nullptr;
}

size_t renewal_listener_calls = 0;
SBS_STATUS renewal_listener_status = SBS_STATUS_INVALID;
RENEWAL_FAILURE_REASON renewal_listener_failure =
    RENEWAL_FAILURE_REASON_NONE;
ULONG renewal_listener_generation_date = 0;
ULONG renewal_listener_expiry_date = 0;
UBYTE renewal_listener_activation_code[RENEWAL_ACTIVATION_CODE_LEN] = {0};
UBYTE renewal_listener_error_code[RENEWAL_ERROR_CODE_LEN] = {0};
bool login_headers_created = false;
HTTP_API_Slist_t login_headers = {};

void RenewalListenerForTest(SUBSCRIPTION_RENEWAL_EVENT *event)
{
    ++renewal_listener_calls;
    if (event != nullptr)
    {
        renewal_listener_status = event->status;
        renewal_listener_failure = event->failure_reason;
        renewal_listener_generation_date =
            event->activation_code_generation_date;
        renewal_listener_expiry_date = event->activation_code_expiry_date;
        std::memcpy(renewal_listener_activation_code, event->activation_code,
                    sizeof(renewal_listener_activation_code));
        std::memcpy(renewal_listener_error_code, event->error_code,
                    sizeof(renewal_listener_error_code));
    }
}

class AppEngineSubscribeManagementTest
    : public EvoBaseFixture<AppEngine_subscribermanagementMock>
{
protected:
    struct PostedHttpResponse
    {
        ULONG event;
        std::vector<std::max_align_t> payload;
    };

    std::deque<PostedHttpResponse> posted_responses_;

    void ExpectHttpResponsePosts(ULONG event, int count)
    {
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                    APISendSelfEvent(event, _, _))
            .Times(count)
            .WillRepeatedly(Invoke([this](ULONG posted_event, void *payload,
                                         int length) {
                EXPECT_NE(payload, nullptr);
                EXPECT_GT(length, 0);
                if (payload == nullptr || length <= 0)
                {
                    return ERROR;
                }
                /* APISendSelfEvent copies a worker's stack payload. Keep an
                 * aligned, owning copy until the simulated event loop runs. */
                PostedHttpResponse response{posted_event, {}};
                response.payload.resize(
                    (length + sizeof(std::max_align_t) - 1) /
                    sizeof(std::max_align_t));
                std::memcpy(response.payload.data(), payload, length);
                posted_responses_.push_back(std::move(response));
                return OK;
            }));
    }

    void DispatchHttpResponse(ULONG expected_event)
    {
        ASSERT_EQ(posted_responses_.size(), 1U);
        auto response = std::move(posted_responses_.front());
        posted_responses_.pop_front();
        ASSERT_EQ(response.event, expected_event);
        /* Deliberately outside the HTTP callback/APISendSelfEvent stack. */
        if (response.event == AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE)
        {
            EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleRenewalHttpResponse(
                          response.event, response.payload.data()), OK);
        }
        else
        {
            ASSERT_EQ(response.event,
                      AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);
            EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleNetworkHttpResponse(
                          response.event, response.payload.data()), OK);
        }
    }

    void RunInvalidActivationResponse(const char *response,
                                      const char *expected_error_code);

    void SetUp() override
    {
        AppEngine_subscribermanagementMock &mock =
            GetInstance<AppEngine_subscribermanagementMock>();

        ENGAPISubscrMgmtRegisterRenewalCodeListener(nullptr);
        renewal_listener_calls = 0;
        renewal_listener_status = SBS_STATUS_INVALID;
        renewal_listener_failure = RENEWAL_FAILURE_REASON_NONE;
        renewal_listener_generation_date = 0;
        renewal_listener_expiry_date = 0;
        std::memset(renewal_listener_activation_code, 0,
                    sizeof(renewal_listener_activation_code));
        std::memset(renewal_listener_error_code, 0,
                    sizeof(renewal_listener_error_code));

        ON_CALL(mock, SYSTEMCONFIG_OpenFile(_, _))
            .WillByDefault(Invoke([](const char *, SYSTEMCONFIG_HANDLE *handle) {
                *handle = static_cast<SYSTEMCONFIG_HANDLE>(1);
                return SYSTEMCONFIG_STATUS_OK;
            }));
        ON_CALL(mock, SYSTEMCONFIG_CloseFile(_))
            .WillByDefault(Return(SYSTEMCONFIG_STATUS_OK));
        ON_CALL(mock, SYSTEMCONFIG_GetStringValue(_, _, _, _, _))
            .WillByDefault(Invoke([](SYSTEMCONFIG_HANDLE, const char *,
                                     const char *key, uint32_t *buffer_len,
                                     char *buffer) {
                const char *value = ConfigStringValue(key);
                if (value == nullptr)
                {
                    return static_cast<SYSTEM_STATUS>(SYSTEMCONFIG_STATUS_NOT_OK);
                }
                const size_t length = std::strlen(value);
                if (length >= *buffer_len)
                {
                    return static_cast<SYSTEM_STATUS>(SYSTEMCONFIG_STATUS_NOT_OK);
                }
                std::memcpy(buffer, value, length);
                *buffer_len = static_cast<uint32_t>(length);
                return SYSTEMCONFIG_STATUS_OK;
            }));
        ON_CALL(mock, SYSTEMCONFIG_GetIntegerValue(_, _, _, _))
            .WillByDefault(Invoke([](SYSTEMCONFIG_HANDLE, const char *,
                                     const char *key, uint32_t *value) {
                if (std::strcmp(key, "subscrmgmt_server_portnum") == 0)
                {
                    *value = 443;
                }
                else if (std::strcmp(key, "max_retries") == 0)
                {
                    *value = 0;
                }
                else if (std::strcmp(key, "request_timeout") == 0)
                {
                    *value = 30;
                }
                else
                {
                    return static_cast<SYSTEM_STATUS>(SYSTEMCONFIG_STATUS_NOT_OK);
                }
                return SYSTEMCONFIG_STATUS_OK;
            }));
        ON_CALL(mock, HTTP_API_SlistAppend(_, _))
            .WillByDefault(Invoke([](HTTP_API_Slist_t *, const char *header) {
                if (std::strcmp(header,
                        "Content-Type: application/x-www-form-urlencoded") == 0)
                {
                    login_headers_created = true;
                }
                return &login_headers;
            }));

        ON_CALL(GetInstance<ciscosafecMock>(), memset_s(_, _, _, _))
            .WillByDefault(Invoke([](void *destination, size_t capacity,
                                     int value, size_t count) {
                if (destination == nullptr || count > capacity)
                {
                    return EINVAL;
                }
                std::memset(destination, value, count);
                return EOK;
            }));
        ON_CALL(GetInstance<ciscosafecMock>(), memcpy_s(_, _, _, _))
            .WillByDefault(Invoke([](void *destination, size_t capacity,
                                     const void *source, size_t count) {
                if (destination == nullptr || source == nullptr ||
                    count > capacity)
                {
                    return EINVAL;
                }
                std::memcpy(destination, source, count);
                return EOK;
            }));
        ON_CALL(GetInstance<ciscosafecMock>(), strncpy_s(_, _, _, _))
            .WillByDefault(Invoke([](char *destination, size_t capacity,
                                     const char *source, size_t count) {
                if (destination == nullptr || source == nullptr ||
                    capacity == 0 || count >= capacity)
                {
                    return EINVAL;
                }
                const size_t length = std::min(std::strlen(source), count);
                std::memcpy(destination, source, length);
                destination[length] = '\0';
                return EOK;
            }));
    }

    void TearDown() override
    {
        EXPECT_TRUE(posted_responses_.empty());
        ENGAPISubscrMgmtRegisterRenewalCodeListener(nullptr);
    }
};

} /* anonymous namespace */

/*
 * These C wrappers delegate subscriber-specific config, async HTTP transport
 * and smart-card ID calls to this suite's isolated GMock object. Timer and
 * HTTP session wrappers are provided by the existing AppEngine mocks.
 */
STATUS HTTPCLIENT_Initialise(void)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .HTTPCLIENT_Initialise();
}

STATUS HTTPCLIENT_CancelRequest(HTTP_API_Handle_t *session_handle)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .HTTPCLIENT_CancelRequest(session_handle);
}

STATUS VIDEOGUARD_GetSmartCardID(ULONG *card_id)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .VIDEOGUARD_GetSmartCardID(card_id);
}

STATUS ENGAPIDiagnosticsGetCaStbId(UBYTE *ca_stb_id, ULONG *num_valid_bytes)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .ENGAPIDiagnosticsGetCaStbId(ca_stb_id, num_valid_bytes);
}

HTTP_API_Slist_t *HTTP_API_SlistAppend(HTTP_API_Slist_t *list,
                                       const char *string)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .HTTP_API_SlistAppend(list, string);
}

void HTTP_API_SlistFreeAll(HTTP_API_Slist_t *list)
{
    GetInstance<AppEngine_subscribermanagementMock>()
        .HTTP_API_SlistFreeAll(list);
}

SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                   SYSTEMCONFIG_HANDLE *handle)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .SYSTEMCONFIG_OpenFile(filename, handle);
}

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .SYSTEMCONFIG_CloseFile(handle);
}

SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(SYSTEMCONFIG_HANDLE handle,
                                          const char *section,
                                          const char *keyword,
                                          uint32_t *buffer_len,
                                          char *buffer)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .SYSTEMCONFIG_GetStringValue(handle, section, keyword, buffer_len,
                                     buffer);
}

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue(SYSTEMCONFIG_HANDLE handle,
                                           const char *section,
                                           const char *keyword,
                                           uint32_t *value)
{
    return GetInstance<AppEngine_subscribermanagementMock>()
        .SYSTEMCONFIG_GetIntegerValue(handle, section, keyword, value);
}

/**
* @Test Case Number: 1
* @brief: A NULL output pointer is safely ignored by the result accessor.
* @details: The accessor accepts a NULL output pointer and returns without
*           attempting to write through it.
* @param[in]    : result = NULL
* @return       : None; no crash or memory write occurs
**/
TEST_F(AppEngineSubscribeManagementTest,
       GetReportNetworkStatusResult_NullOutput_TestNegative)
{
    ENGAPISubscrMgmtGetReportNetworkStatusResult(NULL);
}

/**
* @Test Case Number: 2
* @brief: The accessor copies the complete current result snapshot.
* @details: If no report has run yet, the snapshot is the initialized invalid
*           value. The caller buffer is poisoned before the copy to verify
*           that the accessor returns the complete current snapshot regardless
*           of prior test execution order.
* @param[in]    : result = valid pointer to a result structure
* @return       : result is an empty initial snapshot
**/
TEST_F(AppEngineSubscribeManagementTest,
       GetReportNetworkStatusResult_SnapshotCopy_TestPositive)
{
    REPORT_NETWORK_STATUS_RESULT expected;
    REPORT_NETWORK_STATUS_RESULT result;

    ENGAPISubscrMgmtGetReportNetworkStatusResult(&expected);
    std::memset(&result, 0xA5, sizeof(result));
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);

    EXPECT_EQ(result.timestamp, expected.timestamp);
    EXPECT_EQ(result.status, expected.status);
    EXPECT_TRUE(std::equal(std::begin(result.error_code),
                           std::end(result.error_code),
                           std::begin(expected.error_code)));
    if (expected.timestamp == 0)
    {
        EXPECT_EQ(expected.status, SBS_STATUS_INVALID);
        EXPECT_TRUE(std::all_of(
            std::begin(expected.error_code),
            std::end(expected.error_code),
            [](UBYTE byte) { return byte == 0; }));
    }
}

/**
* @Test Case Number: 3
* @brief: Initialization succeeds when the HTTP client initializes.
* @details: The module initialization entry point forwards to the HTTP client
*           initialization boundary exactly once.
* @param[in]    : HTTP client initialization returns OK
* @return       : None; initialization completes normally
**/
TEST_F(AppEngineSubscribeManagementTest, InitWithHttpClientSuccess_TestPositive)
{
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_Initialise())
        .Times(1)
        .WillOnce(Return(OK));

    SUBSCRIBERMANAGEMENT_Init();
}

/**
* @Test Case Number: 4
* @brief: Initialization tolerates HTTP client initialization failure.
* @details: The module has no status return, so the failure is handled
*           internally without propagating an exception or crashing.
* @param[in]    : HTTP client initialization returns ERROR
* @return       : None
**/
TEST_F(AppEngineSubscribeManagementTest, InitWithHttpClientFailure_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_Initialise())
        .Times(1)
        .WillOnce(Return(ERROR));

    SUBSCRIBERMANAGEMENT_Init();
}

/**
* @Test Case Number: 5
* @brief: A renewal request is rejected when no listener is registered.
* @details: This gate is checked before configuration loading or dispatch;
*           calling the API with no listener therefore has no side effects.
* @param[in]    : Renewal listener is NULL
* @return       : ERROR and no config or HTTP request is issued
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeWithoutListener_TestNegative)
{
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                SYSTEMCONFIG_OpenFile(_, _))
        .Times(0);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(0);

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), ERROR);
}

/**
* @Test Case Number: 6
* @brief: A registered listener permits configured renewal dispatch.
* @details: The config is loaded and the encoded LoginAuthority POST is
*           dispatched. A synchronous transport failure leaves the request
*           retryable and returns ERROR.
* @param[in]    : Valid test config; HTTP dispatch returns ERROR
* @return       : ERROR
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeConfiguredDispatchFailure_TestNegative)
{
    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);

    /* Nine string reads on first load: six server/credential/certificate
     * values and three URL paths. A cached config must not read again. */
    const int loads = login_headers_created ? 0 : 1;
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                SYSTEMCONFIG_GetStringValue(_, _, _, _, _))
        .Times(7 * loads);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                SYSTEMCONFIG_GetStringValue(
                    _, _, StrEq("login_authority_username"), _, _))
        .Times(loads);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                SYSTEMCONFIG_GetStringValue(
                    _, _, StrEq("login_authority_password"), _, _))
        .Times(loads);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(1)
        .WillOnce(Invoke([](UBYTE *url, auto async_callback, void *, void *,
                            APPENG_HTTP_REQUEST_METHOD method, ULONG request_id,
                            HTTP_OPTION_VALUES *options, USHORT option_count,
                            HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/auth");
            EXPECT_NE(async_callback, nullptr);
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            EXPECT_NE(request_id, 0UL);
            EXPECT_EQ(option_count, 8);
            EXPECT_EQ(options[0].http_option, HTTP_API_OPT_HTTPHEADER);
            EXPECT_EQ(options[1].http_option, HTTP_API_OPT_POSTFIELDS);
            const char *body = static_cast<const char *>(options[1].option_value);
            EXPECT_EQ(std::strncmp(body, "grant_type=password&username=a+b%26c&",
                                   std::strlen("grant_type=password&username=a+b%26c&")), 0);
            EXPECT_NE(std::strstr(body, "p%2Bq%3Dr"), nullptr);
            EXPECT_EQ(reinterpret_cast<uintptr_t>(options[2].option_value), 30U);
            EXPECT_STREQ(static_cast<const char *>(options[4].option_value),
                         "/etc/test-ca");
            EXPECT_STREQ(static_cast<const char *>(options[5].option_value),
                         "/etc/test-info");
            *handle = nullptr;
            return ERROR;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(4)
        .WillRepeatedly(Return(OK));

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), ERROR);
}

/**
* @Test Case Number: 7
* @brief: A new renewal trigger defers replacement of an in-flight request.
* @details: An active LoginAuthority transfer is cancelled once. Repeated
*           triggers do not dispatch while cancellation is pending. Only its
*           posted completion event releases the slot and schedules replacement.
* @param[in]    : Listener registered; HTTP dispatch and timer scheduling succeed
* @return       : OK
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeWhileInFlight_TestPositive)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, 1);
    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);
    HTTP_API_ASYNC_NotificationCB_t old_callback = nullptr;
    void *old_id = nullptr;
    TIMEUTIL_TIMER *replacement_timer = nullptr;
    TIMEUTIL_TIMER *failure_timer = nullptr;
    auto *old_handle = reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{1});

    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(2)
        .WillOnce(Invoke([&](UBYTE *url, auto callback, void *, void *,
                            APPENG_HTTP_REQUEST_METHOD, ULONG request_id,
                            HTTP_OPTION_VALUES *, USHORT,
                            HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/auth");
            old_callback = callback;
            old_id = reinterpret_cast<void *>(static_cast<uintptr_t>(request_id));
            *handle = old_handle;
            return OK;
        }))
        .WillOnce(Invoke([](UBYTE *, auto, void *, void *,
                            APPENG_HTTP_REQUEST_METHOD, ULONG,
                            HTTP_OPTION_VALUES *, USHORT,
                            HTTP_API_Handle_t **handle) {
            *handle = nullptr;
            return ERROR;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_CancelRequest(old_handle))
        .Times(1).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_SessionDestroy(old_handle)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(14)
        .WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(2)
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            replacement_timer = timer;
            return OK;
        }))
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            failure_timer = timer;
            return OK;
        }));

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    EXPECT_EQ(renewal_listener_calls, 0U);
    ASSERT_NE(old_callback, nullptr);
    old_callback(old_handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED, 0, old_id);
    EXPECT_EQ(replacement_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    ASSERT_NE(replacement_timer, nullptr);
    EXPECT_EQ(replacement_timer->timer_proc(replacement_timer), ERROR);
    ASSERT_NE(failure_timer, nullptr);
    EXPECT_EQ(failure_timer->timer_proc(failure_timer), OK);
    EXPECT_EQ(renewal_listener_calls, 1U);
}

/**
* @Test Case Number: 8
* @brief: A terminal authentication response reaches the registered listener.
* @details: A configured request receives HTTP 200 without the required
*           access token. Its posted event schedules a notification timer;
*           notification occurs only after that timer fires.
* @param[in]    : Registered listener; response body has no access token
* @return       : Listener receives FAILED with the generic failure reason
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeNotifiesRegisteredListener_TestNegative)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, 1);
    HTTP_API_ASYNC_NotificationCB_t response_callback = nullptr;
    void *write_callback_arg = nullptr;
    void *request_id_arg = nullptr;
    using RenewalWriteCallback = size_t (*)(void *, size_t, size_t, void *);

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);

    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(1)
        .WillOnce(Invoke([&](UBYTE *url,
                            HTTP_API_ASYNC_NotificationCB_t callback,
                            void *write_callback, void *,
                            APPENG_HTTP_REQUEST_METHOD method,
                            ULONG request_id, HTTP_OPTION_VALUES *, USHORT,
                            HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/auth");
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            EXPECT_NE(request_id, 0UL);
            response_callback = callback;
            write_callback_arg = write_callback;
            request_id_arg =
                reinterpret_cast<void *>(static_cast<uintptr_t>(request_id));
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(200UL), Return(HTTP_API_E_OK)));
    TIMEUTIL_TIMER *notification_timer = nullptr;
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(10)
        .WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(1)
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            notification_timer = timer;
            return OK;
        }));

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(response_callback, nullptr);
    ASSERT_NE(write_callback_arg, nullptr);

    const char response[] = "{\"unexpected\":\"response\"}";
    RenewalWriteCallback write_callback =
        reinterpret_cast<RenewalWriteCallback>(write_callback_arg);
    EXPECT_EQ(write_callback(const_cast<char *>(response), 1,
                             sizeof(response) - 1, request_id_arg),
              sizeof(response) - 1);
    response_callback(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0,
                      request_id_arg);

    EXPECT_EQ(notification_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(renewal_listener_calls, 0U);
    ASSERT_NE(notification_timer, nullptr);
    EXPECT_EQ(notification_timer->timer_proc(notification_timer), OK);
    EXPECT_EQ(renewal_listener_calls, 1U);
    EXPECT_EQ(renewal_listener_status, SBS_STATUS_FAILED);
    EXPECT_EQ(renewal_listener_failure, RENEWAL_FAILURE_REASON_OTHERS);
}

/**
* @Test Case Number: 9
* @brief: A successful renewal flow delivers the activation code to its listener.
* @details: The configured LoginAuthority POST returns an access token, its
*           activation timer starts the smart-card POST request, and a
*           successful isSuccess response is delivered by notification timer.
* @param[in]    : Valid config; both HTTP responses are successful
* @return       : Listener receives the activation code and timestamps
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeSuccessfulEndToEndNotifiesListener_TestPositive)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, 2);
    HTTP_API_ASYNC_NotificationCB_t login_authority_callback = nullptr;
    HTTP_API_ASYNC_NotificationCB_t activation_code_callback = nullptr;
    void *login_authority_write_callback_arg = nullptr;
    void *activation_code_write_callback_arg = nullptr;
    void *request_id_arg = nullptr;
    TIMEUTIL_TIMER *activation_timer = nullptr;
    HTTP_API_Slist_t header_list = {};
    using RenewalWriteCallback = size_t (*)(void *, size_t, size_t, void *);

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);

    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(2)
        .WillOnce(Invoke([&](UBYTE *url,
                            HTTP_API_ASYNC_NotificationCB_t callback,
                            void *write_callback, void *,
                            APPENG_HTTP_REQUEST_METHOD method,
                            ULONG request_id, HTTP_OPTION_VALUES *, USHORT,
                            HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/auth");
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            EXPECT_NE(request_id, 0UL);
            login_authority_callback = callback;
            login_authority_write_callback_arg = write_callback;
            request_id_arg =
                reinterpret_cast<void *>(static_cast<uintptr_t>(request_id));
            *handle = nullptr;
            return OK;
        }))
        .WillOnce(Invoke([&](UBYTE *url,
                             HTTP_API_ASYNC_NotificationCB_t callback,
                             void *write_callback, void *,
                             APPENG_HTTP_REQUEST_METHOD method,
                             ULONG request_id, HTTP_OPTION_VALUES *options,
                             USHORT option_count, HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/code");
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            EXPECT_NE(request_id, 0UL);
            EXPECT_EQ(option_count, 8);
            EXPECT_EQ(reinterpret_cast<uintptr_t>(options[2].option_value),
                      30U);
            EXPECT_STREQ(static_cast<const char *>(options[4].option_value),
                         "/etc/test-ca");
            EXPECT_STREQ(static_cast<const char *>(options[5].option_value),
                         "/etc/test-info");
            activation_code_callback = callback;
            activation_code_write_callback_arg = write_callback;
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                ENGAPIVideoguardGetCardStatus(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(CA_CARD_READY), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                VIDEOGUARD_GetSmartCardID(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(12345UL), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(_, _))
        .Times(1)
        .WillOnce(Invoke([](ULONG size, void **request_data) {
            *request_data = std::malloc(size);
            return (*request_data != nullptr) ? OK : ERROR;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistAppend(_, _))
        .Times(login_headers_created ? 3 : 4)
        .WillRepeatedly(Invoke([&](HTTP_API_Slist_t *list,
                                   const char *header) {
            if (std::strcmp(header,
                    "Content-Type: application/x-www-form-urlencoded") == 0)
            {
                login_headers_created = true;
                return &login_headers;
            }
            if (list == nullptr)
            {
                EXPECT_STREQ(header, "Accept:application/json");
            }
            else if (std::strcmp(header, "Content-Type:application/json") == 0)
            {
                EXPECT_EQ(list, &header_list);
            }
            else
            {
                EXPECT_EQ(list, &header_list);
            }
            return &header_list;
        }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(2)
        .WillRepeatedly(DoAll(
            SetArgPointee<2>(200UL), Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistFreeAll(&header_list))
        .Times(1);
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(_))
        .Times(1)
        .WillOnce(Invoke([](void *request_data) {
            std::free(request_data);
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(10)
        .WillRepeatedly(Return(OK));
    TIMEUTIL_TIMER *notification_timer = nullptr;
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(2)
        .WillRepeatedly(Invoke([&](TIMEUTIL_TIMER *timer) {
            if (activation_timer == nullptr) activation_timer = timer;
            else notification_timer = timer;
            return OK;
        }));

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(login_authority_callback, nullptr);
    const char login_response[] = "{\"access_token\":\"test-token\"}";
    auto login_writer = reinterpret_cast<RenewalWriteCallback>(
        login_authority_write_callback_arg);
    EXPECT_EQ(login_writer(const_cast<char *>(login_response), 1,
                           sizeof(login_response) - 1, request_id_arg),
              sizeof(login_response) - 1);
    login_authority_callback(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                             0, request_id_arg);

    EXPECT_EQ(activation_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    ASSERT_NE(activation_timer, nullptr);
    ASSERT_NE(activation_timer->timer_proc, nullptr);
    EXPECT_EQ(activation_timer->timer_proc(activation_timer), OK);

    ASSERT_NE(activation_code_callback, nullptr);
    const char activation_response[] =
        "{\"isSuccess\":true,\"code\":\"CODE-321\",\"iat\":111,\"exp\":222}";
    auto activation_writer = reinterpret_cast<RenewalWriteCallback>(
        activation_code_write_callback_arg);
    EXPECT_EQ(activation_writer(const_cast<char *>(activation_response), 1,
                                sizeof(activation_response) - 1,
                                request_id_arg),
              sizeof(activation_response) - 1);
    activation_code_callback(nullptr,
                             HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED,
                             0, request_id_arg);

    EXPECT_EQ(notification_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(renewal_listener_calls, 0U);
    ASSERT_NE(notification_timer, nullptr);
    EXPECT_EQ(notification_timer->timer_proc(notification_timer), OK);
    EXPECT_EQ(renewal_listener_calls, 1U);
    EXPECT_EQ(renewal_listener_status, SBS_STATUS_SUCCESS);
    EXPECT_EQ(renewal_listener_failure, RENEWAL_FAILURE_REASON_NONE);
    EXPECT_STREQ(reinterpret_cast<const char *>(
                     renewal_listener_activation_code),
                 "CODE-321");
    EXPECT_EQ(renewal_listener_generation_date, 111UL);
    EXPECT_EQ(renewal_listener_expiry_date, 222UL);
}

/**
* @Test Case Number: 10
* @brief: Network-status failure snapshot and in-flight trigger gate are handled.
* @details: A synchronous LoginAuthority transport failure records a local
*           error. A duplicate trigger is ignored during the next dispatch;
*           an HTTP 503 then records only its status after retry exhaustion.
*           Combining these transitions keeps the module's private context
*           independent of test execution order.
* @param[in]    : Valid config; first dispatch fails and the next succeeds
* @return       : ERROR for the failed request; OK for the later triggers
**/
TEST_F(AppEngineSubscribeManagementTest,
       HandleReportNetworkStatusFailureSnapshotAndInFlightGate_TestNegative)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, 1);
    HTTP_API_ASYNC_NotificationCB_t callback = nullptr;
    void *user_data = nullptr;
    TIMEUTIL_TIMER *retry = nullptr;
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(2)
        .WillOnce(Invoke([](UBYTE *url, auto, void *, void *,
                            APPENG_HTTP_REQUEST_METHOD method, ULONG request_id,
                            HTTP_OPTION_VALUES *options, USHORT option_count,
                            HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/auth");
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            EXPECT_NE(request_id, 0UL);
            EXPECT_EQ(option_count, 8);
            EXPECT_EQ(reinterpret_cast<uintptr_t>(options[2].option_value), 30U);
            *handle = nullptr;
            return ERROR;
        }))
        .WillOnce(Invoke([&](UBYTE *url, auto cb, void *, void *,
                            APPENG_HTTP_REQUEST_METHOD method, ULONG request_id,
                            HTTP_OPTION_VALUES *options, USHORT option_count,
                            HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/auth");
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            EXPECT_NE(request_id, 0UL);
            EXPECT_EQ(option_count, 8);
            EXPECT_EQ(reinterpret_cast<uintptr_t>(options[2].option_value), 30U);
            callback = cb;
            user_data = reinterpret_cast<void *>(static_cast<uintptr_t>(request_id));
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(13)
        .WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(3)
        .WillOnce(Return(OK)) /* First request's response poll timer. */
        .WillOnce(Return(OK)) /* Second request's response poll timer. */
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            retry = timer;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(503UL), Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
                ENGAPIAppBaseGetCurrentLocalTimeAsLong(_))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<0>(123UL), Return(OK)));

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), ERROR);

    REPORT_NETWORK_STATUS_RESULT result;
    std::memset(&result, 0xA5, sizeof(result));
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);

    EXPECT_EQ(result.timestamp, 123UL);
    EXPECT_EQ(result.status, SBS_STATUS_FAILED);
    EXPECT_STREQ(reinterpret_cast<const char *>(result.error_code),
                 "ERR-LOCAL-ERROR");

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    ASSERT_NE(callback, nullptr);
    callback(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, user_data);
    EXPECT_EQ(retry, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);
    ASSERT_NE(retry, nullptr);
    EXPECT_EQ(retry->timer_proc(retry), OK);
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
    EXPECT_EQ(result.status, SBS_STATUS_FAILED);
    EXPECT_STREQ(reinterpret_cast<const char *>(result.error_code), "503");
}

/**
* @Test Case Number: 11
* @brief: A non-200 login response retries before notifying the listener.
* @details: With retries disabled, a 503 response containing a misleading
*           business error schedules a deferred timeout notification. The
*           listener sees the synthesized HTTP error only after retry and
*           notification timers.
* @param[in]    : Registered listener; HTTP status 503 and error JSON
* @return       : OK dispatch; deferred FAILED event with ERR-HTTP-503
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeHttpFailureRetriesBeforeTimeout_TestNegative)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, 1);
    HTTP_API_ASYNC_NotificationCB_t callback = nullptr;
    void *user_data = nullptr;
    void *writer = nullptr;
    TIMEUTIL_TIMER *retry = nullptr;
    TIMEUTIL_TIMER *notification = nullptr;

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(1)
        .WillOnce(Invoke([&](UBYTE *, auto cb, void *write_cb, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **handle) {
            callback = cb;
            writer = write_cb;
            user_data = reinterpret_cast<void *>(static_cast<uintptr_t>(id));
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(503UL), Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(11).WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(2)
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            retry = timer;
            return OK;
        }))
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            notification = timer;
            return OK;
        }));

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(callback, nullptr);
    const char response[] = "{\"error\":\"wrong-code\"}";
    auto write = reinterpret_cast<size_t (*)(void *, size_t, size_t, void *)>(
        writer);
    ASSERT_NE(write, nullptr);
    EXPECT_EQ(write(const_cast<char *>(response), 1, sizeof(response) - 1,
                    user_data), sizeof(response) - 1);
    callback(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, user_data);
    EXPECT_EQ(retry, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(renewal_listener_calls, 0U);
    ASSERT_NE(retry, nullptr);
    EXPECT_EQ(retry->timer_proc(retry), OK);
    ASSERT_NE(notification, nullptr);
    EXPECT_EQ(notification->timer_proc(notification), OK);
    EXPECT_EQ(renewal_listener_calls, 1U);
    EXPECT_EQ(renewal_listener_status, SBS_STATUS_FAILED);
    EXPECT_EQ(renewal_listener_failure, RENEWAL_FAILURE_REASON_TIME_OUT);
    EXPECT_STREQ(reinterpret_cast<const char *>(renewal_listener_error_code),
                 "ERR-HTTP-503");
}

/**
* @Test Case Number: 12
* @brief: A business failure uses the nested error code, not the empty code.
* @details: HTTP 200 with isSuccess=false is terminal. Delivery is deferred
*           until the notification timer; the top-level code is a decoy.
* @param[in]    : Login token and activation failure with nested ERR-30
* @return       : FAILED event with illegitimate-usage reason and ERR-30
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeBusinessFailureUsesNestedError_TestNegative)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, 2);
    HTTP_API_ASYNC_NotificationCB_t login = nullptr;
    HTTP_API_ASYNC_NotificationCB_t activation = nullptr;
    void *login_writer = nullptr;
    void *activation_writer = nullptr;
    void *id_arg = nullptr;
    TIMEUTIL_TIMER *activation_timer = nullptr;
    TIMEUTIL_TIMER *notification_timer = nullptr;
    HTTP_API_Slist_t headers = {};

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(2)
        .WillOnce(Invoke([&](UBYTE *, auto callback, void *write_cb, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **handle) {
            login = callback;
            login_writer = write_cb;
            id_arg = reinterpret_cast<void *>(static_cast<uintptr_t>(id));
            *handle = nullptr;
            return OK;
        }))
        .WillOnce(Invoke([&](UBYTE *url, auto callback, void *write_cb, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG,
                             HTTP_OPTION_VALUES *options, USHORT,
                             HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/code");
            EXPECT_STREQ(static_cast<const char *>(options[1].option_value),
                         "{\"ScNumber\":\"12345\"}");
            activation = callback;
            activation_writer = write_cb;
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                ENGAPIVideoguardGetCardStatus(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(CA_CARD_READY), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                VIDEOGUARD_GetSmartCardID(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(12345UL), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(_, _))
        .Times(1)
        .WillOnce(Invoke([](ULONG size, void **ptr) {
            *ptr = std::malloc(size);
            return *ptr ? OK : ERROR;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistAppend(_, _))
        .Times(login_headers_created ? 3 : 4)
        .WillRepeatedly(Invoke([&](HTTP_API_Slist_t *, const char *header) {
            if (std::strcmp(header,
                    "Content-Type: application/x-www-form-urlencoded") == 0)
            {
                login_headers_created = true;
                return &login_headers;
            }
            return &headers;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistFreeAll(&headers)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(_))
        .Times(1)
        .WillOnce(Invoke([](void *ptr) { std::free(ptr); }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<2>(200UL), Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(10).WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(2)
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            activation_timer = timer;
            return OK;
        }))
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            notification_timer = timer;
            return OK;
        }));

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(login, nullptr);
    using Writer = size_t (*)(void *, size_t, size_t, void *);
    const char login_response[] = "{\"access_token\":\"test-token\"}";
    auto write_login = reinterpret_cast<Writer>(login_writer);
    ASSERT_NE(write_login, nullptr);
    EXPECT_EQ(write_login(const_cast<char *>(login_response), 1,
                          sizeof(login_response) - 1, id_arg),
              sizeof(login_response) - 1);
    login(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, id_arg);
    EXPECT_EQ(activation_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    ASSERT_NE(activation_timer, nullptr);
    EXPECT_EQ(activation_timer->timer_proc(activation_timer), OK);
    ASSERT_NE(activation, nullptr);
    const char failure[] =
        "{\"isSuccess\":false,\"code\":\"\",\"error\":"
        "{\"code\":\"ERR-30\",\"description\":{}}}";
    auto write_activation = reinterpret_cast<Writer>(activation_writer);
    ASSERT_NE(write_activation, nullptr);
    EXPECT_EQ(write_activation(const_cast<char *>(failure), 1,
                               sizeof(failure) - 1, id_arg),
              sizeof(failure) - 1);
    activation(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, id_arg);
    EXPECT_EQ(notification_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(renewal_listener_calls, 0U);
    ASSERT_NE(notification_timer, nullptr);
    EXPECT_EQ(notification_timer->timer_proc(notification_timer), OK);
    EXPECT_EQ(renewal_listener_calls, 1U);
    EXPECT_EQ(renewal_listener_status, SBS_STATUS_FAILED);
    EXPECT_EQ(renewal_listener_failure,
              RENEWAL_FAILURE_REASON_NW_ILLIGITIMATE_USAGE);
    EXPECT_STREQ(reinterpret_cast<const char *>(renewal_listener_error_code),
                 "ERR-30");
}

/* The two invalid activation payloads share the same real HTTP callback
 * setup; only the response and expected local error code differ. */
void AppEngineSubscribeManagementTest::RunInvalidActivationResponse(
    const char *response, const char *expected_error_code)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, 2);
    HTTP_API_ASYNC_NotificationCB_t login = nullptr;
    HTTP_API_ASYNC_NotificationCB_t activation = nullptr;
    void *login_writer = nullptr;
    void *activation_writer = nullptr;
    void *id_arg = nullptr;
    TIMEUTIL_TIMER *activation_timer = nullptr;
    TIMEUTIL_TIMER *notification_timer = nullptr;
    HTTP_API_Slist_t headers = {};

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(2)
        .WillOnce(Invoke([&](UBYTE *, auto callback, void *write_cb, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **handle) {
            login = callback;
            login_writer = write_cb;
            id_arg = reinterpret_cast<void *>(static_cast<uintptr_t>(id));
            *handle = nullptr;
            return OK;
        }))
        .WillOnce(Invoke([&](UBYTE *, auto callback, void *write_cb, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **handle) {
            activation = callback;
            activation_writer = write_cb;
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                ENGAPIVideoguardGetCardStatus(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(CA_CARD_READY), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                VIDEOGUARD_GetSmartCardID(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(12345UL), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(_, _))
        .Times(1)
        .WillOnce(Invoke([](ULONG size, void **ptr) {
            *ptr = std::malloc(size);
            return *ptr ? OK : ERROR;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistAppend(_, _))
        .Times(login_headers_created ? 3 : 4)
        .WillRepeatedly(Invoke([&](HTTP_API_Slist_t *, const char *header) {
            if (std::strcmp(header,
                    "Content-Type: application/x-www-form-urlencoded") == 0)
            {
                login_headers_created = true;
                return &login_headers;
            }
            return &headers;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistFreeAll(&headers)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(_))
        .Times(1)
        .WillOnce(Invoke([](void *ptr) { std::free(ptr); }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<2>(200UL), Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(10).WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(2)
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            activation_timer = timer;
            return OK;
        }))
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            notification_timer = timer;
            return OK;
        }));

    EXPECT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(login, nullptr);
    using Writer = size_t (*)(void *, size_t, size_t, void *);
    const char login_response[] = "{\"access_token\":\"test-token\"}";
    auto write_login = reinterpret_cast<Writer>(login_writer);
    ASSERT_NE(write_login, nullptr);
    EXPECT_EQ(write_login(const_cast<char *>(login_response), 1,
                          sizeof(login_response) - 1, id_arg),
              sizeof(login_response) - 1);
    login(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, id_arg);
    EXPECT_EQ(activation_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    ASSERT_NE(activation_timer, nullptr);
    EXPECT_EQ(activation_timer->timer_proc(activation_timer), OK);
    ASSERT_NE(activation, nullptr);
    auto write_activation = reinterpret_cast<Writer>(activation_writer);
    ASSERT_NE(write_activation, nullptr);
    EXPECT_EQ(write_activation(const_cast<char *>(response), 1,
                               std::strlen(response), id_arg),
              std::strlen(response));
    activation(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, id_arg);
    EXPECT_EQ(notification_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE);
    EXPECT_EQ(renewal_listener_calls, 0U);
    ASSERT_NE(notification_timer, nullptr);
    EXPECT_EQ(notification_timer->timer_proc(notification_timer), OK);
    EXPECT_EQ(renewal_listener_calls, 1U);
    EXPECT_EQ(renewal_listener_status, SBS_STATUS_FAILED);
    EXPECT_EQ(renewal_listener_failure, RENEWAL_FAILURE_REASON_OTHERS);
    EXPECT_STREQ(reinterpret_cast<const char *>(renewal_listener_error_code),
                 expected_error_code);
}

/**
* @Test Case Number: 13
* @brief: Missing isSuccess must not activate a decoy code.
* @details: An HTTP 200 activation response with a code but no isSuccess
*           delivers a deferred invalid-response failure.
* @param[in]    : Valid login token, response without isSuccess
* @return       : FAILED event with ERR-INVALID-RESPONSE
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeMissingIsSuccess_TestNegative)
{
    RunInvalidActivationResponse("{\"code\":\"DECOY\"}",
                                 "ERR-INVALID-RESPONSE");
}

/**
* @Test Case Number: 14
* @brief: A true isSuccess without a code is a terminal failure.
* @details: The activation response's valid boolean must be accompanied by
*           a nonempty code; the listener is notified on a timer.
* @param[in]    : Valid login token, isSuccess=true with no code
* @return       : FAILED event with ERR-MISSING-CODE
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeMissingCode_TestNegative)
{
    RunInvalidActivationResponse("{\"isSuccess\":true}",
                                 "ERR-MISSING-CODE");
}

/**
* @Test Case Number: 15
* @brief: A successful report POST updates the network-status result snapshot.
* @details: LoginAuthority yields a token; a deferred report POST uses the
*           smart-card ID. The posted HTTP 200 report event records success
*           and releases its per-request body and header list.
* @param[in]    : Valid login, ready smart card, HTTP 200 report completion
* @return       : OK dispatch, SUCCESS result with timestamp and empty error
**/
TEST_F(AppEngineSubscribeManagementTest,
       HandleReportNetworkStatusSuccessfulPost_TestPositive)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, 2);
    HTTP_API_ASYNC_NotificationCB_t login = nullptr;
    HTTP_API_ASYNC_NotificationCB_t report = nullptr;
    void *login_writer = nullptr;
    void *id_arg = nullptr;
    TIMEUTIL_TIMER *report_timer = nullptr;
    HTTP_API_Slist_t headers = {};

    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(2)
        .WillOnce(Invoke([&](UBYTE *url, auto cb, void *write_cb, void *,
                             APPENG_HTTP_REQUEST_METHOD method, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/renewal/auth");
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            login = cb;
            login_writer = write_cb;
            id_arg = reinterpret_cast<void *>(static_cast<uintptr_t>(id));
            *handle = nullptr;
            return OK;
        }))
        .WillOnce(Invoke([&](UBYTE *url, auto cb, void *, void *,
                             APPENG_HTTP_REQUEST_METHOD method, ULONG id,
                             HTTP_OPTION_VALUES *options, USHORT count,
                             HTTP_API_Handle_t **handle) {
            EXPECT_STREQ(reinterpret_cast<const char *>(url),
                         "https://renewal.test:443/network/report");
            EXPECT_EQ(method, APPENG_HTTP_REQUEST_METHOD_POST);
            EXPECT_EQ(id, reinterpret_cast<uintptr_t>(id_arg));
            EXPECT_EQ(count, 8);
            EXPECT_STREQ(static_cast<const char *>(options[1].option_value),
                         "{\"ScNumber\":\"12345\"}");
            report = cb;
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(),
                ENGAPIVideoguardGetCardStatus(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(CA_CARD_READY), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                VIDEOGUARD_GetSmartCardID(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(12345UL), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_csprofileMock>(), APPBASE_Malloc(_, _))
        .Times(1)
        .WillOnce(Invoke([](ULONG size, void **ptr) {
            *ptr = std::malloc(size);
            return *ptr ? OK : ERROR;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistAppend(_, _))
        .Times(login_headers_created ? 3 : 4)
        .WillRepeatedly(Invoke([&](HTTP_API_Slist_t *, const char *header) {
            if (std::strcmp(header,
                    "Content-Type: application/x-www-form-urlencoded") == 0)
            {
                login_headers_created = true;
                return &login_headers;
            }
            return &headers;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTP_API_SlistFreeAll(&headers)).Times(1);
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(), APIFree(_))
        .Times(1)
        .WillOnce(Invoke([](void *ptr) { std::free(ptr); }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(2)
        .WillRepeatedly(DoAll(SetArgPointee<2>(200UL), Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
                ENGAPIAppBaseGetCurrentLocalTimeAsLong(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(456UL), Return(OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(6).WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(2)
        .WillOnce(Return(OK)) /* Response poll timer precedes HTTP dispatch. */
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            report_timer = timer;
            return OK;
        }));

    EXPECT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    ASSERT_NE(login, nullptr);
    using Writer = size_t (*)(void *, size_t, size_t, void *);
    const char response[] = "{\"access_token\":\"test-token\"}";
    auto write = reinterpret_cast<Writer>(login_writer);
    ASSERT_NE(write, nullptr);
    EXPECT_EQ(write(const_cast<char *>(response), 1, sizeof(response) - 1,
                    id_arg), sizeof(response) - 1);
    login(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, id_arg);
    EXPECT_EQ(report_timer, nullptr);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);
    ASSERT_NE(report_timer, nullptr);
    EXPECT_EQ(report_timer->timer_proc(report_timer), OK);
    ASSERT_NE(report, nullptr);
    report(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, id_arg);
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);

    REPORT_NETWORK_STATUS_RESULT result = {};
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
    EXPECT_EQ(result.timestamp, 456UL);
    EXPECT_EQ(result.status, SBS_STATUS_SUCCESS);
    EXPECT_STREQ(reinterpret_cast<const char *>(result.error_code), "");
    EXPECT_EQ(renewal_listener_calls, 0U);
}

/**
* @Test Case Number: 16
* @brief: The next renewal consumes a completion whose event post failed.
* @details: A completed handle cannot be cancelled. Its parked response must
*           release the slot on the event thread and allow a deferred
*           replacement, without processing the old HTTP response.
* @param[in]    : Failed self-event post and failed cancel of completed handle
* @return       : OK replacement; one old-session destroy; deferred failure
**/
TEST_F(AppEngineSubscribeManagementTest,
       RequestRenewalCodeFailedEventPostConsumedByNextRequest_TestNegative)
{
    HTTP_API_ASYNC_NotificationCB_t callback = nullptr;
    void *user_data = nullptr;
    TIMEUTIL_TIMER *replacement = nullptr;
    TIMEUTIL_TIMER *notification = nullptr;
    auto *handle = reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{16});
    bool destroyed = false;
    int dispatches = 0;

    ENGAPISubscrMgmtRegisterRenewalCodeListener(RenewalListenerForTest);
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(2)
        .WillOnce(Invoke([&](UBYTE *, auto cb, void *, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **session) {
            ++dispatches;
            callback = cb;
            user_data = reinterpret_cast<void *>(static_cast<uintptr_t>(id));
            *session = handle;
            return OK;
        }))
        .WillOnce(Invoke([&](UBYTE *, auto, void *, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **session) {
            ++dispatches;
            EXPECT_NE(id, 0UL);
            EXPECT_NE(id, reinterpret_cast<uintptr_t>(user_data));
            EXPECT_TRUE(destroyed);
            *session = nullptr;
            return ERROR;
        }));
    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_CancelRequest(handle))
        .Times(1).WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_SessionDestroy(handle))
        .Times(1).WillOnce(Invoke([&](HTTP_API_Handle_t *) {
            destroyed = true;
        }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, _, _)).Times(0);
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                APISendSelfEvent(
                    AP_EV_MISC_SUBSCRMGMT_RENEWAL_HTTP_RESPONSE, _, _))
        .Times(1).WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(14).WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(2)
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            replacement = timer;
            return OK;
        }))
        .WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
            notification = timer;
            return OK;
        }));

    ASSERT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    ASSERT_NE(callback, nullptr);
    callback(handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, user_data);
    EXPECT_FALSE(destroyed);
    EXPECT_EQ(replacement, nullptr);
    EXPECT_EQ(dispatches, 1);
    EXPECT_EQ(renewal_listener_calls, 0U);

    /* A new event-thread request, not the worker, consumes the parked
     * handle. */
    ASSERT_EQ(ENGAPISubscrMgmtRequestRenewalCode(), OK);
    EXPECT_TRUE(destroyed);
    EXPECT_EQ(dispatches, 1);
    ASSERT_NE(replacement, nullptr);
    EXPECT_EQ(replacement->timer_proc(replacement), ERROR);
    EXPECT_EQ(dispatches, 2);
    ASSERT_NE(notification, nullptr);
    EXPECT_EQ(notification->timer_proc(notification), OK);
    EXPECT_EQ(renewal_listener_calls, 1U);
    EXPECT_EQ(renewal_listener_status, SBS_STATUS_FAILED);
}

/**
* @Test Case Number: 17
* @brief: The network response poll timer replays a failed event post once.
* @details: A completed login response is parked when posting fails. A later
*           poll rearms itself, processes HTTP 503 and schedules a retry.
*           Another poll must not replay it; retry exhaustion records 503.
* @param[in]    : Failed self-event post; HTTP 503; zero configured retries
* @return       : One response processed and session destroyed; FAILED snapshot
**/
TEST_F(AppEngineSubscribeManagementTest,
       HandleReportNetworkStatusFailedEventPostReplayedByPoll_TestNegative)
{
    HTTP_API_ASYNC_NotificationCB_t callback = nullptr;
    void *user_data = nullptr;
    TIMEUTIL_TIMER *poll = nullptr;
    TIMEUTIL_TIMER *retry = nullptr;
    auto *handle = reinterpret_cast<HTTP_API_Handle_t *>(uintptr_t{17});
    bool destroyed = false;
    bool processed = false;

    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(1)
        .WillOnce(Invoke([&](UBYTE *, auto cb, void *, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **session) {
            callback = cb;
            user_data = reinterpret_cast<void *>(static_cast<uintptr_t>(id));
            *session = handle;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                APISendSelfEvent(
                    AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, _, _))
        .Times(1).WillOnce(Return(ERROR));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(1)
        .WillOnce(Invoke([&](HTTP_API_Handle_t *, HTTP_API_Info_t,
                             ULONG *status) {
            processed = true;
            *status = 503;
            return HTTP_API_E_OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_SessionDestroy(handle))
        .Times(1).WillOnce(Invoke([&](HTTP_API_Handle_t *) {
            destroyed = true;
        }));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(7).WillRepeatedly(Return(OK));
    {
        ::testing::InSequence sequence;
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                    TIMEUTIL_SetTimer(_))
            .Times(1).WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
                poll = timer;
                EXPECT_EQ(timer->delay, 1UL);
                return OK;
            }));
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                    TIMEUTIL_SetTimer(::testing::Eq(::testing::ByRef(poll))))
            .Times(1).WillOnce(Return(OK));
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                    TIMEUTIL_SetTimer(_))
            .Times(1).WillOnce(Invoke([&](TIMEUTIL_TIMER *timer) {
                retry = timer;
                EXPECT_NE(timer, poll);
                return OK;
            }));
        EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                    TIMEUTIL_SetTimer(::testing::Eq(::testing::ByRef(poll))))
            .Times(1).WillOnce(Return(OK));
    }
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
                ENGAPIAppBaseGetCurrentLocalTimeAsLong(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(717UL), Return(OK)));

    ASSERT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    ASSERT_NE(callback, nullptr);
    ASSERT_NE(poll, nullptr);
    callback(handle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, user_data);
    EXPECT_FALSE(processed);
    EXPECT_FALSE(destroyed);
    EXPECT_EQ(retry, nullptr);

    EXPECT_EQ(poll->timer_proc(poll), OK);
    EXPECT_TRUE(processed);
    EXPECT_TRUE(destroyed);
    ASSERT_NE(retry, nullptr);
    /* Exact GetInfo/destroy counts also reject a second replay. */
    EXPECT_EQ(poll->timer_proc(poll), OK);
    EXPECT_EQ(retry->timer_proc(retry), OK);
    REPORT_NETWORK_STATUS_RESULT result = {};
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
    EXPECT_EQ(result.timestamp, 717UL);
    EXPECT_EQ(result.status, SBS_STATUS_FAILED);
    EXPECT_STREQ(reinterpret_cast<const char *>(result.error_code), "503");
    EXPECT_EQ(renewal_listener_calls, 0U);
}

/**
* @Test Case Number: 18
* @brief: A network login without an access token records ERR-ACCESS-TOKEN.
* @details: An HTTP 200 nonempty JSON object lacks the required bearer token.
*           Event-thread processing records a terminal failure, cancels the
*           response poll and never schedules a report or retry.
* @param[in]    : Login response {}; successful HTTP and self-event post
* @return       : Timestamped FAILED snapshot with ERR-ACCESS-TOKEN
**/
TEST_F(AppEngineSubscribeManagementTest,
       HandleReportNetworkStatusMissingAccessToken_TestNegative)
{
    ExpectHttpResponsePosts(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE, 1);
    HTTP_API_ASYNC_NotificationCB_t callback = nullptr;
    void *writer = nullptr;
    void *user_data = nullptr;

    EXPECT_CALL(GetInstance<AppEngine_subscribermanagementMock>(),
                HTTPCLIENT_SendAsyncRequest(_, _, _, _, _, _, _, _, _))
        .Times(1)
        .WillOnce(Invoke([&](UBYTE *, auto cb, void *write_cb, void *,
                             APPENG_HTTP_REQUEST_METHOD, ULONG id,
                             HTTP_OPTION_VALUES *, USHORT,
                             HTTP_API_Handle_t **handle) {
            callback = cb;
            writer = write_cb;
            user_data = reinterpret_cast<void *>(static_cast<uintptr_t>(id));
            *handle = nullptr;
            return OK;
        }));
    EXPECT_CALL(GetInstance<AppEngine_commercialiconMock>(),
                HTTP_API_GetInfo(_, HTTP_API_INFO_RESPONSE_CODE, _))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<2>(200UL), Return(HTTP_API_E_OK)));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_ClearTimer(_))
        .Times(4).WillRepeatedly(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_periodicRebootMock>(),
                TIMEUTIL_SetTimer(_))
        .Times(1).WillOnce(Return(OK));
    EXPECT_CALL(GetInstance<AppEngine_OwrParserMock>(),
                ENGAPIAppBaseGetCurrentLocalTimeAsLong(_))
        .Times(1)
        .WillOnce(DoAll(SetArgPointee<0>(818UL), Return(OK)));

    ASSERT_EQ(SUBSCRIBERMANAGEMENT_HandleReportNetworkStatusEMM(), OK);
    ASSERT_NE(callback, nullptr);
    using Writer = size_t (*)(void *, size_t, size_t, void *);
    auto write = reinterpret_cast<Writer>(writer);
    ASSERT_NE(write, nullptr);
    const char response[] = "{}";
    EXPECT_EQ(write(const_cast<char *>(response), 1, sizeof(response) - 1,
                    user_data), sizeof(response) - 1);
    REPORT_NETWORK_STATUS_RESULT before = {};
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&before);
    callback(nullptr, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, 0, user_data);

    REPORT_NETWORK_STATUS_RESULT pending = {};
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&pending);
    EXPECT_EQ(pending.timestamp, before.timestamp);
    EXPECT_EQ(pending.status, before.status);
    EXPECT_STREQ(reinterpret_cast<const char *>(pending.error_code),
                 reinterpret_cast<const char *>(before.error_code));
    DispatchHttpResponse(AP_EV_MISC_SUBSCRMGMT_NETWORK_HTTP_RESPONSE);

    REPORT_NETWORK_STATUS_RESULT result = {};
    ENGAPISubscrMgmtGetReportNetworkStatusResult(&result);
    EXPECT_EQ(result.timestamp, 818UL);
    EXPECT_EQ(result.status, SBS_STATUS_FAILED);
    EXPECT_STREQ(reinterpret_cast<const char *>(result.error_code),
                 "ERR-ACCESS-TOKEN");
    EXPECT_EQ(renewal_listener_calls, 0U);
}
